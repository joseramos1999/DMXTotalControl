/*
  DMX Total Control
  crashreport.cpp

  Copyright (c) DMX Total Control contributors

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0.txt

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
*/

#include <QGuiApplication>
#include <QRegularExpression>
#include <QJsonArray>
#include <QFileInfo>
#include <QSysInfo>
#include <QLocale>
#include <QScreen>
#include <QFile>
#include <QDir>

#include "crashreport.h"
#include "sessionguard.h"
#include "startupstate.h"
#include "sessionlog.h"
#include "updatechecker.h"
#include "fixturelibrary.h"
#include "appsettings.h"
#include "gdtfshare.h"
#include "dtccore.h"
#include "qlcconfig.h"

namespace
{

/* A token kept aside while the text is scrubbed: characters of the private
   use area that no rule (and no name) can match, its number inside */
QString tokenMark(int index)
{
    QString mark(QChar(0xE000));
    for (const QChar digit : QString::number(index))
        mark.append(QChar(0xE010 + digit.digitValue()));
    mark.append(QChar(0xE001));
    return mark;
}

/* The text of a line of the log: what follows "HH:mm:ss.zzz L T [category] " */
QString lineText(const QString &line, QString *category = nullptr)
{
    static const QRegularExpression timed(QStringLiteral("^\\d\\d:\\d\\d:\\d\\d\\.\\d\\d\\d \\S \\S+ \\[([^\\]]*)\\] (.*)$"));
    const QRegularExpressionMatch match = timed.match(line);
    if (match.hasMatch() == false)
        return line.trimmed();
    if (category != nullptr)
        *category = match.captured(1);
    return match.captured(2);
}

/* The IPv4 address $a.$b.$c.$d is of a private, local or multicast network
   (an Art-Net or sACN network: kept in the report) */
bool privateIpv4(int a, int b)
{
    return a == 0 || a == 10 || a == 127 || a == 2 || (a == 169 && b == 254) || (a == 172 && b >= 16 && b <= 31) ||
           (a == 192 && b == 168) || (a == 100 && b >= 64 && b <= 127) || a >= 224;
}

/* An IPv6 address that tells nothing of where: loopback, link-local,
   unique local, multicast */
bool privateIpv6(const QString &address)
{
    const QString a = address.toLower();
    if (a == QLatin1String("::1") || a == QLatin1String("::"))
        return true;
    return a.startsWith(QLatin1String("fe8")) || a.startsWith(QLatin1String("fe9")) ||
           a.startsWith(QLatin1String("fea")) || a.startsWith(QLatin1String("feb")) ||
           a.startsWith(QLatin1String("fc")) || a.startsWith(QLatin1String("fd")) || a.startsWith(QLatin1String("ff"));
}

/* Each name of $names (case-insensitive; 4 characters or more anywhere,
   shorter ones as a whole word) replaced by $mark in $text */
void replaceNames(QString &text, QStringList names, const QString &mark)
{
    // (the longest first: «Marta Lopez» before «Marta»)
    names.removeDuplicates();
    std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) { return a.size() > b.size(); });
    for (const QString &raw : std::as_const(names))
    {
        const QString name = raw.trimmed();
        if (name.size() < 2)
            continue;
        const QString escaped = QRegularExpression::escape(name);
        const QRegularExpression rule(name.size() >= 4 ? escaped
                                                       : QStringLiteral("(?<![\\p{L}\\p{N}_])") + escaped +
                                                         QStringLiteral("(?![\\p{L}\\p{N}_])"),
                                      QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
        text.replace(rule, mark);
    }
}

/* Where a path that starts at $start of $text ends, and its last extension */
int pathEnd(const QString &text, int start, QString *extension)
{
    // (what can't be in a path, or ends the text around it)
    static const QString stoppers = QStringLiteral("\"<>|*?\t\r\n\u00ab\u00bb\u201c\u201d");
    int run = start;
    while (run < text.size() && stoppers.contains(text.at(run)) == false &&
           (text.at(run).unicode() < 0xE000 || text.at(run).unicode() > 0xF8FF))
        run++;
    // (its last folder: the name of the file is after it)
    int lastSep = -1;
    for (int i = start; i < run; i++)
    {
        if (text.at(i) == QLatin1Char('/') || text.at(i) == QLatin1Char('\\'))
            lastSep = i;
    }
    const int nameStart = lastSep < 0 ? start : lastSep + 1;
    const QString rest = text.mid(nameStart, run - nameStart);
    // the name ends after its extension, one of the kinds of file the program
    // and its parts write (a space, a comma or the end after it): a dot in
    // the name («Boda 14.09 Marta.qxw», «Fiesta v1.2 final.qxw», «J.R.») is
    // no end of it (w2fix)...
    static const QRegularExpression withExtension(
        QStringLiteral("\\.(qxw|qxf|qxi|qxmd|qml|js|dll|exe|txt|log|json|xml|ini|csv|gdtf|mvr|d4|zip|bak|png|jpg|"
                       "jpeg|svg|wav|mp3|mp4|ttf|qm)(?=$|[\\s,;:)\\]]|\\.(?:\\s|$))"),
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = withExtension.match(rest);
    if (match.hasMatch())
    {
        *extension = match.captured(1);
        return nameStart + int(match.capturedEnd());
    }
    extension->clear();
    // ... a name with another dotted end (an unknown kind of file, a folder
    // «jose.ramos»): up to the last one, no extension kept ...
    static const QRegularExpression dotted(QStringLiteral("\\.[A-Za-z0-9]{1,8}(?=$|[\\s,;:)\\]]|\\.(?:\\s|$))"));
    int last = -1;
    QRegularExpressionMatchIterator it = dotted.globalMatch(rest);
    while (it.hasNext())
        last = int(it.next().capturedEnd());
    if (last >= 0)
        return nameStart + last;
    // ... or, without one, at the first space
    static const QRegularExpression stop(QStringLiteral("[\\s,;)\\]]"));
    const int space = int(rest.indexOf(stop));
    return space < 0 ? run : nameStart + space;
}

/* The paths of $text replaced by marks (<path>.qxw) */
void replacePaths(QString &text, QStringList &tokens)
{
    // C:\… C:/… \\server\share\… file:///… %LOCALAPPDATA%\…, and (w2fix) the
    // device and long paths \\?\… \\.\… (\\?\USB#VID_…#<serial>#{…})
    static const QRegularExpression start(QStringLiteral("(?<![A-Za-z0-9])(?:file:/{2,3}(?:[A-Za-z]:)?|[A-Za-z]:[\\\\/]|"
                                                         "\\\\\\\\[?.]\\\\|"
                                                         "\\\\\\\\(?=[^\\\\/\\s])|%[A-Za-z_][A-Za-z0-9_]*%[\\\\/])"));
    int from = 0;
    while (true)
    {
        const QRegularExpressionMatch match = start.match(text, from);
        if (match.hasMatch() == false)
            break;
        const int begin = int(match.capturedStart());
        QString extension;
        const int end = qMax(int(match.capturedEnd()), pathEnd(text, int(match.capturedEnd()), &extension));
        tokens.append(QStringLiteral("<path>") + (extension.isEmpty() ? QString() : QLatin1Char('.') + extension));
        const QString mark = tokenMark(int(tokens.size()) - 1);
        text.replace(begin, end - begin, mark);
        from = begin + int(mark.size());
    }
}

/* (w2fix) The names of the shows the whole paths of $text are of (a
   recovery copy: of its show, its hash and time taken off; the copy of an
   untitled show names none) */
QStringList showNamesIn(const QString &text)
{
    QStringList names;
    if (text.contains(QLatin1String(".qxw"), Qt::CaseInsensitive) == false)
        return names;
    static const QRegularExpression path(QStringLiteral("(?:[A-Za-z]:[\\\\/]|\\\\\\\\)[^\"<>|*?\\r\\n\\x{AB}\\x{BB}\\x{201C}\\x{201D}]*?"
                                                        "\\.qxw(?=$|[\\s,;:)\\]\"])"),
                                         QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression copySuffix(QStringLiteral("-[0-9a-fA-F]{8}(?:-\\d{4}-\\d\\d-\\d\\d_\\d\\d-\\d\\d-\\d\\d(?:_\\d+)?)?$"));
    static const QRegularExpression asideSuffix(QStringLiteral("-\\d{4}-\\d\\d-\\d\\d_\\d\\d-\\d\\d-\\d\\d(?:_\\d+)?$"));
    QRegularExpressionMatchIterator it = path.globalMatch(text);
    while (it.hasNext())
    {
        const QFileInfo file(QDir::fromNativeSeparators(it.next().captured(0)));
        QString name = file.completeBaseName();
        const QString folder = file.absoluteDir().dirName().toLower();
        if (folder == QLatin1String("autosave") || folder == QLatin1String("apartadas"))
        {
            name.remove(copySuffix);
            name.remove(asideSuffix);
        }
        name = name.trimmed();
        if (name.isEmpty() || name.compare(QLatin1String("autosave"), Qt::CaseInsensitive) == 0)
            continue;
        names.append(name);
    }
    return names;
}

/* A rule replaced by a mark of $token (the text of group $keep before it kept) */
void replaceRule(QString &text, const QRegularExpression &rule, QStringList &tokens, const QString &token,
                 const std::function<bool(const QRegularExpressionMatch &)> &applies = nullptr, int keep = 0)
{
    int from = 0;
    while (true)
    {
        const QRegularExpressionMatch match = rule.match(text, from);
        if (match.hasMatch() == false)
            break;
        if (applies && applies(match) == false)
        {
            from = int(match.capturedEnd());
            continue;
        }
        const int begin = keep > 0 ? int(match.capturedEnd(keep)) : int(match.capturedStart());
        const int end = int(match.capturedEnd());
        tokens.append(token);
        const QString mark = tokenMark(int(tokens.size()) - 1);
        text.replace(begin, end - begin, mark);
        from = begin + int(mark.size());
    }
}

} // namespace

CrashReport::CrashReport(DtcCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
{
}

/*********************************************************************
 * What goes out of the text
 *********************************************************************/

QString CrashReport::scrub(const QString &input, const Context &context)
{
    QString text = input;
    QStringList tokens;
    // (the private use area is the marks': none comes from outside)
    for (int i = 0; i < text.size(); i++)
    {
        if (text.at(i).unicode() >= 0xE000 && text.at(i).unicode() <= 0xE0FF)
            text[i] = QLatin1Char('?');
    }

    replacePaths(text, tokens);
    // (w2fix: a name with accents before the @ too: «José.Ramos@…»)
    static const QRegularExpression email(QStringLiteral("[\\p{L}\\p{N}._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}"),
                                          QRegularExpression::UseUnicodePropertiesOption);
    replaceRule(text, email, tokens, QStringLiteral("<email>"));
    // (w2fix) the instance of a USB device: its serial after VID and PID
    // («USB\VID_0403&PID_6001\A10KJXYZ»; the MIDI ports write ':' for '&')
    static const QRegularExpression usbId(QStringLiteral("(VID_[0-9A-Fa-f]{4}[&:]PID_[0-9A-Fa-f]{4})[#\\\\][A-Za-z0-9&:_.-]+"),
                                          QRegularExpression::CaseInsensitiveOption);
    replaceRule(text, usbId, tokens, QStringLiteral("#<serial>"), nullptr, 1);
    // the serial numbers of the interfaces ("S/N: A10KJXYZ", "serial EN123456")
    static const QRegularExpression serialMark(QStringLiteral("(S/N\\s*[:#]?\\s*)[A-Za-z0-9-]+"),
                                               QRegularExpression::CaseInsensitiveOption);
    replaceRule(text, serialMark, tokens, QStringLiteral("<serial>"), nullptr, 1);
    static const QRegularExpression serialWord(QStringLiteral("(\\bserial(?:\\s+number)?\\s*[:#=]?\\s*)[A-Za-z0-9]{8,}"),
                                               QRegularExpression::CaseInsensitiveOption);
    replaceRule(text, serialWord, tokens, QStringLiteral("<serial>"), nullptr, 1);
    static const QRegularExpression mac(QStringLiteral("(?<![0-9A-Fa-f:-])[0-9A-Fa-f]{2}([:-])[0-9A-Fa-f]{2}(?:\\1[0-9A-Fa-f]{2}){4}(?![0-9A-Fa-f:-])"));
    replaceRule(text, mac, tokens, QStringLiteral("<mac>"));
    static const QRegularExpression ipv4(QStringLiteral("(?<![0-9.])(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})(?![0-9]|\\.[0-9])"));
    replaceRule(text, ipv4, tokens, QStringLiteral("<ip>"), [](const QRegularExpressionMatch &m) {
        for (int i = 1; i <= 4; i++)
            if (m.captured(i).toInt() > 255)
                return false;
        return privateIpv4(m.captured(1).toInt(), m.captured(2).toInt()) == false;
    });
    // (eight groups, or two colons together with three groups or more: never
    // a time "23:41:07", nor «Doc::load»)
    static const QRegularExpression ipv6(QStringLiteral("(?<![0-9A-Za-z:.])((?:[0-9A-Fa-f]{1,4}:){7}[0-9A-Fa-f]{1,4}|"
                                                        "(?:[0-9A-Fa-f]{1,4}(?::[0-9A-Fa-f]{1,4})*)?::(?:[0-9A-Fa-f]{1,4}(?::[0-9A-Fa-f]{1,4})*)?)"
                                                        "(?![0-9A-Za-z:])"));
    replaceRule(text, ipv6, tokens, QStringLiteral("<ip>"), [](const QRegularExpressionMatch &m) {
        const QString a = m.captured(1);
        if (a.contains(QLatin1String("::")) && a.split(QLatin1Char(':'), Qt::SkipEmptyParts).count() < 3)
            return false;
        return privateIpv6(a) == false;
    });

    // the names: the account, the user, the computer, the shows
    QStringList names;
    auto mark = [&tokens](const QString &token) {
        tokens.append(token);
        return tokenMark(int(tokens.size()) - 1);
    };
    replaceNames(text, context.accounts, mark(QStringLiteral("<account>")));
    replaceNames(text, context.users, mark(QStringLiteral("<user>")));
    replaceNames(text, context.computers, mark(QStringLiteral("<computer>")));
    replaceNames(text, context.shows, mark(QStringLiteral("<show>")));

    // the marks back as their tokens
    static const QRegularExpression marks(QStringLiteral("\\x{E000}([\\x{E010}-\\x{E019}]+)\\x{E001}"));
    QString out;
    out.reserve(text.size());
    int last = 0;
    auto it = marks.globalMatch(text);
    while (it.hasNext())
    {
        const QRegularExpressionMatch match = it.next();
        out += text.mid(last, match.capturedStart() - last);
        int index = 0;
        for (const QChar c : match.captured(1))
            index = index * 10 + (c.unicode() - 0xE010);
        out += tokens.value(index);
        last = int(match.capturedEnd());
    }
    out += text.mid(last);
    return out;
}

CrashReport::Context CrashReport::localContext() const
{
    if (m_contextSet)
        return m_context;
    Context context;
    for (const char *name : { "USERNAME", "USER" })
        context.users.append(qEnvironmentVariable(name));
    for (const char *name : { "USERPROFILE", "HOME" })
    {
        const QString folder = qEnvironmentVariable(name);
        if (folder.isEmpty() == false)
            context.users.append(QFileInfo(QDir::cleanPath(QDir::fromNativeSeparators(folder))).fileName());
    }
    context.computers.append(qEnvironmentVariable("COMPUTERNAME"));
    context.computers.append(QSysInfo::machineHostName());
    if (m_core != nullptr)
    {
        auto show = [&context](const QString &path) {
            if (path.isEmpty() == false)
                context.shows.append(QFileInfo(path).completeBaseName());
        };
        show(m_core->fileName());
        for (const QString &path : m_core->settings()->recentShows())
            show(path);
        // (Parte 2 · 3a, w3fix: a previous version open, and its show)
        show(m_core->versionFile());
        show(m_core->versionOf());
        if (StartupState *startup = m_core->startup())
        {
            show(LiveResume::showPathOf(startup->previousSnapshot()));
            const QString version = LiveResume::versionOf(startup->previousSnapshot());
            QString of;
            show(version);
            if (ShowVersions::isVersionFile(version, &of))
                show(of);
            show(startup->openingFile());
            for (const QVariant &copy : startup->asideCopies())
                show(copy.toMap().value(QStringLiteral("show")).toString());
        }
        if (m_core->library() != nullptr && m_core->library()->share() != nullptr)
            context.accounts.append(m_core->library()->share()->user());
    }
    for (QStringList *list : { &context.users, &context.computers, &context.shows, &context.accounts })
    {
        list->removeAll(QString());
        list->removeDuplicates();
    }
    return context;
}

/*********************************************************************
 * A session, from its log
 *********************************************************************/

CrashReport::Session CrashReport::readSession(const QString &file, const QString &endedBy)
{
    Session session;
    session.file = file;
    QFile log(file);
    if (log.open(QIODevice::ReadOnly) == false)
        return session;

    static const QRegularExpression head(QStringLiteral("^(.*?) (\\S+(?: GIT)?): session log, started (\\d{4}-\\d\\d-\\d\\d \\d\\d:\\d\\d:\\d\\d)"));
    static const QRegularExpression program(QStringLiteral("^program (\\S+(?: GIT)?) \\(([^)]*)\\), Qt (\\S+)"));
    static const QRegularExpression opened(QStringLiteral("^opened in \\d+ ms: (\\d+ fixtures, \\d+ universes, \\d+ functions)"));
    static const QRegularExpression io(QStringLiteral("^I/O: outputs: (.*?); inputs: (.*); (remote [^;]*)$"));
    QStringList tail;
    int lineNumber = 0;
    // (line by line: a log of 25 MB is read once, its end kept)
    while (log.atEnd() == false)
    {
        QString line = QString::fromUtf8(log.readLine());
        while (line.endsWith(QLatin1Char('\n')) || line.endsWith(QLatin1Char('\r')))
            line.chop(1);
        lineNumber++;
        QString category;
        const QString text = lineText(line, &category);
        if (lineNumber <= 8)
        {
            const QRegularExpressionMatch first = head.match(text);
            if (first.hasMatch())
            {
                session.version = first.captured(2);
                session.started = QDateTime::fromString(first.captured(3), QStringLiteral("yyyy-MM-dd HH:mm:ss"));
            }
            const QRegularExpressionMatch built = program.match(text);
            if (built.hasMatch())
            {
                session.arch = built.captured(2);
                session.qt = built.captured(3);
            }
        }
        // (w2fix) the shows its lines name (opened, saved, autosaved, put
        // aside...): their names go out of the report wherever they are,
        // also when this computer knows them no more
        for (const QString &name : showNamesIn(text))
        {
            if (session.shows.contains(name) == false)
                session.shows.append(name);
        }
        if (category == QLatin1String("dtc"))
        {
            if (text.startsWith(QLatin1String("this session: started again by the guardian")))
                session.afterFault = true;
            const QRegularExpressionMatch show = opened.match(text);
            if (show.hasMatch())
                session.show = show.captured(1);
            const QRegularExpressionMatch patch = io.match(text);
            if (patch.hasMatch())
            {
                session.outputs = patch.captured(1);
                session.inputs = patch.captured(2);
                session.remote = patch.captured(3);
            }
        }
        tail.append(line);
        if (tail.size() > 400)
            tail = tail.mid(tail.size() - 200);
    }
    session.tail = tail.mid(qMax(0, int(tail.size()) - kMaxLines));

    // how it ended: its last lines, and the guardian's
    if (session.started.isValid() == false)
        session.started = QDateTime::fromString(QFileInfo(file).fileName().mid(8, 19), QStringLiteral("yyyy-MM-dd_HH-mm-ss"));
    const QStringList last = tail.mid(qMax(0, int(tail.size()) - 200));
    const SessionLog::End logEnd = SessionLog::classifyEnd(last, endedBy, session.started.date());
    session.lastAt = logEnd.lastAt;
    if (logEnd.kind == SessionLog::EndClean && endedBy != QLatin1String("windows"))
    {
        session.endKind = QStringLiteral("clean");
        return session;
    }
    SessionGuard::Previous previous;
    previous.unclean = true;
    previous.endedBy = endedBy;
    const SessionGuard::End end = SessionGuard::classifyEnd(previous, last, session.started.date());
    session.endKind = end.kind;
    session.endLine = lineText(end.line);
    session.code = end.code;
    return session;
}

/*********************************************************************
 * The text
 *********************************************************************/

QString CrashReport::duration(qint64 ms)
{
    const qint64 minutes = qMax<qint64>(0, ms) / 60000;
    if (minutes < 60)
        return QStringLiteral("%1 min").arg(minutes);
    return QStringLiteral("%1 h %2 min").arg(minutes / 60).arg(minutes % 60);
}

QString CrashReport::liveLine(const QJsonObject &snapshot)
{
    int scenes = 0, cuelists = 0;
    for (const QJsonValue &group : snapshot.value("zones").toObject().value("groups").toArray())
    {
        scenes += int(group.toObject().value("scenes").toArray().count());
        cuelists += int(group.toObject().value("cuelists").toArray().count());
    }
    scenes += int(snapshot.value("functions").toArray().count());
    scenes += int(snapshot.value("surface").toObject().value("held").toArray().count());
    cuelists += int(snapshot.value("cuelists").toArray().count());

    QStringList parts;
    if (scenes > 0 || cuelists > 0)
    {
        QStringList playing;
        if (scenes > 0)
            playing.append(QStringLiteral("%1 scene%2").arg(scenes).arg(scenes == 1 ? "" : "s"));
        if (cuelists > 0)
            playing.append(QStringLiteral("%1 cuelist%2").arg(cuelists).arg(cuelists == 1 ? "" : "s"));
        parts.append(playing.join(QStringLiteral(" and ")) + QStringLiteral(" playing"));
    }
    if (snapshot.value("mixer").toArray().isEmpty() == false)
        parts.append(QStringLiteral("the mixer"));
    const QJsonObject output = snapshot.value("output").toObject();
    const int grandMaster = output.value("grandMaster").toInt(255);
    if (grandMaster < 255)
        parts.append(QStringLiteral("the grand master at %1 %").arg(qRound(qMax(0, grandMaster) * 100.0 / 255.0)));
    if (output.value("blackout").toBool())
        parts.append(QStringLiteral("Blackout on"));
    if (output.value("showStop").toBool())
        parts.append(QStringLiteral("the show stop on"));
    if (parts.isEmpty())
        return QString();
    return parts.join(QStringLiteral(", ")) +
           (output.value("armed").toBool() ? QStringLiteral("; the special effects armed")
                                           : QStringLiteral("; the special effects disarmed"));
}

QString CrashReport::build(const Facts &f)
{
    const Session &s = f.session;
    const bool unexpected = s.endKind != QLatin1String("clean");
    QStringList head;
    head << QStringLiteral("### DMX Total Control %1 — %2")
            .arg(s.version.isEmpty() ? f.version : s.version,
                 unexpected ? QStringLiteral("unexpected close") : QStringLiteral("a session"))
         << QString()
         << QStringLiteral("**What were you doing?** (write it here)")
         << QString();

    const QString version = s.version.isEmpty() ? f.version : s.version;
    const bool development = version.contains(QLatin1String("GIT"));
    QStringList facts;
    facts << QStringLiteral("- Version: %1 (%2, Qt %3), %4")
             .arg(version, s.arch.isEmpty() ? QSysInfo::buildCpuArchitecture() : s.arch,
                  s.qt.isEmpty() ? QString::fromLatin1(qVersion()) : s.qt,
                  development ? QStringLiteral("development build") : QStringLiteral("release build"));
    facts << QStringLiteral("- Windows: %1, %2 screen%3, UI language %4")
             .arg(f.windows).arg(f.screens).arg(f.screens == 1 ? "" : "s").arg(f.language.isEmpty() ? QStringLiteral("en") : f.language);

    QString end;
    if (s.endKind == QLatin1String("clean"))
        end = QStringLiteral("closed cleanly");
    else if (s.endKind == QLatin1String("windows"))
        end = QStringLiteral("Windows ended the session with the program open");
    else if (s.endKind == QLatin1String("update"))
        end = QStringLiteral("closed for an update");
    else if (s.endKind == QLatin1String("fault"))
    {
        // (the filter's line without its stack: the log has it)
        QString line = s.endLine;
        const int stack = int(line.indexOf(QLatin1String("; stack:")));
        if (stack >= 0)
            line = line.left(stack);
        if (line.startsWith(QLatin1String("FAULT ")))
            line = line.mid(6);
        end = QStringLiteral("fault ") + (line.isEmpty() ? s.code : line);
    }
    else
    {
        end = QStringLiteral("closed without being asked to (a power cut, the Task Manager or Windows)") +
              (s.code.isEmpty() ? QString() : QStringLiteral(", exit code ") + s.code);
    }
    facts << QStringLiteral("- End: ") + end;
    const qint64 length = s.started.isValid() && s.lastAt.isValid() ? s.started.msecsTo(s.lastAt) : -1;
    facts << QStringLiteral("- Session: %1; after a fault restart: %2")
             .arg(length >= 0 ? duration(length) : QStringLiteral("unknown length"),
                  s.afterFault ? QStringLiteral("yes") : QStringLiteral("no"));
    facts << QStringLiteral("- Show: %1%2 (the show itself is not included)")
             .arg(s.show.isEmpty() ? QStringLiteral("none opened") : s.show,
                  f.protectedEffects > 0 ? QStringLiteral(", %1 protected special effects").arg(f.protectedEffects) : QString());
    if (s.outputs.isEmpty() == false || s.inputs.isEmpty() == false)
    {
        facts << QStringLiteral("- Outputs: ") + (s.outputs.isEmpty() ? QStringLiteral("none") : s.outputs);
        facts << QStringLiteral("- Controllers and inputs: ") + (s.inputs.isEmpty() ? QStringLiteral("none") : s.inputs);
        if (s.remote.isEmpty() == false)
            facts << QStringLiteral("- Remote control: ") + s.remote.mid(7);
    }
    if (f.live.isEmpty() == false)
        facts << QStringLiteral("- Live: ") + f.live;
    if (f.history.isEmpty() == false)
    {
        facts << QStringLiteral("- Health, the last problems seen:");
        for (const QString &line : f.history)
            facts << QStringLiteral("  - ") + line;
    }

    // the end of the log, as many lines as fit
    const QString before = (head + facts).join(QLatin1Char('\n'));
    QStringList lines = s.tail.mid(qMax(0, int(s.tail.size()) - kMaxLines));
    auto details = [&lines]() {
        QStringList block;
        block << QString()
              << QStringLiteral("<details><summary>End of the log (last %1 lines)</summary>").arg(lines.size())
              << QString();
        for (const QString &line : std::as_const(lines))
            block << QStringLiteral("    ") + line;
        block << QStringLiteral("</details>");
        return block.join(QLatin1Char('\n'));
    };
    QString text = before + QLatin1Char('\n') + (lines.isEmpty() ? QString() : details()) + QLatin1Char('\n');
    while (text.size() > kMaxChars && lines.isEmpty() == false)
    {
        // (the oldest lines go first: the end is what matters)
        lines.removeFirst();
        text = before + QLatin1Char('\n') + (lines.isEmpty() ? QString() : details()) + QLatin1Char('\n');
    }
    if (text.size() > kMaxChars)
        text = text.left(kMaxChars);
    return text;
}

/*********************************************************************
 * For the interface
 *********************************************************************/

QString CrashReport::logsFolder() const
{
    if (m_logsFolder.isEmpty() == false)
        return m_logsFolder;
    if (m_core != nullptr && m_core->startup() != nullptr)
        return m_core->startup()->logsFolder();
    return QDir(SessionGuard::dataFolder()).filePath(QStringLiteral("logs"));
}

QString CrashReport::text(const QString &logFile) const
{
    StartupState *startup = m_core != nullptr ? m_core->startup() : nullptr;
    const QString file = logFile.isEmpty() ? defaultSession() : logFile;
    // (the session that closed before this one: what the start knows of it)
    const bool previous = startup != nullptr && startup->previousLog().isEmpty() == false &&
                          QFileInfo(startup->previousLog()) == QFileInfo(file);
    Session session = readSession(file, previous && startup->endKind() == QLatin1String("windows")
                                        ? QStringLiteral("windows") : QString());
    if (previous && startup->endKind().isEmpty() == false && startup->endKind() != QLatin1String("clean"))
    {
        session.endKind = startup->endKind();
        if (startup->faultLine().isEmpty() == false)
            session.endLine = lineText(startup->faultLine());
        if (startup->faultCode().isEmpty() == false)
            session.code = startup->faultCode();
    }

    // what could tell who or where, out of what comes from the log (w2fix:
    // the shows that session named too)
    Context context = localContext();
    context.shows += session.shows;
    context.shows.removeDuplicates();
    for (QString *field : { &session.endLine, &session.show, &session.outputs, &session.inputs, &session.remote })
        *field = scrub(*field, context);
    for (QString &line : session.tail)
        line = scrub(line, context);

    Facts facts;
    facts.version = QStringLiteral(APPVERSION);
    facts.windows = QStringLiteral("%1 (%2)").arg(QSysInfo::prettyProductName(), QSysInfo::kernelVersion());
    facts.screens = QGuiApplication::instance() != nullptr ? int(QGuiApplication::screens().count()) : 0;
    // (the manual's language is that of the interface; Spanish, its original, says none)
    const QString manual = m_core != nullptr ? m_core->manualLanguage() : QString();
    facts.language = manual.isEmpty() ? (QLocale().name().startsWith(QLatin1String("es")) ? QStringLiteral("es") : QStringLiteral("en"))
                                      : manual;
    facts.session = session;
    if (previous)
    {
        const QJsonObject snapshot = startup->previousSnapshot();
        facts.live = liveLine(snapshot);
        const int protectedCount = snapshot.value("show").toObject().value("protectedCount").toInt(-1);
        facts.protectedEffects = protectedCount;
    }
    if (m_history)
    {
        for (const QString &line : m_history(10))
            facts.history.append(scrub(line, context));
    }
    return build(facts);
}

QVariantList CrashReport::sessions() const
{
    QVariantList list;
    const QDir dir(logsFolder());
    const QString current = SessionLog::fileName();
    const QFileInfoList files = dir.entryInfoList({ QStringLiteral("session-*.txt") }, QDir::Files,
                                                  QDir::Name | QDir::Reversed);
    StartupState *startup = m_core != nullptr ? m_core->startup() : nullptr;
    for (const QFileInfo &file : files)
    {
        if (current.isEmpty() == false && QFileInfo(current) == file)
            continue;
        const bool previous = startup != nullptr && startup->previousLog().isEmpty() == false &&
                              QFileInfo(startup->previousLog()) == file;
        const QString started = file.fileName().mid(8, 19);
        const QDateTime at = QDateTime::fromString(started, QStringLiteral("yyyy-MM-dd_HH-mm-ss"));
        const SessionLog::End end = SessionLog::classifyFile(file.absoluteFilePath(),
                                                             previous && startup->endKind() == QLatin1String("windows") ? QStringLiteral("windows") : QString());
        QString kind = end.kind == SessionLog::EndClean ? QStringLiteral("clean")
                     : end.kind == SessionLog::EndFault ? QStringLiteral("fault")
                     : end.kind == SessionLog::EndWindows ? QStringLiteral("windows") : QStringLiteral("silent");
        if (previous && startup->endKind().isEmpty() == false)
            kind = startup->endKind();
        QString how = kind == QLatin1String("clean") || kind == QLatin1String("update") ? tr("closed cleanly")
                    : kind == QLatin1String("fault") ? tr("closed because of a fault")
                    : kind == QLatin1String("windows") ? tr("Windows shut it down") : tr("closed unexpectedly");
        QStringList label;
        label << QLocale().toString(at, QLocale::ShortFormat);
        if (at.isValid() && end.lastAt.isValid())
            label << duration(at.msecsTo(end.lastAt));
        label << how;
        list.append(QVariantMap({ { QStringLiteral("file"), file.absoluteFilePath() },
                                  { QStringLiteral("label"), label.join(QStringLiteral(" · ")) },
                                  { QStringLiteral("endKind"), kind } }));
    }
    return list;
}

QString CrashReport::defaultSession() const
{
    StartupState *startup = m_core != nullptr ? m_core->startup() : nullptr;
    if (startup != nullptr && startup->previousLog().isEmpty() == false && QFileInfo::exists(startup->previousLog()))
        return startup->previousLog();
    const QVariantList list = sessions();
    for (const QVariant &value : list)
    {
        const QVariantMap session = value.toMap();
        if (session.value(QStringLiteral("endKind")).toString() != QLatin1String("clean"))
            return session.value(QStringLiteral("file")).toString();
    }
    return list.isEmpty() ? QString() : list.first().toMap().value(QStringLiteral("file")).toString();
}

QUrl CrashReport::issueUrl() const
{
    // (nothing filled in: the operator pastes the text he read)
    return QUrl(QStringLiteral("https://github.com/%1/issues/new").arg(UpdateChecker::repository()));
}
