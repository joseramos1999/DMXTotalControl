/*
  DMX Total Control
  visualizerlink.cpp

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

#include "visualizerlink.h"
#include "sessionlog.h"

#include <QDir>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QProcess>
#include <QSettings>
#include <QTimer>
#include <QUdpSocket>
#include <QUuid>

#include <cstring>

#include "doc.h"
#include "inputoutputmap.h"
#include "universe.h"

#define KSettingVisualizerProgram QStringLiteral("visualizer/program")
#define KSettingVisualizerCid     QStringLiteral("visualizer/cid")

namespace
{
/** The visualizer's installer (its AppId never changes, whatever the
 *  program's name): its entry among the installed programs */
constexpr char KInstallerKey[] = "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
                                  "{0204C211-CA5B-4B4B-A50E-DC9C14D736B6}_is1";
/** What the link needs of its control API */
const QStringList KNeededOps = { QStringLiteral("project.get"), QStringLiteral("project.open") };
const int KSlots = 512;
/** At most 40 frames a second; each universe again after a second without
 *  a change (the visualizer drops a source after 2.5 s of silence) */
const int KFeedMs = 25;
const int KKeepAliveMs = 1000;
/** A line of the visualizer longer than this: not one of its answers */
const int KMaxLine = 64 * 1024;

bool samePath(const QString &a, const QString &b)
{
    if (a.isEmpty() || b.isEmpty())
        return false;
    const QString left = QDir::cleanPath(QFileInfo(a).absoluteFilePath());
    const QString right = QDir::cleanPath(QFileInfo(b).absoluteFilePath());
    return left.compare(right, Qt::CaseInsensitive) == 0;
}

bool isProgram(const QString &path)
{
    const QFileInfo info(path);
    return path.isEmpty() == false && info.isFile() && info.suffix().compare("exe", Qt::CaseInsensitive) == 0;
}

/** setDefaultsForTest */
struct TestDefaults
{
    std::function<bool(const QString &, const QStringList &)> launcher;
    std::function<QString()> installedLookup;
    QString pipe;
};

TestDefaults &testDefaults()
{
    static TestDefaults defaults;
    return defaults;
}
}

void VisualizerLink::setDefaultsForTest(std::function<bool(const QString &, const QStringList &)> launcher,
                                        std::function<QString()> installedLookup, const QString &pipe)
{
    testDefaults() = TestDefaults { std::move(launcher), std::move(installedLookup), pipe };
}

VisualizerLink::VisualizerLink(Doc *doc, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
{
    m_launcher = [](const QString &program, const QStringList &arguments) {
        return QProcess::startDetached(program, arguments, QFileInfo(program).absolutePath());
    };
    m_installedLookup = &VisualizerLink::registryProgram;
    const TestDefaults &test = testDefaults();
    if (test.launcher)
        m_launcher = test.launcher;
    if (test.installedLookup)
        m_installedLookup = test.installedLookup;
    if (test.pipe.isEmpty() == false)
        m_pipe = test.pipe;

    // the CID of this computer: one, kept (the visualizer tells sources by it)
    QSettings settings;
    m_cid = QByteArray::fromHex(settings.value(KSettingVisualizerCid).toString().toLatin1());
    if (m_cid.size() != 16)
    {
        m_cid = QUuid::createUuid().toRfc4122();
        settings.setValue(KSettingVisualizerCid, QString::fromLatin1(m_cid.toHex()));
    }

    m_socket = new QLocalSocket(this);
    connect(m_socket, &QLocalSocket::connected, this, &VisualizerLink::connected);
    connect(m_socket, &QLocalSocket::errorOccurred, this, [this]() {
        if (m_state == Starting || m_state == Lost)
            connectFailed();
    });
    connect(m_socket, &QLocalSocket::disconnected, this, &VisualizerLink::disconnected);
    connect(m_socket, &QLocalSocket::readyRead, this, &VisualizerLink::readAnswers);

    m_retryTimer = new QTimer(this);
    m_retryTimer->setSingleShot(true);
    connect(m_retryTimer, &QTimer::timeout, this, &VisualizerLink::tryConnect);

    m_udp = new QUdpSocket(this);
    m_feedTimer = new QTimer(this);
    m_feedTimer->setInterval(KFeedMs);
    connect(m_feedTimer, &QTimer::timeout, this, &VisualizerLink::feedTick);
    m_clock.start();

    refreshProgram();
}

VisualizerLink::~VisualizerLink()
{
    // (the visualizer drops the source at once, and stays open)
    m_closing = true;
    m_retryTimer->stop();
    stopFeed();
    m_pending.clear();
    m_socket->abort();
}

/*********************************************************************
 * The program
 *********************************************************************/

QString VisualizerLink::state() const
{
    switch (m_state)
    {
        case Starting: return QStringLiteral("starting");
        case Linked: return QStringLiteral("linked");
        case Lost: return QStringLiteral("lost");
        case Off: break;
    }
    return QStringLiteral("off");
}

QString VisualizerLink::chosenProgram() const
{
    const QString chosen = QSettings().value(KSettingVisualizerProgram).toString();
    return chosen.isEmpty() ? QString() : QDir::toNativeSeparators(chosen);
}

QUrl VisualizerLink::programFolder() const
{
    const QString program = m_program.isEmpty() ? chosenProgram() : m_program;
    if (program.isEmpty() == false && QFileInfo(program).absoluteDir().exists())
        return QUrl::fromLocalFile(QFileInfo(program).absolutePath());
    return QUrl::fromLocalFile(QDir::rootPath());
}

int VisualizerLink::universes() const
{
    return m_feeding ? int(m_frames.size()) : 0;
}

void VisualizerLink::setLauncher(std::function<bool(const QString &, const QStringList &)> launcher)
{
    m_launcher = std::move(launcher);
}

void VisualizerLink::setInstalledLookup(std::function<QString()> lookup)
{
    m_installedLookup = std::move(lookup);
    refreshProgram();
}

QString VisualizerLink::programFromIcon(const QString &value)
{
    // "C:\Program Files\X\x.exe",0 · C:\…\x.exe,0 · "C:\…\x.exe"
    QString path = value.trimmed();
    const int comma = path.lastIndexOf(',');
    if (comma > 0)
    {
        bool number = false;
        path.mid(comma + 1).trimmed().toInt(&number);
        if (number)
            path = path.left(comma).trimmed();
    }
    if (path.size() >= 2 && path.startsWith('"') && path.endsWith('"'))
        path = path.mid(1, path.size() - 2);
    if (path.isEmpty() || QFileInfo(path).isAbsolute() == false)
        return QString();
    return QDir::toNativeSeparators(QDir::cleanPath(path));
}

QString VisualizerLink::registryProgram()
{
#ifdef Q_OS_WIN
    // the user's installation first, then the one for everybody
    const QStringList roots = { QStringLiteral("HKEY_CURRENT_USER\\"), QStringLiteral("HKEY_LOCAL_MACHINE\\") };
    const QList<QSettings::Format> views = { QSettings::Registry64Format, QSettings::Registry32Format };
    for (const QString &root : roots)
    {
        for (QSettings::Format view : views)
        {
            const QSettings entry(root + QLatin1String(KInstallerKey), view);
            const QString program = programFromIcon(entry.value(QStringLiteral("DisplayIcon")).toString());
            if (isProgram(program))
                return program;
        }
    }
#endif
    return QString();
}

QString VisualizerLink::findInstalled() const
{
    return m_installedLookup ? m_installedLookup() : QString();
}

void VisualizerLink::refreshProgram()
{
    const QString installed = findInstalled();
    const QString chosen = chosenProgram();
    const QString program = isProgram(chosen) ? chosen : installed;
    if (installed == m_installed && program == m_program)
        return;
    m_installed = installed;
    m_program = program;
    emit programChanged();
}

void VisualizerLink::chooseProgram(const QUrl &file)
{
    const QString path = file.isLocalFile() ? file.toLocalFile() : QString();
    QSettings settings;
    if (path.isEmpty())
    {
        settings.remove(KSettingVisualizerProgram);
    }
    else
    {
        if (isProgram(path) == false)
        {
            emit notice(tr("That is not a program (.exe): the 3D visualizer stays as it was"), true);
            return;
        }
        settings.setValue(KSettingVisualizerProgram, QDir::cleanPath(path));
    }
    // (always: chosenProgram, read from the settings, changed)
    m_installed = findInstalled();
    m_program = isProgram(chosenProgram()) ? chosenProgram() : m_installed;
    emit programChanged();
}

QStringList VisualizerLink::launchArguments(const QString &pipe)
{
    return { QStringLiteral("--control"), QStringLiteral("--control-name"), pipe };
}

QString VisualizerLink::projectFor(const QString &show)
{
    if (show.isEmpty())
        return QString();
    const QFileInfo info(show);
    // (where the visualizer offers to save a project made from a show)
    const QString project = info.absoluteDir().filePath(info.completeBaseName() + QStringLiteral(".mvr"));
    if (QFileInfo(project).isFile())
        return QDir::cleanPath(project);
    return QDir::cleanPath(info.absoluteFilePath());
}

/*********************************************************************
 * The connection
 *********************************************************************/

void VisualizerLink::setState(State state)
{
    if (state == m_state)
        return;
    m_state = state;
    emit stateChanged();
}

void VisualizerLink::open()
{
    // (lost: it is being tried again already, with the DMX still going)
    if (m_state != Off)
        return;
    refreshProgram();
    m_retryTimer->stop();
    m_launched = false;
    m_tries.start();
    setState(Starting);
    // (one already running for this program answers: no second window)
    tryConnect();
}

void VisualizerLink::tryConnect()
{
    if (m_state != Starting && m_state != Lost)
        return;
    m_buffer.clear();
    m_socket->abort();
    m_socket->connectToServer(m_pipe);
}

void VisualizerLink::connectFailed()
{
    if (m_state == Lost)
    {
        if (m_tries.elapsed() < m_lostMs)
        {
            m_retryTimer->start(1000);
            return;
        }
        qCInfo(lcDtc) << "3D visualizer: closed";
        m_showWhileLost = false;
        stopFeed();
        setProjectName(QString());
        setState(Off);
        emit notice(tr("The 3D visualizer was closed: it gets no DMX any more"), false);
        return;
    }

    // Starting: nothing answers there yet: the program, once
    if (m_launched == false)
    {
        m_launched = true;
        if (m_program.isEmpty())
        {
            setState(Off);
            emit notice(tr("The 3D visualizer is not on this computer: install it, or choose its program in Options › 3D visualizer"), true);
            return;
        }
        if (m_launcher(m_program, launchArguments(m_pipe)) == false)
        {
            // (never its path: it may go into a fault report)
            qCInfo(lcDtc).noquote() << "3D visualizer: could not start the"
                                    << (m_program == chosenProgram() ? "program chosen" : "installed program");
            setState(Off);
            emit notice(tr("The 3D visualizer could not start: check its program in Options › 3D visualizer"), true);
            return;
        }
        qCInfo(lcDtc) << "3D visualizer: program started";
        m_tries.start();
    }
    if (m_tries.elapsed() < m_startMs)
    {
        m_retryTimer->start(300);
        return;
    }
    qCInfo(lcDtc) << "3D visualizer: no answer";
    m_socket->abort();
    setState(Off);
    emit notice(tr("The 3D visualizer did not answer. Close it and try again; with another program chosen in Options › 3D visualizer, check it is the right one"), true);
}

void VisualizerLink::connected()
{
    m_retryTimer->stop();
    request(QStringLiteral("hello"), QJsonObject(),
            [this](bool ok, const QJsonObject &result, const QString &code, const QString &message) {
        if (ok)
        {
            linked(result);
            return;
        }
        // (closed meanwhile: starting, it is tried again while there is
        // time; unlinked: nothing)
        if (code == QLatin1String("closed"))
        {
            if (m_closing == false && (m_state == Starting || m_state == Lost) && m_retryTimer->isActive() == false)
                connectFailed();
            return;
        }
        qCInfo(lcDtc).noquote() << "3D visualizer: hello refused," << code << message;
        unlink();
        // (no answer in time: busy or stuck, not too old)
        if (code == QLatin1String("timeout"))
            emit notice(tr("The 3D visualizer did not answer. Close it and try again; with another program chosen in Options › 3D visualizer, check it is the right one"), true);
        else
            emit notice(tr("The 3D visualizer did not answer as expected: update it"), true);
    }, 5000);
}

void VisualizerLink::linked(const QJsonObject &hello)
{
    QStringList operations;
    for (const QJsonValue &op : hello.value(QStringLiteral("operations")).toArray())
        operations.append(op.toString());
    for (const QString &needed : KNeededOps)
    {
        if (operations.contains(needed) == false)
        {
            qCInfo(lcDtc).noquote() << "3D visualizer: no" << needed;
            unlink();
            emit notice(tr("This 3D visualizer is too old for DMX Total Control: update it"), true);
            return;
        }
    }
    const bool again = m_state == Lost;
    qCInfo(lcDtc).noquote() << "3D visualizer:" << (again ? "linked again" : "linked")
                            << "(protocol" << QString::number(hello.value(QStringLiteral("protocol")).toInt()) + ")";
    setState(Linked);
    startFeed();
    // (back after a moment: its project as it was, unless another show was
    // opened here meanwhile)
    if (again)
    {
        if (m_showWhileLost)
        {
            m_showWhileLost = false;
            sendShow(true);
        }
        return;
    }
    emit notice(tr("3D visualizer connected: it shows the DMX output of this computer"), false);
    sendShow(true);
}

void VisualizerLink::disconnected()
{
    failPending(QStringLiteral("closed"), QStringLiteral("the connection closed"));
    if (m_closing || m_state != Linked)
        return;
    // (the DMX goes on meanwhile: a moment without the pipe is not a closed
    // visualizer)
    qCInfo(lcDtc) << "3D visualizer: connection lost";
    m_tries.start();
    setState(Lost);
    m_retryTimer->start(500);
}

void VisualizerLink::unlink()
{
    m_retryTimer->stop();
    m_showWhileLost = false;
    stopFeed();
    if (m_state != Off)
        qCInfo(lcDtc) << "3D visualizer: disconnected";
    // (off first: a hello still waiting, answered «closed» now, neither
    // starts the program nor says anything)
    setState(Off);
    m_closing = true;
    failPending(QStringLiteral("closed"), QStringLiteral("unlinked"));
    m_socket->abort();
    m_closing = false;
    m_buffer.clear();
    setProjectName(QString());
}

void VisualizerLink::request(const QString &op, const QJsonObject &args, Answer answer, int timeoutMs)
{
    if (m_socket->state() != QLocalSocket::ConnectedState)
    {
        if (answer)
            answer(false, QJsonObject(), QStringLiteral("closed"), QStringLiteral("not connected"));
        return;
    }
    const qint64 id = m_nextId++;
    QJsonObject line { { QStringLiteral("id"), id }, { QStringLiteral("op"), op } };
    if (args.isEmpty() == false)
        line.insert(QStringLiteral("args"), args);
    m_pending.insert(id, Pending { op, std::move(answer) });
    m_socket->write(QJsonDocument(line).toJson(QJsonDocument::Compact) + '\n');
    m_socket->flush();
    QTimer::singleShot(timeoutMs, this, [this, id]() {
        const auto it = m_pending.find(id);
        if (it == m_pending.end())
            return;
        const Answer late = it->answer;
        const QString op = it->op;
        m_pending.erase(it);
        qCInfo(lcDtc).noquote() << "3D visualizer: no answer to" << op;
        if (late)
            late(false, QJsonObject(), QStringLiteral("timeout"), QStringLiteral("no answer"));
    });
}

void VisualizerLink::failPending(const QString &code, const QString &message)
{
    const QHash<qint64, Pending> pending = m_pending;
    m_pending.clear();
    for (const Pending &one : pending)
        if (one.answer)
            one.answer(false, QJsonObject(), code, message);
}

void VisualizerLink::readAnswers()
{
    m_buffer += m_socket->readAll();
    for (;;)
    {
        const int end = int(m_buffer.indexOf('\n'));
        if (end < 0)
            break;
        const QByteArray line = m_buffer.left(end).trimmed();
        m_buffer.remove(0, end + 1);
        if (line.isEmpty())
            continue;
        const QJsonObject object = QJsonDocument::fromJson(line).object();
        // (ola 2: the visualizer's own events, lines with "event" and no id)
        if (object.contains(QStringLiteral("id")) == false)
            continue;
        const qint64 id = qint64(object.value(QStringLiteral("id")).toDouble(-1));
        const auto it = m_pending.find(id);
        if (it == m_pending.end())
            continue;
        const Answer answer = it->answer;
        m_pending.erase(it);
        if (answer == nullptr)
            continue;
        if (object.value(QStringLiteral("ok")).toBool())
        {
            answer(true, object.value(QStringLiteral("result")).toObject(), QString(), QString());
        }
        else
        {
            const QJsonObject error = object.value(QStringLiteral("error")).toObject();
            answer(false, QJsonObject(), error.value(QStringLiteral("code")).toString(),
                   error.value(QStringLiteral("message")).toString());
        }
        // (an answer may have closed the link)
        if (m_socket->state() != QLocalSocket::ConnectedState)
            return;
    }
    if (m_buffer.size() > KMaxLine)
    {
        qCInfo(lcDtc) << "3D visualizer: a line too long, dropped";
        m_buffer.clear();
    }
}

/*********************************************************************
 * The show
 *********************************************************************/

void VisualizerLink::setShowFile(const QString &path)
{
    m_showFile = path;
}

void VisualizerLink::showOpened()
{
    // (lost meanwhile: it goes when linked again)
    if (m_state == Lost && m_showFile.isEmpty() == false)
        m_showWhileLost = true;
    if (m_state == Linked && m_showFile.isEmpty() == false)
        sendShow(true);
}

void VisualizerLink::openShow()
{
    if (m_state != Linked)
        return;
    sendShow(false);
}

bool VisualizerLink::opensShowFile() const
{
    return m_showFile.isEmpty() == false && samePath(projectFor(m_showFile), m_showFile);
}

void VisualizerLink::setProjectName(const QString &name)
{
    if (name == m_projectName)
        return;
    m_projectName = name;
    emit projectChanged();
}

void VisualizerLink::sendShow(bool automatic)
{
    if (m_showFile.isEmpty())
    {
        if (automatic == false)
            emit notice(tr("Save the show first: the 3D visualizer opens its file"), true);
        return;
    }
    const QString project = projectFor(m_showFile);
    if (QFileInfo(project).isFile() == false)
    {
        if (automatic == false)
            emit notice(tr("The file of the show is not there any more: save it again"), true);
        return;
    }
    request(QStringLiteral("project.get"), QJsonObject(),
            [this, project, automatic](bool ok, const QJsonObject &now, const QString &, const QString &) {
        if (m_state != Linked)
            return;
        // (its project of this show open already: left as it is, with its views)
        if (ok && samePath(now.value(QStringLiteral("path")).toString(), project))
        {
            setProjectName(now.value(QStringLiteral("name")).toString());
            if (automatic == false)
                emit notice(tr("The 3D visualizer has this show open already"), false);
            return;
        }
        const QJsonObject args { { QStringLiteral("path"), QDir::toNativeSeparators(project) } };
        request(QStringLiteral("project.open"), args,
                [this, project](bool opened, const QJsonObject &result, const QString &code, const QString &message) {
            if (opened)
            {
                qCInfo(lcDtc).noquote() << "3D visualizer: opened" << QFileInfo(project).fileName();
                setProjectName(result.value(QStringLiteral("name")).toString());
                return;
            }
            qCInfo(lcDtc).noquote() << "3D visualizer: did not open the show," << code;
            if (code == QLatin1String("closed"))
                return;
            if (code == QLatin1String("unsaved-changes"))
                emit notice(tr("The 3D visualizer has changes not saved, so it keeps its project: save them there, then «Open this show in the 3D visualizer»"), true);
            else if (code == QLatin1String("busy"))
                emit notice(tr("The 3D visualizer is busy (one of its windows is open): close it, then «Open this show in the 3D visualizer»"), true);
            else
                emit notice(tr("The 3D visualizer could not open the show: %1").arg(message), true);
        }, 60000);
    }, 5000);
}

/*********************************************************************
 * The DMX (sACN to this computer only)
 *********************************************************************/

QString VisualizerLink::sourceName()
{
    return QStringLiteral("DMX Total Control");
}

QByteArray VisualizerLink::sacnPacket(quint16 universe, const QByteArray &dmx, quint8 sequence, quint8 priority,
                                      const QByteArray &cid, const QString &source, quint8 options)
{
    // ANSI E1.31: root layer (38 bytes), framing layer (77), DMP layer (11 +
    // the start code and the slots)
    QByteArray packet(126 + KSlots, '\0');
    uchar *d = reinterpret_cast<uchar *>(packet.data());
    auto put16 = [d](int at, int value) {
        d[at] = uchar((value >> 8) & 0xFF);
        d[at + 1] = uchar(value & 0xFF);
    };
    auto put32 = [d](int at, quint32 value) {
        d[at] = uchar((value >> 24) & 0xFF);
        d[at + 1] = uchar((value >> 16) & 0xFF);
        d[at + 2] = uchar((value >> 8) & 0xFF);
        d[at + 3] = uchar(value & 0xFF);
    };
    const int size = int(packet.size());

    put16(0, 0x0010);
    put16(2, 0x0000);
    std::memcpy(d + 4, "ASC-E1.17\0\0\0", 12);
    put16(16, 0x7000 | (size - 16));
    put32(18, 0x00000004);
    if (cid.size() == 16)
        std::memcpy(d + 22, cid.constData(), 16);

    put16(38, 0x7000 | (size - 38));
    put32(40, 0x00000002);
    const QByteArray name = source.toUtf8().left(63);
    std::memcpy(d + 44, name.constData(), size_t(name.size()));
    d[108] = priority;
    put16(109, 0);
    d[111] = sequence;
    d[112] = options;
    put16(113, universe);

    put16(115, 0x7000 | (size - 115));
    d[117] = 0x02;
    d[118] = 0xA1;
    put16(119, 0x0000);
    put16(121, 0x0001);
    put16(123, KSlots + 1);
    d[125] = 0x00;
    std::memcpy(d + 126, dmx.constData(), size_t(qMin(int(dmx.size()), KSlots)));
    return packet;
}

void VisualizerLink::startFeed()
{
    if (m_feeding)
        return;
    m_feeding = true;
    // (its own port on the loopback only: nothing of it on a network)
    if (m_udp->state() == QAbstractSocket::UnconnectedState)
        m_udp->bind(QHostAddress(QHostAddress::LocalHost), 0);
    InputOutputMap *io = m_doc->inputOutputMap();
    connect(io, SIGNAL(universeWritten(quint32,QByteArray)), this, SLOT(slotUniverseWritten(quint32,QByteArray)));
    connect(io, SIGNAL(blackoutChanged(bool)), this, SLOT(slotBlackoutChanged(bool)));
    connect(io, SIGNAL(universeAdded(quint32)), this, SLOT(slotUniverseAdded(quint32)));
    m_frames.clear();
    m_dirty.clear();
    m_darkDue.clear();
    m_sentAt.clear();
    m_sequence.clear();
    fitUniverses();
    feedTick();
    m_feedTimer->start();
    emit stateChanged();
}

void VisualizerLink::stopFeed()
{
    if (m_feeding == false)
        return;
    InputOutputMap *io = m_doc != nullptr ? m_doc->inputOutputMap() : nullptr;
    if (io != nullptr)
    {
        disconnect(io, SIGNAL(universeWritten(quint32,QByteArray)), this, SLOT(slotUniverseWritten(quint32,QByteArray)));
        disconnect(io, SIGNAL(blackoutChanged(bool)), this, SLOT(slotBlackoutChanged(bool)));
        disconnect(io, SIGNAL(universeAdded(quint32)), this, SLOT(slotUniverseAdded(quint32)));
    }
    m_feedTimer->stop();
    // «stream terminated», three times (E1.31): the visualizer lets the
    // source go at once
    for (int round = 0; round < 3; round++)
        for (int u = 0; u < m_frames.size(); u++)
            sendUniverse(u, 0x40);
    m_feeding = false;
    m_frames.clear();
    m_dirty.clear();
    m_darkDue.clear();
    m_sentAt.clear();
    m_sequence.clear();
    if (m_closing == false)
        emit stateChanged();
}

void VisualizerLink::fitUniverses()
{
    InputOutputMap *io = m_doc->inputOutputMap();
    const int count = int(io->universesCount());
    if (count == m_frames.size())
        return;
    const int before = int(m_frames.size());
    m_frames.resize(count);
    m_dirty.resize(count);
    m_darkDue.resize(count);
    m_sentAt.resize(count);
    m_sequence.resize(count);
    // a new one: what it sends now (composed here, in this thread: under
    // the universe's output lock)
    const bool dark = io->blackout();
    for (int u = before; u < count; u++)
    {
        Universe *universe = io->universe(quint32(u));
        m_frames[u] = QByteArray(KSlots, '\0');
        if (universe != nullptr)
            storeFrame(u, universe->outputValuesLocked(dark));
        m_dirty[u] = true;
        m_darkDue[u] = false;
        m_sentAt[u] = -KKeepAliveMs;
        m_sequence[u] = 0;
    }
    if (count != before)
        emit stateChanged();
}

void VisualizerLink::storeFrame(int universe, const QByteArray &data)
{
    if (universe < 0 || universe >= m_frames.size())
        return;
    // (a copy of its own, always: never a view of a universe's memory)
    QByteArray frame(data.constData(), qMin(int(data.size()), KSlots));
    if (frame.size() < KSlots)
        frame.append(QByteArray(KSlots - int(frame.size()), '\0'));
    if (frame != m_frames.at(universe))
    {
        m_frames[universe] = frame;
        m_dirty[universe] = true;
    }
}

void VisualizerLink::slotUniverseWritten(quint32 universe, const QByteArray &data)
{
    if (m_feeding == false)
        return;
    fitUniverses();
    // (Blackout: the frame the outputs get then, without the light,
    // composed at the next tick; $data is always the normal one)
    if (m_doc->inputOutputMap()->blackout())
    {
        if (int(universe) < m_darkDue.size())
            m_darkDue[int(universe)] = true;
        return;
    }
    storeFrame(int(universe), data);
}

void VisualizerLink::slotBlackoutChanged(bool blackout)
{
    if (m_feeding == false)
        return;
    // on: each dark frame at the next tick. Off: the universes send their
    // frame again at once (InputOutputMap::setBlackout asks for it)
    for (int u = 0; u < m_darkDue.size(); u++)
        m_darkDue[u] = blackout;
}

void VisualizerLink::slotUniverseAdded(quint32 universe)
{
    if (m_feeding == false)
        return;
    // a new universe where there was one (another show opened): it starts
    // as its outputs see it, dark, and says only what changes from there
    // (a show dark at rest says nothing: never the old show's light)
    const int u = int(universe);
    if (u < 0 || u >= m_frames.size())
        return;
    m_frames[u] = QByteArray(KSlots, '\0');
    m_dirty[u] = true;
    m_darkDue[u] = m_doc->inputOutputMap()->blackout();
}

void VisualizerLink::feedTick()
{
    if (m_feeding == false)
        return;
    fitUniverses();
    InputOutputMap *io = m_doc->inputOutputMap();
    const bool dark = io->blackout();
    for (int u = 0; u < m_darkDue.size(); u++)
    {
        if (m_darkDue.at(u) == false)
            continue;
        m_darkDue[u] = false;
        Universe *universe = dark ? io->universe(quint32(u)) : nullptr;
        if (universe != nullptr)
            storeFrame(u, universe->outputValuesLocked(true));
    }
    const qint64 now = m_clock.elapsed();
    for (int u = 0; u < m_frames.size(); u++)
        if (m_dirty.at(u) || now - m_sentAt.at(u) >= KKeepAliveMs)
            sendUniverse(u, 0);
}

void VisualizerLink::sendUniverse(int universe, quint8 options)
{
    if (universe < 0 || universe >= m_frames.size() || universe >= 63999)
        return;
    const QByteArray packet = sacnPacket(quint16(universe + 1), m_frames.at(universe), m_sequence.at(universe),
                                         KVisualizerPriority, m_cid, sourceName(), options);
    m_sequence[universe] = quint8(m_sequence.at(universe) + 1);
    m_udp->writeDatagram(packet, QHostAddress(QHostAddress::LocalHost), m_port);
    m_sentAt[universe] = m_clock.elapsed();
    m_dirty[universe] = false;
}
