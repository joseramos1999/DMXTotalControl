/*
  DMX Total Control
  midiwin_test.cpp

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

/*
 * Parte 2 · 4 (w8): the Windows MIDI plugin as it runs on the user's
 * computer (its enumerator, its devices, MidiPlugin), built here on a fake
 * winmm (fakewinmm.cpp): ports that come, go and are numbered anew, a
 * callback while a port closes, a close that fails, a SysEx that never
 * ends. A mistake here is a crash in the MIDI thread during a show; no test
 * here can reach a real MIDI device.
 */

#include <QtTest>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QSettings>
#include <QSemaphore>
#include <QPointer>
#include <atomic>
#include <memory>
#include <thread>
#include <type_traits>

#include "fakewinmm.h"
#include "midiplugin.h"
#include "mididevice.h"
#include "win32midienumeratorprivate.h"
#include "win32midiinputdevice.h"
#include "win32midioutputdevice.h"
#include "outputpatch.h"

namespace
{

/** The MIDI ports of the user's laptop (a Bluetooth pad paired, the APC
 *  mini mk2 plugged in), as winmm listed them */
const QStringList KEdcInputs = { "BT-MIDI-PAD", "APC mini mk2", "MIDIIN2 (APC mini mk2)" };
const QStringList KEdcOutputs = { "Microsoft GS Wavetable Synth", "BT-MIDI-PAD", "APC mini mk2",
                                  "MIDIOUT2 (APC mini mk2)" };
const QString KApc = QStringLiteral("APC mini mk2");
const QString KPad = QStringLiteral("BT-MIDI-PAD");
/** The instance ID the show saved for it (its USB port) */
const QString KApcUid = QStringLiteral("USB\\VID_09E8:PID_004F:MI_00\\A:7DCB32A:0:0000");

/** A note on (channel 1) as winmm gives it */
DWORD noteOn(int note, int velocity)
{
    return DWORD(0x90 | (note << 8) | (velocity << 16));
}

std::unique_ptr<MidiPlugin> newPlugin()
{
    auto plugin = std::make_unique<MidiPlugin>();
    plugin->init();
    return plugin;
}

void edcPorts()
{
    FakeWinmm::setInputNames(KEdcInputs);
    FakeWinmm::setOutputNames(KEdcOutputs);
}

/** As the program asks it (by name: the plugin interface has no such call) */
bool rescan(MidiPlugin *plugin, bool force)
{
    bool changed = false;
    const bool called = QMetaObject::invokeMethod(plugin, "rescanIfChanged", Q_RETURN_ARG(bool, changed),
                                                  Q_ARG(bool, force));
    return called && changed;
}

template <class Device>
Device *device(MidiPlugin *plugin, const QString &name)
{
    // (the devices in the plugin's lists: kept aside ones are not)
    const QList<Device*> all = plugin->findChildren<Device*>();
    const QStringList lines = std::is_same_v<Device, Win32MidiInputDevice> ? plugin->inputs() : plugin->outputs();
    MidiEnumeratorPrivate *d = plugin->findChild<MidiEnumeratorPrivate*>();
    for (Device *dev : all)
    {
        if (dev->name() == name && lines.contains(name) && d->keptAside().contains(dev) == false)
            return dev;
    }
    return nullptr;
}

Win32MidiInputDevice *input(MidiPlugin *plugin, const QString &name)
{
    return device<Win32MidiInputDevice>(plugin, name);
}

Win32MidiOutputDevice *output(MidiPlugin *plugin, const QString &name)
{
    return device<Win32MidiOutputDevice>(plugin, name);
}

QList<MidiDevice*> keptAside(MidiPlugin *plugin)
{
    return plugin->findChild<MidiEnumeratorPrivate*>()->keptAside();
}

/** The DLLs a program imports, read from its own file (its PE import table) */
QStringList importedDlls(const QString &path)
{
    QFile file(path);
    if (file.open(QIODevice::ReadOnly) == false)
        return {};
    const QByteArray pe = file.readAll();
    auto u16 = [&pe](qsizetype at) -> quint32 {
        return at >= 0 && at + 2 <= pe.size() ? quint32(uchar(pe[at]) | (uchar(pe[at + 1]) << 8)) : 0;
    };
    auto u32 = [&](qsizetype at) -> quint32 { return u16(at) | (u16(at + 2) << 16); };
    const qsizetype header = qsizetype(u32(0x3C));
    if (pe.mid(header, 4) != QByteArray("PE\0\0", 4))
        return {};
    const qsizetype coff = header + 4;
    const int sections = int(u16(coff + 2));
    const qsizetype optional = coff + 20;
    const qsizetype directories = optional + (u16(optional) == 0x20B ? 112 : 96);
    const quint32 importRva = u32(directories + 8);
    const qsizetype table = optional + qsizetype(u16(coff + 16));
    auto offsetOf = [&](quint32 rva) -> qsizetype {
        for (int i = 0; i < sections; i++)
        {
            const qsizetype s = table + i * 40;
            const quint32 start = u32(s + 12), size = qMax(u32(s + 8), u32(s + 16));
            if (rva >= start && rva < start + size)
                return qsizetype(rva - start + u32(s + 20));
        }
        return -1;
    };
    QStringList dlls;
    for (qsizetype d = offsetOf(importRva); d >= 0 && d + 20 <= pe.size(); d += 20)
    {
        const quint32 nameRva = u32(d + 12);
        const qsizetype name = nameRva != 0 ? offsetOf(nameRva) : -1;
        if (name < 0 || name >= pe.size())
            break;
        dlls << QString::fromLatin1(pe.constData() + name);
    }
    return dlls;
}

} // namespace

class MidiWin_Test : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    // the plugin here is on the fake: this program imports no winmm.dll
    // (nor SetupAPI), and the table in use is the fake's
    void noRealWinmm();
    // the names winmm lists, in order; UIDs from SetupAPI by which one of a
    // name; listing opens nothing
    void namesAndUids();
    // the same ports: no rescan, nothing emitted; asked (force): emitted,
    // nothing touched
    void unchangedRescanDoesNothing();
    // a port before them goes and comes back: the APC keeps its handle open
    // (no close, no open), its patch's open at the new number does nothing,
    // its values and LEDs follow its new number
    void renumberedPortsStayOpen();
    // the real list of the user's laptop and his show (input Line 0 and
    // feedback Line 1 saved, the pad absent then): opened by name the APC is
    // input 1 and output 2; nothing reaches the pad, also with the numbers
    // of the show or while the lines are numbered anew; a pad another
    // universe opened is refused to the APC's
    void edcWithBluetoothPad();
    // open for its universe: open (nothing opened or sent again: no template
    // again); for another: refused; closed only by its universe
    void openRules();
    // a line two patches have (a QLC+ show that patches one input into two
    // universes): its values go with any universe, as before; with one
    // patch again, with that patch's universe
    void sharedInputAnyUniverse();
    // the data, the LEDs and the settings of a universe reach only the port
    // that universe opened
    void onlyItsUniverse();
    // unplugged: closed and deleted; plugged again: a new device, closed
    void goneDeviceClosed();
    // unplugged and its close fails: kept aside, never deleted (a late call
    // does nothing); the port plugged again opens anew
    void goneDeviceCloseFails();
    // a winmm that doesn't wait for its own callback: closed while a value is
    // being delivered, the device is kept until it ends; the value queued
    // meanwhile is dropped
    void callbackWhileClosing();
    // a late call of winmm to a closed device does nothing
    void lateCallbackIgnored();
    // MIM_CLOSE (winmm closed it: its device went): the port counts as gone
    // at the next look, though still listed; offered again after a while,
    // when the list changed, or asked
    void mimCloseCountsAsGone();
    // a message winmm refuses: the port is lost (told from the event loop),
    // nothing more is written, it counts as gone
    void outputErrorCountsAsGone();
    // the same name on another device-interface path (re-seated between two
    // looks): gone; drivers that don't tell their path: never by that
    void otherInterfaceCountsAsGone();
    // a close that fails on a port still there: not open, doesn't open again,
    // gone at the next look, then back
    void closeFailsOnLivePort();
    // a SysEx that never ends: bounded wait (200 ms), a reset, its bytes kept
    // alive; the port that can't close is kept aside
    void sysexStillPlayingForever();
    // a SysEx winmm gives back only after a reset
    void sysexUntilReset();
    // SysEx in (a full frame of a timecode) still read; its buffers given back
    // and released when it closes
    void sysexInputBuffers();
    void sysexInputTold();
    // the plugin going closes every port
    void destructorClosesAll();
    // the hot plug slots look again without closing the ports open
    void hotplugSlotsKeepOpenPorts();
    // callbacks from winmm's thread all along while ports go, come, are
    // numbered anew and looked at again: no crash, values only from a port
    // open, with its universe
    void stressCallbacksAndRescans();

    // (w8fix) one invalid message (MIM_ERROR: a stray byte, a noisy cable,
    // a Bluetooth pad) on a port that works: only that message is dropped,
    // the port stays open, its next values pass
    void mimErrorKeepsPort();
    // a message refused as busy a moment (MIDIERR_NOTREADY) is no loss: the
    // port stays, the next ones go out
    void notReadyKeepsPort();
    // re-seated fast into the same USB port between two looks: the same
    // names and paths, its handles dead, no MIM_CLOSE. Windows' removal
    // message naming its device makes its ports gone at the next look; they
    // come back as new ports and open; a removal of another device: nothing
    void reseatRemovalNamesDevice();
    // its handles dead with its name still listed (a sleep, a hub): the next
    // LED refused takes its input with it (the same device), not only its
    // output: both come back together and open
    void refusedLedTakesInput();
    // two identical controllers (the same port name), the one away back
    // first in the list: every port of that name is left out a moment and
    // both come back together, each on its own port (never a healthy one
    // closed under its patch)
    void twinsComeBackTogether();
    // the lists change while a look reads them: no port of no name, and the
    // open APC neither closed nor lost (a port gone between the count and
    // the names; a port come between the names and the path of the APC)
    void listsChangingWhileRead();
    // its number taken by another port before a look gave it its new one: an
    // open (as «Buscar de nuevo» or «Preparar» do) never opens that other
    // port (never the pad as the APC's input, nor its LEDs to the pad); the
    // plugin asks for a look, then it opens at its number
    void openAtStaleNumberRefused();
    // a universe sends DMX to one MIDI port and its LEDs to a controller:
    // the ports numbered anew, its old DMX number now the controller's,
    // before the patches were told: no DMX to the controller; once told,
    // each its own
    void feedbackPortNeverGetsOldNumberData();
    // a MIDI clock: a beat on the first clock after a start, then each 24
    void clockBeats();
    void clockOut();

private:
    QTemporaryDir m_dir;
};

void MidiWin_Test::initTestCase()
{
    QVERIFY(m_dir.isValid());
    // the plugin's own folders (its MIDI templates) and its settings (the
    // devices save theirs by port name) in this test's folder: never the
    // user's
    qputenv("DTC_USER_FOLDER", QDir::toNativeSeparators(m_dir.filePath("user")).toLocal8Bit());
    QCoreApplication::setOrganizationName(QString("DMXTotalControlMidiWinTest-%1").arg(QCoreApplication::applicationPid()));
    QCoreApplication::setApplicationName("midiwin");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.filePath("settings"));
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, m_dir.filePath("system"));
}

void MidiWin_Test::init()
{
    FakeWinmm::reset();
    MidiEnumeratorPrivate::setLostHoldMs(3000);
}

void MidiWin_Test::cleanup()
{
    FakeWinmm::joinThreads();
    QCoreApplication::processEvents();
}

void MidiWin_Test::noRealWinmm()
{
    QVERIFY(&win32MidiApi() == &FakeWinmm::api());
    const QStringList dlls = importedDlls(QCoreApplication::applicationFilePath());
    QVERIFY2(dlls.contains("KERNEL32.dll", Qt::CaseInsensitive), qPrintable(dlls.join(", ")));
    QVERIFY2(dlls.contains("winmm.dll", Qt::CaseInsensitive) == false, qPrintable(dlls.join(", ")));
    QVERIFY2(dlls.contains("setupapi.dll", Qt::CaseInsensitive) == false, qPrintable(dlls.join(", ")));
}

void MidiWin_Test::namesAndUids()
{
    edcPorts();
    FakeWinmm::setInstanceIds({ { KApc, { KApcUid } }, { "Twin", { "USB\\TWIN:1", "USB\\TWIN:2" } } });
    auto plugin = newPlugin();
    QCOMPARE(plugin->inputs(), KEdcInputs);
    QCOMPARE(plugin->outputs(), KEdcOutputs);
    QCOMPARE(plugin->inputsUID().at(1), KApcUid);
    QCOMPARE(plugin->outputsUID().at(2), KApcUid);
    // (a port without its SetupAPI entry: its name)
    QCOMPARE(plugin->inputsUID().at(0), KPad);
    QCOMPARE(plugin->inputsUID().at(2), QString("MIDIIN2 (APC mini mk2)"));
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    QCOMPARE(FakeWinmm::openHandles(true) + FakeWinmm::openHandles(false), 0);

    // identical devices: each its own, in order; a third without one
    FakeWinmm::setInputNames({ "Twin", KApc, "Twin", "Twin" });
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(plugin->inputsUID(), QStringList({ "USB\\TWIN:1", KApcUid, "USB\\TWIN:2", "Twin:2" }));
}

void MidiWin_Test::unchangedRescanDoesNothing()
{
    edcPorts();
    auto plugin = newPlugin();
    QSignalSpy changed(plugin.get(), SIGNAL(configurationChanged()));
    const int queries = FakeWinmm::interfaceQueries();
    QCOMPARE(rescan(plugin.get(), false), false);
    QCOMPARE(changed.count(), 0);
    // (no port open: no path asked)
    QCOMPARE(FakeWinmm::interfaceQueries(), queries);
    // asked: emitted once, still nothing changed
    QCOMPARE(rescan(plugin.get(), true), false);
    QCOMPARE(changed.count(), 1);
    QVERIFY(FakeWinmm::takeLog().isEmpty());
}

void MidiWin_Test::renumberedPortsStayOpen()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openOutput(2, 0));
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "openin 1 APC mini mk2", "openout 2 APC mini mk2" }));
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    QPointer<Win32MidiOutputDevice> apcOut = output(plugin.get(), KApc);
    QVERIFY(apcIn && apcOut);
    QSignalSpy changed(plugin.get(), SIGNAL(configurationChanged()));
    QSignalSpy values(plugin.get(), SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)));

    // the pad goes: everything after it gets another number
    FakeWinmm::setInputNames({ KApc, "MIDIIN2 (APC mini mk2)" });
    FakeWinmm::setOutputNames({ "Microsoft GS Wavetable Synth", KApc, "MIDIOUT2 (APC mini mk2)" });
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(plugin->inputs(), QStringList({ KApc, "MIDIIN2 (APC mini mk2)" }));
    // the same objects, open, on their handles: nothing closed or opened
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    QCOMPARE(input(plugin.get(), KApc), apcIn.data());
    QVERIFY(apcIn->isOpen() && apcOut->isOpen());
    QCOMPARE(apcIn->id(), 0u);
    QCOMPARE(apcOut->id(), 1u);
    // its patches open it at its new number: nothing happens, it is open
    QVERIFY(plugin->openInput(0, 0));
    QVERIFY(plugin->openOutput(1, 0));
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    QCOMPARE(FakeWinmm::openHandles(true, KApc), 1);

    // its values (from winmm's thread) with its universe and its new line
    QVERIFY(FakeWinmm::sendInput(KApc, noteOn(0x30, 0x7F)));
    QTRY_COMPARE_WITH_TIMEOUT(values.count(), 1, 3000);
    QCOMPARE(values.first().at(0).toUInt(), 0u);
    QCOMPARE(values.first().at(1).toUInt(), 0u);
    // its LEDs on its new number
    plugin->sendFeedBack(0, 1, 128 + 0x30, 255, QVariant());
    const QStringList log = FakeWinmm::takeLog();
    QCOMPARE(log.size(), 1);
    QVERIFY2(log.first().startsWith("short 2 APC mini mk2 9030"), qPrintable(log.join(", ")));

    // the pad back: the APC at its first numbers, still the same handles
    edcPorts();
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(plugin->inputs(), KEdcInputs);
    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openOutput(2, 0));
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    QCOMPARE(apcIn->id(), 1u);
    QCOMPARE(apcOut->id(), 2u);
    // (the pad's new ports: new devices, closed)
    QVERIFY(input(plugin.get(), KPad) != nullptr && input(plugin.get(), KPad)->isOpen() == false);
}

void MidiWin_Test::edcWithBluetoothPad()
{
    // EDC.qxw saved the APC as Input Line 0 and Feedback Line 1 when the pad
    // wasn't paired: by number those are the pad's input and the pad's
    // output now. By name (the engine, backend_test edcWithBluetoothPad)
    // the patches ask for input 1 and output 2
    edcPorts();
    FakeWinmm::setInstanceIds({ { KApc, { KApcUid } } });
    auto plugin = newPlugin();
    QCOMPARE(plugin->inputs().indexOf(KApc), 1);
    QCOMPARE(plugin->outputs().indexOf(KApc), 2);
    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openOutput(2, 0));
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "openin 1 APC mini mk2", "openout 2 APC mini mk2" }));
    plugin->setParameter(0, 1, QLCIOPlugin::Input, "midichannel", 0);

    // its LEDs to the APC only; the number the show saved (1, the pad's
    // output, never opened) gets nothing, LEDs or data
    plugin->sendFeedBack(0, 2, 128 + 0x38, 255, QVariant());
    QStringList log = FakeWinmm::takeLog();
    QCOMPARE(log.size(), 1);
    QVERIFY(log.first().startsWith("short 2 APC mini mk2 "));
    plugin->sendFeedBack(0, 1, 128 + 0x38, 255, QVariant());
    plugin->writeUniverse(0, 1, QByteArray(16, char(200)), true);
    plugin->setParameter(0, 1, QLCIOPlugin::Output, KPluginSendSysEx, QByteArray::fromHex("F0477F4F62000100F7"));
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    QCOMPARE(FakeWinmm::openHandles(true, KPad) + FakeWinmm::openHandles(false, KPad), 0);
    // (the pad's values: no handle open on it, nothing can come)
    QVERIFY(FakeWinmm::sendInput(KPad, noteOn(1, 100)) == false);

    // the pad goes and comes back during the show: between the rescan and
    // the reconnect of the patches, a write with an old number never reaches
    // another port
    FakeWinmm::setInputNames({ KApc, "MIDIIN2 (APC mini mk2)" });
    FakeWinmm::setOutputNames({ "Microsoft GS Wavetable Synth", KApc, "MIDIOUT2 (APC mini mk2)" });
    QVERIFY(rescan(plugin.get(), false));
    plugin->sendFeedBack(0, 2, 128 + 0x38, 255, QVariant());
    plugin->writeUniverse(0, 2, QByteArray(16, char(200)), true);
    QVERIFY2(FakeWinmm::takeLog().isEmpty(), "MIDIOUT2 got the APC's LEDs");
    QVERIFY(plugin->openInput(0, 0) && plugin->openOutput(1, 0));
    edcPorts();
    QVERIFY(rescan(plugin.get(), false));
    plugin->sendFeedBack(0, 1, 128 + 0x38, 255, QVariant());
    QVERIFY2(FakeWinmm::takeLog().isEmpty(), "the pad got the APC's LEDs");
    QVERIFY(plugin->openInput(1, 0) && plugin->openOutput(2, 0));
    QVERIFY(FakeWinmm::takeLog().isEmpty());

    // the pad used by another universe: the APC's universe never gets it,
    // nor its values (they come with the pad's universe)
    QVERIFY(plugin->openInput(0, 3));
    QVERIFY(plugin->openOutput(1, 3));
    FakeWinmm::takeLog();
    QVERIFY(plugin->openInput(0, 0) == false);
    QVERIFY(plugin->openOutput(1, 0) == false);
    plugin->sendFeedBack(0, 1, 128 + 0x38, 255, QVariant());
    plugin->closeInput(0, 0);
    plugin->closeOutput(1, 0);
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    QSignalSpy values(plugin.get(), SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)));
    QVERIFY(FakeWinmm::sendInput(KPad, noteOn(1, 100)));
    QVERIFY(FakeWinmm::sendInput(KApc, noteOn(2, 100)));
    QTRY_COMPARE_WITH_TIMEOUT(values.count(), 2, 3000);
    QCOMPARE(values.at(0).at(0).toUInt(), 3u);
    QCOMPARE(values.at(0).at(1).toUInt(), 0u);
    QCOMPARE(values.at(1).at(0).toUInt(), 0u);
    QCOMPARE(values.at(1).at(1).toUInt(), 1u);
}

void MidiWin_Test::openRules()
{
    edcPorts();
    auto plugin = newPlugin();
    MidiTemplate *templ = new MidiTemplate();
    templ->setName("Session");
    templ->setInitMessage(QByteArray::fromHex("F0477F4F62000100F7"));
    QVERIFY(plugin->addMidiTemplate(templ));
    output(plugin.get(), KApc)->setMidiTemplateName("Session");

    // closed: opened, with its template
    QVERIFY(plugin->openOutput(2, 0));
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "openout 2 APC mini mk2", "sysex 2 APC mini mk2 F0477F4F62000100F7" }));
    // open for that universe: open, nothing opened or sent again
    QVERIFY(plugin->openOutput(2, 0));
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    // for another one: no
    QVERIFY(plugin->openOutput(2, 1) == false);
    plugin->closeOutput(2, 1);
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    QVERIFY(output(plugin.get(), KApc)->isOpen());
    plugin->closeOutput(2, 0);
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "closeout 2 APC mini mk2" }));
    QCOMPARE(output(plugin.get(), KApc)->openUniverse(), UINT_MAX);

    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openInput(1, 1) == false);
    plugin->closeInput(1, 1);
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "openin 1 APC mini mk2" }));
    QCOMPARE(input(plugin.get(), KApc)->openUniverse(), 0u);
    plugin->closeInput(1, 0);
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "closein 1 APC mini mk2" }));
    // closed by its universe: another one can have it now
    QVERIFY(plugin->openInput(1, 1));
    QCOMPARE(input(plugin.get(), KApc)->openUniverse(), 1u);

    // a port another program holds: it doesn't open (the real result)
    FakeWinmm::setBusy({ KPad });
    QVERIFY(plugin->openInput(0, 2) == false);
    QVERIFY(plugin->openOutput(1, 2) == false);
    QCOMPARE(output(plugin.get(), KPad)->openUniverse(), UINT_MAX);
    // (its universe's settings are kept for the show all the same)
    plugin->setParameter(2, 0, QLCIOPlugin::Input, "midichannel", 15);
    QCOMPARE(plugin->getParameters(2, 0, QLCIOPlugin::Input).value("midichannel").toInt(), 15);
    QCOMPARE(input(plugin.get(), KPad)->midiChannel(), 0);
    FakeWinmm::setBusy({});
    QVERIFY(plugin->openInput(0, 2));
    plugin->setParameter(2, 0, QLCIOPlugin::Input, "midichannel", 15);
    QCOMPARE(input(plugin.get(), KPad)->midiChannel(), 15);
}

void MidiWin_Test::clockOut()
{
    // the bytes of a MIDI clock: to the port its universe opened, only
    edcPorts();
    auto plugin = newPlugin();
    const auto send = [&plugin](quint32 universe, int message) {
        return QMetaObject::invokeMethod(plugin.get(), "sendRealtime", Qt::DirectConnection,
                                         Q_ARG(quint32, universe), Q_ARG(int, message));
    };
    QVERIFY(send(3, 0xF8));
    QVERIFY(plugin->openOutput(1, 3));
    FakeWinmm::takeLog();
    QVERIFY(send(3, 0xFA) && send(3, 0xF8) && send(4, 0xF8));
    const QStringList log = FakeWinmm::takeLog().filter("short");
    QCOMPARE(log.size(), 2);
    QVERIFY2(log.first().endsWith(" fa0000", Qt::CaseInsensitive) && log.last().endsWith(" f80000", Qt::CaseInsensitive), qPrintable(log.join(", ")));
    plugin->closeOutput(1, 3);
    FakeWinmm::takeLog();
    QVERIFY(send(3, 0xF8));
    QVERIFY(FakeWinmm::takeLog().isEmpty());
}

void MidiWin_Test::clockBeats()
{
    edcPorts();
    auto plugin = newPlugin();
    QSignalSpy values(plugin.get(), SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)));
    QVERIFY(plugin->openInput(1, 0));
    // the beats that came before a note sent after $clocks
    int note = 0;
    const auto beatsAfter = [&](int clocks) {
        for (int i = 0; i < clocks; i++)
            FakeWinmm::sendInput(KApc, 0xF8);
        const quint32 channel = quint32(128 + ++note);
        FakeWinmm::sendInput(KApc, noteOn(note, 0x7F));
        const auto count = [&](const std::function<bool(const QList<QVariant> &)> &is) {
            return int(std::count_if(values.cbegin(), values.cend(), is));
        };
        if (QTest::qWaitFor([&]() { return count([&](const QList<QVariant> &v) { return v.at(2).toUInt() == channel; }) > 0; }, 3000) == false)
            return -1;
        return count([](const QList<QVariant> &v) { return v.at(4).toString() == "beat" && v.at(3).toInt() > 0; });
    };
    FakeWinmm::sendInput(KApc, 0xFA);
    QCOMPARE(beatsAfter(0), 0);
    QCOMPARE(beatsAfter(1), 1);
    QCOMPARE(beatsAfter(23), 1);
    QCOMPARE(beatsAfter(1), 2);
    QCOMPARE(beatsAfter(48), 4);
    // a start in the middle: its first clock again
    QCOMPARE(beatsAfter(10), 4);
    FakeWinmm::sendInput(KApc, 0xFA);
    QCOMPARE(beatsAfter(1), 5);
    QCOMPARE(beatsAfter(23), 5);
    QCOMPARE(beatsAfter(1), 6);
}

void MidiWin_Test::sharedInputAnyUniverse()
{
    edcPorts();
    auto plugin = newPlugin();
    QSignalSpy values(plugin.get(), SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)));
    QVERIFY(plugin->openInput(1, 0));
    // (the second patch: refused, the port stays universe 0's)
    QVERIFY(plugin->openInput(1, 4) == false);
    QCOMPARE(input(plugin.get(), KApc)->openUniverse(), 0u);
    QVERIFY(FakeWinmm::sendInput(KApc, noteOn(0x30, 0x7F)));
    QTRY_COMPARE_WITH_TIMEOUT(values.count(), 1, 3000);
    QCOMPARE(values.last().at(0).toUInt(), UINT_MAX);
    QCOMPARE(values.last().at(1).toUInt(), 1u);
    // the second one closed (nothing closed for it): universe 0's again
    plugin->closeInput(1, 4);
    QVERIFY(input(plugin.get(), KApc)->isOpen());
    QVERIFY(FakeWinmm::sendInput(KApc, noteOn(0x31, 0x7F)));
    QTRY_COMPARE_WITH_TIMEOUT(values.count(), 2, 3000);
    QCOMPARE(values.last().at(0).toUInt(), 0u);
}

void MidiWin_Test::onlyItsUniverse()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openOutput(2, 0));
    FakeWinmm::takeLog();
    // data of universe 1 to the line universe 0 opened: nothing
    plugin->writeUniverse(1, 2, QByteArray(4, char(255)), true);
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    plugin->writeUniverse(0, 2, QByteArray(4, char(255)), true);
    QCOMPARE(FakeWinmm::takeLog().size(), 4);

    // a setting of another universe doesn't reach it (a note off stays one)
    plugin->setParameter(1, 2, QLCIOPlugin::Output, "MIDISendNoteOff", false);
    plugin->sendFeedBack(0, 2, 128 + 5, 0, QVariant());
    QStringList log = FakeWinmm::takeLog();
    QVERIFY2(log.size() == 1 && log.first().startsWith("short 2 APC mini mk2 8005"), qPrintable(log.join(", ")));
    plugin->setParameter(0, 2, QLCIOPlugin::Output, "MIDISendNoteOff", false);
    plugin->sendFeedBack(0, 2, 128 + 5, 0, QVariant());
    log = FakeWinmm::takeLog();
    QVERIFY2(log.size() == 1 && log.first() == "short 2 APC mini mk2 900500", qPrintable(log.join(", ")));
    // nor its LEDs or SysEx
    plugin->sendFeedBack(1, 2, 128 + 5, 255, QVariant());
    plugin->setParameter(1, 2, QLCIOPlugin::Output, KPluginSendSysEx, QByteArray::fromHex("F07EF7"));
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    plugin->setParameter(0, 2, QLCIOPlugin::Output, KPluginSendSysEx, QByteArray::fromHex("F07EF7"));
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "sysex 2 APC mini mk2 F07EF7" }));
    // (a SysEx is never kept as a setting)
    QVERIFY(plugin->getParameters(0, 2, QLCIOPlugin::Output).contains(KPluginSendSysEx) == false);
}

void MidiWin_Test::goneDeviceClosed()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openOutput(2, 0));
    FakeWinmm::takeLog();
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    QPointer<Win32MidiOutputDevice> apcOut = output(plugin.get(), KApc);

    // unplugged (its two ports each way go)
    FakeWinmm::setInputNames({ KPad });
    FakeWinmm::setOutputNames({ "Microsoft GS Wavetable Synth", KPad });
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(plugin->inputs(), QStringList({ KPad }));
    const QStringList log = FakeWinmm::takeLog();
    QVERIFY2(log.contains("closein 1 APC mini mk2") && log.contains("closeout 2 APC mini mk2"), qPrintable(log.join(", ")));
    QVERIFY(apcIn.isNull() && apcOut.isNull());
    QCOMPARE(FakeWinmm::openHandles(true) + FakeWinmm::openHandles(false), 0);
    QVERIFY(keptAside(plugin.get()).isEmpty());

    // plugged again (the same USB port): new devices, closed; they open
    edcPorts();
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(input(plugin.get(), KApc) != nullptr && input(plugin.get(), KApc)->isOpen() == false);
    QVERIFY(plugin->openInput(1, 0));
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "openin 1 APC mini mk2" }));
}

void MidiWin_Test::goneDeviceCloseFails()
{
    edcPorts();
    FakeWinmm::setDeadCloseFails(true);
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openOutput(2, 0));
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    QPointer<Win32MidiOutputDevice> apcOut = output(plugin.get(), KApc);
    const DWORD_PTR instance = FakeWinmm::lastInstance(KApc);
    QCOMPARE(instance, DWORD_PTR(apcIn.data()));

    FakeWinmm::setInputNames({ KPad });
    FakeWinmm::setOutputNames({ "Microsoft GS Wavetable Synth", KPad });
    QVERIFY(rescan(plugin.get(), false));
    // its handles may still call it: kept, out of the lists
    QVERIFY(apcIn && apcOut);
    QCOMPARE(keptAside(plugin.get()).size(), 2);
    QVERIFY(apcIn->closeFailed() && apcOut->closeFailed());
    QVERIFY(apcIn->isOpen() == false);
    QCOMPARE(plugin->inputs(), QStringList({ KPad }));
    // a call of winmm after that: nothing (and no crash)
    QSignalSpy values(plugin.get(), SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)));
    QVERIFY(FakeWinmm::callLate(instance, MIM_DATA, noteOn(0x30, 0x7F)));
    QCoreApplication::processEvents();
    QCOMPARE(values.count(), 0);

    // plugged again: a new device opens (the dead handle doesn't hold it)
    edcPorts();
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(input(plugin.get(), KApc) != apcIn.data());
    QVERIFY(plugin->openInput(1, 0));

    // the plugin going: closed again, still failing: never deleted
    plugin.reset();
    QVERIFY(apcIn && apcOut);
    FakeWinmm::setDeadCloseFails(false);
    delete apcIn.data();
    delete apcOut.data();
    QCOMPARE(FakeWinmm::openHandles(true) + FakeWinmm::openHandles(false), 0);
}

void MidiWin_Test::callbackWhileClosing()
{
    edcPorts();
    FakeWinmm::setCloseWaitsForCallbacks(false);
    FakeWinmm::setRealSleep(true);
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    QSignalSpy values(plugin.get(), SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)));

    // a value being delivered (winmm's thread, held inside the callback)
    QSemaphore entered, release;
    // (whatever happens, the thread ends before the semaphores do)
    auto unblock = qScopeGuard([&release]() {
        release.release();
        FakeWinmm::joinThreads();
    });
    connect(apcIn.data(), &MidiInputDevice::valueChanged, apcIn.data(),
            [&entered, &release]() {
                entered.release();
                release.acquire();
            }, Qt::DirectConnection);
    QVERIFY(FakeWinmm::sendInputAsync(KApc, noteOn(0x30, 0x7F)));
    QVERIFY(entered.tryAcquire(1, 5000));

    // closed meanwhile: winmm returns at once, the callback still runs
    plugin->closeInput(1, 0);
    QVERIFY(apcIn->isOpen() == false);
    QVERIFY(apcIn->closeFailed());
    QVERIFY(apcIn->isLost());
    // the next look puts it aside, never deletes it
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(apcIn);
    QVERIFY(keptAside(plugin.get()).contains(apcIn.data()));
    QVERIFY(plugin->inputs().contains(KApc) == false);

    release.release();
    FakeWinmm::joinThreads();
    QVERIFY(apcIn->closeFailed() == false);
    // the value queued before it closed: dropped
    QCoreApplication::processEvents();
    QCOMPARE(values.count(), 0);
    // (once the callback ended, the plugin going deletes it)
    plugin.reset();
    QVERIFY(apcIn.isNull());
}

void MidiWin_Test::lateCallbackIgnored()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    Win32MidiInputDevice *apcIn = input(plugin.get(), KApc);
    const DWORD_PTR instance = FakeWinmm::lastInstance(KApc);
    plugin->closeInput(1, 0);
    QSignalSpy values(plugin.get(), SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)));
    QSignalSpy lost(plugin.get(), SIGNAL(deviceLost()));
    QVERIFY(FakeWinmm::callLate(instance, MIM_DATA, noteOn(0x30, 0x7F)));
    QVERIFY(FakeWinmm::callLate(instance, MIM_CLOSE, 0));
    QCoreApplication::processEvents();
    QCOMPARE(values.count(), 0);
    QCOMPARE(lost.count(), 0);
    QVERIFY(apcIn->isLost() == false);
    // (its own close says MIM_CLOSE too: never a loss)
    QVERIFY(plugin->openInput(1, 0));
    plugin->closeInput(1, 0);
    QCoreApplication::processEvents();
    QCOMPARE(lost.count(), 0);
}

void MidiWin_Test::mimCloseCountsAsGone()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    QSignalSpy lost(plugin.get(), SIGNAL(deviceLost()));
    FakeWinmm::takeLog();

    // winmm closes it (its device went), still listed a moment
    FakeWinmm::killHandles("usb#APC mini mk2#0", true);
    QTRY_COMPARE_WITH_TIMEOUT(lost.count(), 1, 3000);
    QVERIFY(apcIn->isLost());
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(plugin->inputs(), QStringList({ KPad, "MIDIIN2 (APC mini mk2)" }));
    QVERIFY(apcIn.isNull());
    QVERIFY(FakeWinmm::takeLog().contains("closein 1 APC mini mk2"));
    // still listed, the same list: not offered again yet
    QCOMPARE(rescan(plugin.get(), false), false);
    QCOMPARE(plugin->inputs().contains(KApc), false);
    // after a while: a new device, it opens (the dead handle holds nothing)
    MidiEnumeratorPrivate::setLostHoldMs(0);
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(plugin->inputs(), KEdcInputs);
    QVERIFY(plugin->openInput(1, 0));

    // asked («Buscar de nuevo»): at once
    MidiEnumeratorPrivate::setLostHoldMs(60000);
    FakeWinmm::killHandles("usb#APC mini mk2#0", true);
    QTRY_COMPARE_WITH_TIMEOUT(lost.count(), 2, 3000);
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(plugin->inputs().contains(KApc) == false);
    QVERIFY(rescan(plugin.get(), true));
    QVERIFY(plugin->inputs().contains(KApc));
    QVERIFY(plugin->openInput(1, 0));

    // the list changed (it went from it and came back): at once
    FakeWinmm::killHandles("usb#APC mini mk2#0", true);
    QTRY_COMPARE_WITH_TIMEOUT(lost.count(), 3, 3000);
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(plugin->inputs().contains(KApc) == false);
    FakeWinmm::setInputNames({ KPad, "MIDIIN2 (APC mini mk2)" });
    QCOMPARE(rescan(plugin.get(), false), false);
    edcPorts();
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(plugin->inputs(), KEdcInputs);
}

void MidiWin_Test::outputErrorCountsAsGone()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openOutput(2, 0));
    QPointer<Win32MidiOutputDevice> apcOut = output(plugin.get(), KApc);
    QSignalSpy lost(plugin.get(), SIGNAL(deviceLost()));
    FakeWinmm::takeLog();

    // its handle died, the port still listed (a sleep, a hub): the next LED
    // is refused
    FakeWinmm::killHandles("usb#APC mini mk2#0", false);
    plugin->sendFeedBack(0, 2, 128 + 5, 255, QVariant());
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "refused 2 APC mini mk2" }));
    // (told later, from the event loop: never inside the write that saw it,
    // where a listener that looks again would delete the port under it)
    QCOMPARE(lost.count(), 0);
    QTRY_COMPARE_WITH_TIMEOUT(lost.count(), 1, 3000);
    // nothing more is written to it
    plugin->sendFeedBack(0, 2, 128 + 6, 255, QVariant());
    plugin->writeUniverse(0, 2, QByteArray(4, char(9)), true);
    plugin->setParameter(0, 2, QLCIOPlugin::Output, KPluginSendSysEx, QByteArray::fromHex("F07EF7"));
    QVERIFY(FakeWinmm::takeLog().isEmpty());
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(plugin->outputs().contains(KApc) == false);
    QVERIFY(apcOut.isNull());
    QCOMPARE(lost.count(), 1);
}

void MidiWin_Test::otherInterfaceCountsAsGone()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openOutput(2, 0));
    QVERIFY(input(plugin.get(), KApc)->openedInterface().isEmpty() == false);
    FakeWinmm::takeLog();

    // re-seated in another USB port between two looks: the same names, in
    // the same places, another device (no message was missed)
    QList<FakeWinmm::Port> ins = FakeWinmm::inputs(), outs = FakeWinmm::outputs();
    ins[1].path = "usb#APC mini mk2#other";
    outs[2].path = "usb#APC mini mk2#other";
    FakeWinmm::setInputs(ins);
    FakeWinmm::setOutputs(outs);
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(plugin->inputs().contains(KApc) == false);
    QVERIFY(plugin->outputs().contains(KApc) == false);
    QVERIFY(rescan(plugin.get(), true));
    QVERIFY(plugin->openInput(1, 0) && plugin->openOutput(2, 0));
    QCOMPARE(input(plugin.get(), KApc)->openedInterface(), QString("usb#APC mini mk2#other"));

    // drivers that don't tell their path: never gone by that
    FakeWinmm::setNoInterface(true);
    ins[1].path = "usb#APC mini mk2#third";
    FakeWinmm::setInputs(ins);
    QCOMPARE(rescan(plugin.get(), false), false);
}

void MidiWin_Test::closeFailsOnLivePort()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    FakeWinmm::setCloseFails(true, 1);
    plugin->closeInput(1, 0);
    QVERIFY(apcIn->closeFailed());
    QVERIFY(apcIn->isOpen() == false);
    // it doesn't open again (its handle still holds the port)
    QVERIFY(plugin->openInput(1, 0) == false);
    QCOMPARE(FakeWinmm::openHandles(true, KApc), 1);
    // gone at the next look: closed then (it works now), deleted
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(apcIn.isNull());
    QVERIFY(plugin->inputs().contains(KApc) == false);
    QCOMPARE(FakeWinmm::openHandles(true, KApc), 0);
    QVERIFY(rescan(plugin.get(), true));
    QVERIFY(plugin->openInput(1, 0));
}

void MidiWin_Test::sysexStillPlayingForever()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openOutput(2, 0));
    QPointer<Win32MidiOutputDevice> apcOut = output(plugin.get(), KApc);
    FakeWinmm::takeLog();
    FakeWinmm::setSysExMode(FakeWinmm::SysExForever);
    const int sleeps = FakeWinmm::sleeps(), unprepares = FakeWinmm::outUnprepares();

    QElapsedTimer timer;
    timer.start();
    plugin->setParameter(0, 2, QLCIOPlugin::Output, KPluginSendSysEx, QByteArray::fromHex("F0477F4F62000100F7"));
    QVERIFY(timer.elapsed() < 3000);
    // 200 ms at most, a reset, once more; its bytes kept alive
    QCOMPARE(FakeWinmm::sleeps() - sleeps, 200);
    QCOMPARE(FakeWinmm::outUnprepares() - unprepares, 202);
    QCOMPARE(FakeWinmm::outResets(), 1);
    QCOMPARE(apcOut->heldMessages(), 1);
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "sysex 2 APC mini mk2 F0477F4F62000100F7", "resetout 2 APC mini mk2" }));

    // it can't close while winmm has it: kept aside, its bytes alive
    plugin->closeOutput(2, 0);
    QVERIFY(apcOut->closeFailed());
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(apcOut);
    QVERIFY(keptAside(plugin.get()).contains(apcOut.data()));
    QCOMPARE(apcOut->heldMessages(), 1);

    // winmm gives it back at last: the plugin going closes and deletes it
    FakeWinmm::setSysExMode(FakeWinmm::SysExUntilReset);
    plugin.reset();
    QVERIFY(apcOut.isNull());
    QCOMPARE(FakeWinmm::openHandles(false), 0);
}

void MidiWin_Test::sysexUntilReset()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openOutput(2, 0));
    FakeWinmm::setSysExMode(FakeWinmm::SysExUntilReset);
    plugin->setParameter(0, 2, QLCIOPlugin::Output, KPluginSendSysEx, QByteArray::fromHex("F07EF7"));
    QCOMPARE(output(plugin.get(), KApc)->heldMessages(), 0);
    QCOMPARE(FakeWinmm::outResets(), 1);
    // (one that ends at once: no wait)
    FakeWinmm::setSysExMode(FakeWinmm::SysExDone);
    const int sleeps = FakeWinmm::sleeps();
    plugin->setParameter(0, 2, QLCIOPlugin::Output, KPluginSendSysEx, QByteArray::fromHex("F07EF7"));
    QCOMPARE(FakeWinmm::sleeps(), sleeps);
    plugin->closeOutput(2, 0);
    QCOMPARE(FakeWinmm::openHandles(false), 0);
}

void MidiWin_Test::sysexInputBuffers()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QSignalSpy values(plugin.get(), SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)));
    // a full frame of a MIDI timecode (01:02:03:04 at 25 fps)
    QVERIFY(FakeWinmm::sendInputSysEx(KApc, QByteArray::fromHex("F07F7F010121020304F7")));
    QTRY_VERIFY_WITH_TIMEOUT(values.count() >= 1, 3000);
    QVERIFY(values.last().at(4).toString().startsWith("mtc:"));
    // its buffer went back for the next one: a second frame is read too
    QVERIFY(FakeWinmm::sendInputSysEx(KApc, QByteArray::fromHex("F07F7F010121020305F7")));
    QTRY_VERIFY_WITH_TIMEOUT(values.count() >= 2, 3000);
    // closed: its buffers came back, and it closed
    plugin->closeInput(1, 0);
    QCOMPARE(FakeWinmm::openHandles(true), 0);
}

void MidiWin_Test::sysexInputTold()
{
    // what a controller answers, whole, with the universe and the line of its
    // port, in the thread of the program
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 3));
    QSignalSpy told(plugin.get(), SIGNAL(sysExReceived(quint32,quint32,QByteArray)));
    QVERIFY(told.isValid());
    bool here = false;
    connect(plugin.get(), &MidiPlugin::sysExReceived, plugin.get(),
            [&here]() { here = QThread::currentThread() == qApp->thread(); }, Qt::DirectConnection);
    const QByteArray answer = QByteArray::fromHex("F000320108000000007F01F7");
    QVERIFY(FakeWinmm::sendInputSysEx(KApc, answer));
    QTRY_COMPARE_WITH_TIMEOUT(told.count(), 1, 3000);
    QCOMPARE(told.at(0).at(0).toUInt(), 3u);
    QCOMPARE(told.at(0).at(1).toUInt(), 1u);
    QCOMPARE(told.at(0).at(2).toByteArray().toHex(), answer.toHex());
    QVERIFY(here);
    // opened again for another universe: told once, with that one
    plugin->closeInput(1, 3);
    QVERIFY(plugin->openInput(1, 4));
    QVERIFY(FakeWinmm::sendInputSysEx(KApc, answer));
    QTRY_COMPARE_WITH_TIMEOUT(told.count(), 2, 3000);
    QTest::qWait(50);
    QCOMPARE(told.count(), 2);
    QCOMPARE(told.at(1).at(0).toUInt(), 4u);
}

void MidiWin_Test::destructorClosesAll()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(0, 1));
    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openOutput(1, 1));
    QVERIFY(plugin->openOutput(2, 0));
    QCOMPARE(FakeWinmm::openHandles(true) + FakeWinmm::openHandles(false), 4);
    plugin.reset();
    QCOMPARE(FakeWinmm::openHandles(true) + FakeWinmm::openHandles(false), 0);
}

void MidiWin_Test::hotplugSlotsKeepOpenPorts()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    FakeWinmm::takeLog();
    QSignalSpy changed(plugin.get(), SIGNAL(configurationChanged()));
    // another USB device (the DMX interface): the same ports, nothing
    plugin->slotDeviceAdded(0x0403, 0x6001);
    QCOMPARE(changed.count(), 0);
    // the pad gone: the APC still open, at its new number
    FakeWinmm::setInputNames({ KApc });
    plugin->slotDeviceRemoved(0x0403, 0x6001);
    QCOMPARE(changed.count(), 1);
    QVERIFY(apcIn && apcIn->isOpen());
    QVERIFY(FakeWinmm::takeLog().isEmpty());
}

void MidiWin_Test::stressCallbacksAndRescans()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QList<QVariantList> values;
    connect(plugin.get(), &QLCIOPlugin::valueChanged, plugin.get(),
            [&values](quint32 universe, quint32 line, quint32 channel, uchar value, const QString &key) {
                values.append({ universe, line, channel, value, key });
            });

    std::atomic<bool> stop(false);
    std::atomic<int> sent(0);
    // (at most so many values per round: the values queued to this thread
    // stay few, whatever the load of the computer; without it they piled up
    // faster than they were taken and a busy run took minutes)
    std::atomic<int> allowance(0);
    std::thread winmm([&stop, &sent, &allowance]() {
        while (stop.load() == false)
        {
            int left = allowance.load();
            if (left > 0 && allowance.compare_exchange_weak(left, left - 1))
            {
                if (FakeWinmm::sendInputHere(KApc, noteOn(0x30, 0x7F)))
                    sent++;
            }
            std::this_thread::yield();
        }
    });
    auto end = qScopeGuard([&stop, &winmm]() {
        stop = true;
        if (winmm.joinable())
            winmm.join();
    });
    for (int i = 0; i < 300; i++)
    {
        allowance.store(100);
        // the pad comes and goes (the APC renumbered), now and then the APC
        // unplugged and plugged back; its patch opens it at its number
        if (i % 50 == 25)
        {
            FakeWinmm::setInputNames({ KPad });
            rescan(plugin.get(), false);
            QCoreApplication::processEvents();
        }
        FakeWinmm::setInputNames(i % 2 ? QStringList({ KApc, "MIDIIN2 (APC mini mk2)" }) : KEdcInputs);
        rescan(plugin.get(), false);
        const int line = int(plugin->inputs().indexOf(KApc));
        QVERIFY(line >= 0);
        plugin->openInput(quint32(line), 0);
        QCoreApplication::processEvents();
    }
    end.dismiss();
    stop = true;
    winmm.join();
    QCoreApplication::processEvents();
    QVERIFY(sent.load() > 0);
    for (const QVariantList &v : std::as_const(values))
        QCOMPARE(v.at(0).toUInt(), 0u);
    plugin.reset();
    QCOMPARE(FakeWinmm::openHandles(true), 0);
}

void MidiWin_Test::mimErrorKeepsPort()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    QSignalSpy lost(plugin.get(), SIGNAL(deviceLost()));
    QSignalSpy values(plugin.get(), SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)));
    FakeWinmm::takeLog();

    // an invalid message (a data byte without its status), from winmm's thread
    const DWORD_PTR instance = FakeWinmm::lastInstance(KApc);
    std::thread winmm([instance]() { FakeWinmm::callLate(instance, MIM_ERROR, 0x45); });
    winmm.join();
    QCoreApplication::processEvents();
    QTest::qWait(50);
    QCOMPARE(lost.count(), 0);
    QVERIFY(apcIn && apcIn->isLost() == false && apcIn->isOpen());
    // the next look: nothing changed, nothing closed
    QCOMPARE(rescan(plugin.get(), false), false);
    QCOMPARE(plugin->inputs(), KEdcInputs);
    QVERIFY(FakeWinmm::takeLog().filter("closein").isEmpty());
    QCOMPARE(input(plugin.get(), KApc), apcIn.data());
    // its next pad still comes in, with its universe
    QVERIFY(FakeWinmm::sendInput(KApc, noteOn(0x30, 0x7F)));
    QTRY_COMPARE_WITH_TIMEOUT(values.count(), 1, 3000);
    QCOMPARE(values.first().at(0).toUInt(), 0u);
    QCOMPARE(values.first().at(1).toUInt(), 1u);
    // (MIM_CLOSE, winmm closing it, still is a loss)
    std::thread closing([instance]() { FakeWinmm::callLate(instance, MIM_CLOSE, 0); });
    closing.join();
    QTRY_COMPARE_WITH_TIMEOUT(lost.count(), 1, 3000);
    QVERIFY(apcIn->isLost());
}

void MidiWin_Test::notReadyKeepsPort()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openOutput(2, 0));
    QPointer<Win32MidiOutputDevice> apcOut = output(plugin.get(), KApc);
    QSignalSpy lost(plugin.get(), SIGNAL(deviceLost()));
    FakeWinmm::takeLog();

    // an LED and a SysEx refused as busy: no loss
    FakeWinmm::setNotReady(2);
    plugin->sendFeedBack(0, 2, 128 + 5, 255, QVariant());
    plugin->setParameter(0, 2, QLCIOPlugin::Output, KPluginSendSysEx, QByteArray::fromHex("F07EF7"));
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "notready 2 APC mini mk2", "notready 2 APC mini mk2" }));
    QCoreApplication::processEvents();
    QTest::qWait(50);
    QCOMPARE(lost.count(), 0);
    QVERIFY(apcOut && apcOut->isLost() == false);
    // the next ones go out; the next look keeps it
    plugin->sendFeedBack(0, 2, 128 + 6, 255, QVariant());
    const QStringList log = FakeWinmm::takeLog();
    QVERIFY2(log.size() == 1 && log.first().startsWith("short 2 APC mini mk2 9006"), qPrintable(log.join(", ")));
    QCOMPARE(rescan(plugin.get(), false), false);
    QCOMPARE(output(plugin.get(), KApc), apcOut.data());
    QVERIFY(apcOut->isOpen());
}

void MidiWin_Test::reseatRemovalNamesDevice()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openOutput(2, 0));
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    QPointer<Win32MidiOutputDevice> apcOut = output(plugin.get(), KApc);
    QSignalSpy lost(plugin.get(), SIGNAL(deviceLost()));
    QSignalSpy values(plugin.get(), SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)));
    FakeWinmm::takeLog();

    // unplugged and plugged back into the same USB port between two looks:
    // the same names in the same places, the same paths; its old handles
    // dead, and winmm says nothing to them
    FakeWinmm::killHandles("usb#APC mini mk2#0", false);
    // (a look by names alone sees nothing: the pads would stay deaf)
    QCOMPARE(rescan(plugin.get(), false), false);
    QVERIFY(apcIn && apcIn->isOpen());
    QVERIFY(FakeWinmm::sendInput(KApc, noteOn(0x30, 0x7F)) == false);

    // Windows' removal of another device: nothing
    bool any = true;
    QVERIFY(QMetaObject::invokeMethod(plugin.get(), "interfaceRemoved", Q_RETURN_ARG(bool, any),
                                      Q_ARG(QString, "\\\\?\\USB#VID_0403&PID_6001#A1B2C3#{a5dcbf10-6530-11d2-901f-00c04fb951ed}")));
    QVERIFY(any == false);
    QCOMPARE(rescan(plugin.get(), false), false);

    // its own removal (any interface of its device, in Windows' case): its
    // ports are lost, gone at the next look
    QVERIFY(QMetaObject::invokeMethod(plugin.get(), "interfaceRemoved", Q_RETURN_ARG(bool, any),
                                      Q_ARG(QString, "\\\\?\\USB#APC MINI MK2#0#{6994ad04-93ef-11d0-a3cc-00a0c9223196}\\global")));
    QVERIFY(any);
    QVERIFY(apcIn->isLost() && apcOut->isLost());
    QTRY_VERIFY_WITH_TIMEOUT(lost.count() >= 1, 3000);
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(plugin->inputs().contains(KApc) == false);
    QVERIFY(plugin->outputs().contains(KApc) == false);
    const QStringList log = FakeWinmm::takeLog();
    QVERIFY2(log.contains("closein 1 APC mini mk2") && log.contains("closeout 2 APC mini mk2"), qPrintable(log.join(", ")));
    QVERIFY(apcIn.isNull() && apcOut.isNull());

    // a moment later: new ports, they open (the dead handles hold nothing),
    // its pads come in
    MidiEnumeratorPrivate::setLostHoldMs(0);
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(plugin->inputs(), KEdcInputs);
    QCOMPARE(plugin->outputs(), KEdcOutputs);
    QVERIFY(plugin->openInput(1, 0) && plugin->openOutput(2, 0));
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "openin 1 APC mini mk2", "openout 2 APC mini mk2" }));
    QVERIFY(FakeWinmm::sendInput(KApc, noteOn(0x30, 0x7F)));
    QTRY_COMPARE_WITH_TIMEOUT(values.count(), 1, 3000);
    // (a port not open is never marked)
    QVERIFY(QMetaObject::invokeMethod(plugin.get(), "interfaceRemoved", Q_RETURN_ARG(bool, any),
                                      Q_ARG(QString, "\\\\?\\usb#BT-MIDI-PAD#0#{6994ad04-93ef-11d0-a3cc-00a0c9223196}")));
    QVERIFY(any == false);
}

void MidiWin_Test::refusedLedTakesInput()
{
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QVERIFY(plugin->openOutput(2, 0));
    QVERIFY(plugin->openInput(0, 3));
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    QPointer<Win32MidiInputDevice> padIn = input(plugin.get(), KPad);
    QSignalSpy lost(plugin.get(), SIGNAL(deviceLost()));
    FakeWinmm::takeLog();

    // its handles die with its ports still listed: the next LED is refused
    FakeWinmm::killHandles("usb#APC mini mk2#0", false);
    plugin->sendFeedBack(0, 2, 128 + 5, 255, QVariant());
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "refused 2 APC mini mk2" }));
    QTRY_COMPARE_WITH_TIMEOUT(lost.count(), 1, 3000);
    // the next look: its output and its input, the same device, gone; the
    // pad (another device) untouched
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(plugin->outputs().contains(KApc) == false);
    QVERIFY2(plugin->inputs().contains(KApc) == false, "the input of a device whose LEDs died stays deaf");
    QVERIFY(apcIn.isNull());
    QVERIFY(padIn && padIn->isOpen());
    QStringList log = FakeWinmm::takeLog();
    QVERIFY2(log.contains("closein 1 APC mini mk2") && log.filter("BT-MIDI-PAD").isEmpty(), qPrintable(log.join(", ")));

    // back together, both open again
    MidiEnumeratorPrivate::setLostHoldMs(0);
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(plugin->openInput(1, 0) && plugin->openOutput(2, 0));
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "openin 1 APC mini mk2", "openout 2 APC mini mk2" }));
}

void MidiWin_Test::twinsComeBackTogether()
{
    // two APCs that Windows names alike, their ports A and B; universe 0 has
    // the first of that name, universe 1 the second
    const QList<FakeWinmm::Port> both = { { KApc, "usb#A" }, { KApc, "usb#B" } };
    FakeWinmm::setInputs(both);
    FakeWinmm::setOutputs(both);
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(0, 0) && plugin->openOutput(0, 0));
    QVERIFY(plugin->openInput(1, 1) && plugin->openOutput(1, 1));
    FakeWinmm::takeLog();

    // A unplugged: one of that name is left (the documented limit: it may
    // take the first one's place until the other comes back)
    FakeWinmm::setInputs({ { KApc, "usb#B" } });
    FakeWinmm::setOutputs({ { KApc, "usb#B" } });
    QVERIFY(rescan(plugin.get(), false));
    MidiEnumeratorPrivate::setLostHoldMs(0);
    rescan(plugin.get(), false);
    QCOMPARE(plugin->inputs(), QStringList({ KApc }));
    QVERIFY(plugin->openInput(0, 0) && plugin->openOutput(0, 0));
    QCOMPARE(plugin->findChildren<Win32MidiInputDevice*>().size(), 1);
    MidiEnumeratorPrivate::setLostHoldMs(3000);
    FakeWinmm::takeLog();

    // A back, listed first: the device open on B is not the first port of
    // that name any more. Every port of that name is left out a moment (the
    // patches wait), never a healthy one closed while its patch thinks it open
    FakeWinmm::setInputs(both);
    FakeWinmm::setOutputs(both);
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(plugin->inputs().contains(KApc) == false);
    QVERIFY(plugin->outputs().contains(KApc) == false);
    QCOMPARE(FakeWinmm::openHandles(true) + FakeWinmm::openHandles(false), 0);
    // still left out, the same lists
    QCOMPARE(rescan(plugin.get(), false), false);

    // then both together, in winmm's order: each patch opens its own one
    MidiEnumeratorPrivate::setLostHoldMs(0);
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(plugin->inputs(), QStringList({ KApc, KApc }));
    QVERIFY(plugin->openInput(0, 0) && plugin->openOutput(0, 0));
    QVERIFY(plugin->openInput(1, 1) && plugin->openOutput(1, 1));
    QStringList paths;
    for (Win32MidiInputDevice *dev : plugin->findChildren<Win32MidiInputDevice*>())
        paths << QString("%1 %2").arg(dev->openUniverse()).arg(dev->openedInterface());
    paths.sort();
    QCOMPARE(paths, QStringList({ "0 usb#A", "1 usb#B" }));
    // and no look after that touches them
    MidiEnumeratorPrivate::setLostHoldMs(3000);
    FakeWinmm::takeLog();
    QCOMPARE(rescan(plugin.get(), false), false);
    QVERIFY(FakeWinmm::takeLog().isEmpty());
}

void MidiWin_Test::listsChangingWhileRead()
{
    const QList<FakeWinmm::Port> edcInputs = { { KPad, "usb#BT-MIDI-PAD#0" },
                                               { KApc, "usb#APC mini mk2#0" },
                                               { "MIDIIN2 (APC mini mk2)", "usb#MIDIIN2 (APC mini mk2)#0" } };
    const QList<FakeWinmm::Port> noPad = { edcInputs.at(1), edcInputs.at(2) };
    edcPorts();
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(1, 0));
    QPointer<Win32MidiInputDevice> apcIn = input(plugin.get(), KApc);
    FakeWinmm::takeLog();

    // the pad goes after winmm counted 3 inputs and named the first one: the
    // second name read is MIDIIN2, the third one fails
    FakeWinmm::changeBefore(FakeWinmm::InDevCaps, 2, true, noPad);
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(plugin->inputs(), QStringList({ KApc, "MIDIIN2 (APC mini mk2)" }));
    QVERIFY(plugin->inputs().contains(QString()) == false);
    QVERIFY(apcIn && apcIn->isOpen() && apcIn->isLost() == false);
    QCOMPARE(input(plugin.get(), KApc), apcIn.data());
    QCOMPARE(apcIn->id(), 0u);
    QVERIFY2(FakeWinmm::takeLog().filter("closein").isEmpty(), "the open APC was closed");

    // the pad comes back after the names were read, before the path of the
    // open APC is asked: no loss (it was the pad's path at its old number)
    QSignalSpy lost(plugin.get(), SIGNAL(deviceLost()));
    FakeWinmm::changeBefore(FakeWinmm::InInterface, 1, true, edcInputs);
    QVERIFY(rescan(plugin.get(), false));
    QCOMPARE(plugin->inputs(), KEdcInputs);
    QVERIFY(apcIn && apcIn->isOpen());
    QCOMPARE(input(plugin.get(), KApc), apcIn.data());
    QCOMPARE(apcIn->id(), 1u);
    QVERIFY2(FakeWinmm::takeLog().filter("closein").isEmpty(), "the open APC was taken for lost");
    QCoreApplication::processEvents();
    QCOMPARE(lost.count(), 0);
}

void MidiWin_Test::openAtStaleNumberRefused()
{
    // the APC opened with the pad away (input 0, output 1)
    FakeWinmm::setInputNames({ KApc, "MIDIIN2 (APC mini mk2)" });
    FakeWinmm::setOutputNames({ "Microsoft GS Wavetable Synth", KApc, "MIDIOUT2 (APC mini mk2)" });
    auto plugin = newPlugin();
    QVERIFY(plugin->openInput(0, 0) && plugin->openOutput(1, 0));
    QSignalSpy lost(plugin.get(), SIGNAL(deviceLost()));
    FakeWinmm::takeLog();

    // the pad comes, before a look: the numbers of the APC are the pad's
    // now. Its ports closed and opened again at those numbers, as its
    // patches do («Buscar de nuevo», «Preparar»), with drivers that tell no
    // path: never the pad
    FakeWinmm::setNoInterface(true);
    edcPorts();
    plugin->closeInput(0, 0);
    QVERIFY(plugin->openInput(0, 0) == false);
    plugin->closeOutput(1, 0);
    QVERIFY(plugin->openOutput(1, 0) == false);
    plugin->setParameter(0, 1, QLCIOPlugin::Output, KPluginSendSysEx, QByteArray::fromHex("F0477F4F62000100F7"));
    plugin->sendFeedBack(0, 1, 128 + 0x38, 255, QVariant());
    const QStringList log = FakeWinmm::takeLog();
    QCOMPARE(log, QStringList({ "closein 0 APC mini mk2", "closeout 1 APC mini mk2" }));
    QCOMPARE(FakeWinmm::openHandles(true, KPad) + FakeWinmm::openHandles(false, KPad), 0);
    // a look is asked, which gives it its numbers: it opens there
    QTRY_VERIFY_WITH_TIMEOUT(lost.count() >= 1, 3000);
    QVERIFY(rescan(plugin.get(), false));
    QVERIFY(plugin->openInput(1, 0) && plugin->openOutput(2, 0));
    QCOMPARE(FakeWinmm::takeLog(), QStringList({ "openin 1 APC mini mk2", "openout 2 APC mini mk2" }));
}

void MidiWin_Test::feedbackPortNeverGetsOldNumberData()
{
    edcPorts();
    auto plugin = newPlugin();
    // universe 0: its DMX to the pad (line 1), its LEDs to the APC (line 2)
    QVERIFY(plugin->openOutput(1, 0));
    QVERIFY(plugin->openOutput(2, 0));
    FakeWinmm::takeLog();

    // the pad goes: the APC is line 1 now, the patches not told yet
    FakeWinmm::setOutputNames({ "Microsoft GS Wavetable Synth", KApc, "MIDIOUT2 (APC mini mk2)" });
    QVERIFY(rescan(plugin.get(), false));
    FakeWinmm::takeLog();
    plugin->writeUniverse(0, 1, QByteArray(16, char(200)), true);
    QVERIFY2(FakeWinmm::takeLog().isEmpty(), "the APC got DMX");
    // the patches' reconnect: each its own
    QVERIFY(plugin->openOutput(1, 0));
    plugin->sendFeedBack(0, 1, 128 + 5, 255, QVariant());
    QCOMPARE(FakeWinmm::takeLog().size(), 1);

    // the DMX port still there, a port listed before both going (the synth)
    plugin.reset();
    FakeWinmm::reset();
    edcPorts();
    plugin = newPlugin();
    QVERIFY(plugin->openOutput(1, 0));
    QVERIFY(plugin->openOutput(2, 0));
    FakeWinmm::setOutputNames({ KPad, KApc, "MIDIOUT2 (APC mini mk2)" });
    QVERIFY(rescan(plugin.get(), false));
    FakeWinmm::takeLog();
    // (the DMX at its old number 1 is the APC's now; at 0, the pad's number
    // now, not told yet either)
    plugin->writeUniverse(0, 1, QByteArray(16, char(200)), true);
    plugin->writeUniverse(0, 0, QByteArray(16, char(200)), true);
    QVERIFY2(FakeWinmm::takeLog().isEmpty(), "DMX went to a port at another one's number");
    QVERIFY(plugin->openOutput(0, 0) && plugin->openOutput(1, 0));
    plugin->writeUniverse(0, 0, QByteArray(4, char(200)), true);
    QStringList log = FakeWinmm::takeLog();
    QVERIFY2(log.size() == 4 && log.filter("short 1 BT-MIDI-PAD").size() == 4, qPrintable(log.join(", ")));
    plugin->sendFeedBack(0, 1, 128 + 5, 255, QVariant());
    log = FakeWinmm::takeLog();
    QVERIFY2(log.size() == 1 && log.first().startsWith("short 2 APC mini mk2"), qPrintable(log.join(", ")));
}

QTEST_GUILESS_MAIN(MidiWin_Test)

#include "midiwin_test.moc"
