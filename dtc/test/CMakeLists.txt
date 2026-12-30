add_executable(dtc_zone_test
    zone_test.cpp
    ../src/zone.cpp ../src/zone.h
    ../src/scenetaps.cpp ../src/scenetaps.h
    ../src/zonemanager.cpp ../src/zonemanager.h
)

target_include_directories(dtc_zone_test PRIVATE
    ../src
    ../../engine/src
    ../../engine/audio/src
    ../../plugins/interfaces
)

target_link_libraries(dtc_zone_test PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
)

# the backend and what it carries, compiled once for its tests and the ones of
# the pages
add_library(dtc_test_backend OBJECT
    ../src/patchmanager.cpp ../src/patchmanager.h ../src/patchplan.cpp
    ../src/patchimport.cpp ../src/patchsheet.cpp ../src/patchtable.cpp ../src/patchtable.h ../src/patchkinds.cpp ../src/patcheffects.cpp
    ../src/safetymanager.cpp ../src/safetymanager.h ../src/safetyparks.cpp ../src/safetyshowstop.cpp ../src/safetyfade.cpp
    ../src/fixturelook.cpp ../src/fixturelook.h
    ../src/liverecall.cpp ../src/liverecall.h
    ../src/aim.cpp ../src/aim.h
    ../src/cpuload.cpp ../src/cpuload.h
    ../src/powerguard.cpp ../src/powerguard.h
    ../src/fixturelibrary.cpp ../src/fixturelibrary.h
    ../src/gdtfshare.cpp ../src/gdtfshare.h
    ../src/gdtfimporter.cpp ../src/gdtfimporter.h ../src/gdtfexporter.cpp ../src/gdtfexporter.h
    ../src/programmer.cpp ../src/programmer.h
    ../src/planorder.cpp ../src/planorder.h
    ../src/zone.cpp ../src/zone.h
    ../src/scenetaps.cpp ../src/scenetaps.h
    ../src/zonemanager.cpp ../src/zonemanager.h
    ../src/iomanager.cpp ../src/iomanager.h
    ../src/networkwatcher.cpp ../src/networkwatcher.h
    # Parte 2 · 4 (w8b): when the MIDI ports are looked at again
    ../src/midiwatcher.cpp ../src/midiwatcher.h
    ../src/effecteditor.cpp ../src/effecteditor.h
    ../src/timelineeditor.cpp ../src/timelineeditor.h
    ../src/fxtools.cpp ../src/fxtools.h
    ../src/remoteserver.cpp ../src/remoteserver.h
    ../src/qrcode.cpp ../src/qrcode.h
    ../src/mdnsresponder.cpp ../src/mdnsresponder.h
    ../src/updatechecker.cpp ../src/updatechecker.h
    ../src/palettemanager.cpp ../src/palettemanager.h
    ../src/commandline.cpp ../src/commandline.h
    ../src/cuelisteditor.cpp ../src/cuelisteditor.h
    ../src/playbackmanager.cpp ../src/playbackmanager.h
    ../src/timecodereader.cpp ../src/timecodereader.h
    ../src/ltcdecoder.cpp ../src/ltcdecoder.h
    # the remote control page and its icon font
    ../remote/remote.qrc
    ../icons/icons.qrc
    ../../resources/fonts/fonts.qrc
    ../src/showparts.cpp ../src/showparts.h
    ../src/showsurface.cpp ../src/showsurface.h
    ../src/drivecontrol.cpp ../src/drivecontrol.h
    ../src/temposource.cpp ../src/temposource.h
    ../src/clockout.cpp ../src/clockout.h
    ../src/musiclevels.cpp ../src/musiclevels.h
    ../src/messagesender.cpp ../src/messagesender.h
    ../src/dmxinputs.cpp ../src/dmxinputs.h
    ../src/liveupdate.cpp ../src/liveupdate.h
    ../src/fixtureclone.cpp ../src/fixtureclone.h
    ../src/patchhistory.cpp ../src/patchhistory.h
    ../src/stageitems.cpp ../src/stageitems.h
    ../src/effectexchange.cpp ../src/effectexchange.h
    ../src/qlcexchange.cpp ../src/qlcexchange.h
    ../src/livemixer.cpp ../src/livemixer.h
    ../src/controlmapper.cpp ../src/controlmapper.h
    ../src/ledcolours.cpp ../src/ledcolours.h
    ../src/padlights.cpp ../src/padlights.h
    ../src/touchmenu.cpp ../src/touchmenu.h
    ../src/dtccore.cpp ../src/dtccore.h
    ../src/appsettings.cpp ../src/appsettings.h
    ../src/singleinstance.cpp ../src/singleinstance.h
    # Parte 2 · 0.5: the session log
    ../src/sessionlog.cpp ../src/sessionlog.h
    # Parte 2 · 0.3: one list of problems
    ../src/setupprobes.cpp ../src/setupprobes.h
    # Parte 2 · 6: «Revisar el montaje antes del show»
    ../src/setupcheck.cpp ../src/setupcheck.h
    # Parte 2 · 1: the fixture definitions inside the show
    ../src/showfixtures.cpp ../src/showfixtures.h
    # Parte 2 · 2 (w2a): the live snapshot and «Volver a lo que sonaba»
    ../src/livesnapshot.cpp ../src/livesnapshot.h
    ../src/liveresume.cpp ../src/liveresume.h
    ../src/showsurfacelive.cpp
    # Parte 2 · 2 (w2b): the markers, the guardian's rules, the crash
    # filter's line, the start after an unexpected close
    ../src/sessionguard.cpp ../src/sessionguard.h
    ../src/crashfilter.cpp ../src/crashfilter.h
    ../src/startupstate.cpp ../src/startupstate.h
    # Parte 2 · 2 (w2c): «Contar el fallo», the text for GitHub
    ../src/crashreport.cpp ../src/crashreport.h
    # Parte 2 · 3a (w3a): the versions of the show, a show of a newer version
    ../src/showversions.cpp ../src/showversions.h
    # Parte 2 · 5: «Piloto de salud del directo»
    ../src/healthmonitor.cpp ../src/healthmonitor.h
    # Parte 2 · 3b: «Copia en una segunda carpeta»
    ../src/showbackup.cpp ../src/showbackup.h
    # Parte 2 · prueba (w7): where it writes on its own, a test copy (--profile)
    ../src/dtcpaths.cpp ../src/dtcpaths.h
    # «Visualizador 3D» (ola 1): the 3D visualizer opened and fed from here
    ../src/visualizerlink.cpp ../src/visualizerlink.h
    # Parte 2 · 4 (w8): the MIDI ports matched by name (the plugins' rule)
    ../../plugins/midi/src/common/midilinematch.cpp ../../plugins/midi/src/common/midilinematch.h
)

target_include_directories(dtc_test_backend PUBLIC
    ../src
    ../../engine/src
    ../../engine/audio/src
    ../../plugins/interfaces
    ../../plugins/midi/src/common
    ../../plugins/artnet/src
)

add_executable(dtc_backend_test backend_test.cpp)
target_compile_definitions(dtc_backend_test PRIVATE
    DTC_GENERIC_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/../fixtures/Generic"
    # the library the program ships (masterDimmerChoice loads a few real definitions)
    DTC_SYSTEM_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/../../resources/fixtures"
    DTC_RGB_SCRIPTS="${CMAKE_CURRENT_SOURCE_DIR}/../../resources/rgbscripts"
    DTC_AUDIO_PLUGINS="${CMAKE_BINARY_DIR}/engine/audio/plugins/sndfile"
    # (w6osc: no real OSC plugin here: Test OSC, below)
    DTC_LOOPBACK_PLUGIN="${CMAKE_BINARY_DIR}/plugins/loopback/src"
    DTC_ICONS="${CMAKE_CURRENT_SOURCE_DIR}/../icons"
    # the interface and its catalogues (interfaceTranslated)
    DTC_QML="${CMAKE_CURRENT_SOURCE_DIR}/../qml"
    DTC_SOURCES="${CMAKE_CURRENT_SOURCE_DIR}/../src"
    DTC_I18N="${CMAKE_CURRENT_SOURCE_DIR}/../i18n"
)
# a MIDI plugin of the tests: lines named like the controllers, no device
# (in a folder of its own, which the tests load)
add_library(dtc_testmidi SHARED
    testmidi/testmidiplugin.cpp testmidi/testmidiplugin.h
    ../../plugins/interfaces/qlcioplugin.cpp ../../plugins/interfaces/qlcioplugin.h
    # Parte 2 · 4 (w8): its ports kept by name when they come and go, as the
    # real plugin's
    ../../plugins/midi/src/common/midilinematch.cpp ../../plugins/midi/src/common/midilinematch.h
)
target_include_directories(dtc_testmidi PRIVATE
    ../../plugins/interfaces
    ../../engine/src
    ../../plugins/midi/src/common
)
target_link_libraries(dtc_testmidi PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
)
set_target_properties(dtc_testmidi PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/testmidi"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/testmidi")
add_dependencies(dtc_backend_test dtc_testmidi)
target_compile_definitions(dtc_backend_test PRIVATE DTC_TEST_MIDI_PLUGIN="${CMAKE_CURRENT_BINARY_DIR}/testmidi")

# Parte 2 · 0.2: a network plugin of the tests (Art-Net, sACN, OSC alike):
# its lines are the names a test gives it, it opens no socket
add_library(dtc_testnet SHARED
    testnet/testnetplugin.cpp testnet/testnetplugin.h
    ../../plugins/interfaces/qlcioplugin.cpp ../../plugins/interfaces/qlcioplugin.h
)
target_include_directories(dtc_testnet PRIVATE
    ../../plugins/interfaces
    ../../engine/src
)
target_link_libraries(dtc_testnet PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
)
set_target_properties(dtc_testnet PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/testnet"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/testnet")
add_dependencies(dtc_backend_test dtc_testnet)
target_compile_definitions(dtc_backend_test PRIVATE DTC_TEST_NET_PLUGIN="${CMAKE_CURRENT_BINARY_DIR}/testnet")

# (w6osc) the same plugin named "Test OSC": the OSC controllers of the tests
# (a device is OSC to the mappings when its plugin's name says so), with no
# socket and never the real OSC plugin; in a folder of its own too
add_library(dtc_testosc SHARED
    testnet/testnetplugin.cpp testnet/testnetplugin.h
    ../../plugins/interfaces/qlcioplugin.cpp ../../plugins/interfaces/qlcioplugin.h
)
target_compile_definitions(dtc_testosc PRIVATE DTC_TEST_OSC)
target_include_directories(dtc_testosc PRIVATE
    ../../plugins/interfaces
    ../../engine/src
)
target_link_libraries(dtc_testosc PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
)
set_target_properties(dtc_testosc PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/testosc"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/testosc")
add_dependencies(dtc_backend_test dtc_testosc)
target_compile_definitions(dtc_backend_test PRIVATE DTC_TEST_OSC_PLUGIN="${CMAKE_CURRENT_BINARY_DIR}/testosc")

# Parte 2 · 4 (w8): the code of the Windows MIDI plugin itself (its
# enumerator, its devices, MidiPlugin) built on a fake winmm: ports that come,
# go and are numbered anew, a callback while a port closes, a close that
# fails, a SysEx that never ends. It links neither winmm nor SetupAPI (their
# table is the fake's, midiwin/fakewinmm.cpp, not win32midiapi.cpp): no real
# MIDI port can be reached from it. Run by .github/run-tests.sh
if(WIN32)
    set(DTC_MIDI_SOURCES ${CMAKE_SOURCE_DIR}/plugins/midi/src)
    add_executable(dtc_midiwin_test
        midiwin/midiwin_test.cpp
        midiwin/fakewinmm.cpp midiwin/fakewinmm.h
        # (its form: AUTOUIC finds it next to it)
        ${DTC_MIDI_SOURCES}/common/configuremidiplugin.cpp ${DTC_MIDI_SOURCES}/common/configuremidiplugin.h
        ${DTC_MIDI_SOURCES}/common/mididevice.cpp ${DTC_MIDI_SOURCES}/common/mididevice.h
        ${DTC_MIDI_SOURCES}/common/midienumerator.h
        ${DTC_MIDI_SOURCES}/common/midiinputdevice.cpp ${DTC_MIDI_SOURCES}/common/midiinputdevice.h
        ${DTC_MIDI_SOURCES}/common/midioutputdevice.cpp ${DTC_MIDI_SOURCES}/common/midioutputdevice.h
        ${DTC_MIDI_SOURCES}/common/midiplugin.cpp ${DTC_MIDI_SOURCES}/common/midiplugin.h
        ${DTC_MIDI_SOURCES}/common/midiprotocol.cpp ${DTC_MIDI_SOURCES}/common/midiprotocol.h
        ${DTC_MIDI_SOURCES}/common/mtcdecoder.cpp ${DTC_MIDI_SOURCES}/common/mtcdecoder.h
        ${DTC_MIDI_SOURCES}/common/miditemplate.cpp ${DTC_MIDI_SOURCES}/common/miditemplate.h
        ${DTC_MIDI_SOURCES}/common/midilinematch.cpp ${DTC_MIDI_SOURCES}/common/midilinematch.h
        ${DTC_MIDI_SOURCES}/win32/win32midiapi.h
        ${DTC_MIDI_SOURCES}/win32/win32midienumerator.cpp ${DTC_MIDI_SOURCES}/win32/win32midienumeratorprivate.h
        ${DTC_MIDI_SOURCES}/win32/win32midiinputdevice.cpp ${DTC_MIDI_SOURCES}/win32/win32midiinputdevice.h
        ${DTC_MIDI_SOURCES}/win32/win32midioutputdevice.cpp ${DTC_MIDI_SOURCES}/win32/win32midioutputdevice.h
        ../../plugins/interfaces/qlcioplugin.cpp ../../plugins/interfaces/qlcioplugin.h
        ../../engine/src/qlcfile.cpp ../../engine/src/qlcfile.h
    )
    target_include_directories(dtc_midiwin_test PRIVATE
        midiwin
        ${DTC_MIDI_SOURCES}/win32
        ${DTC_MIDI_SOURCES}/common
        ../../plugins/interfaces
        ../../engine/src
    )
    target_link_libraries(dtc_midiwin_test PRIVATE
        Qt${QT_MAJOR_VERSION}::Core
        Qt${QT_MAJOR_VERSION}::Gui
        Qt${QT_MAJOR_VERSION}::Widgets
        Qt${QT_MAJOR_VERSION}::Test
    )
endif()

# the MIDI plugin, when it is built (an APC connected here gets its LEDs ready)
if(TARGET midiplugin)
    target_compile_definitions(dtc_backend_test PRIVATE DTC_MIDI_PLUGIN="$<TARGET_FILE_DIR:midiplugin>")
endif()

target_link_libraries(dtc_test_backend PUBLIC
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Network
    Qt${QT_MAJOR_VERSION}::WebSockets
    Qt${QT_MAJOR_VERSION}::CorePrivate
    Qt${QT_MAJOR_VERSION}::GuiPrivate
    Qt${QT_MAJOR_VERSION}::Test
    qlcplusengine
)
# Parte 2 · 0.4: the queue of the toasts (qml/components/toastqueue.js) runs
# in a JavaScript engine of the test
target_link_libraries(dtc_test_backend PUBLIC Qt${QT_MAJOR_VERSION}::Qml)
# Parte 2 · 4 (w10a): the bars above the pages (StatusBanner, BarGuard) in an
# offscreen Qt Quick window, driven with the mouse and touch
target_link_libraries(dtc_test_backend PUBLIC Qt${QT_MAJOR_VERSION}::Quick)
# (GdtfShare: the saved password, DPAPI; PowerGuard: the power plan)
if(WIN32)
    target_link_libraries(dtc_test_backend PUBLIC crypt32 powrprof dnsapi)
endif()
set_target_properties(dtc_test_backend PROPERTIES AUTORCC ON)
target_link_libraries(dtc_backend_test PRIVATE dtc_test_backend)

# the pages as the user has them, driven with the mouse and the keys (in a
# program of its own: backend_test.cpp takes minutes to compile)
add_executable(dtc_pages_test pages_test.cpp)
target_compile_definitions(dtc_pages_test PRIVATE DTC_QML="${CMAKE_CURRENT_SOURCE_DIR}/../qml")
target_link_libraries(dtc_pages_test PRIVATE dtc_test_backend)

# the built-in manual (DtcCore::manualPage)
file(GLOB DTC_TEST_MANUAL_FILES CONFIGURE_DEPENDS
     "${CMAKE_SOURCE_DIR}/docs/manual/*.md" "${CMAKE_SOURCE_DIR}/docs/manual/*/*.md"
     "${CMAKE_SOURCE_DIR}/docs/manual/img/*.png")
qt_add_resources(dtc_backend_test "test_manual" PREFIX "/manual" BASE "${CMAKE_SOURCE_DIR}/docs/manual"
                 FILES ${DTC_TEST_MANUAL_FILES})
