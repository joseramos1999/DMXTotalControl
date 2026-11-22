/*
  DMX Total Control
  liveresume.h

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

#ifndef LIVERESUME_H
#define LIVERESUME_H

#include <QObject>
#include <QDateTime>
#include <QJsonObject>
#include <QPointer>
#include <QSet>

#include <functional>

class DtcCore;
class Function;
class QTimer;

/**
 * Parte 2 · 2 «Tras un cierre inesperado»: «Volver a lo que sonaba».
 *
 * After a session that closed unexpectedly, the live snapshot it left
 * (LiveSnapshot::previous) is offered: the stage stays at rest until the
 * operator chooses. offer() makes the offer (the start-up decides when);
 * resume() brings back what played, with a 1 s fade, through the same code
 * as «Recuperar lo que sonaba» (LiveRecall::relaunch); notNow() keeps it as
 * the bar «Antes del cierre»; decline() ends it.
 *
 * It never arms the special effects (armed, they are disarmed first; the
 * snapshot's «armed» is never read), never relaunches a function whose
 * every fixture is a protected special effect, nor a sound or a video on
 * its own; flashes and the programmer never come back. A function comes
 * back only with its ID, its type and its name (IDs are given again after
 * deletions); with another ID, the only one of that type and name.
 *
 * The offer ends: used; declined; another show opened or created; 30
 * minutes; or a start by hand: a scene, cuelist, playback or SHOW fader
 * started from the computer (mouse, keyboard, touch), the phone, a key or
 * a MIDI controller of the mappings. The show stop, the parks, Blackout,
 * the grand master, the masters, mappings of OSC or DMX input and the
 * timecode don't end it.
 *
 * The show stop comes back by itself when the program closed less than 10
 * minutes before (restoreShowStop), on the same show.
 */
class LiveResume : public QObject
{
    Q_OBJECT

    /** The offer stands: the dialog, then the bar, the pad, Ctrl+Z, the phone */
    Q_PROPERTY(bool offered READ offered NOTIFY offerChanged)
    /** «Ahora no» was answered: the offer stands as the bar «Antes del cierre» */
    Q_PROPERTY(bool barShown READ barShown NOTIFY offerChanged)
    /** What played: «6 scenes, 2 cuelists, the mixer and the grand master at
     *  80 %», «…, with Blackout on» (translated) */
    Q_PROPERTY(QString summary READ summary NOTIFY offerChanged)
    /** The title of the show of the snapshot, empty for an untitled one */
    Q_PROPERTY(QString showTitle READ showTitle NOTIFY offerChanged)
    /** When the program closed (the snapshot's time, or the later one the
     *  start-up gave: the last line of the log) */
    Q_PROPERTY(QDateTime closedAt READ closedAt NOTIFY offerChanged)
    /** The show file changed since: only what is still in it comes back */
    Q_PROPERTY(bool showFileChanged READ showFileChanged NOTIFY offerChanged)
    /** The special effects were armed then (information only: never armed again) */
    Q_PROPERTY(bool wasArmed READ wasArmed NOTIFY offerChanged)
    /** The show has protected special effects */
    Q_PROPERTY(bool hasProtected READ hasProtected NOTIFY offerChanged)
    /** The show has parked channels (they stay parked) */
    Q_PROPERTY(bool hasParks READ hasParks NOTIFY offerChanged)
    /** The show stop came back by itself at the start (restoreShowStop) */
    Q_PROPERTY(bool showStopRestored READ showStopRestored NOTIFY offerChanged)
    /** «Recuperar también los cambios sin guardar»: resume() and notNow()
     *  open the recovery copy pending (Core.hasRecovery) first. On by default */
    Q_PROPERTY(bool useCopy READ useCopy WRITE setUseCopy NOTIFY offerChanged)
    /** resume() runs, and the 10 s after it (the marker of the session) */
    Q_PROPERTY(bool resuming READ resuming NOTIFY resumingChanged)
    /** Why the last offer ended: "used", "declined", "show" (another show
     *  opened or a new one), "timeout", "hand:computer", "hand:phone",
     *  "hand:midi", "hand:keyboard", "missing" (its show isn't there),
     *  "replaced" (another offer); empty while it stands */
    Q_PROPERTY(QString endReason READ endReason NOTIFY offerChanged)

public:
    /** The fade of what comes back, ms */
    static constexpr uint kResumeFadeMs = 1000;
    /** A snapshot older than this is never offered, ms */
    static constexpr qint64 kMaxAgeMs = 12LL * 3600 * 1000;
    /** How long the offer stands, ms */
    static constexpr int kOfferMs = 30 * 60 * 1000;
    /** The show stop comes back by itself after a close this recent, ms */
    static constexpr qint64 kShowStopMaxAgeMs = 10LL * 60 * 1000;
    /** The resuming marker lasts this long after resume() ends, ms */
    static constexpr int kResumingMarkerMs = 10000;

    explicit LiveResume(DtcCore *core, QObject *parent = nullptr);
    ~LiveResume();

    /*********************************************************************
     * A snapshot read at the start (pure: the start-up decides with them)
     *********************************************************************/
    struct Evaluation
    {
        /** It can be offered */
        bool resumable = false;
        /** "none" (no snapshot), "format", "nothing" (nothing played),
         *  "tooOld", "untitled" (of an untitled show, without its copy),
         *  "missing" (its show isn't there, without a copy), "resumable" */
        QString reason;
        QString showPath;
        /** (Parte 2 · 3a, w3fix) A previous version was open (untitled, a
         *  file): it, opened again as that version */
        QString versionFile;
        bool untitled = false;
        bool showExists = false;
        /** Since the close (0 when the clocks say it is in the future) */
        qint64 ageMs = -1;
        bool playsSomething = false;
        bool showStopWasOn = false;
        bool showFileChanged = false;
    };
    /** $snapshot at $nowMs; $closedAtMs: when the program closed (-1: its
     *  takenAt; the later of both counts); $hasCopy: a recovery copy of its
     *  show is pending (an untitled show, or a show whose file went, can
     *  come back with it) */
    static Evaluation evaluate(const QJsonObject &snapshot, qint64 nowMs, qint64 closedAtMs = -1, bool hasCopy = false);
    /** The snapshot is of the show $path (the same file however it is
     *  written); two untitled shows are never the same (a recovery copy of
     *  an untitled show goes with a snapshot whose showPathOf is empty) */
    static bool sameShow(const QJsonObject &snapshot, const QString &path);
    /** The show of $snapshot: its file, empty for an untitled show */
    static QString showPathOf(const QJsonObject &snapshot)
    {
        return snapshot.value("show").toObject().value("path").toString();
    }
    /** (Parte 2 · 3a, w3fix) The previous version open in $snapshot (its
     *  file; untitled, so showPathOf is empty), empty for none */
    static QString versionOf(const QJsonObject &snapshot)
    {
        return snapshot.value("show").toObject().value("version").toString();
    }
    /** (w3fix) What opens $snapshot's show again: its file, else the version
     *  (openShow opens it as that version), empty for an untitled show */
    static QString reopenPathOf(const QJsonObject &snapshot)
    {
        const QString path = showPathOf(snapshot);
        return path.isEmpty() ? versionOf(snapshot) : path;
    }
    /** (w3fix) The title of $snapshot's show: «EDC», «EDC (versión …)», ""
     *  for an untitled show */
    static QString titleOf(const QJsonObject &snapshot);
    /** Its show file isn't as the session left it (size or time) */
    static bool fileChanged(const QJsonObject &snapshot);
    /** The show stop of $snapshot comes back by itself: it was on and the
     *  program closed less than 10 minutes before $nowMs */
    static bool showStopReturns(const QJsonObject &snapshot, qint64 nowMs, qint64 closedAtMs = -1);
    /** What played (the summary of the dialog), translated */
    static QString describe(const QJsonObject &snapshot);

    /*********************************************************************
     * The offer
     *********************************************************************/
    /** Offer $snapshot (case D of the start-up: after the start-up show is
     *  open). The live snapshot is held meanwhile (LiveSnapshot::setHeld).
     *  @return false when it can't be offered (evaluate), the writer let go */
    bool offer(const QJsonObject &snapshot, qint64 closedAtMs = -1, bool hasCopy = false);
    /** The show stop of $snapshot back on, when it returns
     *  (showStopReturns) and the open show is its show; inside the
     *  resuming marker (resumingStarted/Ended). @return whether it was put */
    bool restoreShowStop(const QJsonObject &snapshot, qint64 closedAtMs = -1);

    bool offered() const { return m_offered; }
    bool barShown() const { return m_barShown; }
    QString summary() const { return m_summary; }
    QString showTitle() const;
    QDateTime closedAt() const;
    bool showFileChanged() const { return m_showFileChanged; }
    bool wasArmed() const;
    bool hasProtected() const;
    bool hasParks() const;
    bool showStopRestored() const { return m_showStopRestored; }
    bool useCopy() const { return m_useCopy; }
    void setUseCopy(bool use);
    bool resuming() const { return m_resumingCount > 0; }
    QString endReason() const { return m_endReason; }
    /** The snapshot offered (empty when none) */
    QJsonObject snapshot() const { return m_snapshot; }

    /** «Volver a lo que sonaba»: the recovery copy first (useCopy), else its
     *  show when another one is open; then everything back, at once (Blackout
     *  before anything starts, the grand master, the show stop, BPM, GO/Stop,
     *  Pulse, cue speed, pages, masters, live options, dimmers, movement
     *  speeds, mixers) and with a 1 s fade (scenes, cuelists on their cue,
     *  playbacks at their level, super scenes where they would be, the
     *  scenes faders of the SHOW hold up, timers); after the fade the
     *  paused ones paused again, «Pausar todo», the mixers' Full and strobe.
     *  (w2fix) The show open has changes and would be replaced
     *  (replacesOpenShow): nothing is done unless $changesAnswered (the
     *  window asked «¿Guardar cambios?» first; the pad and the phone can't:
     *  a message, the offer stands).
     *  @return false when nothing could come back (the copy or the show
     *  couldn't be opened: a message) */
    Q_INVOKABLE bool resume(bool changesAnswered = false);
    /** (w2fix) resume() would open another show over the one open now: the
     *  recovery copy, or the show of the snapshot when the one open isn't it
     *  (nor its copy recovered here) */
    Q_INVOKABLE bool replacesOpenShow() const;
    /** (w2fix) The show open now isn't the one of the snapshot (nor its copy
     *  recovered here): «Volver» opens that one instead */
    Q_INVOKABLE bool otherShowOpen() const;
    /** (w2fix) The question was just shown (the dialog, the bar): what the
     *  pad, a key of the mappings, the SHOW button or the phone send in the
     *  next 500 ms isn't an answer (meant for what was there before) */
    Q_INVOKABLE void markAsked();
    /** The guard of markAsked(), ms */
    static constexpr qint64 kAskedGuardMs = 500;
    /** «Ahora no»: the copy decision now (useCopy: recovered; else left for
     *  the start-up to put aside), the offer stays as the bar */
    Q_INVOKABLE void notNow();
    /** The × of the bar: the offer ends */
    Q_INVOKABLE void decline();
    /** The «Recuperar lo que sonaba» pad, SHOW button, Ctrl+Z and the phone
     *  (after its hold): what Stop all stopped first when it can be brought
     *  back, else the offer. @return whether anything was done */
    Q_INVOKABLE bool recallOrResume();
    /** The offer ends ($reason: see endReason) */
    void end(const QString &reason);

    /** What plays on its own now (the IDs): a start by hand is a new one */
    QSet<quint32> ownPlaying() const;

    /**
     * A control in the hand of the operator: while it lives, what starts
     * (a scene, a cuelist, a playback, a SHOW fader) is a start by hand and
     * ends the offer. $origin: "phone", "midi", "keyboard" (a key of the
     * mappings), "computer"; nullptr: not a hand (OSC, DMX input)
     */
    class HandStart
    {
    public:
        HandStart(LiveResume *resume, const char *origin);
        ~HandStart();
        HandStart(const HandStart &) = delete;
        HandStart &operator=(const HandStart &) = delete;

    private:
        QPointer<LiveResume> m_resume;
        const char *m_origin = nullptr;
        QSet<quint32> m_before;
        int m_relaunches = 0;
        bool m_active = false;
    };

    /** Tests: the clock (ms since 1970) */
    void setClockForTest(const std::function<qint64()> &now) { m_clock = now; }
    /** Tests: how long the offer stands, ms */
    void setOfferMsForTest(int ms) { m_offerMs = ms; }

signals:
    void offerChanged();
    void resumingChanged();
    /** The session marker «resuming» goes on (the start-up connects it) */
    void resumingStarted();
    /** ... and off, 10 s after the last resume ended */
    void resumingEnded();
    /** What came back, and what not */
    void resumed(int scenes, int cuelists, int notBack);
    void ended(const QString &reason);
    /** Something to tell ($error: a failure) */
    void message(const QString &text, bool error);

protected:
    /** The computer: a mouse, key or touch event delivered (while the offer
     *  stands) is a hand; what it started ends the offer */
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool event(QEvent *event) override;

private slots:
    void slotDocCleared();
    void slotWatch();

private:
    qint64 now() const;
    /** (w3fix) The show of $snapshot is the one open (its file, or the same
     *  previous version open) */
    bool isOpen(const QJsonObject &snapshot) const;
    /** What a hand started: the offer ends */
    void handStarted(const QSet<quint32> &before, int relaunches, const char *origin);
    void beginResuming();
    void endResumingLater();
    /** The function of a snapshot entry: its ID with its type and name,
     *  else the only one of that type and name */
    Function *resolve(const QJsonObject &entry) const;
    /** Every fixture with a value in $f is a protected special effect */
    bool effectOnly(Function *f) const;

private:
    DtcCore *m_core;
    QJsonObject m_snapshot;
    bool m_offered = false;
    bool m_barShown = false;
    bool m_useCopy = true;
    bool m_showFileChanged = false;
    bool m_showStopRestored = false;
    QString m_summary;
    QString m_endReason;
    qint64 m_closedAt = 0;
    int m_resumingCount = 0;
    /** The shows this offer opens itself (the copy, its show): no end */
    int m_opening = 0;
    /** One more each time the show is cleared */
    int m_showSerial = 0;
    /** (w2fix) m_showSerial when this offer opened the recovery copy of its
     *  show («Ahora no» with it): the show open is the snapshot's then, also
     *  untitled; -1 none */
    int m_copySerial = -1;
    /** (w2fix) When the question was shown (markAsked), -1 none */
    qint64 m_askedAt = -1;
    int m_offerMs = kOfferMs;
    QTimer *m_offerTimer;
    /** While it stands: what starts by itself (OSC, DMX input, timecode)
     *  is told in the log, and the offer stands */
    QTimer *m_watch;
    QSet<quint32> m_watched;
    /** A computer event is being delivered: what played before it */
    bool m_computerPending = false;
    QSet<quint32> m_computerBefore;
    int m_computerRelaunches = 0;
    std::function<qint64()> m_clock;
};

#endif
