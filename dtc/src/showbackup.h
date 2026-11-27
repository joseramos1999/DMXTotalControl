/*
  DMX Total Control
  showbackup.h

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

#ifndef SHOWBACKUP_H
#define SHOWBACKUP_H

#include <QObject>
#include <QVariant>
#include <QStringList>
#include <QByteArray>
#include <QHash>
#include <QSet>
#include <QUrl>

#include <functional>
#include <memory>

class QAtomicInt;
class QThread;
class QTimer;
class QDateTime;
class AppSettings;
struct BackupShared;
struct BackupEvent;

/**
 * Parte 2 · 3b «Copia en una segunda carpeta» (Core.backup): each Save of a
 * show also copies it, one way, into a second folder (the operator's USB
 * stick, the share of the backup laptop): <second folder>/<name of the
 * show's folder>/<show>.qxw («Shows» for a show at the root of a drive),
 * then the sounds, videos and pictures it uses that lie under its folder
 * (by where they are, whatever form the show stores them in). Fixture
 * definitions travel inside the show (item 1). Versions stay on the
 * computer, and nothing of it enters the recent shows.
 *
 * Never fails, never blocks: everything that touches the second folder runs
 * in one worker thread (BackupWorker, ~background priority, no «no disk» box
 * of Windows). The GUI thread hands over a job (the same bytes the Save
 * wrote, never read back; also when that write failed) and returns at once;
 * it never looks at the second folder. One job per show: a new Save replaces
 * the bytes of a job not started; during its media the worker writes a new
 * show file first. Each file goes to <name>.dtcpart in 1 MB chunks, then in
 * place (MoveFileEx, write-through; rename aside on FAT/exFAT, where the
 * newest complete .dtcold/.dtcpart is put back when the file is missing).
 * Media only when missing or different (size, or a time more than 2 s
 * apart; on FAT a whole number of quarters of an hour too: it keeps local
 * times, read with the zone of today after a change of summer time), at
 * most 4 MB/s, and not in show mode (until «Copiar ahora» or the end of show
 * mode; switched on during a copy, it stops between two chunks). A media
 * file that can't go alone (over 4 GB on FAT32, open elsewhere, unreadable
 * here) leaves the others going, and the copy fails with it. A file this
 * computer didn't write there (another computer saved over it since: the
 * bytes of a show say it) is never written over: it is renamed aside «EDC
 * (cambiado en otro ordenador 2026-11-21 19.09).qxw» first, with a message
 * and the pilot. What this computer wrote is remembered per destination
 * (the volume and the folder below its root; a network path: the folder).
 * A show that lives in the second folder makes no copy (no job either).
 *
 * The folder is found by the identity of its volume (a stick that changes
 * letter), by its label only where the chosen folder exists (a stick
 * formatted again); a network path as it is. The copies not done are kept
 * in backup/pending (their bytes spooled in <AppLocalData>/backup/pending)
 * and tried again at the next Save, when a volume arrives, every 60 s, on
 * «Copiar ahora» and at the next start.
 */
class ShowBackup : public QObject
{
    Q_OBJECT

    /** "off" (switched off, or no folder chosen), "ok" (all copied, or
     *  nothing yet), "copying", "waiting" (the folder or its drive isn't
     *  there), "failing" (an error: full, write-protected, denied...),
     *  "inside" (the show open lives in the second folder: no copy) */
    Q_PROPERTY(QString state READ state NOTIFY changed)
    /** The state line of Options (this screen only: it may name the folder) */
    Q_PROPERTY(QString statusText READ statusText NOTIFY changed)
    /** The last copy made: { show (its name), file (the copy, native path),
     *  folder (the second folder then, native), at (ms since 1970), time
     *  ("HH:mm") }; empty: none this session */
    Q_PROPERTY(QVariantMap lastCopy READ lastCopy NOTIFY changed)
    /** While copying: 0..1 of the file being copied, else -1 */
    Q_PROPERTY(qreal progress READ progress NOTIFY changed)
    /** «E:\DTC («KINGSTON»)», «\\portatil\shows»; empty: no folder */
    Q_PROPERTY(QString folderLabel READ folderLabel NOTIFY changed)
    /** The folder as chosen (native), empty: none */
    Q_PROPERTY(QString folder READ folder NOTIFY changed)
    /** Waiting, failing, not answering: what the health pilot shows (this
     *  screen only: it may name the folder); empty: no problem */
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    /** The files of the show open: { copied (how many lie under its folder:
     *  they are copied), count (how many lie elsewhere: they aren't), files
     *  [their names], pictures [the names of its SHOW pictures: the SHOW
     *  keeps them by their whole path, they aren't seen on another computer
     *  if the folder changes] } (refreshOutsideFiles()) */
    Q_PROPERTY(QVariantMap outsideFiles READ outsideFiles NOTIFY outsideFilesChanged)
    /** The shows whose copy isn't done (backup/pending) */
    Q_PROPERTY(int pending READ pending NOTIFY changed)
    /** The show open has no copy of its last Save in the second folder yet
     *  (waiting, failing, not answering): «· sin segunda copia» */
    Q_PROPERTY(bool showPending READ showPending NOTIFY changed)
    /** A copy has run for 20 s without any progress: «la carpeta no
     *  responde» (amber; nothing is cancelled) */
    Q_PROPERTY(bool notResponding READ notResponding NOTIFY changed)
    /** In show mode only the show file is copied: its sounds, videos and
     *  pictures wait for «Copiar ahora» or the end of show mode */
    Q_PROPERTY(bool mediaWaiting READ mediaWaiting NOTIFY changed)

public:
    explicit ShowBackup(AppSettings *settings, QObject *parent = nullptr);
    ~ShowBackup();

    QString state() const;
    QString statusText() const;
    QVariantMap lastCopy() const { return m_lastCopy; }
    qreal progress() const { return m_progress; }
    QString folderLabel() const;
    QString folder() const;
    QString problem() const;
    QVariantMap outsideFiles() const { return m_outside; }
    int pending() const { return int(m_jobs.size()); }
    bool showPending() const;
    bool notResponding() const { return m_notResponding; }
    bool mediaWaiting() const { return m_mediaWaiting; }

    /** «Elegir…»: $url becomes the second folder (in the worker, what it is
     *  on is recorded: the identity and label of its volume and the folder
     *  below its root; nothing for a network path). The same folder chosen
     *  again: what it is on is looked at again (another stick at its letter).
     *  Refused (the reason): the folder of the show open or one inside it, a
     *  versions folder. @return empty when it was taken */
    Q_INVOKABLE QString chooseFolder(const QUrl &url);
    /** «Copiar ahora»: the copies not done are tried again now (in show
     *  mode, with their media); none: the show open, from its file */
    Q_INVOKABLE void copyNow();
    /** The files of the show open again (outsideFiles) */
    Q_INVOKABLE void refreshOutsideFiles();

    /** The second copy is on (switched on, with a folder) */
    bool active() const;
    /** The Save of $show wrote (or, $saveFailed, couldn't write) $bytes: they
     *  go to the second folder, with $companions (files of the show under
     *  its folder, absolute paths), in the worker. Returns at once */
    void enqueue(const QString &show, const QByteArray &bytes, const QStringList &companions,
                 bool saveFailed = false);
    /** A message of the window (main's HotPlugFilter): a volume that arrives
     *  tries the copies not done again (once for several messages) */
    bool nativeMessage(void *message);
    /** The same, testable: $message, $wParam and the device type of its
     *  header (-1: none) */
    bool deviceMessage(unsigned message, quintptr wParam, int deviceType);
    /** Closing: no new job, the copy running cancelled (CancelSynchronousIo
     *  on the worker), at most $ms. @return false when the worker still runs
     *  (it is left: it touches nothing of the program any more). What isn't
     *  done stays in backup/pending */
    bool shutdown(int ms);

    /** The files of a show for the second copy (DtcCore gives them) */
    struct ShowFiles
    {
        QString show;
        /** Under its folder: copied */
        QStringList companions;
        /** Elsewhere: counted, not copied */
        QStringList outside;
        /** Its SHOW pictures (kept by their whole path) */
        QStringList pictures;
    };
    /** The files of $show (the show open) */
    void setFilesSource(const std::function<ShowFiles(const QString &show)> &source);
    /** The show open (its file; empty: untitled) */
    void setCurrentShow(const QString &path);

    /** For the health pilot (HealthMonitor::setBackupSource): { state,
     *  text, detail (this screen only), remoteText, publicText (nothing
     *  private: no path, no address, no name), aside: the same four of the
     *  copies kept aside this session (another computer had changed them),
     *  until another show is opened or the folder is chosen again } */
    QVariantMap healthReading() const;

    /** (--backup-state, screenshots only) The state shown: waiting,
     *  failing, copying, ok */
    void simulate(const QString &state);

    /*********************************************************************
     * The pure parts (tests)
     *********************************************************************/
    /** A volume of this computer */
    struct Volume
    {
        /** «\\?\Volume{…}\» */
        QString guid;
        QString label;
        /** Where it is mounted now ("E:/"; a test: a folder), empty: not */
        QString root;
        /** "NTFS", "FAT32", "exFAT"... */
        QString fileSystem = QStringLiteral("NTFS");
        bool removable = true;
    };
    /** What was recorded of the folder when it was chosen */
    struct Recorded
    {
        /** As chosen ('/' separators) */
        QString folder;
        /** The identity of its volume; empty: a network path (or unknown):
         *  the folder as it is */
        QString volume;
        QString label;
        /** The folder below the root of its volume ("DTC"; "": the root) */
        QString relative;
    };
    /** How volumes are found (the system's; a table in the tests) */
    struct VolumeLookup
    {
        std::function<QStringList(const QString &guid)> mountPoints;
        std::function<QList<Volume>()> volumes;
        std::function<bool(const QString &folder)> isFolder;
    };
    /** Where the second folder is now */
    struct Destination
    {
        /** The folder now; empty: not there (reason) */
        QString path;
        /** "" (found), "noFolder", "notMounted" (its drive isn't there),
         *  "folderMissing" (the drive is, the folder isn't), "chooseAgain" (a
         *  drive with its label but without the folder) */
        QString reason;
        /** Found by its label: the identity of that volume (recorded then) */
        QString volume;
        /** The label of the drive of "chooseAgain" */
        QString label;
    };
    /** $recorded found through $lookup: a network path as it is (no lookup);
     *  the volume at its letter now; not mounted: a volume of the same label
     *  on which the folder exists. Never creates the folder */
    static Destination resolveDestination(const Recorded &recorded, const VolumeLookup &lookup);
    /** $path below $folder (by its components, any case, '/' or '\'): its
     *  path below it ("sounds/Intro.wav"), empty when it isn't below */
    static QString relativeUnder(const QString &path, const QString &folder);
    /** The folder of the second folder a show goes into: the name of its
     *  folder, «Shows» at the root of a drive */
    static QString showFolderName(const QString &show);
    /** «EDC (cambiado en otro ordenador 2026-11-21 19.09).qxw» for $file
     *  changed at $time, with $words; " (2)"... when $taken says so */
    static QString asideName(const QString &file, const QDateTime &time, const QString &words,
                             const std::function<bool(const QString &)> &taken = {});

    /*********************************************************************
     * Tests (static: set before the core exists; resetTestHooks() after)
     *********************************************************************/
    /** These volumes instead of the system's (never one of this computer) */
    static void setVolumesForTest(const QList<Volume> &volumes);
    /** Each file written in the second folder waits $ms first (a slow
     *  device); $ignoresCancel: a hung one, which cancelling doesn't wake */
    static void setDelayForTest(int ms, bool ignoresCancel = false);
    /** A write fails after $bytes ($leavesPart: its .dtcpart stays, as a
     *  stick pulled out); -1: never */
    static void setFailAfterBytesForTest(qint64 bytes, bool leavesPart = false);
    /** (w6fix) How that write fails: the kind of FileError ("full", the
     *  default; "cancelled", "inUse", "other"...) with its system $code;
     *  only the file named $onlyFile (empty: every file) */
    static void setFailKindForTest(const QString &kind, quint32 code = 0, const QString &onlyFile = QString());
    /** (w6fix) Each chunk of a media file takes $ms more (a drive slower
     *  than the rate of the media) */
    static void setChunkDelayForTest(int ms);
    /** (w6fix) A file of $size bytes that takes no room (sparse on NTFS):
     *  one over 4 GB for a test */
    static bool makeLargeFileForTest(const QString &path, qint64 size);
    /** Counts the show files and the media files written */
    static void setCopyCounterForTest(QAtomicInt *shows, QAtomicInt *media);
    /** The retry every $retryMs, «no responde» after $notRespondingMs */
    static void setTimingForTest(int retryMs, int notRespondingMs);
    static void resetTestHooks();
    /** The worker threads that run (one left by shutdown() counts) */
    static int liveWorkersForTest();
    /** How many times the system's volumes were asked (a test: never) */
    static int systemVolumeCallsForTest();
    /** The worker thread was started */
    bool workerStartedForTest() const { return m_thread != nullptr; }
    /** Waits (events too) until the worker has nothing to do, at most $ms */
    bool waitForIdleForTest(int ms);
    /** The system's lookup (in the worker) */
    static VolumeLookup systemLookup();

signals:
    void changed();
    void outsideFilesChanged();
    /** A message for the bottom of the window: $level "info", "warning" or
     *  "error"; $key: a message with the same key replaces its own ("save":
     *  in the place of «Show guardado») */
    void notice(const QString &text, const QString &level, const QString &key);

private slots:
    void slotSettingsChanged();
    void slotWatch();

private:
    // (the worker tells this object through it: apply())
    friend struct BackupShared;

    /** What the GUI knows of a copy not done */
    struct JobInfo
    {
        QString show;
        /** Its newest job (an older one being made may still answer) */
        quint64 serial = 0;
        bool saveFailed = false;
        /** It has been waiting or failing (its end: «Copia hecha en …») */
        bool wasBlocked = false;
        /** Its show file is in the second folder (its media may wait) */
        bool showDone = false;
        /** Its media wait for the end of show mode */
        bool held = false;
        /** From backup/pending at the start, «Copiar ahora», a retry: no
         *  message of a missing folder */
        bool quiet = false;
        /** "", "waiting", "failing" */
        QString blocked;
    };

    void startWorker();
    void pushConfig();
    void poke(bool mediaNow = false);
    void apply(const BackupEvent &event);
    void addPending(const QString &show);
    void removePending(const QString &show);
    void restorePending();
    QString spoolFile(const QString &show, const QString &suffix) const;
    void writeSpool(const QString &show, const QByteArray &bytes, const QStringList &companions, bool saveFailed);
    /** Its spooled bytes ($all: and its list of files) */
    void removeSpool(const QString &show, bool all);
    QString errorText(const QString &kind, const QString &message, const QString &file) const;
    /** A failure in English, without a path (the session log, publicText) */
    static QString englishKind(const QString &kind, quint32 code);
    QString waitingText() const;
    /** (w6fix) The message of $first kept aside as $aside, and $more files
     *  of the same copy with it */
    QString asideText(const QString &first, const QString &aside, int more) const;
    /** (w6fix) $path lies in the second folder (as chosen, where it was
     *  found last), or the worker said so: no job (strings only); it is
     *  "inside" from then on */
    bool insideSecondFolder(const QString &path);
    /** The folder where it was found last, else as chosen (native) */
    QString folderLabelPath() const;
    void updateWatch();
    QString blockedState() const;

    AppSettings *m_settings;
    bool m_showMode = false;
    /** The folder whose volume the worker was asked about */
    QString m_identifyAsked;
    /** Since when the folder doesn't answer (ms since 1970) */
    qint64 m_notRespondingSince = -1;
    std::shared_ptr<BackupShared> m_shared;
    QThread *m_thread = nullptr;
    QTimer *m_watch = nullptr;
    QTimer *m_arrival = nullptr;
    bool m_accepting = true;
    QString m_appData;

    std::function<ShowFiles(const QString &)> m_files;
    QString m_currentShow;
    QVariantMap m_outside;

    /* what the worker said */
    QHash<QString, JobInfo> m_jobs;
    QSet<QString> m_inside;
    bool m_busy = false;
    QString m_copyingShow;
    QString m_copyingFile;
    qreal m_progress = -1;
    bool m_notResponding = false;
    bool m_mediaWaiting = false;
    QString m_reason;          // waiting: Destination::reason
    QString m_reasonLabel;     // chooseAgain: that drive's label
    QString m_error;           // failing: the text
    QString m_errorKind;
    quint32 m_errorCode = 0;   // failing: the system's code (publicText)
    qint64 m_blockedSince = -1;
    QString m_folderNow;       // where the folder was found last (native)
    QVariantMap m_lastCopy;

    /* the messages said once */
    /** What the session log said last of each show's copy */
    QHash<QString, QString> m_logged;
    QSet<QString> m_toldMissing;
    QSet<QString> m_toldErrors;
    bool m_toldNotResponding = false;
    /** (w6fix) The files kept aside in the second folder this session
     *  (another computer had changed them): their names and the names they
     *  have now, for the pilot until another show is opened */
    QStringList m_asideFiles;
    QStringList m_asideNames;
    /** The copy whose files were kept aside last: one message that grows */
    quint64 m_foreignSerial = 0;
    QString m_foreignFirst;
    QString m_foreignFirstAside;
    int m_foreignCount = 0;

    QString m_simulated;
};

#endif
