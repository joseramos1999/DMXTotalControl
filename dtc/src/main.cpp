/*
  DMX Total Control
  main.cpp

  Copyright (c) DMX Total Control contributors

  Based on Q Light Controller Plus
  Copyright (c) Heikki Junnila, Massimo Callegari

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

#include <QFile>
#include <QApplication>
#include <QCommandLineParser>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QTranslator>
#include <QSettings>
#include <QFileInfo>
#include <QLocale>
#include <QIcon>
#include <QUrl>
#include <QKeySequence>
#include <QQuickItem>
#include <QStandardPaths>
#include <QDir>
#include <QScopeGuard>
#include <QScreen>
#include <QElapsedTimer>
#include <qpa/qwindowsysteminterface.h>
#include <memory>

#include "dtccore.h"
#include "zonemanager.h"
#include "patchmanager.h"
#include "programmer.h"
#include "iomanager.h"
#include "appsettings.h"
#include "fixturelibrary.h"
#include "effecteditor.h"
#include "timelineeditor.h"
#include "fxtools.h"
#include "remoteserver.h"
#include "showsurface.h"
#include "drivecontrol.h"
#include "livemixer.h"
#include "controlmapper.h"
#include "uiaudit.h"
#include "singleinstance.h"
#include "zone.h"
#include "powerguard.h"
// Parte 2 · 4: the MIDI ports looked at again when a device comes or goes
#include "iomanager.h"
#include "midiwatcher.h"
#include "safetymanager.h"
#include "sessionlog.h"
// Parte 2 · 2 (w2b): the markers of the session, its guardian, the crash filter
#include "sessionguard.h"
#include "crashfilter.h"
#include "startupstate.h"
// Parte 2 · prueba (w7): a test copy with folders of its own (--profile)
#include "dtcpaths.h"
#include "qlcconfig.h"
#include <QSessionManager>
#include <QJsonDocument>
#if !defined(Q_OS_WIN)
#include <QMessageBox>
#endif

#if defined(Q_OS_WIN)
#include <QAbstractNativeEventFilter>
#include <qt_windows.h>
#include "hotplugmonitor.h"

/** The device changes Windows sends the window (a USB device plugged in or
 *  out), on to the hot plug monitor: the DMX USB interfaces (IOManager);
 *  and the power changes (the charger plugged in or out) to PowerGuard.
 *  Parte 2 · 3b: and the volumes that arrive (a USB stick) to the second
 *  copy, which tries again what waits (the USB handling stays as it was).
 *  Parte 2 · 4: and every device change to the MIDI watcher (a burst of
 *  them is one look at the MIDI ports) */
class HotPlugFilter final : public QAbstractNativeEventFilter
{
public:
    HotPlugFilter(PowerGuard *power, ShowBackup *backup, MidiWatcher *midi)
        : m_power(power), m_backup(backup), m_midi(midi) {}

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override
    {
        Q_UNUSED(result)
        if (eventType == "windows_generic_MSG")
        {
            long handled = 0;
            HotPlugMonitor::parseWinEvent(message, &handled);
            if (m_power != nullptr)
                m_power->nativeMessage(message);
            if (m_backup != nullptr)
                m_backup->nativeMessage(message);
            if (m_midi != nullptr)
                m_midi->nativeMessage(message);
            // (Parte 2 · 2, w2fix) how the end of the session Windows asked
            // for went: cancelled (a program said no, the user), a close
            // right after is a clean one; ended, it ends now
            const MSG *msg = static_cast<const MSG *>(message);
            if (msg != nullptr && msg->message == WM_ENDSESSION)
                SessionGuard::endSessionAnswered(msg->wParam != FALSE);
        }
        // (Qt handles every message as always)
        return false;
    }

private:
    PowerGuard *m_power;
    ShowBackup *m_backup;
    MidiWatcher *m_midi;
};
#endif

/** Parte 2 · 2 (w4b): a launch that could neither hand its show over nor
 *  take the lock says so in a small box of the system ($text, in the
 *  language of the program), above the window of the one that starts */
static void tellStillStarting(const QString &text)
{
#if defined(Q_OS_WIN)
    const QString title = QStringLiteral(APPNAME);
    MessageBoxW(nullptr, reinterpret_cast<const wchar_t *>(text.utf16()), reinterpret_cast<const wchar_t *>(title.utf16()),
                MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND | MB_TOPMOST);
#else
    QMessageBox::information(nullptr, QStringLiteral(APPNAME), text);
#endif
}

/** --page and the step page: of --keys: the page $page of the window, by
 *  its number (0 Live … 9 Playbacks, 10 Monitor, 11 Plan) or by its name (live,
 *  show…: Main's pageOfId); an unknown name does nothing (barra de
 *  pestañas · ola 1) */
static void showPage(QObject *window, const QString &page)
{
    bool number = false;
    int index = page.toInt(&number);
    if (number == false)
    {
        QVariant found;
        if (QMetaObject::invokeMethod(window, "pageOfId", Q_RETURN_ARG(QVariant, found), Q_ARG(QVariant, page.trimmed())) == false)
            return;
        index = found.toInt();
    }
    if (index >= 0)
        window->setProperty("currentPage", index);
}

#define DTC_QML_BACKEND "DMXTotalControl.Backend"

int main(int argc, char *argv[])
{
    // Parte 2 · 2 (w2b): the guardian of the program that holds the lock
    // (dmxtotalcontrol.exe --guard <pid>, started by it): a process of its
    // own, no window, before anything else
    if (argc >= 3 && qstrcmp(argv[1], "--guard") == 0)
        return SessionGuard::runGuardian(argc, argv);

    // Parte 2 · prueba (w7): a test copy (--profile <folder>) writes all it
    // writes on its own in that folder: settings (INI files, the crash
    // markers too), session logs, recovery copies, live snapshots, the
    // records of the second copy, the user fixture folder, Qt's caches, the
    // temporary files (DtcPaths). Only the files picked in a dialog go
    // elsewhere. First thing: before any setting is read (the size of the
    // interface, just below) and before the application exists
    DtcPaths::useProfile(DtcPaths::profileFromArguments(argc, argv));
    const bool testCopy = DtcPaths::profile().isEmpty() == false;

    // screenshots (--grab) leave the settings of the user alone: they use
    // their own, empty each time (the recent shows, the size, the guide...).
    // (w4fix: only --grab itself, «--grab FILE» or «--grab=FILE»: --grab-after
    // alone is a normal launch, through the single instance; without --grab
    // it does nothing)
    bool grabbing = false;
    for (int i = 1; i < argc; i++)
        grabbing = grabbing || qstrcmp(argv[i], "--grab") == 0 || QByteArray(argv[i]).startsWith("--grab=");

    // the size of the interface (Options), before the application exists.
    // (Parte 2 · 2, w2fix: put here, the guardian is started without it: the
    // program it starts again after a fault takes the size saved then)
    const int uiScale = grabbing ? 100 : AppSettings::savedUiScale();
    const bool scaleSetHere = uiScale != 100 && qEnvironmentVariableIsEmpty("QT_SCALE_FACTOR");
    if (scaleSetHere)
        qputenv("QT_SCALE_FACTOR", QByteArray::number(uiScale / 100.0));

    // QApplication rather than QGuiApplication: some I/O plugins
    // still open QtWidgets configuration dialogs
    QApplication app(argc, argv);

    QApplication::setOrganizationName("DMXTotalControl");
    QApplication::setOrganizationDomain("dmxtotalcontrol.org");
    QApplication::setApplicationName(APPNAME);
    QApplication::setApplicationVersion(QString(APPVERSION));
    if (grabbing)
    {
        QApplication::setOrganizationName("DMXTotalControlGrab");
        // (w7: a screenshot of a test copy keeps the settings of its folder,
        // from one run to the next; without --profile they are cleared)
        if (testCopy == false)
            QSettings().clear();
        QSettings().setValue("ui/guideShown", true);
    }

    // the icon of the windows and the taskbar (the D alone under 24 px)
    QIcon appIcon;
    for (int size : { 16, 20, 24, 32, 40, 48, 64, 128, 256 })
        appIcon.addFile(QStringLiteral(":/icons/dtc-%1.png").arg(size), QSize(size, size));
    QApplication::setWindowIcon(appIcon);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral(APPNAME));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("file", "Show file to open.", "[file]");
    QCommandLineOption localeOption(QStringList() << "l" << "locale",
                                    "UI language, e.g. es_ES or en_US.", "locale");
    parser.addOption(localeOption);
    QCommandLineOption grabOption("grab", "Developer: save a screenshot of the window and quit.", "file");
    parser.addOption(grabOption);
    QCommandLineOption auditOption("audit", "Developer: with --grab, write what is hard to read on that screen (contrast, shortened or overflowing texts) to this file.", "file");
    parser.addOption(auditOption);
    QCommandLineOption sceneOption("scene", "Developer: open the Scenes page on this scene ID.", "id");
    parser.addOption(sceneOption);
    QCommandLineOption editShowOption("edit-show", "Developer: open the Show page in edit mode, with this control selected.", "widget");
    parser.addOption(editShowOption);
    QCommandLineOption selectAllOption("select-all", "Developer: select every fixture in Program (features).");
    parser.addOption(selectAllOption);
    QCommandLineOption mixerOption("mixer", "Developer: open the Live page on the mixer.");
    parser.addOption(mixerOption);
    QCommandLineOption fxOption("fx", "Developer: open the Program page on the FX.");
    parser.addOption(fxOption);
    QCommandLineOption fxMacroOption("fx-macro", "Developer: put an FX macro on the selection.", "macro");
    parser.addOption(fxMacroOption);
    // DMX Total Control: (FX ola B) the import of a library of FX macros, its conflicts asked
    QCommandLineOption fxImportOption("fx-import", "Developer: open the Program page on the FX, importing this library of FX macros (.dtcfxlib).", "file");
    parser.addOption(fxImportOption);
    QCommandLineOption palettesOption("palettes", "Developer: open the Program page on the palettes.");
    parser.addOption(palettesOption);
    QCommandLineOption commandOption("command", "Developer: run a command line in Program (\"1 THRU 4 @ FULL\").", "command");
    parser.addOption(commandOption);
    QCommandLineOption keypadOption("keypad", "Developer: open the keypad of the command line.");
    parser.addOption(keypadOption);
    QCommandLineOption newShowOption("new-show", "Developer: start a new show (File > New) one second after opening.");
    parser.addOption(newShowOption);
    QCommandLineOption remoteOption("remote", "Developer: start the remote control on a port, without saving it.", "port");
    parser.addOption(remoteOption);
    QCommandLineOption learnOption("learn", "Developer: start in learn mode (mappings).");
    parser.addOption(learnOption);
    QCommandLineOption mappingOption("mapping", "Developer: open the Mappings page with this mapping ID selected.", "id");
    parser.addOption(mappingOption);
    QCommandLineOption patchViewOption("patch-view", "Developer: open the Patch page on a view (list, grid, plan, live) or a dialog (limits, limits-all: the limits of every fixture, menu: the fixture menu on the fixtures protected from the grand master; menu-one, menu-free, menu-mixed, menu-effect, menu-identify, menu-plan, menu-edge, menu-unparked: its other states, effect: the special effect of the first protected fixture, matrix, add, share: the GDTF-Share browser of Add fixtures; import: the Import menu; look: the Look menu of the plan, on its Icon entry; show-fixtures: the dialog Fixtures of this show, as the chip of the Patch opens it).", "view");
    parser.addOption(patchViewOption);
    QCommandLineOption patchImportOption("patch-import", "Developer: the preview of a patch import from this fixture table (CSV) or rig (MVR).", "file.csv");
    parser.addOption(patchImportOption);
    QCommandLineOption patchImportPickOption("patch-import-pick", "Developer: with --patch-import, the library picker of a fixture type of the table (the first one not found).");
    parser.addOption(patchImportPickOption);
    QCommandLineOption playOption("play", "Developer: play this scene ID on start, outside of the groups (with --page 6: the DMX levels).", "id");
    parser.addOption(playOption);
    QCommandLineOption secondOption("second", "Developer: open the second window on a page (show, live, playbacks, monitor, plan); with --grab, the screenshot is of it.", "page");
    parser.addOption(secondOption);
    QCommandLineOption sizeOption("size", "Developer: the size of the window (1440x900), for screenshots.", "WxH");
    parser.addOption(sizeOption);
    QCommandLineOption loadCueOption("load-cue", "Developer: load a cue of a cuelist in the programmer (cuelist ID:cue index).", "id:index");
    parser.addOption(loadCueOption);
    QCommandLineOption goCueOption("go-cue", "Developer: play a cuelist from a cue, as its playback does (cuelist ID:cue index).", "id:index");
    parser.addOption(goCueOption);
    QCommandLineOption recordOption("record", "Developer: open the record dialog of the Program page.");
    parser.addOption(recordOption);
    QCommandLineOption cueSelectOption("cue-select", "Developer: select these cues (indexes: 3,4) in the cuelist open in Scenes (after --load-cue).", "indexes");
    parser.addOption(cueSelectOption);
    QCommandLineOption cueFadeOption("cue-fade", "Developer: one second after start, set the fade of a cue (cuelist ID:cue index:ms).", "id:index:ms");
    parser.addOption(cueFadeOption);
    QCommandLineOption renameOption("rename", "Developer: one second after start, rename a function (ID:name).", "id:name");
    parser.addOption(renameOption);
    QCommandLineOption laterOption("later", "Developer: run a command line 1.5 seconds after start (after --cue-fade and --rename).", "command");
    parser.addOption(laterOption);
    QCommandLineOption pbSlotsOption("pb-slots", "Developer: faders per playback page (8, 10, 12, 16, 20).", "count");
    parser.addOption(pbSlotsOption);
    QCommandLineOption pbSelectOption("pb-select", "Developer: select this playback (slot index from 0) of the current playback page.", "slot");
    parser.addOption(pbSelectOption);
    QCommandLineOption pbGoOption("pb-go", "Developer: one second after start, GO on these playbacks of the current page (slot indexes from 0: 0,1,1 = two GOs on the second one; p1 pauses the second one).", "slots");
    parser.addOption(pbGoOption);
    QCommandLineOption pbAssignOption("pb-assign", "Developer: the Playbacks page with the list of scenes to assign.");
    parser.addOption(pbAssignOption);
    QCommandLineOption pbRecordOption("pb-record", "Developer: arm Record on the Playbacks page (needs values in the programmer: --command).");
    parser.addOption(pbRecordOption);
    QCommandLineOption pbDialogOption("pb-dialog", "Developer: open a menu or dialog of the Playbacks page: menu, add, assign, properties (with :slot), pages, update.", "kind:slot");
    parser.addOption(pbDialogOption);
    QCommandLineOption pbNextOption("pb-next", "Developer: 1.7 seconds after start (after --pb-go), Next on a cue of a playback of the current page (slot:cue index).", "slot:cue");
    parser.addOption(pbNextOption);
    QCommandLineOption keysOption("keys", "Developer: from one second after start, a step every 100 ms (wait:ms waits that long before the next step), the focus item logged after each: page:N shows a page, key:Space presses a key sequence (hold:Space holds it, 3 auto-repeats), down:A and up:A press and release a key in two steps, text:abc types, click:x,y clicks (left button; click:x,y,shift or ,ctrl with that key held), rclick:x,y clicks the right button, press:x,y and release:x,y press and release the left button in two steps (held between them), move:x,y moves the pointer there (no button), drag:x1,y1,x2,y2 drags (drag:x1,y1,x2,y2,shift or ,ctrl with that key held), close: asks the window to close (as its close button). Steps separated by ';'.", "steps");
    parser.addOption(keysOption);
    QCommandLineOption guideOption("guide", "Developer: open the first steps guide on this step (from 0).", "step");
    parser.addOption(guideOption);
    QCommandLineOption helpPageOption("help-page", "Developer: open the manual on this page (index, directo...).", "name");
    parser.addOption(helpPageOption);
    QCommandLineOption themeOption("theme", "Developer: use this theme (dark, light, contrast, night) for this run, without saving it.", "name");
    parser.addOption(themeOption);
    // (barra de pestañas · ola 1)
    QCommandLineOption railOption("rail", "Developer: the tabs of the rail for this run, without saving them: their ids in order, separated by commas, a hidden one with '-' before it (live,show,-patch). A page not named goes after the one before it on a new rail.", "ids");
    parser.addOption(railOption);
    QCommandLineOption updateUrlOption("update-url", "Developer: check for updates at once against this release list (a GitHub API URL, or a file:/// JSON in its shape), without the repository rule.", "url");
    parser.addOption(updateUrlOption);
    QCommandLineOption grabAfterOption("grab-after", "Developer: with --grab, the screenshot this many ms after start (2000).", "ms");
    parser.addOption(grabAfterOption);
    QCommandLineOption showModeOption("show-mode", "Developer: start in show mode (Options, saved: the screenshots have settings of their own).");
    parser.addOption(showModeOption);
    QCommandLineOption onBatteryOption("on-battery", "Developer: with --grab, the computer runs on its battery, at this percent (-1: unknown). The screenshots never read the battery nor the power plan of this computer. Without --grab it does nothing: the program reads this computer.", "percent");
    parser.addOption(onBatteryOption);
    QCommandLineOption armedOption("armed", "Developer: with --grab, arm the special effects once the show is open (before --play). Without --grab it does nothing: the program always starts disarmed.");
    parser.addOption(armedOption);
    QCommandLineOption showStopOption("show-stop", "Developer: with --grab, the show stop on 0.8 s after the show is open (after --armed and --play: a head holds where the scene put it). Without --grab it does nothing.");
    parser.addOption(showStopOption);
    QCommandLineOption recallOption("recall", "Developer: with --grab, Stop all 0.8 s after the show is open (after --play): what it stopped can be brought back. Without --grab it does nothing.");
    parser.addOption(recallOption);
    QCommandLineOption fadeBlackOption("fade-black", "Developer: with --grab, a fade to black of this many ms 0.8 s after the show is open (after --play). Without --grab it does nothing.", "ms");
    parser.addOption(fadeBlackOption);
    QCommandLineOption stopFadeOption("stop-fade", "Developer: with --grab, Stop all fades out in this many ms (Options, saved: the screenshots have settings of their own). Without --grab it does nothing.", "ms");
    parser.addOption(stopFadeOption);
    QCommandLineOption usbSuspendOption("usb-suspend", "Developer: with --grab, the power plan lets Windows suspend the USB ports (USB selective suspend). Without --grab it does nothing: the program reads this computer.");
    parser.addOption(usbSuspendOption);
    QCommandLineOption logFolderOption("log-folder", "Developer: with --grab, write the session log into this folder (the screenshots write none: they don't hold the program's lock). Without --grab it does nothing: the program writes it in its data folder.", "folder");
    parser.addOption(logFolderOption);
    QCommandLineOption toastOption("toast", "Developer: with --grab, messages at the bottom of the window as the program shows them: steps separated by ';', each ms|kind|key|text (ms after start; kind i for information, e for an error; key may be empty: a message with the same key replaces its own). Without --grab it does nothing.", "steps");
    parser.addOption(toastOption);
    QCommandLineOption pageOption("page", "Page to show at startup: its number (0 Live, 1 Show, 2 Program, 3 Scenes, 4 Patch, 5 Fixtures, 6 Outputs, 7 Mappings, 8 Options, 9 Playbacks, 10 Monitor, 11 Plan) or its name (live, show, program, scenes, patch, fixtures, outputs, mappings, options, playbacks, monitor, plan).", "page");
    parser.addOption(pageOption);
    // Parte 2 · 2 (w2b): after a crash, and its developer options
    QCommandLineOption afterFaultOption("after-fault", "Started again by its guardian after a fault (the guardian adds it: the start says what happened).");
    parser.addOption(afterFaultOption);
    QCommandLineOption crashOfferOption("crash-offer", "Developer: with --grab, the session before closed unexpectedly with this live snapshot (a JSON payload, format 1) of the show given: the start as it would be after it. Without --grab it does nothing.", "payload.json");
    parser.addOption(crashOfferOption);
    QCommandLineOption crashCopyOption("crash-copy", "Developer: with --grab and a --crash-* option, the session before also left a recovery copy of the show given. Without --grab it does nothing.");
    parser.addOption(crashCopyOption);
    QCommandLineOption crashOpeningOption("crash-opening", "Developer: with --grab, the session before closed while opening the show given (with --crash-copy: its recovery copy); the show is not opened. Without --grab it does nothing.");
    parser.addOption(crashOpeningOption);
    QCommandLineOption crashResumingOption("crash-resuming", "Developer: with --grab, the session before closed while bringing back what was playing. Without --grab it does nothing.");
    parser.addOption(crashResumingOption);
    QCommandLineOption crashEndOption("crash-end", "Developer: with --grab and a --crash-* option, how the session before ended: fault (the default), silent, windows, closing. Without --grab it does nothing.", "kind");
    parser.addOption(crashEndOption);
    QCommandLineOption crashSafeOption("crash-safe", "Developer: with --grab, a safe start of this level (1: the last show not opened, 2: nor the user's fixture folder). Without --grab it does nothing.", "level");
    parser.addOption(crashSafeOption);
    // (Parte 2 · 2, w2c: what the operator sees after a crash)
    QCommandLineOption crashReportOption("crash-report", "Developer: with --grab, «Contar el fallo» open on this session log (scrubbed as it would be shown). Without --grab it does nothing.", "log.txt");
    parser.addOption(crashReportOption);
    QCommandLineOption crashUiOption("crash-ui", "Developer: with --grab and a --crash-* option, a step of the start after a crash: notnow (the dialog answered «Ahora no»: the bar «Antes del cierre»), nocopy (its copy unticked), report («Contar el fallo» from the dialog), copies (the copy put aside, the ▾ of Open on «Copias de recuperación»), copy (the dialog of a copy put aside), options (Options on its rows of the crashes). Without --grab it does nothing.", "step");
    parser.addOption(crashUiOption);
    QCommandLineOption crashAfterOption("crash-after", "Developer: only with the environment variable DTC_CRASH_TEST=1, never with --grab: a fault this many ms after start, to try the crash filter, the guardian and the start after it by hand (ms:kind, kind access, abort, throw or stack).", "ms");
    parser.addOption(crashAfterOption);
    // (Parte 2 · 3a, w3a: the versions of the show, a show of a newer version)
    QCommandLineOption versionsOption("versions", "Developer: with --grab, the ▾ of Open open on «Versiones anteriores». Without --grab it does nothing.");
    parser.addOption(versionsOption);
    QCommandLineOption openVersionOption("open-version", "Developer: with --grab, open the Nth newest previous version (from 1) of the show given. Without --grab it does nothing.", "n");
    parser.addOption(openVersionOption);
    QCommandLineOption newerShowOption("newer-show", "Developer: with --grab, the show opened as if saved by a newer DMX Total Control (VERSION:FORMAT:SAFETY, 9.0.0:99:99). Without --grab it does nothing.", "version:format:safety");
    parser.addOption(newerShowOption);
    // (Parte 2 · 6: «Revisar el montaje»)
    QCommandLineOption checkOption("check", "Developer: with --grab, the panel «Revisión del montaje» open at start. Without --grab it does nothing.");
    parser.addOption(checkOption);
    QCommandLineOption checkNoticeOption("check-notice", "Developer: with --grab, the notice of the opening of the check of the setup without its 3 s wait. Without --grab it does nothing.");
    parser.addOption(checkNoticeOption);
    // (Parte 2 · 5: «Piloto de salud del directo»)
    QCommandLineOption healthOption("health", "Developer: with --grab, show these problems on the health pilot (output, network, controller, timing, cpu, engine, autosave, battery, remote; each :error or :warning, e.g. output:error,cpu:warning). Without --grab it does nothing.", "list");
    parser.addOption(healthOption);
    // (Parte 2 · 3b: «Copia en una segunda carpeta»)
    QCommandLineOption backupFolderOption("backup-folder", "Developer: with --grab, the second copy on, into this folder (the screenshots' own settings). Without --grab it does nothing.", "folder");
    parser.addOption(backupFolderOption);
    QCommandLineOption backupStateOption("backup-state", "Developer: with --grab, the second copy shown in this state (waiting, failing, copying, ok), nothing copied. Without --grab it does nothing.", "state");
    parser.addOption(backupStateOption);
    // (Parte 2 · prueba, w7: read at the very start, see DtcPaths)
    QCommandLineOption profileOption("profile", "Developer: a test copy: everything the program writes on its own (the settings, as INI files, the session logs, the crash markers, the recovery copies, the live snapshots, the records of the second copy, the user fixture folder, the caches, the temporary files) goes into this folder; only the files picked in a dialog go elsewhere. The window says it is a test. The single-instance lock stays the normal one: a test copy never runs beside the program. With --grab the screenshot uses this folder too and keeps its settings.", "folder");
    parser.addOption(profileOption);
    // (Parte 2 · 4: «Los controladores MIDI se reconectan solos»)
    QCommandLineOption midiPluginDirOption("midi-plugin-dir", "Developer: with --grab, the MIDI plugin of the tests from this folder (build/dtc/test/testmidi) as the \"MIDI\" one, with no port: a controller of the show waits for its port (the screenshots load no real MIDI plugin). Without --grab it does nothing.", "folder");
    parser.addOption(midiPluginDirOption);
    QCommandLineOption midiPlugOption("midi-plug", "Developer: with --grab and --midi-plugin-dir, these ports (names separated by ',') plugged into that plugin 1.5 seconds after start (after the first step of --keys), as a device that comes (a controller of the show back, «2- APC mini mk2» taken as its own, a new controller offered). Without --grab it does nothing.", "ports");
    parser.addOption(midiPlugOption);
    parser.process(app);
    // (w4fix: a «--grab» that isn't the option, as a show named so after
    // «--», never runs a program beside the one that holds the lock)
    if (grabbing && parser.isSet(grabOption) == false)
    {
        qWarning("--grab needs the file of the screenshot");
        return 2;
    }

    // The UI is written in English; other languages come from :/i18n.
    // (Parte 2 · 2, w4b: before the single instance below, whose box speaks
    // the language of the program; only read here, nothing written)
    QString language = parser.isSet(localeOption) ? parser.value(localeOption)
                                                   : QSettings().value("ui/language").toString();
    QLocale locale = language.isEmpty() ? QLocale() : QLocale(language);
    // dates and numbers in the language of the app, not the one of the system
    if (language.isEmpty() == false)
        QLocale::setDefault(locale);
    QTranslator translator;
    if (translator.load(locale, "dtc", "_", ":/i18n"))
        app.installTranslator(&translator);

    // One program per user: a second launch (a show opened from the
    // Explorer) gives its show to the one that runs, which comes to the
    // front and opens it, and quits. Not for screenshots (--grab): they run
    // beside the program, with settings and recovery copies of their own.
    // Any other run shares those with the program, so it is the program.
    // Parte 2 · 2 (w4b) «El segundo espera y cede»: a launch never runs
    // without the lock. The one running may still be starting (it reads
    // nothing yet), quitting or gone: this one tries again for about 30 s,
    // and runs if the lock is freed meanwhile. Else it says so and goes,
    // having touched nothing (no log, no markers, no settings, no outputs,
    // no recovery copies); the launch the guardian started after a fault
    // (--after-fault) without a box: nobody may be there to close it
    std::unique_ptr<SingleInstance> instance;
    if (grabbing == false)
    {
        const QString file = parser.positionalArguments().isEmpty()
                           ? QString() : QFileInfo(parser.positionalArguments().first()).absoluteFilePath();
        // (Parte 2 · prueba, w7: the lock is always the normal one, in the
        // data folder of the user, also for a test copy (--profile): the
        // test copy and the program never run at the same time, which would
        // both open the DMX interfaces; a second launch of either gives its
        // show to the one that runs, as always. Only the lock: the rest of
        // a test copy is in its own folder)
        instance = std::make_unique<SingleInstance>(SingleInstance::defaultKey(), DtcPaths::lockFile());
        const SingleInstance::LaunchStep step = instance->startOrHandOver(file, parser.isSet(afterFaultOption));
        if (step == SingleInstance::HandedOver || step == SingleInstance::GiveUpQuietly)
            return 0;
        if (step != SingleInstance::Run)
        {
            // (w4fix: a lock file that can't be made is said as that)
            tellStillStarting(step == SingleInstance::GiveUpCannotLock
                              ? SingleInstance::cannotLockText(instance->lockFolder())
                              : SingleInstance::stillStartingText());
            return 1;
        }
    }

    // (Parte 2 · 2, w2b: what the session before left, before anything of
    // this one is written: its log is kept)
    const SessionGuard::Previous before = instance ? SessionGuard::readPrevious() : SessionGuard::Previous();
    // DMX Total Control: the session log (<AppLocalData>/logs), written only
    // by the program that holds the lock: a launch that hands its show over
    // or gives up (w4b: no launch runs without the lock any more) logs to
    // the debugger only (two programs would write and rotate the same
    // folder). The screenshots, in a folder they are given. (Here instance
    // is null only for a screenshot: w4fix, a run with --grab itself)
    if (instance)
        SessionLog::install(DtcPaths::logsFolder(), { before.log });
    else if (grabbing && parser.isSet(logFolderOption) && parser.isSet(grabOption))
        SessionLog::install(parser.value(logFolderOption));
    // (w7: the log of a test copy says so, without its folder)
    if (testCopy)
        qCInfo(lcDtc, "a test copy (--profile): settings, logs, recovery copies and user folders of its own");
    // ("clean exit", once everything below is torn down: the core included)
    int exitCode = 0;
    const auto logEnd = qScopeGuard([&exitCode]() { SessionLog::end(exitCode); });
    // Parte 2 · 2 (w2b): the markers of this session (how it ends, what it
    // does), only by the program that holds the lock; its crash filter and
    // its guardian, which starts it again after a fault. A clean end clears
    // them once the core is gone (before «clean exit»)
    SessionGuard::begin(instance.get(), SessionLog::fileName(), parser.isSet(afterFaultOption));
    if (SessionGuard::active())
    {
        CrashFilter::install();
        if (SessionGuard::startGuardian(scaleSetHere) == false)
            qCWarning(lcDtc) << "the guardian could not be started: no start again after a fault";
    }
    const auto sessionEnd = qScopeGuard([]() {
        GuiWatchdog::stop();
        SessionGuard::endClean();
    });

    QQuickStyle::setStyle("Basic");

    // the screenshots show the same computer each time: plugged in, no
    // battery, no USB selective suspend, but for what they are told. Only
    // them: a shortcut with --usb-suspend never hides the real battery
    if (grabbing)
    {
        PowerGuard::Reading reading;
        reading.usbSuspendAc = parser.isSet(usbSuspendOption) ? 1 : 0;
        reading.usbSuspendDc = reading.usbSuspendAc;
        if (parser.isSet(onBatteryOption))
        {
            reading.hasBattery = true;
            reading.onBattery = true;
            reading.batteryPercent = qBound(-1, parser.value(onBatteryOption).toInt(), 100);
        }
        PowerGuard::setReaderForTest([reading]() { return reading; });
        // (Parte 2 · 3a, w3a: a version pruned by a screenshot is deleted in
        // its own folder, never put in the Recycle Bin of this computer; no
        // window of the Explorer either)
        ShowVersions::setDiscardHook([](const QString &file) { return QFile::remove(file); });
        ShowVersions::setOpenFolderHook([](const QString &) { return false; });
    }

    // (Parte 2 · 2, w2b: the developer options of the start after a crash,
    // only for a screenshot: a session before made up, as if it had closed
    // unexpectedly; nothing written but a recovery copy of the show given in
    // the screenshots' own data folder)
    const QString givenShow = parser.positionalArguments().isEmpty()
                            ? QString() : QFileInfo(parser.positionalArguments().first()).absoluteFilePath();
    const bool crashGrab = grabbing && parser.isSet(grabOption) &&
                           (parser.isSet(crashOfferOption) || parser.isSet(crashOpeningOption) ||
                            parser.isSet(crashResumingOption) || parser.isSet(crashSafeOption) ||
                            parser.isSet(crashCopyOption) || parser.isSet(crashEndOption));
    SessionGuard::End crashEnd;
    if (crashGrab)
    {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const QString endKind = parser.isSet(crashEndOption) ? parser.value(crashEndOption) : QStringLiteral("fault");
        // (the copies an earlier screenshot left in their data folder: none)
        const QDir grabData(SessionGuard::dataFolder());
        QFile::remove(grabData.filePath(QStringLiteral("autosave.qxw")));
        QDir(grabData.filePath(QStringLiteral("autosave"))).removeRecursively();
        QString copy;
        if (parser.isSet(crashCopyOption) && QFileInfo::exists(givenShow))
        {
            copy = DtcCore::recoveryCopyFor(givenShow);
            QFile::remove(copy);
            QFile::copy(givenShow, copy);
            QFile names(copy + QStringLiteral(".path"));
            if (names.open(QIODevice::WriteOnly | QIODevice::Truncate))
                names.write(givenShow.toUtf8());
        }
        SessionGuard::Previous made;
        made.known = true;
        made.unclean = true;
        made.startedAt = now - 3LL * 3600 * 1000;
        made.endedBy = endKind == QLatin1String("windows") ? endKind : QString();
        made.closing = endKind == QLatin1String("closing");
        made.resuming = parser.isSet(crashResumingOption);
        made.starting = parser.isSet(crashSafeOption);
        made.opening = parser.isSet(crashOpeningOption);
        made.openingCopy = made.opening && copy.isEmpty() == false;
        made.openingFile = made.openingCopy ? copy : givenShow;
        made.openingShow = givenShow;
        SessionGuard::simulate(made, parser.value(crashSafeOption).toInt());
        crashEnd.kind = endKind == QLatin1String("closing") ? QStringLiteral("silent") : endKind;
        crashEnd.lastAt = QDateTime::fromMSecsSinceEpoch(now - 2 * 60 * 1000);
        if (crashEnd.kind == QLatin1String("fault"))
        {
            crashEnd.code = QStringLiteral("0xC0000005");
            crashEnd.line = QStringLiteral("23:41:07.512 F G [fault] FAULT 0xC0000005 (access violation reading 0x18) "
                                           "in qlcplusengine.dll+0x1A2B30, thread G");
        }
    }

    DtcCore core;
    // the manual in the language of the interface (English without a translation)
    core.setUiLanguage(translator.isEmpty() ? QString("") : translator.language());
    if (parser.isSet(themeOption))
        core.settings()->setThemeOverride(parser.value(themeOption));
    if (parser.isSet(railOption))
    {
        QStringList order, hidden;
        for (const QString &id : parser.value(railOption).split(QLatin1Char(','), Qt::SkipEmptyParts))
        {
            const QString name = id.trimmed();
            if (name.startsWith(QLatin1Char('-')))
                hidden << name.mid(1);
            order << (name.startsWith(QLatin1Char('-')) ? name.mid(1) : name);
        }
        core.settings()->setRailOverride(order, hidden);
    }
    // Parte 2 · 2 (w2b): the start after a session that didn't end cleanly:
    // what is never offered again goes aside before the live snapshot reads
    // what the session before left (what it was bringing back when it closed).
    // (The plugins are loaded: the crash filter knows their modules)
    if (SessionGuard::active())
    {
        CrashFilter::refreshModules();
        core.startup()->start(SessionGuard::previous());
    }
    // Parte 2 · 2 (w2a): what plays, kept on the disk for a crash: only by
    // the program that holds the lock (never the screenshots: w4b, no other
    // launch gets here without it), before the start-up show opens. What the
    // session before left is read first (core.liveSnapshot()->previous())
    if (instance)
        core.liveSnapshot()->setEnabled(true);
    // (w2b: which case, and which show opens at the start)
    if (SessionGuard::active())
    {
        core.startup()->decide(core.liveSnapshot()->previous());
    }
    else if (crashGrab)
    {
        // (the payload as of the show given, closed two minutes ago)
        QJsonObject shot;
        if (parser.isSet(crashOfferOption))
        {
            QFile payload(parser.value(crashOfferOption));
            if (payload.open(QIODevice::ReadOnly))
                shot = QJsonDocument::fromJson(payload.readAll()).object();
            if (shot.isEmpty() == false)
            {
                QJsonObject show = shot.value("show").toObject();
                if (givenShow.isEmpty() == false)
                    show.insert("path", givenShow);
                shot.insert("show", show);
                shot.insert("format", LiveSnapshot::kFormat);
                shot.insert("takenAt", QDateTime::currentMSecsSinceEpoch() - 2 * 60 * 1000);
            }
        }
        core.startup()->simulate(crashEnd, shot);
    }

    qmlRegisterSingletonInstance(DTC_QML_BACKEND, 1, 0, "Core", &core);
    qmlRegisterUncreatableType<ZoneManager>(DTC_QML_BACKEND, 1, 0, "ZoneManager", "Owned by Core");
    qmlRegisterUncreatableType<Zone>(DTC_QML_BACKEND, 1, 0, "Zone", "Owned by ZoneManager");
    qmlRegisterUncreatableType<PatchManager>(DTC_QML_BACKEND, 1, 0, "PatchManager", "Owned by Core");
    qmlRegisterUncreatableType<Programmer>(DTC_QML_BACKEND, 1, 0, "Programmer", "Owned by Core");
    qmlRegisterUncreatableType<IOManager>(DTC_QML_BACKEND, 1, 0, "IOManager", "Owned by Core");
    qmlRegisterUncreatableType<AppSettings>(DTC_QML_BACKEND, 1, 0, "AppSettings", "Owned by Core");
    qmlRegisterUncreatableType<FixtureLibrary>(DTC_QML_BACKEND, 1, 0, "FixtureLibrary", "Owned by Core");
    qmlRegisterUncreatableType<GdtfShare>(DTC_QML_BACKEND, 1, 0, "GdtfShare", "Owned by FixtureLibrary");
    qmlRegisterUncreatableType<EffectEditor>(DTC_QML_BACKEND, 1, 0, "EffectEditor", "Owned by Core");
    qmlRegisterUncreatableType<TimelineEditor>(DTC_QML_BACKEND, 1, 0, "TimelineEditor", "Owned by Core");
    qmlRegisterUncreatableType<FxMacros>(DTC_QML_BACKEND, 1, 0, "FxMacros", "Owned by Core");
    qmlRegisterUncreatableType<RemoteServer>(DTC_QML_BACKEND, 1, 0, "RemoteServer", "Owned by Core");
    qmlRegisterUncreatableType<UpdateChecker>(DTC_QML_BACKEND, 1, 0, "UpdateChecker", "Owned by Core");
    qmlRegisterUncreatableType<ShowSurface>(DTC_QML_BACKEND, 1, 0, "ShowSurface", "Owned by Core");
    qmlRegisterUncreatableType<DriveControl>(DTC_QML_BACKEND, 1, 0, "DriveControl", "Owned by Core");
    qmlRegisterUncreatableType<TempoSource>(DTC_QML_BACKEND, 1, 0, "TempoSource", "Owned by Core");
    qmlRegisterUncreatableType<MusicLevels>(DTC_QML_BACKEND, 1, 0, "MusicLevels", "Owned by Core");
    qmlRegisterUncreatableType<MessageSender>(DTC_QML_BACKEND, 1, 0, "MessageSender", "Owned by Core");
    qmlRegisterUncreatableType<DmxInputs>(DTC_QML_BACKEND, 1, 0, "DmxInputs", "Owned by Core");
    qmlRegisterUncreatableType<LiveUpdate>(DTC_QML_BACKEND, 1, 0, "LiveUpdate", "Owned by Core");
    qmlRegisterUncreatableType<FixtureClone>(DTC_QML_BACKEND, 1, 0, "FixtureClone", "Owned by Core");
    qmlRegisterUncreatableType<PatchHistory>(DTC_QML_BACKEND, 1, 0, "PatchHistory", "Owned by Core");
    qmlRegisterUncreatableType<StageItems>(DTC_QML_BACKEND, 1, 0, "StageItems", "Owned by Core");
    qmlRegisterUncreatableType<LiveMixer>(DTC_QML_BACKEND, 1, 0, "LiveMixer", "Owned by Core");
    qmlRegisterUncreatableType<ControlMapper>(DTC_QML_BACKEND, 1, 0, "ControlMapper", "Owned by Core");
    qmlRegisterUncreatableType<PaletteManager>(DTC_QML_BACKEND, 1, 0, "PaletteManager", "Owned by Core");
    qmlRegisterUncreatableType<CommandLine>(DTC_QML_BACKEND, 1, 0, "CommandLine", "Owned by Core");
    qmlRegisterUncreatableType<CuelistEditor>(DTC_QML_BACKEND, 1, 0, "CuelistEditor", "Owned by Core");
    qmlRegisterUncreatableType<PlaybackManager>(DTC_QML_BACKEND, 1, 0, "PlaybackManager", "Owned by Core");
    qmlRegisterUncreatableType<TimecodeReader>(DTC_QML_BACKEND, 1, 0, "TimecodeReader", "Owned by Core");
    qmlRegisterUncreatableType<PowerGuard>(DTC_QML_BACKEND, 1, 0, "PowerGuard", "Owned by Core");
    qmlRegisterUncreatableType<SafetyManager>(DTC_QML_BACKEND, 1, 0, "SafetyManager", "Owned by Core");
    qmlRegisterUncreatableType<LiveRecall>(DTC_QML_BACKEND, 1, 0, "LiveRecall", "Owned by Core");
    qmlRegisterUncreatableType<ShowFixtures>(DTC_QML_BACKEND, 1, 0, "ShowFixtures", "Owned by Core");
    // (Parte 2 · 2, w2a)
    qmlRegisterUncreatableType<LiveSnapshot>(DTC_QML_BACKEND, 1, 0, "LiveSnapshot", "Owned by Core");
    qmlRegisterUncreatableType<LiveResume>(DTC_QML_BACKEND, 1, 0, "LiveResume", "Owned by Core");
    // (Parte 2 · 2, w2b)
    qmlRegisterUncreatableType<StartupState>(DTC_QML_BACKEND, 1, 0, "StartupState", "Owned by Core");
    // (Parte 2 · 2, w2c)
    qmlRegisterUncreatableType<CrashReport>(DTC_QML_BACKEND, 1, 0, "CrashReport", "Owned by Core");
    // (Parte 2 · 3a, w3a)
    qmlRegisterUncreatableType<ShowVersions>(DTC_QML_BACKEND, 1, 0, "ShowVersions", "Owned by Core");
    // (Parte 2 · 6)
    qmlRegisterUncreatableType<SetupCheck>(DTC_QML_BACKEND, 1, 0, "SetupCheck", "Owned by Core");
    // (Parte 2 · 5)
    qmlRegisterUncreatableType<HealthMonitor>(DTC_QML_BACKEND, 1, 0, "HealthMonitor", "Owned by Core");
    // (Parte 2 · 3b)
    qmlRegisterUncreatableType<ShowBackup>(DTC_QML_BACKEND, 1, 0, "ShowBackup", "Owned by Core");
    // («Visualizador 3D»)
    qmlRegisterUncreatableType<VisualizerLink>(DTC_QML_BACKEND, 1, 0, "VisualizerLink", "Owned by Core");
    // (--check-notice: only for a screenshot, before the start-up show opens)
    if (grabbing && parser.isSet(grabOption) && parser.isSet(checkNoticeOption))
        core.check()->setSettleMs(0);
    // (Parte 2 · 4: only for a screenshot, before the show opens: the MIDI
    // plugin of the tests with no port, so its controllers wait for theirs)
    if (grabbing && parser.isSet(grabOption) && parser.isSet(midiPluginDirOption) &&
        core.io()->loadScreenshotMidi(parser.value(midiPluginDirOption)) == false)
        qWarning("--midi-plugin-dir: no MIDI plugin of the tests in that folder");

    // (w2b: a show given is opened, also the one that closed the program
    // while it opened: asked explicitly. The screenshot of that start leaves
    // it closed, as the start would. Parte 2 · 3a: a previous version given
    // opens as one: openShow sends it there)
    if (parser.positionalArguments().isEmpty() == false && (crashGrab && parser.isSet(crashOpeningOption)) == false)
    {
        QFileInfo fi(parser.positionalArguments().first());
        core.openShow(QUrl::fromLocalFile(fi.absoluteFilePath()));
    }
    else if (crashGrab == false)
    {
        core.openStartupShow();
    }
    // (Parte 2 · 3a, w3a: only for a screenshot: a previous version of the
    // show given opened, the show open as if a newer version had saved it)
    if (grabbing && parser.isSet(grabOption) && parser.isSet(openVersionOption) && givenShow.isEmpty() == false)
    {
        const QList<ShowVersions::Entry> versions = ShowVersions::list(givenShow);
        const int nth = parser.value(openVersionOption).toInt();
        if (nth >= 1 && nth <= versions.count())
            core.openVersion(QUrl::fromLocalFile(versions.at(nth - 1).file));
        else
            qWarning("--open-version: the show has %d previous version(s)", int(versions.count()));
    }
    if (grabbing && parser.isSet(grabOption) && parser.isSet(newerShowOption))
    {
        const QStringList parts = parser.value(newerShowOption).split(QLatin1Char(':'));
        core.simulateNewerShow(parts.value(0), parts.value(1, QStringLiteral("1")).toInt(),
                               parts.value(2, QStringLiteral("1")).toInt());
    }
    // (Parte 2 · 5: only for a screenshot: problems on the health pilot, as
    // their sources say them)
    if (grabbing && parser.isSet(grabOption) && parser.isSet(healthOption))
        core.health()->simulate(parser.value(healthOption));
    // (Parte 2 · 3b: only for a screenshot, in its own settings: the second
    // copy on into the folder given; a state shown, nothing copied)
    if (grabbing && parser.isSet(grabOption) && parser.isSet(backupFolderOption))
    {
        core.settings()->setBackupEnabled(true);
        const QString refused = core.backup()->chooseFolder(QUrl::fromLocalFile(parser.value(backupFolderOption)));
        if (refused.isEmpty() == false)
            qWarning("--backup-folder: %s", qPrintable(refused));
    }
    if (grabbing && parser.isSet(grabOption) && parser.isSet(backupStateOption))
        core.backup()->simulate(parser.value(backupStateOption));
    // (w2b: once the start-up show is open: «Volver a lo que sonaba» offered,
    // the show stop back by itself, the DMX USB interfaces looked for again)
    core.startup()->afterStartupShow();

    // keyboard mappings work on every page
    app.installEventFilter(core.mapping());

    if (parser.isSet(showModeOption))
        core.settings()->setShowMode(true);

    QQmlApplicationEngine engine;
    // (w7: a test copy's QML storage, if any were used, in its own folder:
    // else in the data folder of the user. Its QML disk cache and Qt Quick's
    // pipeline cache follow the environment DtcPaths set)
    if (testCopy)
        engine.setOfflineStoragePath(QDir(DtcPaths::dataFolder()).filePath(QStringLiteral("QML/OfflineStorage")));
    // Qt.uiLanguage: the language of the interface ("en" without a translation)
    engine.setUiLanguage(translator.isEmpty() ? QStringLiteral("en") : translator.language());
    // Prefer the deployed QML modules: some Qt builds (e.g. MSYS2) also
    // register module qmldirs in resources, where their plugins can't be found
    engine.addImportPath(QCoreApplication::applicationDirPath() + "/qml");
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("DMXTotalControl", "Main");

    QQuickWindow *window = engine.rootObjects().isEmpty() ? nullptr :
                           qobject_cast<QQuickWindow *>(engine.rootObjects().first());
#if defined(Q_OS_WIN)
    // the window is told of the USB devices plugged in or out
    HotPlugFilter hotPlugFilter(core.power(), core.backup(), core.io()->midiWatcher());
    if (window)
    {
        app.installNativeEventFilter(&hotPlugFilter);
        HotPlugMonitor::setWinId(window->winId());
        // (one that came while the program started: before this, no one was told)
        core.io()->lookForInterfaces();
    }
#endif
    // Parte 2 · 6: the check of the setup at the opening counts its 3 s from
    // here too (the window, the DMX USB interfaces of the start looked for)
    core.check()->windowReady();
    // DMX Total Control: the session log says how this session looks (the
    // screens, the interface) and what happens to it now and then: a line
    // every 10 minutes, the processor busy, the battery, the closing
    // (the connections go with the timer, before what they read)
    QElapsedTimer uptime;
    uptime.start();
    QTimer heartbeat;
    if (SessionLog::installed())
    {
        QStringList screens;
        for (const QScreen *screen : QGuiApplication::screens())
            screens << QStringLiteral("%1x%2 at %3x").arg(screen->size().width()).arg(screen->size().height())
                                                    .arg(screen->devicePixelRatio());
        qCInfo(lcDtc).noquote() << QStringLiteral("screens: %1 (%2)").arg(screens.count()).arg(screens.join(QStringLiteral(", ")));
        qCInfo(lcDtc).noquote() << QStringLiteral("interface: language %1, theme %2, scale %3 %, show mode %4")
                                   .arg(translator.isEmpty() ? QStringLiteral("en") : translator.language(),
                                        core.settings()->theme())
                                   .arg(uiScale)
                                   .arg(core.settings()->showMode() ? QStringLiteral("on") : QStringLiteral("off"));
        // the graphics the window really got (a driver that fails falls back),
        // once its scene graph is ready (on the thread that renders it)
        if (window)
            QObject::connect(window, &QQuickWindow::sceneGraphInitialized, window, [window]() {
                const QSGRendererInterface *renderer = window->rendererInterface();
                const QSGRendererInterface::GraphicsApi api = renderer != nullptr ? renderer->graphicsApi()
                                                                                  : QSGRendererInterface::Unknown;
                QString graphics;
                switch (api)
                {
                case QSGRendererInterface::Software: graphics = QStringLiteral("software"); break;
                case QSGRendererInterface::OpenGL: graphics = QStringLiteral("OpenGL"); break;
                case QSGRendererInterface::Direct3D11: graphics = QStringLiteral("Direct3D 11"); break;
                case QSGRendererInterface::Direct3D12: graphics = QStringLiteral("Direct3D 12"); break;
                case QSGRendererInterface::Vulkan: graphics = QStringLiteral("Vulkan"); break;
                default: graphics = QStringLiteral("other (%1)").arg(int(api)); break;
                }
                qCInfo(lcDtc).noquote() << "graphics:" << graphics;
            }, Qt::DirectConnection);

        heartbeat.setInterval(10 * 60 * 1000);
        QObject::connect(&heartbeat, &QTimer::timeout, &heartbeat, [&core, &uptime]() {
            const qint64 minutes = uptime.elapsed() / 60000;
            qCInfo(lcDtc).noquote() << QStringLiteral("running for %1 h %2 min, processor %3 %, %4 functions playing")
                                       .arg(minutes / 60).arg(minutes % 60).arg(core.cpuLoad()).arg(core.runningFunctions());
        });
        heartbeat.start();
        // (the processor at 90 % or more for 10 s: once, until it is lower)
        auto busySince = std::make_shared<qint64>(-1);
        auto busyTold = std::make_shared<bool>(false);
        QObject::connect(&core, &DtcCore::cpuLoadChanged, &heartbeat, [&core, &uptime, busySince, busyTold]() {
            const int load = core.cpuLoad();
            if (load < 90)
            {
                if (*busyTold)
                    qCInfo(lcDtc, "processor at %d %%: below 90 %% again", load);
                *busySince = -1;
                *busyTold = false;
                return;
            }
            if (*busySince < 0)
                *busySince = uptime.elapsed();
            if (*busyTold == false && uptime.elapsed() - *busySince >= 10000)
            {
                *busyTold = true;
                qCWarning(lcDtc, "processor at %d %% for 10 s or more (%d functions playing)", load, core.runningFunctions());
            }
        });
        // (the charger plugged in or out, the battery low)
        auto power = std::make_shared<QString>();
        auto tellPower = [&core, power]() {
            const PowerGuard *guard = core.power();
            const QString now = guard->hasBattery() == false ? QStringLiteral("no battery")
                              : guard->onBattery() ? QStringLiteral("on battery%1").arg(guard->batteryLow() ? QStringLiteral(", low") : QString())
                              : QStringLiteral("on the charger");
            if (now == *power)
                return;
            *power = now;
            qCInfo(lcDtc).noquote() << QStringLiteral("power: %1").arg(now)
                                       + (guard->hasBattery() && guard->batteryPercent() >= 0
                                          ? QStringLiteral(" (%1 %)").arg(guard->batteryPercent()) : QString());
        };
        tellPower();
        QObject::connect(core.power(), &PowerGuard::changed, &heartbeat, tellPower);
        QObject::connect(&app, &QCoreApplication::aboutToQuit, &core, []() { qCInfo(lcDtc, "closing"); });
    }
    // Parte 2 · 2 (w2b): the markers of this session as it goes (only the
    // program that holds the lock): started once the window shows its first
    // frame (then the watchdog of the window), closing, Windows ending it;
    // the modules of the crash filter now and then (plugins load late)
    QTimer modulesTimer;
    if (SessionGuard::active())
    {
        auto shown = std::make_shared<bool>(false);
        auto connection = std::make_shared<QMetaObject::Connection>();
        auto started = [shown, connection]() {
            if (*shown)
                return;
            *shown = true;
            QObject::disconnect(*connection);
            SessionGuard::setStarting(false);
            CrashFilter::refreshModules();
            GuiWatchdog::start();
            qCInfo(lcDtc, "started");
        };
        if (window)
            *connection = QObject::connect(window, &QQuickWindow::frameSwapped, &core, started, Qt::QueuedConnection);
        // (a window that never shows a frame, minimized: started anyway)
        QTimer::singleShot(window ? 20000 : 0, &core, started);
        QObject::connect(&app, &QCoreApplication::aboutToQuit, &core, []() {
            GuiWatchdog::stop();
            SessionGuard::setClosing();
        });
        QObject::connect(&app, &QGuiApplication::commitDataRequest, &core, [&core](QSessionManager &) {
            qCInfo(lcDtc) << "Windows asks to end the session";
            SessionGuard::windowsEnding();
            // the changes since the last recovery copy: one more now (Windows
            // may close the program before anyone answers «Save changes?»)
            if (core.settings()->autosaveEnabled())
                QMetaObject::invokeMethod(&core, "slotAutosave", Qt::DirectConnection);
            // (it didn't: a program that said no, the user who cancelled)
            QTimer::singleShot(30000, &core, []() {
                if (SessionGuard::endedBy() == QLatin1String("windows"))
                {
                    qCInfo(lcDtc) << "Windows did not end the session";
                    SessionGuard::setEndedBy(QString());
                }
            });
        }, Qt::DirectConnection);
        modulesTimer.setInterval(60000);
        QObject::connect(&modulesTimer, &QTimer::timeout, &modulesTimer, []() { CrashFilter::refreshModules(); });
        modulesTimer.start();
    }
    // (a fault on purpose, to try all of it by hand: never in a screenshot)
    if (parser.isSet(crashAfterOption) && grabbing == false && qEnvironmentVariableIntValue("DTC_CRASH_TEST") == 1)
    {
        const QString value = parser.value(crashAfterOption);
        const QString kind = value.section(QLatin1Char(':'), 1);
        QTimer::singleShot(qMax(0, value.section(QLatin1Char(':'), 0, 0).toInt()), &core, [kind]() {
            CrashFilter::crashNow(kind);
        });
    }
    // a second launch: the window comes to the front, as it was (full
    // screen, maximized), and opens the show it was given as File > Open
    // does (the unsaved changes asked first)
    if (window && instance)
        QObject::connect(instance.get(), &SingleInstance::activationRequested, window, [window](const QString &file) {
            // (w4b: said in the session log of this program, the one that
            // holds the lock; the launch writes nothing)
            qCInfo(lcDtc) << (file.isEmpty() ? "a second launch asked for the window"
                                             : "a second launch handed over its show");
            if (window->windowStates() & Qt::WindowMinimized)
                window->setWindowStates(window->windowStates() & ~Qt::WindowMinimized);
            window->raise();
            window->requestActivate();
            if (file.isEmpty() == false)
                QMetaObject::invokeMethod(window, "openFromOutside", Q_ARG(QVariant, QVariant(QUrl::fromLocalFile(file))));
        });
    if (window && parser.isSet(pageOption))
        showPage(window, parser.value(pageOption));
    if (window && parser.isSet(sceneOption))
        window->setProperty("startScene", parser.value(sceneOption).toInt());
    if (window && parser.isSet(editShowOption))
        window->setProperty("startEditShow", parser.value(editShowOption));
    if (window && parser.isSet(selectAllOption))
        core.programmer()->selectAll();
    if (window && parser.isSet(mixerOption))
        window->setProperty("showMixer", true);
    if (window && parser.isSet(fxOption))
        window->setProperty("showFx", true);
    if (window && parser.isSet(fxMacroOption))
        core.fxMacros()->apply(parser.value(fxMacroOption));
    if (window && parser.isSet(fxImportOption))
        window->setProperty("startFxImport", QUrl::fromLocalFile(parser.value(fxImportOption)));
    if (window && parser.isSet(palettesOption))
        window->setProperty("showPalettes", true);
    if (window && parser.isSet(commandOption))
        core.commands()->execute(parser.value(commandOption));
    if (window && parser.isSet(keypadOption))
        window->setProperty("showKeypad", true);
    if (window && parser.isSet(newShowOption))
        QTimer::singleShot(1000, &core, [&core]() { core.newShow(); });
    // the remote control, when it is on
    core.remote()->apply();
    if (parser.isSet(remoteOption))
        core.remote()->startOn(parser.value(remoteOption).toInt());
    if (window && parser.isSet(learnOption))
        core.mapping()->setLearnMode(true);
    if (window && parser.isSet(mappingOption))
        window->setProperty("startMapping", parser.value(mappingOption).toInt());
    if (window && parser.isSet(patchViewOption))
        window->setProperty("startPatchView", parser.value(patchViewOption));
    if (window && parser.isSet(patchImportOption))
    {
        window->setProperty("startPatchImportPick", parser.isSet(patchImportPickOption));
        window->setProperty("startPatchImport", QUrl::fromLocalFile(QFileInfo(parser.value(patchImportOption)).absoluteFilePath()));
    }
    // (armed before the scene plays: a scene that already holds an effect
    // when the effects are armed never fires it). Only for a screenshot: a
    // shortcut or a script with --armed never starts the program armed
    if (window && parser.isSet(armedOption) && parser.isSet(grabOption))
        core.safety()->arm();
    if (window && parser.isSet(playOption))
    {
        core.effects()->togglePreview(parser.value(playOption).toUInt());
        window->setProperty("showLevels", true);
    }
    // (a moment later: the scene of --play went out, the heads hold there.
    // Only for a screenshot, as --armed)
    if (window && parser.isSet(showStopOption) && parser.isSet(grabOption))
        QTimer::singleShot(800, &core, [&core]() { core.safety()->setShowStop(true); });
    // (Stop all, a fade to black: only for a screenshot, as --armed)
    if (parser.isSet(stopFadeOption) && parser.isSet(grabOption))
        core.settings()->setStopAllFadeMs(parser.value(stopFadeOption).toInt());
    if (window && parser.isSet(recallOption) && parser.isSet(grabOption))
        QTimer::singleShot(800, &core, [&core]() { core.stopAll(); });
    if (window && parser.isSet(fadeBlackOption) && parser.isSet(grabOption))
    {
        const int ms = parser.value(fadeBlackOption).toInt();
        QTimer::singleShot(800, &core, [&core, ms]() { core.safety()->fadeToBlack(ms); });
    }

    if (window && parser.isSet(sizeOption))
    {
        const QStringList size = parser.value(sizeOption).split('x');
        if (size.count() == 2)
            window->resize(size.at(0).toInt(), size.at(1).toInt());
    }
    if (window && parser.isSet(loadCueOption))
    {
        const QStringList cue = parser.value(loadCueOption).split(':');
        if (cue.count() == 2)
        {
            core.cuelists()->setSelectedId(cue.at(0).toInt());
            core.cuelists()->loadCue(cue.at(0).toUInt(), cue.at(1).toInt(), true);
        }
    }
    if (window && parser.isSet(cueSelectOption))
    {
        QVariantList indexes;
        for (const QString &index : parser.value(cueSelectOption).split(',', Qt::SkipEmptyParts))
            indexes.append(index.trimmed().toInt());
        window->setProperty("startCueSelection", indexes);
    }
    // edits a while after start, as the user would make them (selections kept?)
    if (window && parser.isSet(cueFadeOption))
    {
        const QStringList cue = parser.value(cueFadeOption).split(':');
        if (cue.count() == 3)
            QTimer::singleShot(1000, &core, [&core, cue]() {
                core.cuelists()->setCueTimes(cue.at(0).toUInt(), { cue.at(1).toInt() }, cue.at(2).toInt(), -1, -1);
            });
    }
    if (window && parser.isSet(renameOption))
    {
        const QString value = parser.value(renameOption);
        const int colon = int(value.indexOf(':'));
        if (colon > 0)
            QTimer::singleShot(1000, &core, [&core, value, colon]() {
                core.renameFunction(value.left(colon).toUInt(), value.mid(colon + 1));
            });
    }
    if (window && parser.isSet(laterOption))
    {
        const QString command = parser.value(laterOption);
        QTimer::singleShot(1500, &core, [&core, command]() { core.commands()->execute(command); });
    }
    if (window && parser.isSet(goCueOption))
    {
        const QStringList cue = parser.value(goCueOption).split(':');
        if (cue.count() == 2)
            core.playbacks()->goToFunction(cue.at(0).toInt(), cue.at(1).toInt());
    }
    if (window && parser.isSet(recordOption))
        window->setProperty("showRecord", true);
    if (window && parser.isSet(pbSlotsOption))
        core.playbacks()->setSlotsPerPage(parser.value(pbSlotsOption).toInt());
    if (window && parser.isSet(pbSelectOption))
        core.playbacks()->select(-1, parser.value(pbSelectOption).toInt());
    if (window && parser.isSet(pbAssignOption))
        window->setProperty("showPlaybackAssign", true);
    if (window && parser.isSet(pbRecordOption))
        window->setProperty("armPlaybackRecord", true);
    if (window && parser.isSet(guideOption))
        window->setProperty("startGuide", parser.value(guideOption).toInt());
    if (window && parser.isSet(helpPageOption))
        window->setProperty("startHelp", parser.value(helpPageOption));
    if (window && parser.isSet(pbDialogOption))
        window->setProperty("startPlaybackDialog", parser.value(pbDialogOption));
    // (Parte 2 · 2, w2c: only for a screenshot, as --armed)
    if (window && parser.isSet(crashReportOption) && parser.isSet(grabOption))
        window->setProperty("startCrashReport", QFileInfo(parser.value(crashReportOption)).absoluteFilePath());
    if (window && parser.isSet(crashUiOption) && parser.isSet(grabOption))
        window->setProperty("startCrashStep", parser.value(crashUiOption));
    // (Parte 2 · 3a, w3a: only for a screenshot; Main.qml opens the ▾ of Open
    // on «Versiones anteriores» when its startVersions is set)
    if (window && parser.isSet(versionsOption) && parser.isSet(grabOption))
        window->setProperty("startVersions", true);
    // (Parte 2 · 6: only for a screenshot; Main.qml opens the panel
    // «Revisión del montaje» when its startCheck is set)
    if (window && parser.isSet(checkOption) && parser.isSet(grabOption))
        window->setProperty("startCheck", true);
    if (window && parser.isSet(pbGoOption))
    {
        const QStringList slotList = parser.value(pbGoOption).split(',', Qt::SkipEmptyParts);
        QTimer::singleShot(1000, &core, [&core, slotList]() {
            for (const QString &slot : slotList)
                if (slot.trimmed().startsWith(QLatin1Char('p')) == false)
                    core.playbacks()->go(-1, slot.trimmed().toInt());
        });
        // "p2": pause the third one, once it plays
        QTimer::singleShot(1500, &core, [&core, slotList]() {
            for (const QString &slot : slotList)
                if (slot.trimmed().startsWith(QLatin1Char('p')))
                    core.playbacks()->pause(-1, slot.trimmed().mid(1).toInt());
        });
    }
    if (window && parser.isSet(pbNextOption))
    {
        const QStringList next = parser.value(pbNextOption).split(':');
        if (next.count() == 2)
            QTimer::singleShot(1700, &core, [&core, next]() {
                core.playbacks()->setNextCue(-1, next.at(0).toInt(), next.at(1).toInt());
            });
    }
    // (Parte 2 · 4, --midi-plug: 1.5 s after the window, its ports plugged
    // into the MIDI plugin of the tests, as when a device comes; after the
    // first step of --keys)
    if (window && grabbing && parser.isSet(grabOption) && parser.isSet(midiPluginDirOption) &&
        parser.isSet(midiPlugOption))
    {
        const QStringList ports = parser.value(midiPlugOption).split(QLatin1Char(','), Qt::SkipEmptyParts);
        QTimer::singleShot(1500, window, [&core, ports]() {
            if (core.io()->plugScreenshotMidi(ports) == false)
                qWarning("--midi-plug: the ports didn't change");
        });
    }
    if (window && parser.isSet(keysOption))
    {
        // through the window system, as typed: shortcuts and focus as for real
        const QStringList steps = parser.value(keysOption).split(';', Qt::SkipEmptyParts);
        // (wait:ms: the next step that much later instead of 100 ms)
        int at = 1000;
        for (int i = 0; i < steps.count(); i++)
        {
            const QString step = steps.at(i).trimmed();
            if (step.startsWith(QLatin1String("wait:")))
            {
                at += qMax(0, step.section(QLatin1Char(':'), 1).toInt());
                continue;
            }
            const int stepAt = at;
            at += 100;
            QTimer::singleShot(stepAt, window, [window, step]() {
                using WSI = QWindowSystemInterface;
                const QString arg = step.section(QLatin1Char(':'), 1);
                if (step.startsWith(QLatin1String("page:")))
                {
                    showPage(window, arg);
                }
                else if (step.startsWith(QLatin1String("key:")) || step.startsWith(QLatin1String("hold:")))
                {
                    // hold: a key held down, with 3 auto-repeats
                    const QKeySequence sequence(arg);
                    if (sequence.isEmpty() == false)
                    {
                        const QKeyCombination combo = sequence[0];
                        const QString text = combo.key() == Qt::Key_Space ? QStringLiteral(" ") : QString();
                        const int repeats = step.startsWith(QLatin1String("hold:")) ? 3 : 0;
                        for (int r = 0; r <= repeats; r++)
                            WSI::handleKeyEvent<WSI::SynchronousDelivery>(window, QEvent::KeyPress, combo.key(), combo.keyboardModifiers(), text, r > 0);
                        WSI::handleKeyEvent<WSI::SynchronousDelivery>(window, QEvent::KeyRelease, combo.key(), combo.keyboardModifiers(), text);
                    }
                }
                else if (step.startsWith(QLatin1String("down:")) || step.startsWith(QLatin1String("up:")))
                {
                    // a key pressed in one step and released in a later one
                    // (with its text, as typed: "a" for A)
                    const QKeySequence sequence(arg);
                    if (sequence.isEmpty() == false)
                    {
                        const QKeyCombination combo = sequence[0];
                        const int key = combo.key();
                        const QString text = key == Qt::Key_Space ? QStringLiteral(" ")
                                           : key < 0x80 ? QString(QChar(key)).toLower() : QString();
                        WSI::handleKeyEvent<WSI::SynchronousDelivery>(window, step.startsWith(QLatin1String("down:")) ? QEvent::KeyPress : QEvent::KeyRelease,
                                                                      key, combo.keyboardModifiers(), text);
                    }
                }
                else if (step.startsWith(QLatin1String("text:")))
                {
                    for (const QChar c : arg)
                    {
                        const int key = c.toUpper().unicode();
                        WSI::handleKeyEvent<WSI::SynchronousDelivery>(window, QEvent::KeyPress, key, Qt::NoModifier, QString(c));
                        WSI::handleKeyEvent<WSI::SynchronousDelivery>(window, QEvent::KeyRelease, key, Qt::NoModifier, QString(c));
                    }
                }
                else if (step.startsWith(QLatin1String("click:")))
                {
                    const QPointF local(arg.section(QLatin1Char(','), 0, 0).toDouble(), arg.section(QLatin1Char(','), 1, 1).toDouble());
                    const QPointF global = window->mapToGlobal(local);
                    // click:x,y,shift / click:x,y,ctrl: with that key held
                    const QString held = arg.section(QLatin1Char(','), 2, 2);
                    const Qt::KeyboardModifiers mods = held == QLatin1String("shift") ? Qt::ShiftModifier
                                                     : held == QLatin1String("ctrl") ? Qt::ControlModifier : Qt::NoModifier;
                    WSI::handleMouseEvent<WSI::SynchronousDelivery>(window, local, global, Qt::LeftButton, Qt::LeftButton, QEvent::MouseButtonPress, mods);
                    WSI::handleMouseEvent<WSI::SynchronousDelivery>(window, local, global, Qt::NoButton, Qt::LeftButton, QEvent::MouseButtonRelease, mods);
                }
                else if (step.startsWith(QLatin1String("press:")) || step.startsWith(QLatin1String("release:")))
                {
                    // the left button pressed in one step and released in a
                    // later one (held: buttons that repeat go on)
                    const QPointF local(arg.section(QLatin1Char(','), 0, 0).toDouble(), arg.section(QLatin1Char(','), 1, 1).toDouble());
                    const QPointF global = window->mapToGlobal(local);
                    if (step.startsWith(QLatin1String("press:")))
                        WSI::handleMouseEvent<WSI::SynchronousDelivery>(window, local, global, Qt::LeftButton, Qt::LeftButton, QEvent::MouseButtonPress);
                    else
                        WSI::handleMouseEvent<WSI::SynchronousDelivery>(window, local, global, Qt::NoButton, Qt::LeftButton, QEvent::MouseButtonRelease);
                }
                else if (step.startsWith(QLatin1String("move:")))
                {
                    // the pointer moved there, no button: what it hovered is left
                    const QPointF local(arg.section(QLatin1Char(','), 0, 0).toDouble(), arg.section(QLatin1Char(','), 1, 1).toDouble());
                    WSI::handleMouseEvent<WSI::SynchronousDelivery>(window, local, window->mapToGlobal(local), Qt::NoButton, Qt::NoButton, QEvent::MouseMove);
                }
                else if (step == QLatin1String("close:"))
                {
                    // the window asked to close, as its close button or Alt+F4 do
                    // (show mode asks first; else the program ends)
                    window->close();
                }
                else if (step.startsWith(QLatin1String("rclick:")))
                {
                    // the right button: context menus
                    const QPointF local(arg.section(QLatin1Char(','), 0, 0).toDouble(), arg.section(QLatin1Char(','), 1, 1).toDouble());
                    const QPointF global = window->mapToGlobal(local);
                    WSI::handleMouseEvent<WSI::SynchronousDelivery>(window, local, global, Qt::RightButton, Qt::RightButton, QEvent::MouseButtonPress);
                    WSI::handleMouseEvent<WSI::SynchronousDelivery>(window, local, global, Qt::NoButton, Qt::RightButton, QEvent::MouseButtonRelease);
                }
                else if (step.startsWith(QLatin1String("drag:")))
                {
                    // drag:x1,y1,x2,y2: pressed at the first point, moved in
                    // ten steps to the second, released there (drag:x1,y1,
                    // x2,y2,ctrl or ,shift: with that key held)
                    const QStringList p = arg.split(QLatin1Char(','));
                    if (p.count() == 4 || p.count() == 5)
                    {
                        const QPointF from(p.at(0).toDouble(), p.at(1).toDouble());
                        const QPointF to(p.at(2).toDouble(), p.at(3).toDouble());
                        const QString held = p.value(4);
                        const Qt::KeyboardModifiers mods = held == QLatin1String("shift") ? Qt::ShiftModifier
                                                         : held == QLatin1String("ctrl") ? Qt::ControlModifier : Qt::NoModifier;
                        WSI::handleMouseEvent<WSI::SynchronousDelivery>(window, from, window->mapToGlobal(from), Qt::LeftButton, Qt::LeftButton, QEvent::MouseButtonPress, mods);
                        for (int i = 1; i <= 10; i++)
                        {
                            const QPointF at = from + (to - from) * (i / 10.0);
                            WSI::handleMouseEvent<WSI::SynchronousDelivery>(window, at, window->mapToGlobal(at), Qt::LeftButton, Qt::NoButton, QEvent::MouseMove, mods);
                        }
                        WSI::handleMouseEvent<WSI::SynchronousDelivery>(window, to, window->mapToGlobal(to), Qt::NoButton, Qt::LeftButton, QEvent::MouseButtonRelease, mods);
                    }
                }
                QQuickItem *focus = window->activeFocusItem();
                qInfo("keys: %s -> focus %s, playback keys %d", qPrintable(step),
                      focus != nullptr ? focus->metaObject()->className() : "none",
                      int(window->property("playbackKeys").toBool()));
            });
        }
    }
    // messages at the bottom, as the program shows them (only for a
    // screenshot): ms|kind|key|text, kind i or e
    if (window && parser.isSet(toastOption) && parser.isSet(grabOption))
    {
        for (const QString &step : parser.value(toastOption).split(QLatin1Char(';'), Qt::SkipEmptyParts))
        {
            const QStringList parts = step.split(QLatin1Char('|'));
            if (parts.count() < 4)
                continue;
            const int at = qMax(0, parts.at(0).trimmed().toInt());
            const bool error = parts.at(1).trimmed() == QLatin1String("e");
            const QString key = parts.at(2).trimmed();
            const QString text = parts.mid(3).join(QLatin1Char('|'));
            QTimer::singleShot(at, window, [window, text, error, key]() {
                QMetaObject::invokeMethod(window, "showMessage", Q_ARG(QVariant, QVariant(text)),
                                          Q_ARG(QVariant, QVariant(error)), Q_ARG(QVariant, QVariant(key)));
            });
        }
    }

    if (window && parser.isSet(grabOption))
    {
        const QString grabFile = parser.value(grabOption);
        const QString auditFile = parser.value(auditOption);
        QQuickWindow *shot = window;
        if (parser.isSet(secondOption))
        {
            window->setProperty("startSecond", parser.value(secondOption));
            shot = qvariant_cast<QQuickWindow *>(window->property("otherWindow"));
        }
        const int grabAfter = parser.isSet(grabAfterOption) ? qMax(0, parser.value(grabAfterOption).toInt()) : 2000;
        QTimer::singleShot(grabAfter, window, [window, shot, grabFile, auditFile]() {
            // what is hard to read on the screen grabbed, a line each
            if (auditFile.isEmpty() == false)
            {
                QFile file(auditFile);
                if (file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
                    file.write((UiAudit::run(shot).join('\n') + '\n').toUtf8());
            }
            (shot != nullptr ? shot : window)->grabWindow().save(grabFile);
            // (w7: the title, which the screenshot of the window has not:
            // a test copy says «(prueba)» there)
            qInfo("grab: window title \"%s\"", qUtf8Printable(window->title()));
            QCoreApplication::quit();
        });
    }

    // updates: a check a day (not in the screenshots of the developer options),
    // or at once against another release list
    if (parser.isSet(updateUrlOption))
    {
        core.updates()->setApiUrl(parser.value(updateUrlOption));
        core.updates()->check(false);
    }
    else if (parser.isSet(grabOption) == false)
    {
        core.updates()->checkOnStartup();
        // and new fixtures in the Open Fixture Library, if it is downloaded
        core.library()->checkOnStartup(core.updates()->autoCheck());
        // and newer revisions on GDTF-Share of the fixtures downloaded from it
        core.library()->share()->checkOnStartup(core.updates()->autoCheck());
    }
    else
    {
        // (the screenshots show the newer revisions the saved list knows:
        // nothing is asked)
        core.library()->share()->checkOnStartup(false);
    }

    const int result = app.exec();
    // the update the user left for the exit
    core.updates()->runPendingInstall();
    exitCode = result;
    return result;
}
