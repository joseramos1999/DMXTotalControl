/*
  DMX Total Control
  crashreport.h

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

#ifndef CRASHREPORT_H
#define CRASHREPORT_H

#include <QObject>
#include <QDateTime>
#include <QJsonObject>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

#include <functional>

class DtcCore;

/**
 * Parte 2 · 2 «Tras un cierre inesperado»: «Contar el fallo» (Core.crashReport).
 *
 * A text for a new issue on GitHub, in English (whoever fixes the fault reads
 * it there): the version, Windows, how the session ended, the show in numbers,
 * the interfaces and controllers of that session (its last I/O line), what
 * played and the end of its log (150 lines at most, 30,000 characters).
 *
 * Nothing is ever sent: the operator reads the whole text, copies it by hand
 * and opens the page of a new issue himself (issueUrl, without anything
 * filled in). What could tell who he is or where goes before it is shown
 * (scrub): paths, his Windows user name, the computer's name, the names of
 * his shows, e-mail addresses, public IP addresses (the private ones of an
 * Art-Net or sACN network stay: they matter for an output problem), MAC
 * addresses, serial numbers, the GDTF-Share account.
 */
class CrashReport : public QObject
{
    Q_OBJECT

public:
    /** At most this many lines of the log, and characters in all */
    static constexpr int kMaxLines = 150;
    static constexpr int kMaxChars = 30000;

    explicit CrashReport(DtcCore *core, QObject *parent = nullptr);

    /*********************************************************************
     * What goes out of the text (pure)
     *********************************************************************/
    struct Context
    {
        /** The Windows user names (USERNAME, the folder of the profile) */
        QStringList users;
        /** The computer's names */
        QStringList computers;
        /** The names of the shows (without folder nor extension) */
        QStringList shows;
        /** The GDTF-Share account */
        QStringList accounts;
    };
    /** $text without what could tell who or where: <path> (its last
     *  extension kept: <path>.qxw), <user>, <computer>, <show>, <email>,
     *  <ip> (public addresses only), <mac>, <serial>, <account>. A name of 4
     *  characters or more goes anywhere, a shorter one as a whole word */
    static QString scrub(const QString &text, const Context &context);
    /** This computer: its user, its names, the shows of the recent list and
     *  the one open, the saved GDTF-Share account */
    Context localContext() const;

    /*********************************************************************
     * A session, from its log (pure)
     *********************************************************************/
    struct Session
    {
        QString file;
        /** When it started (its first line), when its log last wrote */
        QDateTime started;
        QDateTime lastAt;
        /** "clean", "fault", "silent" (nobody closed it), "windows" */
        QString endKind;
        /** The FAULT, ABORT or TERMINATE line, or the guardian's (the text
         *  after its time and category) */
        QString endLine;
        /** The exit or exception code, when known */
        QString code;
        /** It was started again by the guardian after a fault */
        bool afterFault = false;
        /** The program of that session: "1.1.2", "x86_64", "6.8.3" */
        QString version;
        QString arch;
        QString qt;
        /** Its last show opened: "158 fixtures, 4 universes, 99 functions" */
        QString show;
        /** Its last I/O line, its parts */
        QString outputs;
        QString inputs;
        QString remote;
        /** The end of its log */
        QStringList tail;
        /** (w2fix) The names of the shows its own lines name (opened, saved,
         *  autosaved...): out of the report, also those this computer
         *  doesn't know any more */
        QStringList shows;
    };
    /** $file read (the whole of it once, line by line); $endedBy: what the
     *  markers said ("windows"), when it is the session before */
    static Session readSession(const QString &file, const QString &endedBy = QString());

    /*********************************************************************
     * The text (pure)
     *********************************************************************/
    struct Facts
    {
        /** This program and this computer (now: the same computer) */
        QString version;
        QString windows;
        int screens = 0;
        QString language;
        /** The session told (its fields already scrubbed) */
        Session session;
        /** What played when it closed (English, see liveLine) */
        QString live;
        /** Its show had protected special effects: how many */
        int protectedEffects = -1;
        /** The last problems the health pilot saw (its public texts) */
        QStringList history;
    };
    /** The Markdown text of the issue */
    static QString build(const Facts &facts);
    /** What a live snapshot played, in English ("6 scenes and 2 cuelists
     *  playing, the mixer, the grand master at 80 %, Blackout on; the special
     *  effects disarmed"); empty when nothing */
    static QString liveLine(const QJsonObject &snapshot);
    /** "3 h 12 min" */
    static QString duration(qint64 ms);

    /*********************************************************************
     * For the interface
     *********************************************************************/
    /** The text for the session of $logFile (empty: the one that closed
     *  unexpectedly before this one, else the newest), scrubbed */
    Q_INVOKABLE QString text(const QString &logFile = QString()) const;
    /** The sessions before this one, the newest first: [{ file, label,
     *  endKind }] («21/11 23:41 · 3 h 12 min · se cerró por un fallo») */
    Q_INVOKABLE QVariantList sessions() const;
    /** The session «Contar un fallo» shows first: the one that closed
     *  unexpectedly before this one, else the newest that didn't end
     *  cleanly, else the newest */
    Q_INVOKABLE QString defaultSession() const;
    /** The page of a new issue on GitHub, nothing filled in (no query) */
    Q_INVOKABLE QUrl issueUrl() const;

    /** The health pilot (Parte 2 · 5): its last problems for the report
     *  ($count at most, public texts only). Unset until it exists */
    void setHistorySource(const std::function<QStringList(int)> &source) { m_history = source; }
    /** Tests: the folder of the session logs, this computer's names */
    void setLogsFolderForTest(const QString &folder) { m_logsFolder = folder; }
    void setContextForTest(const Context &context) { m_context = context; m_contextSet = true; }

private:
    QString logsFolder() const;

private:
    DtcCore *m_core;
    std::function<QStringList(int)> m_history;
    QString m_logsFolder;
    Context m_context;
    bool m_contextSet = false;
};

#endif
