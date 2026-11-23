/*
  DMX Total Control
  setupcheck.h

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

#ifndef SETUPCHECK_H
#define SETUPCHECK_H

#include <QObject>
#include <QDateTime>
#include <QThreadPool>
#include <QVariant>
#include <QTimer>
#include <QSet>

#include "setupprobes.h"

class QXmlStreamReader;
class QXmlStreamWriter;
class DtcCore;

/** Our section of the show: the problems marked «Está bien así» */
#define KXMLDTCSetupCheck QStringLiteral("SetupCheck")

/**
 * «Revisar el montaje antes del show» (Parte 2 · 6): what will go wrong on
 * stage with the show open, on this computer. It only reads (the probes of
 * SetupProbes): never a plugin asked for its lines on a timer, never the
 * internet (GDTF-Share only by «Comprobar ahora», checkGdtfNow()).
 *
 * Its list is made again at once when a show opens (afterLoad()), on
 * «Revisar de nuevo» (run()), and 500 ms after something it looks at
 * changes (the fixtures, the stage, the groups, the universes and their
 * outputs, the devices and the mappings, the missing files, the functions,
 * the GDTF-Share updates, the network cards). The network cards are read
 * again when it opens, when it settles, on «Revisar de nuevo» and every
 * 10 s while the panel is open (panelOpen); the missing files only when it
 * opens and on «Revisar de nuevo» (off the GUI thread).
 *
 * The notice of the opening (openNotice): 3 s after a show opens or after
 * the window is ready (windowReady()), whichever is later, and once nothing
 * holds it (held: the dialogs of the start), its grave problems are said
 * once: a bar on the setup pages, one toast on the live pages (Main.qml
 * decides where; openNotice is the fact). It goes by itself when no grave
 * problem is left, with dismissNotice(), and with the next show. Never for
 * a new show, an import into the show, nor an example show, nor with
 * «Revisar el montaje al abrir un show» off (AppSettings::checkOnOpen).
 *
 * «Está bien así» (ignore()): content problems only, saved in the show.
 * «Ocultar por ahora» (hideForNow()): any problem, until the show is opened
 * again or the environment changes (the IPv4 addresses of this computer,
 * the DMX USB or MIDI lines, a resume from sleep); never saved. The health
 * pilot (item 5) asks hidden() too.
 */
class SetupCheck : public QObject
{
    Q_OBJECT

    /** The problems shown: not marked as fine, not hidden for now. Each:
     *  SetupProblem::toMap() ({ key, kind, severity, environment, area,
     *  title, detail, publicText, count, target { page, view, ids,
     *  universes, device, functionId, mappingId, manufacturer, model },
     *  actions [{ id, text, value }], ignorable }) */
    Q_PROPERTY(QVariantList problems READ problems NOTIFY changed)
    /** Marked «Está bien así» (still there): «Volver a avisar» */
    Q_PROPERTY(QVariantList ignoredProblems READ ignoredProblems NOTIFY changed)
    /** Hidden for now (still there) */
    Q_PROPERTY(QVariantList hiddenProblems READ hiddenProblems NOTIFY changed)
    /** Of problems */
    Q_PROPERTY(int graveCount READ graveCount NOTIFY changed)
    Q_PROPERTY(int warningCount READ warningCount NOTIFY changed)
    Q_PROPERTY(int infoCount READ infoCount NOTIFY changed)
    /** When the list was made (invalid: never for this show) */
    Q_PROPERTY(QDateTime checkedAt READ checkedAt NOTIFY changed)
    /** What it looked at, for «Todo en orden»: { fixtures, universes (with
     *  an output), controllers (connected and enabled), missingFiles } */
    Q_PROPERTY(QVariantMap looked READ looked NOTIFY changed)
    /** The notice of the opening is on (see the class) */
    Q_PROPERTY(bool openNotice READ openNotice NOTIFY openNoticeChanged)
    /** Its text for the bar: «Al abrir EDC: 2 problemas graves · Universos
     *  1–8 sin la salida del show · Falta APC mini mk2» (the stand-ins
     *  first, two titles, then «y N más») */
    Q_PROPERTY(QString openSummary READ openSummary NOTIFY openNoticeChanged)
    /** Its text for the toast of the live pages: «Al abrir EDC: 2
     *  problemas graves · revísalo en Patch» */
    Q_PROPERTY(QString openToast READ openToast NOTIFY openNoticeChanged)
    /** One key per opening that has a notice ("" without one): the same
     *  key is the same notice (the toast once) */
    Q_PROPERTY(QString openNoticeKey READ openNoticeKey NOTIFY openNoticeChanged)
    /** The notice waits while this is set (the crash dialog, the recovery
     *  question, the first steps guide: Main.qml) */
    Q_PROPERTY(bool held READ held WRITE setHeld NOTIFY heldChanged)
    /** The panel is open: the network cards are read every 10 s */
    Q_PROPERTY(bool panelOpen READ panelOpen WRITE setPanelOpen NOTIFY panelOpenChanged)
    /** Why the last growStageToFixtures() didn't */
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit SetupCheck(DtcCore *core, QObject *parent = nullptr);
    ~SetupCheck();

    QVariantList problems() const;
    QVariantList ignoredProblems() const;
    QVariantList hiddenProblems() const;
    int graveCount() const;
    int warningCount() const;
    int infoCount() const;
    QDateTime checkedAt() const;
    QVariantMap looked() const;
    bool openNotice() const;
    QString openSummary() const;
    QString openToast() const;
    QString openNoticeKey() const;
    bool held() const;
    void setHeld(bool held);
    bool panelOpen() const;
    void setPanelOpen(bool open);
    QString lastError() const;

    /** Every problem of the last run (also those marked or hidden), sorted */
    QList<SetupProblem> allProblems() const;
    /** «Ocultar por ahora», for the health pilot too */
    HiddenProblems *hidden() const;
    /** Hidden for now, or marked «Está bien así» (a content key) */
    bool isSilenced(const QString &key) const;

    /** «Revisar de nuevo»: everything now; $network: the network cards and
     *  the missing files read again (off the GUI thread: the list follows
     *  when they come), and the devices of the mappings */
    Q_INVOKABLE void run(bool network = true);
    /** «Está bien así»: false for a key that isn't of the content of the
     *  show (SetupProbes::isContentKind()). Saved with the show (it is
     *  marked modified) */
    Q_INVOKABLE bool ignore(const QString &key);
    /** «Volver a avisar» */
    Q_INVOKABLE void unignore(const QString &key);
    /** «Ocultar por ahora» */
    Q_INVOKABLE void hideForNow(const QString &key);
    /** Shown again */
    Q_INVOKABLE void unhide(const QString &key);
    /** «Agrandar el escenario» (plan.outside): false, lastError says why */
    Q_INVOKABLE bool growStageToFixtures();
    /** × of the notice of the opening */
    Q_INVOKABLE void dismissNotice();
    /** «Comprobar ahora» (gdtf.newer): asks GDTF-Share for a new list,
     *  signing in if needed; nothing about the show is sent */
    Q_INVOKABLE void checkGdtfNow();

    /** A show was opened (DtcCore::loadShow, after checkFiles()): $autoPlaced,
     *  the fixtures the plan placed by itself; $path, its file (an example
     *  show has no notice). The list is made at once (queued: not before the
     *  first frame); the notice waits for the settle time */
    void afterLoad(const QList<quint32> &autoPlaced, const QString &path = QString());
    /** The show goes (clearShow): nothing of it is left (its marks, what
     *  was hidden for now, the notice) */
    void clear();
    /** The window is ready and the DMX USB interfaces of the start were
     *  looked for (main.cpp): the settle time counts from now too */
    void windowReady();
    /** The settle time, ms (3000; the tests and --check-notice: 0) */
    void setSettleMs(int ms);
    int settleMs() const;
    /** (Parte 2 · 5) A show was opened and its check hasn't settled yet:
     *  the health pilot keeps what is missing then amber (settled() ends it) */
    bool settling() const { return m_notice == Notice::Waiting; }
    /** Tests: this snapshot instead of the NetworkWatcher's (and no reading
     *  of the cards); an empty one takes the watcher's again */
    void setNetworkSnapshot(const NetworkWatcher::Snapshot &snapshot);
    /** Tests: the interval of the reading while the panel is open */
    void setNetworkIntervalForTest(int ms);
    /** Tests: the folder of the example shows (empty: the program's) */
    static void setExamplesFolderForTest(const QString &folder);
    /** $path is an example show (installed next to the program) */
    static bool isExampleShow(const QString &path);

    /** The marked keys: <SetupCheck><Ignored Key="…"/></SetupCheck>, those
     *  of a kind that was looked at and that no longer match dropped (those
     *  of a kind that couldn't be, as GDTF-Share without a list, kept) */
    void saveXML(QXmlStreamWriter *writer) const;
    void loadXML(QXmlStreamReader &reader);
    /** The keys marked «Está bien así», sorted */
    QStringList ignoredKeys() const;

signals:
    void changed();
    void openNoticeChanged();
    /** (Parte 2 · 5) The check of an opening settled (with its notice or
     *  without one): what it found is what was missing at the opening */
    void settled();
    void heldChanged();
    void panelOpenChanged();
    void lastErrorChanged();

public slots:
    /** Something it looks at changed: a run in 500 ms (w6fix: public, a
     *  Save tells it too: DtcCore::saveShowTo) */
    void schedule();

private slots:
    void settle();
    /** The lines of a plugin changed (the engine, by its name) */
    void slotPluginConfigurationChanged(const QString &plugin);

private:
    /** $devices: the devices of the mappings read again (readDevices(): the
     *  lines of the plugins never on a timer, only when they changed or
     *  asked, and only when needed) */
    void runNow(bool devices);
    /** (w6fix) ControlMapper::devices() (it lists the lines of every input
     *  plugin) only when a device of the mappings isn't enabled; else the
     *  devices enabled, from their patches, join m_devices */
    void readDevices();
    QList<SetupProblem> probe() const;
    /** The keys of the content problems now (the probes again) */
    QSet<QString> contentKeysNow() const;
    /** What is shown, marked, hidden: from the last run */
    void refilter();
    void updateNotice();
    void scheduleSettle();
    void setOpenNotice(bool on);
    void readNetworkAgain();
    void recheckFiles();
    /** The IPv4 addresses, the DMX USB and MIDI lines: what was hidden for
     *  now shows again when they change */
    void noteEnvironment();
    void readEnvironmentLines();
    NetworkWatcher::Snapshot snapshot() const;

    DtcCore *m_core;
    HiddenProblems *m_hidden;
    QTimer m_liveTimer;
    QTimer m_settleTimer;
    QTimer m_networkTimer;
    /** (the missing files, read off the GUI thread) */
    QThreadPool m_pool;

    QList<SetupProblem> m_all;
    QVariantList m_visible;
    QVariantList m_ignoredList;
    QVariantList m_hiddenList;
    int m_grave = 0;
    int m_warning = 0;
    int m_info = 0;
    QDateTime m_checkedAt;
    /** The minute of m_checkedAt last told (changed()) */
    QString m_toldMinute;
    QVariantMap m_looked;

    /** «Está bien así» (the show's) */
    QSet<QString> m_ignored;
    /** The show's own opening: what the plan placed, its missing files */
    QList<quint32> m_autoPlaced;
    QStringList m_missingFiles;
    QDateTime m_filesCheckedAt;
    bool m_filesChecking = false;
    /** One more per show: what comes late of another one is dropped */
    int m_generation = 0;

    /** ControlMapper::devices(), read on demand (w6fix: and the devices
     *  enabled since, from their patches) */
    QVariantList m_devices;
    bool m_devicesStale = true;
    /** (w6fix) ControlMapper::devices() was read in this session: a device
     *  of the mappings that isn't among them is «not connected» */
    bool m_devicesRead = false;
    QStringList m_environmentLines;

    /** The notice: waiting for the settle time, shown, or done */
    enum class Notice { None, Waiting, Shown, Done };
    Notice m_notice = Notice::None;
    bool m_noticeWanted = false;
    bool m_openNotice = false;
    QString m_openSummary;
    QString m_openToast;
    QString m_openNoticeKey;
    /** A grave problem found by a reading just after the settle time (the
     *  network cards are read in a worker) still makes the notice */
    qint64 m_lateUntilMs = 0;
    bool m_windowReady = false;
    qint64 m_loadedAtMs = -1;
    qint64 m_windowReadyAtMs = -1;
    int m_settleMs = 3000;
    bool m_held = false;
    bool m_panelOpen = false;
    QString m_lastError;

    NetworkWatcher::Snapshot m_testSnapshot;
    bool m_hasTestSnapshot = false;
};

#endif
