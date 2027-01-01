/*
  DMX Total Control
  showversions.h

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

#ifndef SHOWVERSIONS_H
#define SHOWVERSIONS_H

#include <QObject>
#include <QDateTime>
#include <QHash>
#include <QLocale>
#include <QStringList>
#include <QThreadPool>
#include <QVariantList>

#include <functional>
#include <memory>

class QThread;

/*
 * Parte 2 · 3a: the format of the show file this program writes, on its root
 * element: <Workspace DtcFormat="1" DtcSafetyFormat="1">. A show with a
 * higher number was saved by a newer DMX Total Control that writes parts
 * this one doesn't know: it drops them when it saves over the show.
 *
 * THE RULE: raise KShowFormat in the change that writes anything an older
 * release would drop or read wrongly (a new function type, a new element or
 * attribute that matters, a new meaning of a value), ALSO in development
 * builds (they keep the version string of the last release: «1.1.2 GIT»).
 * Raise KShowSafetyFormat too when that thing belongs to output safety: the
 * protected special effects, the parks, the show stop, the protection from
 * the grand master, anything that keeps something from firing or from going
 * dark. The test showFormatFingerprint fails when the names a saved show
 * writes change: then update its list and, if an older version would lose
 * it, raise these.
 *
 * 1 = everything up to and including Parte 2 (with «Proteger del gran
 * master», the first such change). A show without them (1.1.2 and before,
 * QLC+) counts as 1 and 1. QLC+ only reads CurrentWindow on that element.
 * 2 = the pages of the SHOW fixed on the tab bar (barra de pestañas · ola
 * 3): the ID of each page and <Pinned> in <Surface>; an older version
 * drops only them.
 * 3 = the patterns of the FX over the 2D plan: Plan, PlanRepeat... in a
 * <Layer>; an older version plays the plain wave and drops them. Also a
 * super scene on the timecode (Timecode, TimecodeOffset): on its own clock.
 * And the times per attribute of a scene (AttributeTimes): its own fades.
 * And the DMX inputs mixed in (DmxInputs): without them.
 * And the heads a scene holds still under the movements (Held): they move.
 * Not raised by a new type of section of the SHOW («Paletas», ola 4): an
 * older version (1.1.2 too) keeps a section of a type it doesn't know with
 * every attribute, shows it empty and saves it back as it was.
 */
constexpr int KShowFormat = 3;
constexpr int KShowSafetyFormat = 1;
#define KXMLDTCFormat       QStringLiteral("DtcFormat")
#define KXMLDTCSafetyFormat QStringLiteral("DtcSafetyFormat")

/**
 * Parte 2 · 3a «Historial de versiones del show» (Core.versions).
 *
 * A version is the show file as it was on the disk just before a Save
 * replaced it, byte for byte, kept in a folder «Versiones» beside the show
 * (the name by the language of the program when it is made: folderNames();
 * every known name is read), named «<show> <yyyy-MM-dd HH.mm.ss>.qxw» after
 * the time that file was saved (« (2)», « (3)»… when taken), with that time.
 * Per show the newest 20 are kept plus the newest of each day of the last 30
 * days (Options), 50 at most; the others go to the Recycle Bin where the
 * volume has one (deleted elsewhere; tests and screenshots: setDiscardHook).
 *
 * The static helpers touch the disk (but isVersionFile, label, title,
 * readCreator, toPrune); the object keeps the list of the open show, read in
 * a worker (one at a time, a newer request drops an older result, the Creator
 * of each file read once by its name, size and time, never for a file of the
 * cloud that isn't on this computer): reading the list never touches the
 * disk. Versions are written in a worker too (keepPreviousAsync).
 */
class ShowVersions : public QObject
{
    Q_OBJECT

    /** The versions of the show open (of the show the version open comes
     *  from), the newest first: [{ file, url, name (the file name), time,
     *  label («Hoy 18:40»), savedWith (the version of DMX Total Control that
     *  saved it when it is another one, "" else), current (it is the version
     *  open) }]. The last list read: reading it never touches the disk */
    Q_PROPERTY(QVariantList list READ versionList NOTIFY changed)
    /** A list of this show was read (until then: «Buscando…») */
    Q_PROPERTY(bool listed READ listed NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)
    /** The show they are of (its path, empty: none, an untitled show) and
     *  its name («EDC») */
    Q_PROPERTY(QString show READ show NOTIFY changed)
    Q_PROPERTY(QString showName READ showName NOTIFY changed)
    /** Its versions folder (the one a Save writes into), empty while none */
    Q_PROPERTY(QString folder READ folder NOTIFY changed)

public:
    /** A version of a show */
    struct Entry
    {
        QString file;
        /** When the file it keeps was saved (from its name) */
        QDateTime time;
        /** The « (n)» of a name that was taken, 0 without */
        int suffix = 0;
        QDateTime fileTime;
        qint64 size = 0;
        /** The version of DMX Total Control that saved it when it is another
         *  one than this program (« · 1.1.0»), "" else or when not read */
        QString savedWith;
    };

    /** Who saved a show: its <Creator> and the format on its root element */
    struct Creator
    {
        /** It is a show (a Workspace) */
        bool found = false;
        QString name;
        QString version;
        int format = 1;
        int safetyFormat = 1;
    };

    /** A version open: of which show, which file, its time */
    struct Origin
    {
        QString show;
        QString file;
        QDateTime time;
        /** The show file was there when the version was opened */
        bool showExists = false;
        bool isValid() const { return show.isEmpty() == false; }
    };

    /** The file a Save is about to replace, read once (readPrevious) */
    struct Previous
    {
        /** There was one, and it could be read */
        bool exists = false;
        QByteArray bytes;
        /** Its first bytes (its Creator) */
        QByteArray head;
        /** When it was saved */
        QDateTime time;
        qint64 size = 0;
        /** A show above kLargeShow: a copy of it in its versions folder (its
         *  bytes are not read) */
        QString copy;
    };

    /** «Keep the file a Save replaced as a version» */
    struct Job
    {
        /** The show (where the version goes, and its name) */
        QString show;
        Previous previous;
        /** Its versions pruned after it (not with the versions off: a restore
         *  or a confirmed overwrite still keeps one) */
        bool prune = true;
        int keep = 20;
        int days = 30;
        /** The language of the folder made (see folderNameFor) */
        QString language;
        /** (w3fix) Kept on purpose: «Volver a esta versión», a confirmed
         *  «Guardar encima» (its failure is always said, as an error) */
        bool forced = false;
        /** (w3fix) The .bak this same Save made of that file (its bytes),
         *  empty when it made none: the failure names it */
        QString backup;
    };

    struct Result
    {
        QString show;
        /** The version written, empty when none */
        QString file;
        /** Why not, in the language of the program, and in English (the
         *  English one names no file: what a failure is told once by) */
        QString error;
        QString logError;
        /** The versions that went */
        QStringList pruned;
        bool toRecycleBin = false;
        /** (w3fix) The pruning was skipped: the clock is behind the versions */
        bool clockBehind = false;
        /** (w3fix) Of the Job */
        bool forced = false;
        QString backup;
    };

    /** A show above this is copied as it is, never read into memory */
    static constexpr qint64 kLargeShow = 64LL * 1024 * 1024;
    /** (w3fix) A version or the file a Save replaces dated more than this
     *  after now: the clock is behind (a laptop whose clock went back): no
     *  pruning then, it would take the versions kept by their day */
    static constexpr qint64 kClockSlackSecs = 24 * 3600;
    /** At most this many versions of a show (or the number kept, when it is
     *  higher) */
    static constexpr int kMaxVersions = 50;
    /** How much of a file readCreator needs */
    static constexpr int kHeadBytes = 4096;

    explicit ShowVersions(QObject *parent = nullptr);
    ~ShowVersions();

    /*********************************************************************
     * Names and folders
     *********************************************************************/
    /** The names of a versions folder, one per language (es «Versiones»,
     *  en/fr «Versions», pt «Versões», it «Versioni», de «Versionen»): a
     *  constant, never a translation (a catalogue can't break it) */
    static QStringList folderNames();
    /** The one for $language ("es", "pt_BR"...; null: the locale's) */
    static QString folderNameFor(const QString &language);
    /** $name is one of folderNames() (any case) */
    static bool isFolderName(const QString &name);
    /** The versions folders there are beside $show (disk) */
    static QStringList versionsFolders(const QString &show);
    /** The one a version of $show goes into: one there is (the one of
     *  $language first), else (with $create) the one of $language made.
     *  Empty when there is none (and why, in $error) */
    static QString versionsFolder(const QString &show, bool create, const QString &language = QString(),
                                  QString *error = nullptr);
    /** $path is a version: its name «<show> <yyyy-MM-dd HH.mm.ss>[ (n)].qxw»
     *  (any case) inside a versions folder; then $show (the show beside that
     *  folder), $time, $suffix. Never touches the disk */
    static bool isVersionFile(const QString &path, QString *show = nullptr, QDateTime *time = nullptr,
                              int *suffix = nullptr);
    /** $fileName is the name of a version of the show $showName («EDC»: never
     *  «EDC-lit …» nor the versions of a show «EDC 2026-01-01 10.00.00») */
    static bool isVersionName(const QString &fileName, const QString &showName, QDateTime *time = nullptr,
                              int *suffix = nullptr);
    /** The versions of $show, the newest first (by the time in their name,
     *  then the « (n)», then the time of the file). Disk */
    static QList<Entry> list(const QString &show);

    /*********************************************************************
     * Writing and pruning
     *********************************************************************/
    /** The file $show before a Save replaces it ($copyLarge: a show above
     *  largeShow() is copied into its versions folder, of $language; also
     *  without it when that show is of a newer format: its version is kept
     *  on purpose then). The copy has a name of its own (w3fix: two Saves
     *  waiting for the worker never share it) */
    static Previous readPrevious(const QString &show, bool copyLarge, const QString &language = QString());
    /** A Previous not used (its own copy goes, never another one's) */
    static void dropPrevious(const Previous &previous);
    /** Keep the file a Save replaced: nothing when it equals $current (the
     *  same bytes; a large show compared in the worker); written whole
     *  (QSaveFile) with the time it was saved, « (2)» on a name taken; then
     *  the versions of the show pruned, never the one just written (w3fix),
     *  and none while the clock is behind them */
    static Result keepPrevious(const Job &job, const QByteArray &current = QByteArray());
    /** The versions of $show beyond the newest $keep and the newest of each
     *  of the last $days days (kMaxVersions at most, or $keep) go: to the
     *  Recycle Bin where there is one ($toRecycleBin), else deleted. Never a
     *  file that isn't a version of $show, never $justWritten (w3fix: it
     *  counts as the newest, whatever its name says). @return the files
     *  that went */
    static QStringList prune(const QString &show, int keep, int days, const QDateTime &now,
                             bool *toRecycleBin = nullptr, const QString &justWritten = QString());
    /** Which of $entries (the newest first) prune() takes away (pure).
     *  Nothing while one of them is dated more than kClockSlackSecs after
     *  $now (w3fix: the clock is behind them) */
    static QList<int> toPrune(const QList<Entry> &entries, int keep, int days, const QDateTime &now);
    /** (w3fix) $time is more than kClockSlackSecs after $now */
    static bool clockBehind(const QDateTime &time, const QDateTime &now);
    /** A show above this many bytes is copied, never read into memory
     *  (kLargeShow; the tests set less) */
    static qint64 largeShow();
    static void setLargeShowForTest(qint64 bytes);

    /*********************************************************************
     * Texts and the Creator (pure)
     *********************************************************************/
    /** «Hoy 18:40», «Ayer 23:15», «jue 19 nov · 21:02» (the last 7 days),
     *  «12 nov 2026 · 21:02», in the language of $locale */
    static QString label(const QDateTime &time, const QDateTime &now, const QLocale &locale = QLocale());
    /** The title of a version open: «EDC (versión 2026-11-20 18.40)» (a file
     *  name: Save as and the copy for QLC+ propose it) */
    static QString title(const QString &show, const QDateTime &time);
    /** Who saved the show of these first bytes of its file */
    static Creator readCreator(const QByteArray &head);
    /** ... of the file $path (its first kHeadBytes; disk) */
    static Creator readCreatorOf(const QString &path);
    /** A show of a newer DMX Total Control: "format" (it has parts this one
     *  doesn't know: DtcFormat or DtcSafetyFormat above this program's),
     *  "version" (only its version is newer), "" (not newer, or not saved by
     *  DMX Total Control: QLC+, no Creator). compareVersions without « GIT» */
    static QString newerKind(const Creator &creator);
    /** ... and its safety settings are newer (DtcSafetyFormat) */
    static bool newerSafety(const Creator &creator);

    /*********************************************************************
     * The recovery copy of a version open (autosave.qxw.version)
     *********************************************************************/
    /** The file beside the recovery copy $copy that says it is a version */
    static QString recoverySidecar(const QString &copy);
    /** Written before the copy: the show, the time, the version file */
    static bool writeRecoverySidecar(const QString &copy, const Origin &origin, QString *error = nullptr);
    /** Once the copy is written: the file beside it gets its time */
    static void syncRecoverySidecar(const QString &copy);
    /** What it says, trusted only when the copy is there and the file is
     *  not older than it (a stale one: an invalid Origin) */
    static Origin readRecoverySidecar(const QString &copy);

    /*********************************************************************
     * The object: the list of the show open
     *********************************************************************/
    QVariantList versionList() const;
    bool listed() const;
    int count() const;
    QString show() const;
    QString showName() const;
    QString folder() const;
    /** The versions of the last list read (no disk) */
    QList<Entry> entries() const;

    /** The show whose versions are listed (empty: none) and the version open
     *  ($current, ticked). Another show: read again */
    void setShow(const QString &show, const QString &current = QString());
    /** The language of the program (DtcCore::setUiLanguage): the name of the
     *  folder made. Null: the locale's */
    void setLanguage(const QString &language);
    /** The language a version folder is made in (never null) */
    QString language() const;

    /** Read the list again, in the worker (after a Save, when the ▾ opens) */
    Q_INVOKABLE void refresh();
    /** Open the versions folder in the Explorer. False without one */
    Q_INVOKABLE bool openFolder();
    /** How many versions of the show the next Save would take away with
     *  $keep and $days (Options: «Al próximo Guardar se quitarán N
     *  versiones de “EDC”»), from the last list read (no disk) */
    Q_INVOKABLE int pruneCount(int keep, int days) const;

    /** keepPrevious($job) in the worker of the writes (one after the other):
     *  versionWritten or versionFailed when done (nothing when there was
     *  nothing to keep). $current: the bytes the Save wrote (the same:
     *  nothing) */
    void keepPreviousAsync(const Job &job, const QByteArray &current);
    /** The writes handed over are done and told (tests, the end). False
     *  when one still runs after $ms */
    bool waitForWrites(int ms = 10000);
    /** The same for the listing */
    bool waitForListing(int ms = 10000);

    /*********************************************************************
     * Hooks (tests, screenshots)
     *********************************************************************/
    /** What prunes a version: the hook instead of the Recycle Bin (the tests
     *  and the screenshots: a plain delete in their own folders). Empty: the
     *  Recycle Bin (never while QStandardPaths' test mode is on) */
    static void setDiscardHook(const std::function<bool(const QString &)> &discard);
    /** The Recycle Bin can be used now (no hook, not in test mode) */
    static bool recycleBinAllowed();
    /** How many times this process asked for the Recycle Bin */
    static int recycleBinCalls();
    /** What opens a folder in the Explorer (the screenshots: nothing) */
    static void setOpenFolderHook(const std::function<bool(const QString &)> &open);
    /** The clock (tests); empty: the real one */
    static void setClockForTest(const std::function<QDateTime()> &now);
    static QDateTime now();
    /** A file whose content is not on this computer (a file of the cloud):
     *  its Creator is not read. Tests: their own rule; empty: the attributes */
    static void setPlaceholderHookForTest(const std::function<bool(const QString &)> &isPlaceholder);
    /** The listing waits this long first (tests: a slow folder) */
    static void setListingDelayForTest(int ms);
    /** (w3fix) How long the end waits for the writes (5 s; tests less) */
    static void setEndWaitForTest(int ms);
    /** (w3fix) The shows whose version was handed over and isn't done yet,
     *  by the worker's own account (the first one: the one it writes) */
    QStringList pendingWritesForTest() const;
    /** How many Creators and listings the workers read (all objects) */
    static int creatorReadsForTest();
    static int listingsForTest();
    /** The results this object dropped (a newer request came), and the
     *  thread of its last listing */
    int droppedForTest() const { return m_dropped; }
    QThread *lastListingThreadForTest() const { return m_lastListingThread; }

signals:
    void changed();
    /** A version of $show was written ($file), $pruned others went */
    void versionWritten(const QString &show, const QString &file, int pruned);
    /** It couldn't be ($error in the language of the program; $logError in
     *  English, naming no file: the same failure at each Save has the same
     *  one). $forced: it was kept on purpose (a restore, a confirmed
     *  «Guardar encima»); $backup: the .bak that Save made of it, if any */
    void versionFailed(const QString &show, const QString &error, const QString &logError, bool forced,
                       const QString &backup);

private:
    /** What a listing found, with what it read of each file */
    struct Cached
    {
        qint64 size = 0;
        QDateTime time;
        QString savedWith;
    };
    struct Listing
    {
        quint64 generation = 0;
        QString show;
        QList<Entry> entries;
        QHash<QString, Cached> cache;
        QString folder;
        QThread *thread = nullptr;
    };
    static Listing readListing(const QString &show, const QString &language, const QHash<QString, Cached> &cache);
    void startListing();
    void applyListing(const Listing &listing);
    void applyWrite(const Result &result);
    void rebuildList();

    QString m_show;
    QString m_current;
    QString m_language;
    QList<Entry> m_entries;
    QVariantList m_list;
    bool m_listed = false;
    QString m_folder;
    QHash<QString, Cached> m_cache;
    /** One more at each request: an older result is dropped */
    quint64 m_generation = 0;
    bool m_listing = false;
    bool m_listAgain = false;
    int m_dropped = 0;
    QThread *m_lastListingThread = nullptr;
    /** The writes handed over and not told yet */
    int m_writes = 0;
    /** (w3fix) The writes handed over and not done yet, by the worker's own
     *  account (shared with it: one that never ends is named at the end) */
    struct PendingWrites;
    std::shared_ptr<PendingWrites> m_pendingWrites;
    quint64 m_nextWrite = 0;
    /** The workers (no parent: one that never ends is left at the end,
     *  never waited for for ever) */
    QThreadPool *m_listPool = nullptr;
    QThreadPool *m_writePool = nullptr;
};

#endif
