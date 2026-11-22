/*
  DMX Total Control
  singleinstance.h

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

#ifndef SINGLEINSTANCE_H
#define SINGLEINSTANCE_H

#include <QObject>
#include <QString>

class QLocalServer;
class QLockFile;

/** One program running per user. A second launch (a show opened from the
 *  Explorer while the program runs) gives the running one the show it was
 *  asked to open, or nothing, and quits: the running one comes to the
 *  front and opens it (see main). Two engines would send to the same
 *  universes and controllers, and share the settings and the recovery.
 *
 *  Parte 2 · 2 (w4b) «El segundo espera y cede»: a launch never runs
 *  without the lock (startOrHandOver). While the one running is still
 *  starting (its core, the plugins, its show: it reads nothing yet) the
 *  launch waits and tries again, up to kLaunchWaitMs in all; a lock freed
 *  meanwhile (a program that quit or crashed) is taken. With neither, it
 *  says so in a box (never the one the guardian starts again after a fault,
 *  --after-fault: unattended) and goes, having touched nothing */
class SingleInstance : public QObject
{
    Q_OBJECT

public:
    /** What a launch does, once it tried for the lock and to hand over */
    enum LaunchStep
    {
        /** It holds the lock: it is the program, it runs */
        Run,
        /** The program running took its show (or just the window): it quits */
        HandedOver,
        /** Neither yet, within the wait: it tries again */
        TryAgain,
        /** Neither, the wait is over: it says so (a box) and quits */
        GiveUp,
        /** The same for the launch the guardian started (--after-fault):
         *  it quits without a word (never a box left on an unattended screen) */
        GiveUpQuietly,
        /** (w4fix) Neither, the wait is over, and the lock file itself can't
         *  be made (its folder can't be written): it says that (a box), not
         *  «already starting», and quits */
        GiveUpCannotLock
    };
    /** The wait of a launch in all, ms (the one running may be starting) */
    static constexpr int kLaunchWaitMs = 30000;

    /** Pure: the step after a try. $handedOver: the program running took
     *  the show; $gotLock: this launch holds the lock; $elapsedMs since the
     *  launch began trying; $afterFault: started by the guardian;
     *  $cannotLock (w4fix): its last try couldn't make the lock file at all
     *  (not «another one holds it»). Run only with the lock, whatever else */
    static LaunchStep decideLaunch(bool handedOver, bool gotLock, qint64 elapsedMs, bool afterFault,
                                   qint64 waitMs = kLaunchWaitMs, bool cannotLock = false);

    /** A launch: the lock, else $file (as sendToRunning) handed over to the
     *  program running; tried again while neither, up to $waitMs in all. A
     *  lock nobody can hold (w4fix: empty or unreadable, left by a power cut
     *  between its creation and its data, or naming this very process) is
     *  removed and taken once nobody answered: Windows never lets the lock
     *  of a program still running be removed.
     *  @return Run (the lock is held), HandedOver, GiveUp, GiveUpQuietly or
     *  GiveUpCannotLock (never TryAgain). Nothing is written but the lock */
    LaunchStep startOrHandOver(const QString &file, bool afterFault, int waitMs = kLaunchWaitMs);

    /** What the box of a launch that gave up says, in the language of the
     *  program (its translator installed first) */
    static QString stillStartingText();
    /** (w4fix) ... and of one that couldn't make its lock file in $folder */
    static QString cannotLockText(const QString &folder);
    /** The folder of the lock file */
    QString lockFolder() const;

    /** $key names the running program (see defaultKey()); $lockFile is the
     *  file that says it runs */
    SingleInstance(const QString &key, const QString &lockFile, QObject *parent = nullptr);
    ~SingleInstance();

    /** "DMXTotalControl-<user name>" */
    static QString defaultKey();

    /** Become the running program: false when another one is, after waiting
     *  up to $timeout ms for it to go. Two launches at once: one of them
     *  gets the lock, the other gives it its show */
    bool start(int timeout = 0);
    /** It holds the lock: it is the running program (Parte 2 · 2: only
     *  that one writes the markers of the session, SessionGuard) */
    bool holdsLock() const;

    /** Take no more shows (the program quits: a launch meanwhile waits for
     *  it to go). It still runs: the lock stays until it is deleted. (w4fix:
     *  a launch connected just before is let go without an answer too: it
     *  waits for the lock as well) */
    void stopListening();

    /** Give $file (an absolute path; empty: just the window) to the program
     *  running with $key, and let it come to the front. @return true once
     *  it said it has it; false when none is reached within $timeout ms, or
     *  the one reached doesn't take it (it quits, or it crashed and the
     *  system still holds it). One that is busy (opening a show) gets a
     *  while longer to read it: $readTimeout ms more (-1: 15 s). The one
     *  running acts once the launch has gone with its answer; a launch that
     *  gives up waiting (w4fix) first looks once more (an answer seen late is
     *  taken), then tells it so before it goes, also when the answer reached
     *  it in the last moment or its line is still on its way, so its show
     *  never opens later (a launch of an older version doesn't say it: its
     *  show may) */
    static bool sendToRunning(const QString &key, const QString &file, int timeout = 3000, int readTimeout = -1);

signals:
    /** A second launch asked for the window, and to open $file (empty: none) */
    void activationRequested(const QString &file);

private slots:
    void slotNewConnection();

private:
    /** (w4fix) A lock nobody can hold any more removed (see startOrHandOver) */
    bool removeDeadLock();

private:
    QString m_key;
    QString m_lockFile;
    QLockFile *m_lock;
    QLocalServer *m_server;
    /** (w4fix) stopListening: no answer any more, to anyone */
    bool m_closing = false;
};

#endif
