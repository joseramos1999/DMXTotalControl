/*
  DMX Total Control
  appsettings.cpp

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

#include <QColor>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QRegularExpression>

#include "appsettings.h"
#include "qlcconfig.h"

#define KSettingLanguage        QStringLiteral("ui/language")
#define KSettingAutosave        QStringLiteral("autosave/enabled")
#define KSettingAutosaveMinutes QStringLiteral("autosave/minutes")
#define KSettingOpenLast        QStringLiteral("startup/openLastShow")
#define KSettingGMIntensity     QStringLiteral("output/grandMasterIntensityOnly")
#define KSettingPriority        QStringLiteral("playback/defaultPriority")
#define KSettingLivePriority    QStringLiteral("playback/liveEditPriority")
#define KSettingLiveRelease     QStringLiteral("playback/liveEditRelease")
#define KSettingFavoriteColors  QStringLiteral("programmer/favoriteColors")
// (FX ola B: the favourite FX macros on this computer)
#define KSettingFxFavourites    QStringLiteral("programmer/fxFavourites")
#define KSettingRecent          QStringLiteral("files/recent")
// (+ the kind of file: images, audio...)
#define KSettingDialogFolder    QStringLiteral("files/folder-")
#define KSettingSession         QStringLiteral("session/running")
#define KSettingStartShowFull   QStringLiteral("startup/showFullScreen")
#define KSettingStartShowLocked QStringLiteral("startup/showLocked")
// (Parte 2 · 6: «Revisar el montaje al abrir un show»)
#define KSettingCheckOnOpen     QStringLiteral("startup/checkOnOpen")
#define KSettingLockedScreens   QStringLiteral("lock/screens")
#define KSettingLockPassword    QStringLiteral("lock/password")
#define KSettingClearAfterRecord QStringLiteral("programmer/clearAfterRecord")
// (the key the audio capture of the engine reads)
#define KSettingAudioInput      QStringLiteral("audio/input")
#define KSettingTheme           QStringLiteral("ui/theme")
#define KSettingUiScale         QStringLiteral("ui/scale")
#define KSettingGuideShown      QStringLiteral("ui/guideShown")
#define KSettingPlanLegend      QStringLiteral("ui/planLegend")
#define KSettingProgramPlan     QStringLiteral("ui/programPlan")
#define KSettingProgramPlanWidth QStringLiteral("ui/programPlanWidth")
#define KSettingPlanLabelsProgram QStringLiteral("ui/planLabelsProgram")
#define KSettingPlanLabelsPatch QStringLiteral("ui/planLabelsPatch")
// (barra de pestañas · ola 1: the rail on this computer, the page at startup)
#define KSettingRailOrder       QStringLiteral("ui/railOrder")
#define KSettingRailHidden      QStringLiteral("ui/railHidden")
#define KSettingStartPage       QStringLiteral("startup/page")
#define KSettingLastPage        QStringLiteral("startup/lastPage")
#define KSettingSecondWindow    QStringLiteral("ui/secondWindow")
#define KSettingMainWindow      QStringLiteral("ui/mainWindow")
#define KSettingKeepAwake       QStringLiteral("power/keepAwake")
#define KSettingShowMode        QStringLiteral("live/showMode")
#define KSettingAutoDisarm      QStringLiteral("safety/autoDisarmMinutes")
#define KSettingStopAllFade     QStringLiteral("live/stopAllFadeMs")
// (Parte 2 · 3a: the versions of the shows)
#define KSettingVersions        QStringLiteral("versions/enabled")
#define KSettingVersionsKeep    QStringLiteral("versions/keep")
#define KSettingVersionsDays    QStringLiteral("versions/days")
#define KSettingVersionsTold    QStringLiteral("versions/told")
// (Parte 2 · 3b: the second folder)
#define KSettingBackup          QStringLiteral("backup/enabled")
#define KSettingBackupFolder    QStringLiteral("backup/folder")
#define KSettingBackupVolume    QStringLiteral("backup/volume")
#define KSettingBackupLabel     QStringLiteral("backup/label")
#define KSettingBackupRelative  QStringLiteral("backup/relative")
#define KSettingBackupMedia     QStringLiteral("backup/media")
#define KSettingBackupPending   QStringLiteral("backup/pending")

#define MAX_RECENT_SHOWS 8

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
{
}

QString AppSettings::language() const
{
    return m_settings.value(KSettingLanguage).toString();
}

void AppSettings::setLanguage(const QString &language)
{
    if (language == this->language())
        return;
    m_settings.setValue(KSettingLanguage, language);
    emit languageChanged();
}

bool AppSettings::autosaveEnabled() const
{
    return m_settings.value(KSettingAutosave, true).toBool();
}

void AppSettings::setAutosaveEnabled(bool enable)
{
    if (enable == autosaveEnabled())
        return;
    m_settings.setValue(KSettingAutosave, enable);
    emit autosaveChanged();
}

int AppSettings::autosaveMinutes() const
{
    return qBound(1, m_settings.value(KSettingAutosaveMinutes, 2).toInt(), 60);
}

void AppSettings::setAutosaveMinutes(int minutes)
{
    minutes = qBound(1, minutes, 60);
    if (minutes == autosaveMinutes())
        return;
    m_settings.setValue(KSettingAutosaveMinutes, minutes);
    emit autosaveChanged();
}

bool AppSettings::openLastShow() const
{
    return m_settings.value(KSettingOpenLast, true).toBool();
}

void AppSettings::setOpenLastShow(bool enable)
{
    if (enable == openLastShow())
        return;
    m_settings.setValue(KSettingOpenLast, enable);
    emit openLastShowChanged();
}

bool AppSettings::grandMasterIntensityOnly() const
{
    return m_settings.value(KSettingGMIntensity, true).toBool();
}

void AppSettings::setGrandMasterIntensityOnly(bool enable)
{
    if (enable == grandMasterIntensityOnly())
        return;
    m_settings.setValue(KSettingGMIntensity, enable);
    emit grandMasterModeChanged();
}

int AppSettings::defaultPriority() const
{
    return qBound(0, m_settings.value(KSettingPriority, 5).toInt(), 10);
}

void AppSettings::setDefaultPriority(int priority)
{
    priority = qBound(0, priority, 10);
    if (priority == defaultPriority())
        return;
    m_settings.setValue(KSettingPriority, priority);
    emit defaultPriorityChanged();
}

QStringList AppSettings::recentShows() const
{
    // forget the shows that have been moved or deleted (once: m_recent)
    if (m_recentRead == false)
    {
        m_recentRead = true;
        for (const QString &path : m_settings.value(KSettingRecent).toStringList())
        {
            if (QFileInfo::exists(path))
                m_recent.append(path);
        }
    }
    return m_recent;
}

void AppSettings::addRecentShow(const QString &path)
{
    if (path.isEmpty())
        return;

    QStringList list = m_settings.value(KSettingRecent).toStringList();
    list.removeAll(path);
    list.prepend(path);
    while (list.count() > MAX_RECENT_SHOWS)
        list.removeLast();
    m_settings.setValue(KSettingRecent, list);

    recentShows();
    m_recent.removeAll(path);
    m_recent.prepend(path);
    while (m_recent.count() > MAX_RECENT_SHOWS)
        m_recent.removeLast();
    emit recentShowsChanged();
}

void AppSettings::clearRecentShows()
{
    m_settings.remove(KSettingRecent);
    m_recent.clear();
    m_recentRead = true;
    emit recentShowsChanged();
}

QString AppSettings::dialogFolder(const QString &kind) const
{
    return m_settings.value(KSettingDialogFolder + kind).toString();
}

void AppSettings::setDialogFolder(const QString &kind, const QString &folder)
{
    m_settings.setValue(KSettingDialogFolder + kind, folder);
}

bool AppSettings::sessionRunning() const
{
    return m_settings.value(KSettingSession, false).toBool();
}

void AppSettings::setSessionRunning(bool running)
{
    m_settings.setValue(KSettingSession, running);
    m_settings.sync();
}

int AppSettings::liveEditPriority() const
{
    return qBound(0, m_settings.value(KSettingLivePriority, 10).toInt(), 10);
}

void AppSettings::setLiveEditPriority(int priority)
{
    priority = qBound(0, priority, 10);
    if (priority == liveEditPriority())
        return;
    m_settings.setValue(KSettingLivePriority, priority);
    emit liveEditChanged();
}

QString AppSettings::liveEditRelease() const
{
    QString mode = m_settings.value(KSettingLiveRelease, "channels").toString();
    return mode == "keep" || mode == "all" ? mode : QString("channels");
}

void AppSettings::setLiveEditRelease(const QString &mode)
{
    if (mode == liveEditRelease())
        return;
    m_settings.setValue(KSettingLiveRelease, mode);
    emit liveEditChanged();
}

QStringList AppSettings::favoriteColors() const
{
    return m_settings.value(KSettingFavoriteColors).toStringList();
}

void AppSettings::setFavoriteColors(const QStringList &colors)
{
    if (colors == favoriteColors())
        return;
    m_settings.setValue(KSettingFavoriteColors, colors);
    emit favoriteColorsChanged();
}

void AppSettings::addFavoriteColor(const QString &color)
{
    QStringList colors = favoriteColors();
    QString name = QColor(color).name();
    colors.removeAll(name);
    colors.prepend(name);
    while (colors.count() > 24)
        colors.removeLast();
    setFavoriteColors(colors);
}

void AppSettings::removeFavoriteColor(const QString &color)
{
    QStringList colors = favoriteColors();
    colors.removeAll(QColor(color).name());
    setFavoriteColors(colors);
}

QStringList AppSettings::fxFavourites() const
{
    QStringList ids;
    for (const QString &id : m_settings.value(KSettingFxFavourites).toStringList())
    {
        if (id.isEmpty() || id.size() > 128 || ids.contains(id))
            continue;
        ids.append(id);
        if (ids.count() >= 512)
            break;
    }
    return ids;
}

void AppSettings::setFxFavourites(const QStringList &ids)
{
    if (ids.isEmpty())
        m_settings.remove(KSettingFxFavourites);
    else
        m_settings.setValue(KSettingFxFavourites, ids);
}

/*********************************************************************
 * Startup and lock
 *********************************************************************/

bool AppSettings::startShowFullScreen() const
{
    return m_settings.value(KSettingStartShowFull, false).toBool();
}

void AppSettings::setStartShowFullScreen(bool enable)
{
    if (enable == startShowFullScreen())
        return;
    m_settings.setValue(KSettingStartShowFull, enable);
    emit startupChanged();
}

bool AppSettings::startShowLocked() const
{
    return m_settings.value(KSettingStartShowLocked, false).toBool();
}

void AppSettings::setStartShowLocked(bool enable)
{
    if (enable == startShowLocked())
        return;
    m_settings.setValue(KSettingStartShowLocked, enable);
    emit startupChanged();
}

bool AppSettings::checkOnOpen() const
{
    return m_settings.value(KSettingCheckOnOpen, true).toBool();
}

void AppSettings::setCheckOnOpen(bool enable)
{
    if (enable == checkOnOpen())
        return;
    m_settings.setValue(KSettingCheckOnOpen, enable);
    emit checkOnOpenChanged();
}

QStringList AppSettings::lockedScreens() const
{
    return m_settings.value(KSettingLockedScreens).toStringList();
}

void AppSettings::setLockedScreens(const QStringList &screens)
{
    if (screens == lockedScreens())
        return;
    m_settings.setValue(KSettingLockedScreens, screens);
    emit lockChanged();
}

bool AppSettings::hasLockPassword() const
{
    return m_settings.value(KSettingLockPassword).toString().isEmpty() == false;
}

static QString passwordHash(const QString &salt, const QString &password)
{
    return QString::fromLatin1(QCryptographicHash::hash((salt + password).toUtf8(), QCryptographicHash::Sha256).toHex());
}

void AppSettings::setLockPassword(const QString &password)
{
    if (password.isEmpty())
    {
        m_settings.remove(KSettingLockPassword);
    }
    else
    {
        // salt:hash, never the password itself
        QString salt = QString::number(QRandomGenerator::global()->generate64(), 36);
        m_settings.setValue(KSettingLockPassword, salt + ":" + passwordHash(salt, password));
    }
    emit lockChanged();
}

bool AppSettings::checkLockPassword(const QString &password) const
{
    const QString stored = m_settings.value(KSettingLockPassword).toString();
    if (stored.isEmpty())
        return true;
    const QString salt = stored.section(':', 0, 0);
    return stored.section(':', 1) == passwordHash(salt, password);
}

bool AppSettings::clearAfterRecord() const
{
    return m_settings.value(KSettingClearAfterRecord, true).toBool();
}

void AppSettings::setClearAfterRecord(bool enable)
{
    if (enable == clearAfterRecord())
        return;
    m_settings.setValue(KSettingClearAfterRecord, enable);
    emit clearAfterRecordChanged();
}

QString AppSettings::audioInput() const
{
    return m_settings.value(KSettingAudioInput).toString();
}

void AppSettings::setAudioInput(const QString &name)
{
    if (name == audioInput())
        return;
    if (name.isEmpty())
        m_settings.remove(KSettingAudioInput);
    else
        m_settings.setValue(KSettingAudioInput, name);
    emit audioInputChanged();
}

/*********************************************************************
 * Safety during the show
 *********************************************************************/

bool AppSettings::keepAwake() const
{
    return m_settings.value(KSettingKeepAwake, true).toBool();
}

void AppSettings::setKeepAwake(bool enable)
{
    if (enable == keepAwake())
        return;
    m_settings.setValue(KSettingKeepAwake, enable);
    emit liveSafetyChanged();
}

bool AppSettings::showMode() const
{
    return m_settings.value(KSettingShowMode, false).toBool();
}

void AppSettings::setShowMode(bool enable)
{
    if (enable == showMode())
        return;
    m_settings.setValue(KSettingShowMode, enable);
    emit liveSafetyChanged();
}

int AppSettings::autoDisarmMinutes() const
{
    // (a value out of range, from an edited registry: the nearest one)
    bool ok = false;
    const int minutes = m_settings.value(KSettingAutoDisarm, 10).toInt(&ok);
    return ok ? qBound(0, minutes, 120) : 10;
}

void AppSettings::setAutoDisarmMinutes(int minutes)
{
    minutes = qBound(0, minutes, 120);
    if (minutes == autoDisarmMinutes())
        return;
    m_settings.setValue(KSettingAutoDisarm, minutes);
    emit liveSafetyChanged();
}

int AppSettings::stopAllFadeMs() const
{
    // (a value out of range, from an edited registry: the nearest one)
    bool ok = false;
    const int ms = m_settings.value(KSettingStopAllFade, 0).toInt(&ok);
    return ok ? qBound(0, ms, 5000) : 0;
}

void AppSettings::setStopAllFadeMs(int ms)
{
    ms = qBound(0, ms, 5000);
    if (ms == stopAllFadeMs())
        return;
    m_settings.setValue(KSettingStopAllFade, ms);
    emit liveSafetyChanged();
}

/*********************************************************************
 * The versions of the shows (Parte 2 · 3a)
 *********************************************************************/

bool AppSettings::versionsEnabled() const
{
    return m_settings.value(KSettingVersions, true).toBool();
}

void AppSettings::setVersionsEnabled(bool enable)
{
    if (enable == versionsEnabled())
        return;
    m_settings.setValue(KSettingVersions, enable);
    emit versionsChanged();
}

int AppSettings::versionsKeep() const
{
    // (a value out of range, from an edited registry: the nearest one)
    bool ok = false;
    const int count = m_settings.value(KSettingVersionsKeep, 20).toInt(&ok);
    return ok ? qBound(5, count, 100) : 20;
}

void AppSettings::setVersionsKeep(int count)
{
    count = qBound(5, count, 100);
    if (count == versionsKeep())
        return;
    m_settings.setValue(KSettingVersionsKeep, count);
    emit versionsChanged();
}

int AppSettings::versionsDays() const
{
    bool ok = false;
    const int days = m_settings.value(KSettingVersionsDays, 30).toInt(&ok);
    return ok ? qBound(0, days, 365) : 30;
}

void AppSettings::setVersionsDays(int days)
{
    days = qBound(0, days, 365);
    if (days == versionsDays())
        return;
    m_settings.setValue(KSettingVersionsDays, days);
    emit versionsChanged();
}

bool AppSettings::versionsTold() const
{
    return m_settings.value(KSettingVersionsTold, false).toBool();
}

void AppSettings::setVersionsTold(bool told)
{
    if (told == versionsTold())
        return;
    m_settings.setValue(KSettingVersionsTold, told);
}

/*********************************************************************
 * The second folder (Parte 2 · 3b)
 *********************************************************************/

bool AppSettings::backupEnabled() const
{
    return m_settings.value(KSettingBackup, false).toBool();
}

void AppSettings::setBackupEnabled(bool enable)
{
    if (enable == backupEnabled())
        return;
    m_settings.setValue(KSettingBackup, enable);
    emit backupChanged();
}

QString AppSettings::backupFolder() const
{
    return m_settings.value(KSettingBackupFolder).toString();
}

void AppSettings::setBackupFolder(const QString &folder)
{
    if (folder == backupFolder())
        return;
    m_settings.setValue(KSettingBackupFolder, folder);
    // (what the folder before was on is not this one's)
    m_settings.remove(KSettingBackupVolume);
    m_settings.remove(KSettingBackupLabel);
    m_settings.remove(KSettingBackupRelative);
    emit backupChanged();
}

QString AppSettings::backupVolume() const
{
    return m_settings.value(KSettingBackupVolume).toString();
}

QString AppSettings::backupLabel() const
{
    return m_settings.value(KSettingBackupLabel).toString();
}

QString AppSettings::backupRelative() const
{
    return m_settings.value(KSettingBackupRelative).toString();
}

void AppSettings::setBackupIdentity(const QString &volume, const QString &label, const QString &relative)
{
    if (volume == backupVolume() && label == backupLabel() && relative == backupRelative())
        return;
    m_settings.setValue(KSettingBackupVolume, volume);
    m_settings.setValue(KSettingBackupLabel, label);
    m_settings.setValue(KSettingBackupRelative, relative);
    emit backupChanged();
}

bool AppSettings::backupMedia() const
{
    return m_settings.value(KSettingBackupMedia, true).toBool();
}

void AppSettings::setBackupMedia(bool enable)
{
    if (enable == backupMedia())
        return;
    m_settings.setValue(KSettingBackupMedia, enable);
    emit backupChanged();
}

QStringList AppSettings::backupPending() const
{
    return m_settings.value(KSettingBackupPending).toStringList();
}

void AppSettings::setBackupPending(const QStringList &shows)
{
    if (shows == backupPending())
        return;
    if (shows.isEmpty())
        m_settings.remove(KSettingBackupPending);
    else
        m_settings.setValue(KSettingBackupPending, shows);
    // (on the disk now: a crash or a plug pulled keeps it)
    m_settings.sync();
}

/*********************************************************************
 * Look
 *********************************************************************/

QStringList AppSettings::themes()
{
    return { QStringLiteral("dark"), QStringLiteral("light"), QStringLiteral("contrast"), QStringLiteral("night") };
}

QString AppSettings::theme() const
{
    if (m_themeOverride.isEmpty() == false)
        return m_themeOverride;
    const QString theme = m_settings.value(KSettingTheme).toString();
    return themes().contains(theme) ? theme : QStringLiteral("dark");
}

void AppSettings::setTheme(const QString &theme)
{
    if (themes().contains(theme) == false)
        return;
    const QString before = this->theme();
    m_themeOverride.clear();
    m_settings.setValue(KSettingTheme, theme);
    if (theme != before)
        emit themeChanged();
}

void AppSettings::setThemeOverride(const QString &theme)
{
    if (themes().contains(theme) == false)
        return;
    const QString before = this->theme();
    m_themeOverride = theme;
    if (theme != before)
        emit themeChanged();
}

int AppSettings::uiScale() const
{
    return qBound(80, m_settings.value(KSettingUiScale, 100).toInt(), 150);
}

void AppSettings::setUiScale(int percent)
{
    percent = qBound(80, percent, 150);
    if (percent == uiScale())
        return;
    m_settings.setValue(KSettingUiScale, percent);
    emit uiScaleChanged();
}

int AppSettings::savedUiScale()
{
    // (main reads it before the application, and its names, exist. Parte 2 ·
    // prueba, w7: in the format of the settings, the INI files of a test
    // copy, set before this: that constructor alone is always the registry)
    QSettings settings(QSettings::defaultFormat(), QSettings::UserScope, QStringLiteral("DMXTotalControl"), QStringLiteral(APPNAME));
    return qBound(80, settings.value(KSettingUiScale, 100).toInt(), 150);
}

bool AppSettings::guideShown() const
{
    return m_settings.value(KSettingGuideShown, false).toBool();
}

void AppSettings::setGuideShown(bool shown)
{
    if (shown == guideShown())
        return;
    m_settings.setValue(KSettingGuideShown, shown);
    emit guideShownChanged();
}

QString AppSettings::planLegend() const
{
    const QString state = m_settings.value(KSettingPlanLegend).toString();
    return state == QLatin1String("open") || state == QLatin1String("closed") ? state : QString();
}

void AppSettings::setPlanLegend(const QString &state)
{
    const QString value = state == QLatin1String("open") || state == QLatin1String("closed") ? state : QString();
    if (value == planLegend())
        return;
    if (value.isEmpty())
        m_settings.remove(KSettingPlanLegend);
    else
        m_settings.setValue(KSettingPlanLegend, value);
    emit planLegendChanged();
}

bool AppSettings::programPlan() const
{
    return m_settings.value(KSettingProgramPlan, false).toBool();
}

void AppSettings::setProgramPlan(bool plan)
{
    if (plan == programPlan())
        return;
    m_settings.setValue(KSettingProgramPlan, plan);
    emit programPlanChanged();
}

int AppSettings::programPlanWidth() const
{
    return qBound(380, m_settings.value(KSettingProgramPlanWidth, 520).toInt(), 4000);
}

void AppSettings::setProgramPlanWidth(int width)
{
    if (width == programPlanWidth())
        return;
    m_settings.setValue(KSettingProgramPlanWidth, width);
    emit programPlanChanged();
}

// the labels of a plan: one of those, else the names (stored only when not
// the names)
static QString planLabelsOf(const QString &labels)
{
    static const QStringList known { "name", "number", "address", "numberName", "numberAddress", "none" };
    return known.contains(labels) ? labels : QStringLiteral("name");
}

QString AppSettings::planLabelsProgram() const
{
    return planLabelsOf(m_settings.value(KSettingPlanLabelsProgram).toString());
}

void AppSettings::setPlanLabelsProgram(const QString &labels)
{
    const QString value = planLabelsOf(labels);
    if (value == planLabelsProgram())
        return;
    if (value == QLatin1String("name"))
        m_settings.remove(KSettingPlanLabelsProgram);
    else
        m_settings.setValue(KSettingPlanLabelsProgram, value);
    emit planLabelsChanged();
}

QString AppSettings::planLabelsPatch() const
{
    return planLabelsOf(m_settings.value(KSettingPlanLabelsPatch).toString());
}

void AppSettings::setPlanLabelsPatch(const QString &labels)
{
    const QString value = planLabelsOf(labels);
    if (value == planLabelsPatch())
        return;
    if (value == QLatin1String("name"))
        m_settings.remove(KSettingPlanLabelsPatch);
    else
        m_settings.setValue(KSettingPlanLabelsPatch, value);
    emit planLabelsChanged();
}

/*********************************************************************
 * The rail of the pages (barra de pestañas · ola 1)
 *********************************************************************/

bool AppSettings::railId(const QString &id)
{
    static const QRegularExpression pattern(QStringLiteral("^[a-z][a-z0-9-]{0,31}$"));
    return pattern.match(id).hasMatch();
}

// the ids of a list that are ids, each once, 64 at most (what railorder.js
// keeps)
static QStringList railIds(const QStringList &ids)
{
    QStringList result;
    for (const QString &id : ids)
        if (AppSettings::railId(id) && result.contains(id) == false && result.count() < 64)
            result << id;
    return result;
}

QStringList AppSettings::railOrder() const
{
    if (m_railOverride)
        return m_railOrderOverride;
    return railIds(m_settings.value(KSettingRailOrder).toStringList());
}

QStringList AppSettings::railHidden() const
{
    if (m_railOverride)
        return m_railHiddenOverride;
    return railIds(m_settings.value(KSettingRailHidden).toStringList());
}

void AppSettings::setRail(const QStringList &order, const QStringList &hidden)
{
    const QStringList newOrder = railIds(order);
    const QStringList newHidden = railIds(hidden);
    const bool same = newOrder == railOrder() && newHidden == railHidden();
    const bool wasOverride = m_railOverride;
    m_railOverride = false;
    m_railOrderOverride.clear();
    m_railHiddenOverride.clear();
    // (nothing kept for a new install: the rail of the version that runs)
    if (newOrder.isEmpty())
        m_settings.remove(KSettingRailOrder);
    else
        m_settings.setValue(KSettingRailOrder, newOrder);
    if (newHidden.isEmpty())
        m_settings.remove(KSettingRailHidden);
    else
        m_settings.setValue(KSettingRailHidden, newHidden);
    if (same == false || wasOverride)
        emit railChanged();
}

void AppSettings::setRailOverride(const QStringList &order, const QStringList &hidden)
{
    m_railOverride = true;
    m_railOrderOverride = railIds(order);
    m_railHiddenOverride = railIds(hidden);
    emit railChanged();
}

// the page at startup: "" (Live), "last" or an id
static QString startPageOf(const QString &page)
{
    return page == QLatin1String("last") || AppSettings::railId(page) ? page : QString();
}

QString AppSettings::startPage() const
{
    const QString page = startPageOf(m_settings.value(KSettingStartPage).toString());
    return page == QLatin1String("live") ? QString() : page;
}

void AppSettings::setStartPage(const QString &page)
{
    QString value = startPageOf(page);
    if (value == QLatin1String("live"))
        value.clear();
    // (Live: nothing kept, also over a value that is no page)
    const QString before = startPage();
    if (value.isEmpty())
        m_settings.remove(KSettingStartPage);
    else
        m_settings.setValue(KSettingStartPage, value);
    if (startPage() != before)
        emit startupChanged();
}

QVariantMap AppSettings::secondWindow() const
{
    return QJsonDocument::fromJson(m_settings.value(KSettingSecondWindow).toByteArray()).object().toVariantMap();
}

void AppSettings::setSecondWindow(const QVariantMap &window)
{
    if (window == secondWindow())
        return;
    m_settings.setValue(KSettingSecondWindow, QJsonDocument(QJsonObject::fromVariantMap(window)).toJson(QJsonDocument::Compact));
    emit secondWindowChanged();
}

QVariantMap AppSettings::mainWindow() const
{
    return QJsonDocument::fromJson(m_settings.value(KSettingMainWindow).toByteArray()).object().toVariantMap();
}

void AppSettings::setMainWindow(const QVariantMap &window)
{
    if (window == mainWindow())
        return;
    m_settings.setValue(KSettingMainWindow, QJsonDocument(QJsonObject::fromVariantMap(window)).toJson(QJsonDocument::Compact));
    emit mainWindowChanged();
}

QString AppSettings::lastPage() const
{
    const QString page = m_settings.value(KSettingLastPage).toString();
    return railId(page) ? page : QString();
}

void AppSettings::setLastPage(const QString &page)
{
    const QString value = railId(page) ? page : QString();
    if (value == lastPage())
        return;
    if (value.isEmpty())
        m_settings.remove(KSettingLastPage);
    else
        m_settings.setValue(KSettingLastPage, value);
    emit startupChanged();
}
