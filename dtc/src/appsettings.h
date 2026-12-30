/*
  DMX Total Control
  appsettings.h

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

#ifndef APPSETTINGS_H
#define APPSETTINGS_H

#include <QObject>
#include <QSettings>
#include <QStringList>

/**
 * User preferences, persisted with QSettings
 */
class AppSettings : public QObject
{
    Q_OBJECT

    /** UI language, e.g. "es_ES". Empty follows the system. Needs a restart */
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    /** The colours of the interface: "dark" (default), "light", "contrast" or
     *  "night" (dim and red, for dark booths). It changes at once */
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged)
    /** The size of the interface in percent (80-150), for small laptops and
     *  touch screens. Needs a restart */
    Q_PROPERTY(int uiScale READ uiScale WRITE setUiScale NOTIFY uiScaleChanged)
    /** The first steps guide was offered (at the first start) */
    Q_PROPERTY(bool guideShown READ guideShown WRITE setGuideShown NOTIFY guideShownChanged)
    /** The legend of the stage plan (its fixture types): "open", "closed",
     *  or "" until the user opens or closes it (open with two types or more) */
    Q_PROPERTY(QString planLegend READ planLegend WRITE setPlanLegend NOTIFY planLegendChanged)
    /** DMX Total Control: what the stage plan says under each fixture, on
     *  the plan of «Programar» and on the one of the Patch (each remembers
     *  its own): "name", "number", "address", "numberName",
     *  "numberAddress" or "none" */
    /** Program: the plan instead of the tiles, and how wide (px) */
    Q_PROPERTY(bool programPlan READ programPlan WRITE setProgramPlan NOTIFY programPlanChanged)
    Q_PROPERTY(int programPlanWidth READ programPlanWidth WRITE setProgramPlanWidth NOTIFY programPlanChanged)
    Q_PROPERTY(QString planLabelsProgram READ planLabelsProgram WRITE setPlanLabelsProgram NOTIFY planLabelsChanged)
    Q_PROPERTY(QString planLabelsPatch READ planLabelsPatch WRITE setPlanLabelsPatch NOTIFY planLabelsChanged)
    /** DMX Total Control (barra de pestañas · ola 1): the tabs of the rail
     *  on the left, on this computer (components/railorder.js): their order
     *  (every id, the hidden ones and those of a newer version too; empty:
     *  the order of a new install) and the hidden ones. setRail sets both */
    Q_PROPERTY(QStringList railOrder READ railOrder NOTIFY railChanged)
    Q_PROPERTY(QStringList railHidden READ railHidden NOTIFY railChanged)
    /** The page shown at startup: "" Live (as always), "last" the last one
     *  shown (lastPage), or the id of a page ("show", "program"…). Never
     *  after a session that didn't end cleanly, nor a locked one (Live) */
    Q_PROPERTY(QString startPage READ startPage WRITE setStartPage NOTIFY startupChanged)
    /** The id of the page shown last, kept while startPage is "last" */
    Q_PROPERTY(QString lastPage READ lastPage WRITE setLastPage NOTIFY startupChanged)
    /** The second window on this computer (components/SecondWindow.qml): open,
     *  what it shows, its screen and its size */
    Q_PROPERTY(QVariantMap secondWindow READ secondWindow WRITE setSecondWindow NOTIFY secondWindowChanged)
    /** Where the main window was the last time: x, y, width, height (not
     *  maximized), maximized */
    Q_PROPERTY(QVariantMap mainWindow READ mainWindow WRITE setMainWindow NOTIFY mainWindowChanged)
    Q_PROPERTY(bool autosaveEnabled READ autosaveEnabled WRITE setAutosaveEnabled NOTIFY autosaveChanged)
    Q_PROPERTY(int autosaveMinutes READ autosaveMinutes WRITE setAutosaveMinutes NOTIFY autosaveChanged)
    Q_PROPERTY(bool openLastShow READ openLastShow WRITE setOpenLastShow NOTIFY openLastShowChanged)
    /** Grand master acting on intensity channels only (true) or on every channel */
    Q_PROPERTY(bool grandMasterIntensityOnly READ grandMasterIntensityOnly WRITE setGrandMasterIntensityOnly NOTIFY grandMasterModeChanged)
    Q_PROPERTY(int defaultPriority READ defaultPriority WRITE setDefaultPriority NOTIFY defaultPriorityChanged)
    Q_PROPERTY(QStringList recentShows READ recentShows NOTIFY recentShowsChanged)
    /** Live edits (the programmer) beat the scenes of this priority and below */
    Q_PROPERTY(int liveEditPriority READ liveEditPriority WRITE setLiveEditPriority NOTIFY liveEditChanged)
    /** When a scene starts: "keep" the live edits, release the "channels" it uses, or reset "all" */
    Q_PROPERTY(QString liveEditRelease READ liveEditRelease WRITE setLiveEditRelease NOTIFY liveEditChanged)
    /** Favourite colours of the colour picker */
    Q_PROPERTY(QStringList favoriteColors READ favoriteColors WRITE setFavoriteColors NOTIFY favoriteColorsChanged)
    /** Open the SHOW (Touch) full screen at startup, and locked (kiosk) */
    Q_PROPERTY(bool startShowFullScreen READ startShowFullScreen WRITE setStartShowFullScreen NOTIFY startupChanged)
    Q_PROPERTY(bool startShowLocked READ startShowLocked WRITE setStartShowLocked NOTIFY startupChanged)
    /** Lock: the screens that need the password ("setup", "program", "show") */
    Q_PROPERTY(QStringList lockedScreens READ lockedScreens WRITE setLockedScreens NOTIFY lockChanged)
    Q_PROPERTY(bool hasLockPassword READ hasLockPassword NOTIFY lockChanged)
    /** The programmer is cleared after recording a cue or a new cuelist */
    Q_PROPERTY(bool clearAfterRecord READ clearAfterRecord WRITE setClearAfterRecord NOTIFY clearAfterRecordChanged)
    /** The audio input of Pulse and of the audio matrices, by its name.
     *  Empty: the default one of the system */
    Q_PROPERTY(QString audioInput READ audioInput WRITE setAudioInput NOTIFY audioInputChanged)
    /** Windows keeps the computer awake and its screen on while the program
     *  runs (on by default) */
    Q_PROPERTY(bool keepAwake READ keepAwake WRITE setKeepAwake NOTIFY liveSafetyChanged)
    /** Show mode: closing the program or opening another show asks to hold
     *  a button. Locking the SHOW turns it on */
    Q_PROPERTY(bool showMode READ showMode WRITE setShowMode NOTIFY liveSafetyChanged)
    /** The special effects disarm by themselves after this many minutes
     *  without a fire (0-120; 0: never; 10 by default) */
    Q_PROPERTY(int autoDisarmMinutes READ autoDisarmMinutes WRITE setAutoDisarmMinutes NOTIFY liveSafetyChanged)
    /** Stop all fades the functions out in this many ms (0-5000; 0: at once,
     *  as always). A second Stop all during the fade stops at once */
    Q_PROPERTY(int stopAllFadeMs READ stopAllFadeMs WRITE setStopAllFadeMs NOTIFY liveSafetyChanged)
    /** Parte 2 · 3a: each Save keeps the file it replaces as a version (on
     *  by default); of each show the newest versionsKeep (5-100, 20) and the
     *  newest of each day of the last versionsDays days (0-365, 30; 0: only
     *  the number) stay, 50 at most (or versionsKeep when it is higher) */
    Q_PROPERTY(bool versionsEnabled READ versionsEnabled WRITE setVersionsEnabled NOTIFY versionsChanged)
    Q_PROPERTY(int versionsKeep READ versionsKeep WRITE setVersionsKeep NOTIFY versionsChanged)
    Q_PROPERTY(int versionsDays READ versionsDays WRITE setVersionsDays NOTIFY versionsChanged)
    /** Parte 2 · 6: «Revisar el montaje al abrir un show» (on by default):
     *  a show that opens with grave problems says so once it has settled */
    Q_PROPERTY(bool checkOnOpen READ checkOnOpen WRITE setCheckOnOpen NOTIFY checkOnOpenChanged)
    /** Parte 2 · 3b: «Copiar también en otra carpeta» (off by default): each
     *  Save copies the show into backupFolder (Core.backup.chooseFolder
     *  sets it), with its sounds, videos and pictures (backupMedia, on) */
    Q_PROPERTY(bool backupEnabled READ backupEnabled WRITE setBackupEnabled NOTIFY backupChanged)
    Q_PROPERTY(QString backupFolder READ backupFolder NOTIFY backupChanged)
    Q_PROPERTY(bool backupMedia READ backupMedia WRITE setBackupMedia NOTIFY backupChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);

    QString language() const;
    void setLanguage(const QString &language);

    bool autosaveEnabled() const;
    void setAutosaveEnabled(bool enable);

    int autosaveMinutes() const;
    void setAutosaveMinutes(int minutes);

    bool openLastShow() const;
    void setOpenLastShow(bool enable);

    bool grandMasterIntensityOnly() const;
    void setGrandMasterIntensityOnly(bool enable);

    int defaultPriority() const;
    void setDefaultPriority(int priority);

    int liveEditPriority() const;
    void setLiveEditPriority(int priority);
    QString liveEditRelease() const;
    void setLiveEditRelease(const QString &mode);
    QStringList favoriteColors() const;
    void setFavoriteColors(const QStringList &colors);
    Q_INVOKABLE void addFavoriteColor(const QString &color);
    Q_INVOKABLE void removeFavoriteColor(const QString &color);
    /** DMX Total Control (FX ola B): the ids of the favourite FX macros on
     *  this computer, in their order: each once, 128 characters at most, 512
     *  at most (FxMacros keeps them and ignores the ones it doesn't have) */
    QStringList fxFavourites() const;
    /** (none: the key goes) */
    void setFxFavourites(const QStringList &ids);

    QStringList recentShows() const;
    Q_INVOKABLE void addRecentShow(const QString &path);
    Q_INVOKABLE void clearRecentShows();

    bool startShowFullScreen() const;
    void setStartShowFullScreen(bool enable);
    bool startShowLocked() const;
    void setStartShowLocked(bool enable);

    bool checkOnOpen() const;
    void setCheckOnOpen(bool enable);

    QStringList lockedScreens() const;
    void setLockedScreens(const QStringList &screens);
    bool hasLockPassword() const;
    /** An empty password removes it */
    Q_INVOKABLE void setLockPassword(const QString &password);
    /** True without a password, or when it is the right one */
    Q_INVOKABLE bool checkLockPassword(const QString &password) const;

    bool clearAfterRecord() const;
    void setClearAfterRecord(bool enable);

    QString audioInput() const;
    void setAudioInput(const QString &name);

    bool keepAwake() const;
    void setKeepAwake(bool enable);
    bool showMode() const;
    void setShowMode(bool enable);
    int autoDisarmMinutes() const;
    void setAutoDisarmMinutes(int minutes);
    int stopAllFadeMs() const;
    void setStopAllFadeMs(int ms);

    bool versionsEnabled() const;
    void setVersionsEnabled(bool enable);
    int versionsKeep() const;
    void setVersionsKeep(int count);
    int versionsDays() const;
    void setVersionsDays(int days);
    /** The first version made on this computer was said (where it is) */
    bool versionsTold() const;
    void setVersionsTold(bool told);

    /* Parte 2 · 3b: the second folder */
    bool backupEnabled() const;
    void setBackupEnabled(bool enable);
    /** The folder as chosen ('/'); a new one forgets what its volume was */
    QString backupFolder() const;
    void setBackupFolder(const QString &folder);
    /** What it was on (the worker looked): the identity of its volume
     *  («\\?\Volume{…}\»; empty: a network path, or not known), its label,
     *  the folder below its root */
    QString backupVolume() const;
    QString backupLabel() const;
    QString backupRelative() const;
    void setBackupIdentity(const QString &volume, const QString &label, const QString &relative);
    bool backupMedia() const;
    void setBackupMedia(bool enable);
    /** The shows whose copy isn't done (on the disk at once: a crash, a
     *  plug pulled); no signal */
    QStringList backupPending() const;
    void setBackupPending(const QStringList &shows);

    QString theme() const;
    void setTheme(const QString &theme);
    /** A theme for this run only, not saved (the developer screenshots) */
    void setThemeOverride(const QString &theme);
    static QStringList themes();

    int uiScale() const;
    void setUiScale(int percent);
    /** The scale saved, read before the application exists (main) */
    static int savedUiScale();

    bool guideShown() const;
    void setGuideShown(bool shown);

    QString planLegend() const;
    void setPlanLegend(const QString &state);
    bool programPlan() const;
    void setProgramPlan(bool plan);
    int programPlanWidth() const;
    void setProgramPlanWidth(int width);
    QString planLabelsProgram() const;
    void setPlanLabelsProgram(const QString &labels);
    QString planLabelsPatch() const;
    void setPlanLabelsPatch(const QString &labels);

    /** (barra de pestañas · ola 1) The rail: its ids as the settings keep
     *  them (railId), each once, 64 at most; both empty: a new install */
    QStringList railOrder() const;
    QStringList railHidden() const;
    Q_INVOKABLE void setRail(const QStringList &order, const QStringList &hidden);
    /** A rail for this run only, not saved (the developer option --rail:
     *  "live,show,-patch", «-» hidden); setRail ends it */
    void setRailOverride(const QStringList &order, const QStringList &hidden);
    /** An id of a page as the settings keep it: a lower case letter, then
     *  lower case letters, digits and «-», 32 at most */
    static bool railId(const QString &id);
    QString startPage() const;
    void setStartPage(const QString &page);
    QString lastPage() const;
    void setLastPage(const QString &page);
    QVariantMap secondWindow() const;
    void setSecondWindow(const QVariantMap &window);
    QVariantMap mainWindow() const;
    void setMainWindow(const QVariantMap &window);

    /** The folder a file dialog of $kind (image, audio...) chose a file in last */
    QString dialogFolder(const QString &kind) const;
    void setDialogFolder(const QString &kind, const QString &folder);

    /** Set while the application runs: still set at startup means a crash */
    bool sessionRunning() const;
    void setSessionRunning(bool running);

signals:
    void languageChanged();
    void autosaveChanged();
    void openLastShowChanged();
    void grandMasterModeChanged();
    void defaultPriorityChanged();
    void liveEditChanged();
    void favoriteColorsChanged();
    void recentShowsChanged();
    void startupChanged();
    void secondWindowChanged();
    void mainWindowChanged();
    void lockChanged();
    void clearAfterRecordChanged();
    void audioInputChanged();
    void liveSafetyChanged();
    void themeChanged();
    void uiScaleChanged();
    void guideShownChanged();
    void planLegendChanged();
    void programPlanChanged();
    void planLabelsChanged();
    void railChanged();
    void versionsChanged();
    void checkOnOpenChanged();
    void backupChanged();

private:
    QSettings m_settings;
    /** The recent shows that were there when first read: the disk is looked
     *  at once (the menus read them again at every Save, and a show on a
     *  network share that doesn't answer froze it) */
    mutable QStringList m_recent;
    mutable bool m_recentRead = false;
    QString m_themeOverride;
    bool m_railOverride = false;
    QStringList m_railOrderOverride;
    QStringList m_railHiddenOverride;
};

#endif
