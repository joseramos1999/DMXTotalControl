/*
  Q Light Controller
  win32midienumeratorprivate.cpp

  Copyright (c) Heikki Junnila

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

#include <windows.h>
#include <QDebug>
#include <QHash>
#include <type_traits>

#include "win32midienumeratorprivate.h"
#include "win32midioutputdevice.h"
#include "win32midiinputdevice.h"
// DMX Total Control: winmm and SetupAPI through their table (the device
// instance IDs are read there, buildMidiDeviceMap), the ports matched by
// name and which one of that name
#include "win32midiapi.h"
#include "midilinematch.h"

/****************************************************************************
 * MIDIEnumeratorPrivate
 ****************************************************************************/

MidiEnumeratorPrivate::MidiEnumeratorPrivate(MidiEnumerator* parent)
    : QObject(parent)
{
    qDebug() << Q_FUNC_INFO;
}

MidiEnumeratorPrivate::~MidiEnumeratorPrivate()
{
    qDebug() << Q_FUNC_INFO;

    // DMX Total Control: each one closed before it goes; one that still
    // can't be closed is never deleted (winmm may call it back): it stays,
    // as the program ends
    QList<MidiDevice*> devices;
    for (MidiOutputDevice *dev : std::as_const(m_outputDevices))
        devices << dev;
    for (MidiInputDevice *dev : std::as_const(m_inputDevices))
        devices << dev;
    devices << m_keptAside;
    m_outputDevices.clear();
    m_inputDevices.clear();
    m_keptAside.clear();
    for (MidiDevice *dev : std::as_const(devices))
    {
        dev->disconnect();
        dev->close();
        Win32MidiInputDevice *in = qobject_cast<Win32MidiInputDevice*>(dev);
        Win32MidiOutputDevice *out = qobject_cast<Win32MidiOutputDevice*>(dev);
        if ((in != NULL && in->closeFailed()) || (out != NULL && out->closeFailed()))
            dev->setParent(NULL);
        else
            delete dev;
    }
}

MidiEnumerator* MidiEnumeratorPrivate::enumerator() const
{
    return qobject_cast<MidiEnumerator*> (parent());
}

QVariant MidiEnumeratorPrivate::makeUID(const QString& name, QMap<QString, int>& seen,
                                        const QMap<QString, QStringList>& deviceMap)
{
    int count = seen.value(name, 0);
    seen[name] = count + 1;

    const QStringList& ids = deviceMap.value(name);
    if (count < ids.size())
        return QVariant(ids.at(count));

    // Fallback for virtual/software ports not present in SetupAPI
    if (count == 0)
        return QVariant(name);
    return QVariant(QString("%1:%2").arg(name).arg(count));
}

QString MidiEnumeratorPrivate::extractInputName(UINT id)
{
    MIDIINCAPS caps;
    MMRESULT result = win32MidiApi().inGetDevCaps(id, &caps, sizeof(MIDIINCAPS));
    if (result == MMSYSERR_NOERROR)
    {
#ifdef UNICODE
        return QString::fromUtf16(reinterpret_cast<char16_t*>(caps.szPname));
#else
        return QString::fromLocal8Bit(caps.szPname);
#endif
    }
    else
    {
        return QString();
    }
}

QString MidiEnumeratorPrivate::extractOutputName(UINT id)
{
    MIDIOUTCAPS caps;
    MMRESULT result = win32MidiApi().outGetDevCaps(id, &caps, sizeof(MIDIOUTCAPS));
    if (result == MMSYSERR_NOERROR)
    {
#ifdef UNICODE
        return QString::fromUtf16(reinterpret_cast<char16_t*>(caps.szPname));
#else
        return QString::fromLocal8Bit(caps.szPname);
#endif
    }
    else
    {
        return QString();
    }
}

void MidiEnumeratorPrivate::rescan()
{
    qDebug() << Q_FUNC_INFO;

    // DMX Total Control: it used to delete every device and make them again:
    // an open input kept calling the deleted object back (a crash in the
    // MIDI thread at its next message) and its port stayed taken. Now the
    // devices still there are kept as they are (rescanIfChanged)
    rescanIfChanged(true);

    emit configurationChanged();
}

/****************************************************************************
 * DMX Total Control: ports that come and go while the program runs
 ****************************************************************************/

/** (see lostHoldMs()) */
static int s_lostHoldMs = 3000;

int MidiEnumeratorPrivate::lostHoldMs()
{
    return s_lostHoldMs;
}

void MidiEnumeratorPrivate::setLostHoldMs(int ms)
{
    s_lostHoldMs = ms;
}

/** (see readNames()) The name of the input ($input) or output port $id:
 *  false when winmm doesn't give it (that port went meanwhile) */
static bool portName(bool input, UINT id, QString *name)
{
    const Win32MidiApi &api = win32MidiApi();
    if (input)
    {
        MIDIINCAPS caps;
        if (api.inGetDevCaps(id, &caps, sizeof(MIDIINCAPS)) != MMSYSERR_NOERROR)
            return false;
#ifdef UNICODE
        *name = QString::fromUtf16(reinterpret_cast<char16_t*>(caps.szPname));
#else
        *name = QString::fromLocal8Bit(caps.szPname);
#endif
        return true;
    }
    MIDIOUTCAPS caps;
    if (api.outGetDevCaps(id, &caps, sizeof(MIDIOUTCAPS)) != MMSYSERR_NOERROR)
        return false;
#ifdef UNICODE
    *name = QString::fromUtf16(reinterpret_cast<char16_t*>(caps.szPname));
#else
    *name = QString::fromLocal8Bit(caps.szPname);
#endif
    return true;
}

bool MidiEnumeratorPrivate::readNames(bool input, QStringList *names, bool *holes)
{
    // (winmm's lists may change while they are read: Windows rebuilds them
    // in a thread of its own, a device that comes or goes renumbers every
    // port after it)
    const Win32MidiApi &api = win32MidiApi();
    const UINT count = input ? api.inGetNumDevs() : api.outGetNumDevs();
    QStringList list;
    QList<bool> named;
    for (UINT id = 0; id < count; id++)
    {
        QString name;
        named << portName(input, id, &name);
        list << name;
    }
    // (the ports at its end winmm didn't name: not there)
    while (named.isEmpty() == false && named.last() == false)
    {
        named.removeLast();
        list.removeLast();
    }
    // one it didn't name before one it did: the list moved meanwhile, or a
    // port winmm can't name (its number kept: a port of no name, taken only
    // when two reads agree, see rescanIfChanged())
    *holes = named.contains(false);
    if ((input ? api.inGetNumDevs() : api.outGetNumDevs()) != count)
        return false;
    *names = list;
    return true;
}

void MidiEnumeratorPrivate::retire(MidiDevice *device)
{
    // (nothing more from it: its values, its loss)
    device->disconnect();
    device->close();
    Win32MidiInputDevice *in = qobject_cast<Win32MidiInputDevice*>(device);
    Win32MidiOutputDevice *out = qobject_cast<Win32MidiOutputDevice*>(device);
    if ((in != NULL && in->closeFailed()) || (out != NULL && out->closeFailed()))
    {
        // its handle may still call it back: never deleted while so
        qWarning() << "[MIDI] a port that couldn't be closed is kept aside:" << device->name();
        m_keptAside << device;
        return;
    }
    delete device;
}

QList<MidiDevice*> MidiEnumeratorPrivate::keptAside() const
{
    return m_keptAside;
}

/** How many times a look reads winmm's lists before it gives up (they kept
 *  changing while they were read: the next look sees them) */
static const int KLookTries = 4;

bool MidiEnumeratorPrivate::rescanIfChanged(bool force)
{
    // (a look on lists that changed while they were read would compare a
    // device with another port: read again until two reads agree)
    QStringList inputsBefore, outputsBefore;
    bool readBefore = false;
    for (int attempt = 0; attempt < KLookTries; attempt++)
    {
        QStringList inputsNow, outputsNow;
        bool inputHoles = false, outputHoles = false;
        if (readNames(true, &inputsNow, &inputHoles) == false || readNames(false, &outputsNow, &outputHoles) == false)
        {
            readBefore = false;
            continue;
        }
        // (a port winmm didn't name: only the same list twice)
        if ((inputHoles || outputHoles) && (readBefore == false || inputsNow != inputsBefore || outputsNow != outputsBefore))
        {
            inputsBefore = inputsNow;
            outputsBefore = outputsNow;
            readBefore = true;
            continue;
        }

        // the ports lost while open, their device-interface paths read now,
        // before anything slow (SetupAPI)
        QSet<QString> lostInputs, lostOutputs;
        findLost(inputsNow, outputsNow, &lostInputs, &lostOutputs);

        // the lists again: the paths were read on these lists, or not
        QStringList inputsAgain, outputsAgain;
        if (readNames(true, &inputsAgain, &inputHoles) == false || readNames(false, &outputsAgain, &outputHoles) == false ||
            inputsAgain != inputsNow || outputsAgain != outputsNow)
        {
            readBefore = false;
            continue;
        }
        return update(force, inputsNow, outputsNow, lostInputs, lostOutputs);
    }

    // they kept changing: nothing touched; looked at again soon (a device
    // that comes or goes sends its messages meanwhile too)
    qWarning() << "[MIDI] the ports kept changing while they were read: looked at again soon";
    QMetaObject::invokeMethod(this, "deviceLost", Qt::QueuedConnection);
    return false;
}

void MidiEnumeratorPrivate::findLost(const QStringList &inputsNow, const QStringList &outputsNow,
                                     QSet<QString> *lostInputs, QSet<QString> *lostOutputs)
{
    // the devices that lost their port, of each direction, by the name of
    // their port: lost while open (winmm closed it, refused a message on a
    // dead handle, it couldn't be closed, Windows said its device went), or
    // open on a device that is not the one there now under its name; and
    // the devices those were open on (their interfaces)
    QSet<QString> lostDevices;
    auto look = [&](const auto &devices, const QStringList &now, const bool input, QSet<QString> *lost)
    {
        QStringList before;
        for (const auto *dev : devices)
            before << dev->name();
        const QList<int> match = MidiLineMatch::match(before, now);
        QList<bool> matched(devices.size(), false);
        for (int i = 0; i < now.size(); i++)
        {
            const int j = match.at(i);
            if (j < 0)
                continue;
            matched[j] = true;
            const auto *dev = devices.at(j);
            bool gone = dev->isLost();
            if (gone == false && dev->isOpen() && dev->openedInterface().isEmpty() == false)
            {
                const QString path = win32MidiInterface(input, UINT(i));
                gone = path.isEmpty() == false && path.compare(dev->openedInterface(), Qt::CaseInsensitive) != 0;
            }
            if (gone == false)
                continue;
            lost->insert(now.at(i));
            lostDevices.insert(MidiLineMatch::interfaceKey(dev->openedInterface()));
        }
        // (a port of a device that left the list: its device went)
        for (int j = 0; j < devices.size(); j++)
        {
            if (matched.at(j) == false && devices.at(j)->isOpen())
                lostDevices.insert(MidiLineMatch::interfaceKey(devices.at(j)->openedInterface()));
        }
    };
    auto inputs = [this]() {
        QList<const Win32MidiInputDevice*> list;
        for (MidiInputDevice *dev : std::as_const(m_inputDevices))
            list << static_cast<const Win32MidiInputDevice*>(dev);
        return list;
    }();
    auto outputs = [this]() {
        QList<const Win32MidiOutputDevice*> list;
        for (MidiOutputDevice *dev : std::as_const(m_outputDevices))
            list << static_cast<const Win32MidiOutputDevice*>(dev);
        return list;
    }();
    look(inputs, inputsNow, true, lostInputs);
    look(outputs, outputsNow, false, lostOutputs);
    lostDevices.remove(QString());

    // the other ports open on one of those devices, of either direction (an
    // LED winmm refused: its input is dead too; a re-seat between two looks
    // that only one port showed): lost with it
    auto withThem = [&lostDevices](const auto &devices, const QStringList &now, QSet<QString> *lost)
    {
        for (const auto *dev : devices)
        {
            if (dev->isOpen() && now.contains(dev->name()) && lost->contains(dev->name()) == false &&
                lostDevices.contains(MidiLineMatch::interfaceKey(dev->openedInterface())))
                lost->insert(dev->name());
        }
    };
    withThem(inputs, inputsNow, lostInputs);
    withThem(outputs, outputsNow, lostOutputs);
}

int MidiEnumeratorPrivate::markInterfaceLost(const QString &path)
{
    const QString key = MidiLineMatch::interfaceKey(path);
    if (key.isEmpty())
        return 0;
    int lost = 0;
    for (MidiInputDevice *dev : std::as_const(m_inputDevices))
    {
        Win32MidiInputDevice *in = static_cast<Win32MidiInputDevice*>(dev);
        if (in->isOpen() && MidiLineMatch::interfaceKey(in->openedInterface()) == key)
        {
            in->markLost();
            lost++;
        }
    }
    for (MidiOutputDevice *dev : std::as_const(m_outputDevices))
    {
        Win32MidiOutputDevice *out = static_cast<Win32MidiOutputDevice*>(dev);
        if (out->isOpen() && MidiLineMatch::interfaceKey(out->openedInterface()) == key)
        {
            out->markLost();
            lost++;
        }
    }
    return lost;
}

bool MidiEnumeratorPrivate::update(bool force, const QStringList &inputsNow, const QStringList &outputsNow,
                                   const QSet<QString> &lostInputs, const QSet<QString> &lostOutputs)
{
    // the ports left out after they were lost while open: offered again
    // once winmm's lists changed (the device went and came back), after a
    // while (a handle that died with its port still there), or when asked
    if (m_lostPorts.isEmpty() == false &&
        (force || inputsNow != m_inputsAtLoss || outputsNow != m_outputsAtLoss ||
         (m_lostSince.isValid() && m_lostSince.elapsed() >= s_lostHoldMs)))
    {
        m_lostPorts.clear();
    }

    // the device instance IDs (SetupAPI): read only for a new port
    bool deviceMapRead = false;
    QMap<QString, QStringList> deviceMap;
    auto uidOf = [&](const QString &name, int occurrence) {
        if (deviceMapRead == false)
        {
            deviceMap = win32MidiApi().deviceInstanceIds();
            deviceMapRead = true;
        }
        QMap<QString, int> seen;
        seen[name] = occurrence;
        return makeUID(name, seen, deviceMap);
    };

    QList<LostPort> lostNow;
    // one direction: its devices against the names winmm lists now
    auto apply = [&](auto &devices, const QStringList &now, const bool input, const QSet<QString> &lost) -> bool
    {
        using Base = std::remove_pointer_t<typename std::remove_reference_t<decltype(devices)>::value_type>;
        using Device = std::conditional_t<std::is_same_v<Base, MidiInputDevice>,
                                          Win32MidiInputDevice, Win32MidiOutputDevice>;

        QStringList before;
        for (Base *dev : std::as_const(devices))
            before << dev->name();
        const QList<int> match = MidiLineMatch::match(before, now);

        // (the ports left out, of this direction, by name)
        QHash<QString, int> held;
        for (const LostPort &port : std::as_const(m_lostPorts))
            if (port.input == input)
                held[port.name]++;

        QList<Base*> next;
        QList<bool> matched(devices.size(), false);
        QHash<QString, int> occurrence;
        for (int i = 0; i < now.size(); i++)
        {
            const QString &name = now.at(i);
            const int k = occurrence.value(name, 0);
            occurrence[name] = k + 1;
            const int j = match.at(i);
            // a port of that name lost while open (findLost()): it counts as
            // gone, and so do the others of its name, open or not, left out
            // all of them: which one is which isn't sure any more (two
            // identical controllers, one back first in the list, would else
            // leave a healthy one closed under its patch). They come back
            // together as new devices, in winmm's order
            if (lost.contains(name))
            {
                if (j >= 0)
                {
                    matched[j] = true;
                    if (devices.at(j)->isOpen() || static_cast<Device*>(devices.at(j))->isLost())
                        qWarning() << "[MIDI] port lost while open:" << name;
                    retire(devices.at(j));
                }
                lostNow.append({ input, name });
                continue;
            }
            if (j >= 0)
            {
                matched[j] = true;
                Device *dev = static_cast<Device*>(devices.at(j));
                // kept as it is, open or not: only its number changes
                dev->setId(UINT(i));
                next << dev;
                continue;
            }
            // a port left out after it was lost: not yet
            if (held.value(name, 0) > 0)
            {
                held[name]--;
                continue;
            }
            Device *dev = new Device(uidOf(name, k), name, UINT(i), this);
            // (always later, from the event loop: never inside a write that
            // saw it, which may hold the plugin's lock, nor in winmm's thread)
            connect(dev, SIGNAL(lost()), this, SIGNAL(deviceLost()), Qt::QueuedConnection);
            next << dev;
        }
        // not there any more: closed, and deleted (or kept aside)
        for (int j = 0; j < devices.size(); j++)
        {
            if (matched.at(j) == false)
                retire(devices.at(j));
        }

        const bool changed = next != devices;
        devices = next;
        return changed;
    };

    const bool inputsChanged = apply(m_inputDevices, inputsNow, true, lostInputs);
    const bool outputsChanged = apply(m_outputDevices, outputsNow, false, lostOutputs);

    if (lostNow.isEmpty() == false)
    {
        m_lostPorts << lostNow;
        m_inputsAtLoss = inputsNow;
        m_outputsAtLoss = outputsNow;
        m_lostSince.start();
    }

    return inputsChanged || outputsChanged;
}

MidiOutputDevice* MidiEnumeratorPrivate::outputDevice(const QVariant& uid) const
{
    QListIterator <MidiOutputDevice*> it(m_outputDevices);
    while (it.hasNext() == true)
    {
        MidiOutputDevice* dev(it.next());
        if (dev->uid() == uid)
            return dev;
    }

    return NULL;
}

MidiInputDevice* MidiEnumeratorPrivate::inputDevice(const QVariant& uid) const
{
    QListIterator <MidiInputDevice*> it(m_inputDevices);
    while (it.hasNext() == true)
    {
        MidiInputDevice* dev(it.next());
        if (dev->uid() == uid)
            return dev;
    }

    return NULL;
}

QList <MidiOutputDevice*> MidiEnumeratorPrivate::outputDevices() const
{
    return m_outputDevices;
}

QList <MidiInputDevice*> MidiEnumeratorPrivate::inputDevices() const
{
    return m_inputDevices;
}

/****************************************************************************
 * MIDIEnumerator
 ****************************************************************************/

MidiEnumerator::MidiEnumerator(QObject* parent)
    : QObject(parent)
    , d_ptr(new MidiEnumeratorPrivate(this))
{
    qDebug() << Q_FUNC_INFO;
    connect(d_ptr, SIGNAL(configurationChanged()), this, SIGNAL(configurationChanged()));
    // (DMX Total Control)
    connect(d_ptr, SIGNAL(deviceLost()), this, SIGNAL(deviceLost()));
}

MidiEnumerator::~MidiEnumerator()
{
    qDebug() << Q_FUNC_INFO;
    delete d_ptr;
    d_ptr = NULL;
}

void MidiEnumerator::rescan()
{
    qDebug() << Q_FUNC_INFO;
    d_ptr->rescan();
}

bool MidiEnumerator::rescanIfChanged(bool force)
{
    // (DMX Total Control)
    return d_ptr->rescanIfChanged(force);
}

int MidiEnumerator::markInterfaceLost(const QString &path)
{
    // (DMX Total Control)
    return d_ptr->markInterfaceLost(path);
}

QList <MidiOutputDevice*> MidiEnumerator::outputDevices() const
{
    return d_ptr->outputDevices();
}

QList <MidiInputDevice*> MidiEnumerator::inputDevices() const
{
    return d_ptr->inputDevices();
}

MidiOutputDevice* MidiEnumerator::outputDevice(const QVariant& uid) const
{
    return d_ptr->outputDevice(uid);
}

MidiInputDevice* MidiEnumerator::inputDevice(const QVariant& uid) const
{
    return d_ptr->inputDevice(uid);
}
