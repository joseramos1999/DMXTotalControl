/*
  DMX Total Control
  startupstate.h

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

#ifndef STARTUPSTATE_H
#define STARTUPSTATE_H

#include <QObject>
#include <QDateTime>
#include <QJsonObject>
#include <QVariantList>

#include <functional>

#include "sessionguard.h"
#include "showversions.h"

class DtcCore;
class QTimer;

/**
 * Parte 2 · 2 «Tras un cierre inesperado»: the start after a session that
 * didn't end cleanly (Core.startup), what it decided and what the start-up
 * dialogs show. The stage starts at rest: nothing of what played goes out
 * before the operator chooses.
 *
 * main() (the program that holds the lock) runs it in three steps:
 *   start(previous): what is never offered again goes aside, before the
 *     live snapshot is read (what was being brought back when it closed, the
 *     recovery copy whose opening closed it);
 *   decide(snapshot): which case, and which show opens at the start
 *     (startupShow());
 *   afterStartupShow(): once that show is open, the offer «Volver a lo que
 *     sonaba» (LiveResume), the show stop back by itself, the DMX USB
 *     interfaces looked for again at 3, 10 and 30 s.
 *
 * kind (the dialog of the start):
 *   "none"     clean (or closed for an update);
 *   "resume"   D: what played can come back (Core.liveResume offers it; with
 *              the copy of its show as «Recuperar también los cambios sin
 *              guardar» when copySameShow);
 *   "copy"     E: a recovery copy, nothing to bring back (or what played was
 *              of another show, or older than 12 h): «¿Recuperar el show sin
 *              guardar?» with how it closed;
 *   "opening"  A/B: it closed while opening a show (heldBack: not opened by
 *              itself this time) or a recovery copy (copyAside: put aside);
 *              a recovery copy pending is offered too (Core.hasRecovery);
 *   "resuming" C: it closed while bringing back what played: not offered
 *              again (snapshotAside); a recovery copy is offered as usual;
 *   "notice"   F: it closed, nothing to offer: a banner.
 * safeStart (with any kind): 1 the last show wasn't opened (two crashes in a
 * row while starting), 2 nor the user's fixture folder (three).
 *
 * A recovery copy is never deleted by an answer: not used («Volver» or
 * «Ahora no» without it, the offer ended), it goes aside (asideCopies, «Copias
 * de recuperación»), until the next Save of its show or 30 days.
 */
class StartupState : public QObject
{
    Q_OBJECT

    /** The dialog of the start (see above) */
    Q_PROPERTY(QString kind READ kind NOTIFY changed)
    /** The dialog (or the banner) is still to be shown: dismiss() */
    Q_PROPERTY(bool pending READ pending NOTIFY changed)
    /** How the session before ended: "clean", "update", "windows", "fault",
     *  "silent" (nobody closed it: a power cut, the Task Manager, Windows) */
    Q_PROPERTY(QString endKind READ endKind NOTIFY changed)
    /** The fault: its code ("0xC0000005") and its line of the log (English) */
    Q_PROPERTY(QString faultCode READ faultCode NOTIFY changed)
    Q_PROPERTY(QString faultLine READ faultLine NOTIFY changed)
    /** When it closed (the end of its log, or what played's time) */
    Q_PROPERTY(QDateTime closedAt READ closedAt NOTIFY changed)
    /** The show open when it closed (what played's show; the one it was
     *  opening; ""): its title */
    Q_PROPERTY(QString showTitle READ showTitle NOTIFY changed)
    /** It closed while starting, opening, closing */
    Q_PROPERTY(bool whileStarting READ whileStarting NOTIFY changed)
    Q_PROPERTY(bool whileClosing READ whileClosing NOTIFY changed)
    /** A/B: the file it was opening, the title of its show, a recovery copy */
    Q_PROPERTY(QString openingFile READ openingFile NOTIFY changed)
    Q_PROPERTY(QString openingTitle READ openingTitle NOTIFY changed)
    Q_PROPERTY(bool openingCopy READ openingCopy NOTIFY changed)
    /** A: that show isn't opened by itself this time (a fault, or the second
     *  time in a row); else it opened and the banner says what happened */
    Q_PROPERTY(bool heldBack READ heldBack NOTIFY changed)
    /** B: that copy was put aside, never deleted */
    Q_PROPERTY(bool copyAside READ copyAside NOTIFY changed)
    /** C: what played was put aside and isn't offered */
    Q_PROPERTY(bool snapshotAside READ snapshotAside NOTIFY changed)
    /** (w2fix) What played is of the session before the last one (that one
     *  closed while it was offered): its time isn't the close's */
    Q_PROPERTY(bool heldSnapshot READ heldSnapshot NOTIFY changed)
    /** D: the recovery copy pending is of what played's show */
    Q_PROPERTY(bool copySameShow READ copySameShow NOTIFY changed)
    /** F: what played was of an untitled show never saved */
    Q_PROPERTY(bool untitledLost READ untitledLost NOTIFY changed)
    /** 0, 1 (the last show not opened), 2 (nor the user's fixture folder) */
    Q_PROPERTY(int safeStart READ safeStart NOTIFY changed)
    /** The guardian started this session again after a fault */
    Q_PROPERTY(bool afterFault READ afterFault NOTIFY changed)
    /** The log of the session that closed («Contar el fallo») */
    Q_PROPERTY(QString previousLog READ previousLog NOTIFY changed)
    /** The folder of the session logs («Abrir la carpeta») */
    Q_PROPERTY(QString logsFolder READ logsFolder CONSTANT)
    /** «Volver a abrir el programa tras un fallo» (on): the guardian starts it
     *  again (crash/restartAfterFault) */
    Q_PROPERTY(bool restartAfterFault READ restartAfterFault WRITE setRestartAfterFault NOTIFY restartAfterFaultChanged)
    /** «Copias de recuperación»: the copies put aside, the newest first
     *  [{ file, show, title, time, asideAt }] */
    Q_PROPERTY(QVariantList asideCopies READ asideCopies NOTIFY asideCopiesChanged)

public:
    /** The DMX USB interfaces looked for again after an unclean end, ms */
    static constexpr int kRescanMs[3] = { 3000, 10000, 30000 };
    /** The opening marker stays this long after a show opened, ms */
    static constexpr int kOpeningHoldMs = 10000;

    explicit StartupState(DtcCore *core, QObject *parent = nullptr);
    ~StartupState();

    /*********************************************************************
     * The decision (pure)
     *********************************************************************/
    struct Input
    {
        SessionGuard::Previous previous;
        SessionGuard::End end;
        /** What the session before left (LiveSnapshot::previous) */
        QJsonObject snapshot;
        qint64 nowMs = 0;
        /** A recovery copy pending (DtcCore::hasRecovery), and its show */
        bool hasCopy = false;
        QString copyShow;
        /** (Parte 2 · 3a, w3fix) ... the untitled copy of a previous version
         *  open: that version's file (its file beside it says so) */
        QString copyVersion;
        /** See SessionGuard::openingCrashes */
        int openingCrashes = 0;
    };
    struct Decision
    {
        QString kind = QStringLiteral("none");
        /** Offer what played (LiveResume::offer) */
        bool offer = false;
        /** The show stop back by itself, when it returns (LiveResume::restoreShowStop) */
        bool restoreShowStop = false;
        /** A: the file it was opening isn't opened by itself */
        bool heldBack = false;
        /** D: the show of what played opens at the start (rule b) */
        QString preferShow;
        bool copySameShow = false;
        bool untitledLost = false;
        /** The DMX USB interfaces looked for again (an unclean end) */
        bool rescans = false;
        /** (w2fix) The snapshot is older than the session before: that one
         *  kept it held while its offer stood (and closed meanwhile). Its age
         *  counts from its own time, and the show stop that comes back is
         *  the one of the session before (its marker), not the snapshot's */
        bool heldSnapshot = false;
        /** The show stop was on when it closed (what restoreShowStop reads) */
        bool showStopOn = false;
        /** Why (the live snapshot's evaluation), for the log */
        QString why;
    };
    static Decision decide(const Input &input);
    /** (w2fix) $snapshot as the show stop of $decision says it was */
    static QJsonObject withShowStop(const QJsonObject &snapshot, bool on);
    /** The show the start opens: $recentFirst, the show of what played (D),
     *  none in a safe start or when $show closed the program while it opened */
    static QString startupShow(const Decision &decision, const QString &recentFirst, const QString &heldBackFile,
                               int safeStart);
    /** The DMX USB outputs of $patches ({ plugin, patched, gone, open }) want
     *  their interfaces looked for again: one waits, or isn't open */
    static bool dmxUsbWants(const QVariantList &patches);

    /*********************************************************************
     * The start (main)
     *********************************************************************/
    /** Step 1, before the live snapshot is read ($liveFolder: its folder,
     *  empty for the program's) */
    void start(const SessionGuard::Previous &previous, const QString &liveFolder = QString());
    /** Step 2: $snapshot, what the session before left */
    void decide(const QJsonObject &snapshot);
    /** What openStartupShow() opens ($recentFirst: the last show) */
    QString startupShow(const QString &recentFirst) const;
    /** Step 3, once the start-up show is open (or none) */
    void afterStartupShow();
    /** The screenshots of the developer options: the session before
     *  (SessionGuard::simulate), how it ended and what played ($snapshot) */
    void simulate(const SessionGuard::End &end, const QJsonObject &snapshot);

    /*********************************************************************
     * During the session
     *********************************************************************/
    /** DtcCore::loadShow: $file is being opened as $show (the marker until
     *  10 s after it opened; at once when it didn't) */
    void openingStarted(const QString &file, const QString &show);
    void openingEnded(bool opened);
    /** A new show: no opening any more */
    void clearOpening();
    /** A show was saved: its copies put aside go */
    void showSaved(const QString &path);

    QString kind() const { return m_decision.kind; }
    bool pending() const { return m_pending; }
    QString endKind() const { return m_end.kind; }
    QString faultCode() const { return m_end.code; }
    QString faultLine() const { return m_end.line; }
    QDateTime closedAt() const;
    QString showTitle() const;
    bool whileStarting() const { return m_previous.unclean && m_previous.starting; }
    bool whileClosing() const { return m_previous.unclean && m_previous.closing; }
    QString openingFile() const { return m_previous.opening ? m_previous.openingFile : QString(); }
    QString openingTitle() const;
    bool openingCopy() const { return m_previous.opening && m_previous.openingCopy; }
    bool heldBack() const { return m_decision.heldBack; }
    bool copyAside() const { return m_copyAside; }
    bool snapshotAside() const { return m_snapshotAside; }
    bool heldSnapshot() const { return m_decision.heldSnapshot; }
    bool copySameShow() const { return m_decision.copySameShow; }
    bool untitledLost() const { return m_decision.untitledLost; }
    int safeStart() const { return m_safeStart; }
    bool afterFault() const { return m_afterFault; }
    QString previousLog() const { return m_previous.unclean ? m_previous.log : QString(); }
    QString logsFolder() const;
    bool restartAfterFault() const;
    void setRestartAfterFault(bool on);
    QVariantList asideCopies() const;
    /** What was decided (tests) */
    Decision decision() const { return m_decision; }
    SessionGuard::End end() const { return m_end; }

    /** The dialog or the banner was answered or closed */
    Q_INVOKABLE void dismiss();
    /** A: open the show it was opening anyway (the marker is set again: a
     *  second crash keeps it closed next time too) */
    Q_INVOKABLE bool openAnyway();
    /** B, «Copias de recuperación»: open a copy put aside as the show it
     *  was (modified; it stays aside until that show is saved) */
    Q_INVOKABLE bool openAsideCopy(const QString &file);
    /** B: open the show the copy is of, as it was saved */
    Q_INVOKABLE bool openSavedShow();
    /** The list of the copies put aside read again (asideCopies is a list
     *  kept: the menu never reads the disk) */
    Q_INVOKABLE void refreshAsideCopies();
    /** (w2c) Abrir ▾ › «Copias de recuperación»: a copy put aside opened as
     *  an untitled show with its changes (its sounds and videos found from
     *  the folder of its show; Save asks where: it stays aside until that
     *  show is saved) */
    Q_INVOKABLE bool openAsideCopyUntitled(const QString &file);
    /** (w2c) «Descartar la copia»: a copy put aside deleted, when asked (the
     *  only way one goes before the next Save of its show or 30 days) */
    Q_INVOKABLE bool discardAsideCopy(const QString &file);
    /** (w2c) What the session before left playing (the report) */
    QJsonObject previousSnapshot() const { return m_snapshot; }

    /** Tests: the 10 s of the opening marker, the rescans ($delays, the
     *  check, the rescan itself) */
    void setOpeningHoldMsForTest(int ms) { m_openingHoldMs = ms; }
    void setRescansForTest(const QList<int> &delays, const std::function<bool()> &wants,
                           const std::function<void()> &rescan);

signals:
    void changed();
    void restartAfterFaultChanged();
    void asideCopiesChanged();

private slots:
    void slotOfferChanged();

private:
    /** The DMX USB outputs wait or aren't open (the doc) */
    bool dmxUsbWaiting() const;
    void scheduleRescans();
    /** The copy pending goes aside (D, the offer answered without it) */
    void putPendingCopyAside(const char *why);
    /** (Parte 2 · 3a, w3fix) The untitled copy it was opening: of which
     *  version (its file beside it, where the copy is now) */
    void readOpeningOrigin();

private:
    DtcCore *m_core;
    SessionGuard::Previous m_previous;
    SessionGuard::End m_end;
    Decision m_decision;
    QJsonObject m_snapshot;
    bool m_started = false;
    bool m_pending = false;
    bool m_copyAside = false;
    /** Where that copy is now */
    QString m_copyAsidePath;
    /** (w3fix) The version that copy was of (invalid: none, a plain show) */
    ShowVersions::Origin m_openingOrigin;
    bool m_snapshotAside = false;
    bool m_afterFault = false;
    int m_safeStart = 0;
    /** The copy pending went with the offer (D): not used, it goes aside */
    bool m_copyWithOffer = false;
    QTimer *m_openingTimer;
    int m_openingHoldMs = kOpeningHoldMs;
    /** The copies put aside, as last read */
    QVariantList m_asideCopies;
    QList<int> m_rescanDelays;
    std::function<bool()> m_rescanWants;
    std::function<void()> m_rescan;
};

#endif
