set(module_name "${APPBINARY}")

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

set(SRC_FILES
    src/main.cpp
    src/appsettings.cpp src/appsettings.h
    src/dtccore.cpp src/dtccore.h
    src/effecteditor.cpp src/effecteditor.h
    src/timelineeditor.cpp src/timelineeditor.h
    src/fxtools.cpp src/fxtools.h
    src/remoteserver.cpp src/remoteserver.h
    src/qrcode.cpp src/qrcode.h
    src/mdnsresponder.cpp src/mdnsresponder.h
    src/updatechecker.cpp src/updatechecker.h
    src/uiaudit.cpp src/uiaudit.h
    src/scenetaps.cpp src/scenetaps.h
    src/singleinstance.cpp src/singleinstance.h
    src/aim.cpp src/aim.h
    src/cpuload.cpp src/cpuload.h
    src/powerguard.cpp src/powerguard.h
    src/palettemanager.cpp src/palettemanager.h
    src/commandline.cpp src/commandline.h
    src/cuelisteditor.cpp src/cuelisteditor.h
    src/playbackmanager.cpp src/playbackmanager.h
    src/timecodereader.cpp src/timecodereader.h
    src/ltcdecoder.cpp src/ltcdecoder.h
    src/showparts.cpp src/showparts.h
    src/showsurface.cpp src/showsurface.h
    src/drivecontrol.cpp src/drivecontrol.h
    src/temposource.cpp src/temposource.h
    src/clockout.cpp src/clockout.h
    src/musiclevels.cpp src/musiclevels.h
    src/messagesender.cpp src/messagesender.h
    src/dmxinputs.cpp src/dmxinputs.h
    src/liveupdate.cpp src/liveupdate.h
    src/fixtureclone.cpp src/fixtureclone.h
    src/patchhistory.cpp src/patchhistory.h
    src/stageitems.cpp src/stageitems.h
    src/effectexchange.cpp src/effectexchange.h
    src/qlcexchange.cpp src/qlcexchange.h
    src/livemixer.cpp src/livemixer.h
    src/controlmapper.cpp src/controlmapper.h
    # the colours of the SHOW on the pads of the controllers
    src/ledcolours.cpp src/ledcolours.h
    src/padlights.cpp src/padlights.h
    src/touchmenu.cpp src/touchmenu.h
    src/fixturelibrary.cpp src/fixturelibrary.h
    src/gdtfshare.cpp src/gdtfshare.h
    src/gdtfimporter.cpp src/gdtfimporter.h src/gdtfexporter.cpp src/gdtfexporter.h
    src/iomanager.cpp src/iomanager.h
    src/networkwatcher.cpp src/networkwatcher.h
    # Parte 2 · 4: when the MIDI ports are looked at again
    src/midiwatcher.cpp src/midiwatcher.h
    src/patchmanager.cpp src/patchmanager.h src/patchplan.cpp
    src/patchimport.cpp src/patchsheet.cpp src/patchtable.cpp src/patchtable.h src/patchkinds.cpp src/patcheffects.cpp
    src/safetymanager.cpp src/safetymanager.h src/safetyparks.cpp src/safetyshowstop.cpp src/safetyfade.cpp
    src/fixturelook.cpp src/fixturelook.h
    src/liverecall.cpp src/liverecall.h
    src/programmer.cpp src/programmer.h
    src/planorder.cpp src/planorder.h
    src/zone.cpp src/zone.h
    src/zonemanager.cpp src/zonemanager.h
    # Parte 2 · 0.5: the session log
    src/sessionlog.cpp src/sessionlog.h
    # Parte 2 · 0.3: one list of problems (the setup check, the health pilot)
    src/setupprobes.cpp src/setupprobes.h
    # Parte 2 · 6: «Revisar el montaje antes del show»
    src/setupcheck.cpp src/setupcheck.h
    # Parte 2 · 1: the fixture definitions travel inside the show
    src/showfixtures.cpp src/showfixtures.h
    # Parte 2 · 2 (w2a): the live snapshot and «Volver a lo que sonaba»
    src/livesnapshot.cpp src/livesnapshot.h
    src/liveresume.cpp src/liveresume.h
    src/showsurfacelive.cpp
    # Parte 2 · 2 (w2b): the markers of the session, its guardian, the crash
    # filter and the watchdog, the start after an unexpected close
    src/sessionguard.cpp src/sessionguard.h
    src/crashfilter.cpp src/crashfilter.h
    src/startupstate.cpp src/startupstate.h
    # Parte 2 · 2 (w2c): «Contar el fallo», the text for GitHub
    src/crashreport.cpp src/crashreport.h
    # Parte 2 · 3a (w3a): the versions of the show, a show of a newer version
    src/showversions.cpp src/showversions.h
    # Parte 2 · 5: «Piloto de salud del directo»
    src/healthmonitor.cpp src/healthmonitor.h
    # Parte 2 · 3b: «Copia en una segunda carpeta»
    src/showbackup.cpp src/showbackup.h
    # Parte 2 · prueba (w7): where it writes on its own, a test copy (--profile)
    src/dtcpaths.cpp src/dtcpaths.h
    # «Visualizador 3D» (ola 1): the 3D visualizer opened and fed from here
    src/visualizerlink.cpp src/visualizerlink.h
)

set(QML_FILES
    qml/Main.qml
    qml/Theme.qml
    qml/components/AppButton.qml
    qml/components/AppScrollBar.qml
    qml/components/AppScrollView.qml
    qml/components/ThemedWindow.qml
    qml/components/SecondWindow.qml
    qml/components/AppFileDialog.qml
    qml/components/AppMenu.qml
    qml/components/ActionMenu.qml
    qml/components/ActionMenuItem.qml
    qml/components/MenuHeader.qml
    qml/components/MenuSection.qml
    qml/components/AppSwitch.qml
    qml/components/HSlider.qml
    qml/components/TapRhythm.qml
    qml/components/RhythmBar.qml
    qml/components/IconLabel.qml
    qml/components/MapTarget.qml
    qml/components/NavButton.qml
    qml/components/Panel.qml
    qml/components/StagePlan.qml
    qml/components/TextPrompt.qml
    qml/components/QrCode.qml
    qml/components/DragScroll.qml
    qml/components/KeepPlace.qml
    qml/components/SceneBrowser.qml
    qml/components/SideWheel.qml
    qml/components/FxShape.qml
    qml/components/FxShapePicker.qml
    qml/components/FxMacroDialog.qml
    qml/components/PartChips.qml
    qml/components/HistoryButtons.qml
    qml/components/PartsDialog.qml
    qml/components/ConfirmDialog.qml
    qml/components/PlayArea.qml
    qml/components/CutText.qml
    qml/components/RowDrag.qml
    qml/components/FxControls.qml
    # FX ola A: the shape of an FX by name, the timing chips (FxShapePicker,
    # FxControls, the backend test)
    qml/components/fxshapes.js
    qml/components/FxFixtureOffsets.qml
    qml/components/ReleaseNotes.qml
    qml/components/UpdateBanner.qml
    qml/components/HelpPanel.qml
    qml/components/FirstStepsGuide.qml
    qml/components/FxPreview.qml
    qml/components/LockDialog.qml
    qml/components/MissingFilesDialog.qml
    qml/components/ShowFixturesDialog.qml
    qml/components/TimeSpin.qml
    qml/components/LiveTimeBar.qml
    qml/components/TimecodeField.qml
    qml/components/VFader.qml
    qml/components/HoldButton.qml
    qml/components/HoldDialog.qml
    qml/components/StatusBanner.qml
    qml/components/EffectsPopup.qml
    # Parte 2 · 2 (w2c): after an unexpected close, «Contar el fallo», the
    # recovery copies kept aside
    qml/components/CrashDialog.qml
    qml/components/CrashReportDialog.qml
    qml/components/RecoveryCopyDialog.qml
    # Parte 2 · 0.4: the queue of the toasts (Main.qml, the backend test)
    qml/components/toastqueue.js
    # Parte 2 · 3a (w4a): what a show says when it opens, on the live pages
    qml/components/opennotice.js
    # Parte 2 · 4 (w8c): the controllers that come and go, one message per
    # device at a time (Main.qml, the backend test)
    qml/components/devicetoasts.js
    # Parte 2 · 4 (w10a): the bars above the pages that moved, and the page
    # once a bar was closed by hand, take no click for 500 ms (StatusBanner,
    # Main.qml, the backend test)
    qml/components/BarGuard.qml
    qml/components/barguard.js
    # «Programar» ola 2: picking fixtures on the stage plan (StagePlan, the
    # pages of «Programar» and the Patch, the backend test), its tools and labels
    qml/components/planpick.js
    qml/patch/patchsearch.js
    qml/components/PlanPickTools.qml
    qml/components/PlanLabelsMenu.qml
    # Barra de pestañas ola 1: the rail of this computer (Main.qml, the
    # backend test), its menu and «Personalizar la barra»
    qml/components/railorder.js
    qml/components/NavRail.qml
    qml/components/RailDialog.qml
    # Barra de pestañas ola 5: the names of the fixtures over the DMX levels
    # (DmxMonitor, the backend test)
    qml/components/dmxnames.js
    # Parte 2 · 6 (w6b): «Revisar» and the panel «Revisión del montaje»
    qml/components/CheckButton.qml
    qml/components/SetupCheckPanel.qml
    # Parte 2 · 5 (w5b): «Estado del directo», under the health pilot
    qml/components/HealthPopup.qml
    qml/live/LivePage.qml
    qml/live/ZoneColumn.qml
    qml/live/SceneTile.qml
    qml/live/FunctionPicker.qml
    qml/live/SceneProperties.qml
    qml/live/MixerStrip.qml
    qml/live/MixerRow.qml
    qml/show/ShowPage.qml
    qml/show/SectionNode.qml
    qml/show/SectionView.qml
    qml/show/PalettesSection.qml
    qml/show/SectionProperties.qml
    qml/show/SurfaceButton.qml
    qml/show/SurfaceFader.qml
    qml/show/SurfaceDial.qml
    qml/programmer/ProgrammerPage.qml
    qml/programmer/FixtureTile.qml
    qml/programmer/ChannelFader.qml
    qml/programmer/RecordDialog.qml
    qml/programmer/LiveUpdateDialog.qml
    qml/patch/DuplicateDialog.qml
    qml/patch/CloneDialog.qml
    qml/patch/ChangeFixtureDialog.qml
    qml/programmer/FeaturesView.qml
    qml/programmer/FxPanel.qml
    # FX ola B: the macro browser of Programar › FX, what it shows (the backend test)
    qml/programmer/FxMacroBrowser.qml
    qml/programmer/fxbrowser.js
    qml/programmer/CommandBar.qml
    qml/programmer/PalettesView.qml
    qml/programmer/XYGrid.qml
    qml/programmer/FanShapes.qml
    qml/programmer/ColorField.qml
    qml/scenes/ScenesPage.qml
    qml/scenes/StaticEditor.qml
    qml/scenes/StepsEditor.qml
    qml/scenes/MoveFxEditor.qml
    qml/scenes/ColourFxEditor.qml
    qml/scenes/CurveFxEditor.qml
    qml/scenes/PlaybackPanel.qml
    qml/scenes/RackEditor.qml
    qml/scenes/SuperSceneEditor.qml
    qml/scenes/FxSceneEditor.qml
    qml/scenes/TimelineTrack.qml
    qml/scenes/TimelineBlock.qml
    qml/scenes/CuelistView.qml
    qml/scenes/CueTimeField.qml
    qml/scenes/CueTimesView.qml
    qml/scenes/AttributeTimes.qml
    qml/scenes/CueActionsView.qml
    qml/scenes/TrackingSheet.qml
    qml/scenes/CuelistOptions.qml
    qml/scenes/CueExistsDialog.qml
    qml/scenes/QlcExportDialog.qml
    qml/scenes/QlcImportDialog.qml
    qml/playbacks/PlaybacksPage.qml
    qml/playbacks/PlaybackStrip.qml
    qml/playbacks/PlaybackSlotDialog.qml
    qml/playbacks/PlaybackAssignDialog.qml
    qml/playbacks/SelectedCuelist.qml
    qml/patch/PatchPage.qml
    qml/patch/StageItemDialog.qml
    qml/patch/AddFixtureDialog.qml
    qml/patch/EditFixtureDialog.qml
    qml/patch/ReaddressDialog.qml
    qml/patch/FixtureOptionsDialog.qml
    qml/patch/AimSettingsDialog.qml
    qml/patch/SpecialEffectDialog.qml
    qml/patch/MatrixDialog.qml
    qml/patch/PatchImportDialog.qml
        qml/patch/PatchSheetDialog.qml
    qml/patch/PatchGrid.qml
    qml/fixtures/FixtureEditorPage.qml
    qml/fixtures/CapabilitiesDialog.qml
    qml/fixtures/LibraryPicker.qml
    qml/fixtures/GdtfShareDialog.qml
    qml/setup/OutputsPage.qml
    qml/setup/OutputSettingsDialog.qml
    qml/setup/InputSettingsDialog.qml
    qml/setup/DmxMonitor.qml
    qml/mapping/MappingsPage.qml
    qml/mapping/MappingEditor.qml
    qml/mapping/MusicBands.qml
        qml/components/MessageFields.qml
        qml/live/SceneMessages.qml
    qml/mapping/InputMonitor.qml
    # Barra de pestañas ola 5: the page «Monitor»
    qml/monitor/MonitorPage.qml
    qml/monitor/PlayingList.qml
    qml/settings/OptionsPage.qml
    qml/settings/RemoteProfile.qml
)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# Fonts shared with QLC+: Roboto (Apache 2.0) and FontAwesome Free (OFL).
# The icon: icons/make-icons.sh makes its files from the SVGs
set(RESOURCE_FILES ../resources/fonts/fonts.qrc remote/remote.qrc icons/icons.qrc)

if(WIN32)
    # the icon of the executable and its version information
    string(REGEX MATCH "^([0-9]+)\\.([0-9]+)\\.([0-9]+)" DTC_VERSION_MATCH "${APPVERSION}")
    set(DTC_VERSION_MAJOR ${CMAKE_MATCH_1})
    set(DTC_VERSION_MINOR ${CMAKE_MATCH_2})
    set(DTC_VERSION_PATCH ${CMAKE_MATCH_3})
    set(DTC_ICON_FILE "${CMAKE_CURRENT_SOURCE_DIR}/icons/dtc.ico")
    configure_file(icons/dtc.rc.in ${CMAKE_CURRENT_BINARY_DIR}/dtc.rc @ONLY)
    list(APPEND RESOURCE_FILES ${CMAKE_CURRENT_BINARY_DIR}/dtc.rc)
    qt_add_executable(${module_name} WIN32 ${SRC_FILES} ${RESOURCE_FILES})
else()
    qt_add_executable(${module_name} ${SRC_FILES} ${RESOURCE_FILES})
endif()

qt_add_qml_module(${module_name}
    URI DMXTotalControl
    VERSION 1.0
    QML_FILES ${QML_FILES}
)

# Translations, embedded under :/i18n. Update the .ts files with the
# ${module_name}_lupdate target
# The manual (docs/manual), built in for the help panel (F12): the original
# in Spanish, the other languages in a folder each (en, pt, fr, it, de)
file(GLOB DTC_MANUAL_FILES CONFIGURE_DEPENDS
     "${CMAKE_SOURCE_DIR}/docs/manual/*.md" "${CMAKE_SOURCE_DIR}/docs/manual/*/*.md"
     "${CMAKE_SOURCE_DIR}/docs/manual/img/*.png")
qt_add_resources(${module_name} "manual" PREFIX "/manual" BASE "${CMAKE_SOURCE_DIR}/docs/manual"
                 FILES ${DTC_MANUAL_FILES})

qt_add_translations(${module_name}
    TS_FILES i18n/dtc_es.ts i18n/dtc_pt.ts i18n/dtc_fr.ts i18n/dtc_it.ts i18n/dtc_de.ts
    RESOURCE_PREFIX /i18n
    LUPDATE_OPTIONS -no-obsolete -locations none
)

target_include_directories(${module_name} PRIVATE
    src
    ../engine/src
    ../engine/audio/src
    ../plugins/interfaces
)

target_link_libraries(${module_name} PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Qml
    Qt${QT_MAJOR_VERSION}::Quick
    Qt${QT_MAJOR_VERSION}::QuickControls2
    Qt${QT_MAJOR_VERSION}::Network
    Qt${QT_MAJOR_VERSION}::WebSockets
    Qt${QT_MAJOR_VERSION}::CorePrivate
    Qt${QT_MAJOR_VERSION}::GuiPrivate
    qlcplusengine
)
# the GDTF-Share password, saved encrypted for the Windows user (DPAPI);
# the power plan, read for its USB selective suspend (PowerGuard)
if(WIN32)
    target_link_libraries(${module_name} PRIVATE crypt32 powrprof dnsapi)
endif()

# The repository whose GitHub releases the updates come from
set(DTC_GITHUB_REPO "joseramos1999/DMXTotalControl" CACHE STRING
    "GitHub repository (owner/name) of the releases the updates come from")
target_compile_definitions(${module_name} PRIVATE DTC_UPDATE_REPO="${DTC_GITHUB_REPO}")

install(TARGETS ${module_name} DESTINATION ${INSTALLROOT}/${BINDIR})

# Basic generic fixtures, see fixtures/generate-generic.pl
install(DIRECTORY fixtures/Generic/ DESTINATION ${INSTALLROOT}/${FIXTUREDIR}/DMXTotalControl
        FILES_MATCHING PATTERN "*.qxf")

# The example shows (written by the backend test exampleShows), opened from
# the ▾ menu next to Open and by the first steps guide
cmake_path(APPEND INSTALLROOT "${DATADIR}" "Examples" OUTPUT_VARIABLE DTC_EXAMPLES_DESTINATION)
install(DIRECTORY examples/ DESTINATION ${DTC_EXAMPLES_DESTINATION} FILES_MATCHING PATTERN "*.qxw")

# The license and the notices go with the program (Apache License 2.0,
# section 4), and the license of the icon font
if(WIN32)
    install(FILES ${CMAKE_SOURCE_DIR}/COPYING DESTINATION ${INSTALLROOT}/${DATADIR} RENAME LICENSE.txt)
    install(FILES ${CMAKE_SOURCE_DIR}/NOTICE DESTINATION ${INSTALLROOT}/${DATADIR} RENAME NOTICE.txt)
    install(FILES ${CMAKE_SOURCE_DIR}/resources/fonts/OFL.txt DESTINATION ${INSTALLROOT}/${DATADIR} RENAME FontAwesome-OFL.txt)
endif()

add_subdirectory(test)
