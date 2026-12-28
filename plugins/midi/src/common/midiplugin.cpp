/*
  Q Light Controller
  midiplugin.cpp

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

#if defined(WIN32) || defined(Q_OS_WIN)
#   include <Windows.h>
#else
#   include <unistd.h>
#endif

#include <QDebug>

#include "configuremidiplugin.h"
#include "midioutputdevice.h"
#include "midiinputdevice.h"
#include "midienumerator.h"
#include "midiprotocol.h"
#include "midiplugin.h"
#include "qlcconfig.h"
#include "qlcfile.h"
// (DMX Total Control: KPluginSendSysEx, KPluginKeepsOpenLines)
#include "outputpatch.h"
// (DMX Total Control: the open rule of a port)
#include "midilinematch.h"

/*****************************************************************************
 * Initialization
 *****************************************************************************/

void MidiPlugin::init()
{
    qDebug() << Q_FUNC_INFO;

    m_enumerator = new MidiEnumerator(this);
    connect(m_enumerator, SIGNAL(configurationChanged()),
            this, SIGNAL(configurationChanged()));
    // (DMX Total Control: a port lost while open)
    connect(m_enumerator, SIGNAL(deviceLost()), this, SIGNAL(deviceLost()));
    m_enumerator->rescan();

#if defined(WIN32) || defined(Q_OS_WIN)
    // DMX Total Control: its rescans keep the ports still there open
    // (rescanIfChanged): a patch never closes its port to find it again
    setProperty(KPluginKeepsOpenLines, true);
#endif

    loadMidiTemplates(userMidiTemplateDirectory());
    loadMidiTemplates(systemMidiTemplateDirectory());
}

/*****************************************************************************
 * DMX Total Control: ports that come and go while the program runs
 *****************************************************************************/

bool MidiPlugin::rescanIfChanged(bool force)
{
#if defined(WIN32) || defined(Q_OS_WIN)
    bool changed = false;
    {
        // (the universe threads don't write while the lists change)
        QMutexLocker locker(&m_devicesMutex);
        changed = m_enumerator->rescanIfChanged(force);
    }
    // (once, without the lock: the patches reconnect now, in this thread)
    if (changed || force)
        emit configurationChanged();
    return changed;
#else
    Q_UNUSED(force)
    return false;
#endif
}

bool MidiPlugin::interfaceRemoved(const QString &path)
{
#if defined(WIN32) || defined(Q_OS_WIN)
    // (the universe threads don't write to a port being marked)
    QMutexLocker locker(&m_devicesMutex);
    return m_enumerator->markInterfaceLost(path) > 0;
#else
    Q_UNUSED(path)
    return false;
#endif
}

void MidiPlugin::sendRealtime(quint32 universe, int message)
{
    QMutexLocker locker(&m_devicesMutex);
    const QList<MidiOutputDevice*> devices = m_enumerator->outputDevices();
    for (MidiOutputDevice *dev : devices)
    {
        if (dev->isOpen() && dev->openUniverse() == universe)
            dev->writeFeedback(uchar(message), 0, 0);
    }
}

MidiPlugin::~MidiPlugin()
{
    qDebug() << Q_FUNC_INFO;

    Q_ASSERT(m_enumerator != NULL);
    delete m_enumerator;
}

QString MidiPlugin::name() const
{
    return QString("MIDI");
}

int MidiPlugin::capabilities() const
{
    return QLCIOPlugin::Output | QLCIOPlugin::Input | QLCIOPlugin::Feedback | QLCIOPlugin::Beats;
}

/*****************************************************************************
 * Outputs
 *****************************************************************************/

bool MidiPlugin::openOutput(quint32 output, quint32 universe)
{
    qDebug() << "[MIDI] open output: " << output;

    // (DMX Total Control: the universe threads don't write meanwhile)
    QMutexLocker locker(&m_devicesMutex);

    MidiOutputDevice* dev = outputDevice(output);

    if (dev == NULL)
        return false;

    addToMap(universe, output, Output);

    // DMX Total Control: open already for this universe (its line got
    // another number): it is, nothing is opened or sent again (an APC40
    // mkII would get its template and lose its LEDs); open for another
    // universe: not for this one (the line that took its number)
    switch (MidiLineMatch::openAction(dev->isOpen(), dev->openUniverse(), universe))
    {
        case MidiLineMatch::AlreadyOpen:
            // (its number now: its data from here on)
            dev->setOpenLine(output);
            return true;
        case MidiLineMatch::Refuse:
            return false;
        case MidiLineMatch::Open:
            break;
    }

    // DMX Total Control: whether it opened (a port another program holds
    // doesn't open: its patch says so)
    if (dev->open() == false)
        return false;
    dev->setOpenUniverse(universe);
    dev->setOpenLine(output);

    if (dev->midiTemplateName() != "")
    {
        qDebug() << "[MIDI] Opening device with template: " << dev->midiTemplateName();

        MidiTemplate* templ = midiTemplate(dev->midiTemplateName());

        if (templ != NULL)
            dev->writeSysEx(templ->initMessage());
    }
    return true;
}

void MidiPlugin::closeOutput(quint32 output, quint32 universe)
{
    qDebug() << Q_FUNC_INFO;

    // (DMX Total Control: the universe threads don't write meanwhile)
    QMutexLocker locker(&m_devicesMutex);

    MidiOutputDevice* dev = outputDevice(output);
    if (dev != NULL)
    {
        // DMX Total Control: (universe and line in this order: they were
        // swapped, and the map kept the line) and only a port this universe
        // opened is closed (not the one that took its number)
        removeFromMap(universe, output, Output);
        if (dev->isOpen() && dev->openUniverse() == universe)
        {
            dev->close();
            dev->setOpenUniverse(UINT_MAX);
            dev->setOpenLine(UINT_MAX);
        }
    }
}

QStringList MidiPlugin::outputs()
{
    //qDebug() << Q_FUNC_INFO;

    QStringList list;

    QListIterator <MidiOutputDevice*> it(m_enumerator->outputDevices());
    while (it.hasNext() == true)
        list << it.next()->name();

    return list;
}

QStringList MidiPlugin::outputsUID()
{
    QStringList list;

    QListIterator <MidiOutputDevice*> it(m_enumerator->outputDevices());
    while (it.hasNext() == true)
    {
        MidiOutputDevice* dev = it.next();
        list << dev->uid().toString();
    }

    return list;
}

QString MidiPlugin::pluginInfo() const
{
    QString str;

    str += QString("<HTML>");
    str += QString("<HEAD>");
    str += QString("<TITLE>%1</TITLE>").arg(name());
    str += QString("</HEAD>");
    str += QString("<BODY>");

    str += QString("<P>");
    str += QString("<H3>%1</H3>").arg(name());
    str += tr("This plugin provides input/output support for MIDI devices.");
    str += QString("</P>");

    return str;
}

QString MidiPlugin::outputInfo(quint32 output)
{
    qDebug() << Q_FUNC_INFO;

    QString str;

    if (output == QLCIOPlugin::invalidLine())
    {
        str += QString("<BR><B>%1</B>").arg(tr("No output support available."));
        return str;
    }

    MidiOutputDevice* dev = outputDevice(output);
    if (dev != NULL)
    {
        QString status;
        str += QString("<H3>%1 %2</H3>").arg(tr("Output")).arg(outputs()[output]);
        str += QString("<P>");
        if (dev->isOpen() == true)
            status = tr("Open");
        else
            status = tr("Not Open");
        str += QString("%1: %2").arg(tr("Status")).arg(status);
        str += QString("</P>");
    }
    else
    {
        if (output < (quint32)outputs().length())
            str += QString("<H3>%1 %2</H3>").arg(tr("Invalid Output")).arg(outputs()[output]);
    }

    str += QString("</BODY>");
    str += QString("</HTML>");

    return str;
}

void MidiPlugin::writeUniverse(quint32 universe, quint32 output, const QByteArray &data, bool dataChanged)
{
    // DMX Total Control: (a universe thread) the lists don't change
    // meanwhile; only to a port this universe opened, at the line it has
    // for its patch (a line that took another one's number never gets its
    // data: not even the LEDs of this universe's controller, between a look
    // that renumbered them and the reconnect of the patches)
    QMutexLocker locker(&m_devicesMutex);

    MidiOutputDevice* dev = outputDevice(output);
    if (dev != NULL && dataChanged && dev->isOpen() && dev->openUniverse() == universe && dev->openLine() == output)
        dev->writeUniverse(data);
}

MidiOutputDevice* MidiPlugin::outputDevice(quint32 output) const
{
    if (output < quint32(m_enumerator->outputDevices().size()))
        return m_enumerator->outputDevices().at(output);
    else
        return NULL;
}

/*****************************************************************************
 * Inputs
 *****************************************************************************/

bool MidiPlugin::openInput(quint32 input, quint32 universe)
{
    qDebug() << "[MIDI] Open Input: " << input;

    MidiInputDevice* dev = inputDevice(input);
    if (dev == NULL)
        return false;

    // DMX Total Control: (also when it doesn't open, or isn't this
    // universe's: the settings its patch gives are kept for the show)
    addToMap(universe, input, Input);

    // DMX Total Control: open already for this universe (its line got
    // another number, KPluginKeepsOpenLines): it is, nothing is opened
    // again (false here would leave its patch deaf); open for another
    // universe: not for this one, as before
    switch (MidiLineMatch::openAction(dev->isOpen(), dev->openUniverse(), universe))
    {
        case MidiLineMatch::AlreadyOpen:
            return true;
        case MidiLineMatch::Refuse:
            return false;
        case MidiLineMatch::Open:
            break;
    }

    // (DMX Total Control: once, also for a port opened again)
    connect(dev, SIGNAL(valueChanged(QVariant,ushort,uchar)),
            this, SLOT(slotValueChanged(QVariant,ushort,uchar)), Qt::UniqueConnection);
    // DMX Total Control: and the MIDI timecode
    connect(dev, SIGNAL(keyValueChanged(QVariant,ushort,uchar,QString)),
            this, SLOT(slotKeyValueChanged(QVariant,ushort,uchar,QString)), Qt::UniqueConnection);
    // DMX Total Control: and what a controller answers
    connect(dev, SIGNAL(sysExReceived(QVariant,QByteArray)),
            this, SLOT(slotSysExReceived(QVariant,QByteArray)), Qt::UniqueConnection);
    if (dev->open() == false)
        return false;
    dev->setOpenUniverse(universe);
    return true;
}

void MidiPlugin::closeInput(quint32 input, quint32 universe)
{
    qDebug() << Q_FUNC_INFO;

    MidiInputDevice* dev = inputDevice(input);
    if (dev == NULL)
        return;

    // DMX Total Control: (universe and line in this order: they were
    // swapped, and the map kept the line) and only a port this universe
    // opened is closed (not the one that took its number)
    removeFromMap(universe, input, Input);
    if (dev->isOpen() == true && dev->openUniverse() == universe)
    {
        dev->close();
        dev->setOpenUniverse(UINT_MAX);
        disconnect(dev, SIGNAL(valueChanged(QVariant,ushort,uchar)),
                   this, SLOT(slotValueChanged(QVariant,ushort,uchar)));
        disconnect(dev, SIGNAL(keyValueChanged(QVariant,ushort,uchar,QString)),
                   this, SLOT(slotKeyValueChanged(QVariant,ushort,uchar,QString)));
        disconnect(dev, SIGNAL(sysExReceived(QVariant,QByteArray)),
                   this, SLOT(slotSysExReceived(QVariant,QByteArray)));
    }
}

QStringList MidiPlugin::inputs()
{
    //qDebug() << Q_FUNC_INFO;

    QStringList list;

    QListIterator <MidiInputDevice*> it(m_enumerator->inputDevices());
    while (it.hasNext() == true)
        list << it.next()->name();

    return list;
}

QStringList MidiPlugin::inputsUID()
{
    QStringList list;

    QListIterator <MidiInputDevice*> it(m_enumerator->inputDevices());
    while (it.hasNext() == true)
    {
        MidiInputDevice* dev = it.next();
        list << dev->uid().toString();
    }

    return list;
}

QString MidiPlugin::inputInfo(quint32 input)
{
    qDebug() << Q_FUNC_INFO;

    QString str;
/*
    str += QString("<HTML>");
    str += QString("<HEAD>");
    str += QString("<TITLE>%1</TITLE>").arg(name());
    str += QString("</HEAD>");
    str += QString("<BODY>");
*/
    if (input == QLCIOPlugin::invalidLine())
    {
        str += QString("<BR><B>%1</B>").arg(tr("No input support available."));
        return str;
    }

    MidiInputDevice* dev = inputDevice(input);
    if (dev != NULL)
    {
        QString status;
        str += QString("<H3>%1 %2</H3>").arg(tr("Input")).arg(inputs()[input]);
        str += QString("<P>");
        if (dev->isOpen() == true)
            status = tr("Open");
        else
            status = tr("Not Open");
        str += QString("%1: %2").arg(tr("Status")).arg(status);
        str += QString("</P>");
    }
    else
    {
        if (input < (quint32)inputs().length())
            str += QString("<H3>%1 %2</H3>").arg(tr("Invalid Input")).arg(inputs()[input]);
    }

    str += QString("</BODY>");
    str += QString("</HTML>");

    return str;
}

void MidiPlugin::sendFeedBack(quint32 universe, quint32 output, quint32 channel, uchar value, const QVariant &params)
{
    qDebug() << "[sendFeedBack] universe:" << universe << ", output:" << output;

    MidiOutputDevice* dev = outputDevice(output);
    // (DMX Total Control: only to a port this universe opened, at its line:
    // never the LEDs of a controller to the device that took its number)
    if (dev != NULL && dev->isOpen() && dev->openUniverse() == universe && dev->openLine() == output)
    {
        qDebug() << "[sendFeedBack] Dev:" << dev->name() << ", channel:" << channel << ", value:" << value << dev->sendNoteOff();
        uchar cmd = 0;
        uchar data1 = 0, data2 = 0;
        int midiChannel = dev->midiChannel();
        if (params.isValid() && params.toInt() >= 0)
            midiChannel += params.toInt();

        if (QLCMIDIProtocol::feedbackToMidi(channel, value, midiChannel, dev->sendNoteOff(),
                                        &cmd, &data1, &data2) == true)
        {
            qDebug() << "[sendFeedBack] cmd:" << cmd << "data1:" << data1 << "data2:" << data2;
            dev->writeFeedback(cmd, data1, data2);
        }
    }
}

void MidiPlugin::sendSysEx(quint32 output, const QByteArray &data)
{
    qDebug() << "sendSysEx data: " << data;

    // (DMX Total Control: the patches send theirs through setParameter(),
    // KPluginSendSysEx, to the port their universe opened)
    MidiOutputDevice* dev = outputDevice(output);
    if (dev != NULL)
        dev->writeSysEx(data);
}

MidiInputDevice* MidiPlugin::inputDevice(quint32 input) const
{
    if (input < quint32(m_enumerator->inputDevices().size()))
        return m_enumerator->inputDevices().at(input);
    else
        return NULL;
}

int MidiPlugin::emittingInput(const QVariant &uid) const
{
    // DMX Total Control: the device that sent it, itself (two ports may
    // share a UID: a name without its SetupAPI entry), still in the list
    // and open: a value queued before its port went is dropped. The sender
    // is only compared, never read: it may be gone
    const QObject *from = sender();
    const QList<MidiInputDevice*> devices = m_enumerator->inputDevices();
    for (int i = 0; i < devices.size(); i++)
    {
        MidiInputDevice *dev = devices.at(i);
        if (dev == from)
            return (dev->uid() == uid && dev->isOpen()) ? i : -1;
    }
    return -1;
}

quint32 MidiPlugin::emittingUniverse(int input) const
{
    // DMX Total Control: the universe that opened it; a line that more than
    // one patch has (a QLC+ show that patches one input into two universes)
    // keeps «any universe», as before
    int patches = 0;
    for (auto it = m_universesMap.cbegin(); it != m_universesMap.cend(); ++it)
    {
        if (it.value().inputLine == quint32(input))
            patches++;
    }
    if (patches > 1)
        return UINT_MAX;
    return m_enumerator->inputDevices().at(input)->openUniverse();
}

void MidiPlugin::slotValueChanged(const QVariant& uid, ushort channel, uchar value)
{
    // DMX Total Control: with the universe that opened it (its patch alone
    // takes it: not the one of a line that has its number now)
    const int i = emittingInput(uid);
    if (i >= 0)
    {
        emit valueChanged(emittingUniverse(i), i, channel, value,
                          channel == CHANNEL_OFFSET_MBC_BEAT ? "beat" : "");
    }
}

void MidiPlugin::slotKeyValueChanged(const QVariant& uid, ushort channel, uchar value, const QString& key)
{
    // DMX Total Control: the MIDI timecode, with its time in the key
    const int i = emittingInput(uid);
    if (i >= 0)
        emit valueChanged(emittingUniverse(i), i, channel, value, key);
}

void MidiPlugin::slotSysExReceived(const QVariant& uid, const QByteArray& message)
{
    const int i = emittingInput(uid);
    if (i >= 0)
        emit sysExReceived(emittingUniverse(i), i, message);
}

/*****************************************************************************
 * Configuration
 *****************************************************************************/

void MidiPlugin::configure()
{
    qDebug() << Q_FUNC_INFO;
    ConfigureMidiPlugin cmp(this);
    cmp.exec();

    // walk the universe map to update/add the
    // plugin custom parameters
    QMap<quint32, PluginUniverseDescriptor>::iterator it = m_universesMap.begin();
    for (; it != m_universesMap.end(); it++)
    {
        const quint32 universe = it.key();
        it.value().inputParameters.clear();

        quint32 inLine = it.value().inputLine;

        if (inLine != UINT_MAX)
        {
            MidiInputDevice *dev = inputDevice(inLine);
            if (dev != NULL)
            {
                if (dev->midiChannel() != 0)
                    QLCIOPlugin::setParameter(universe, inLine, Input,
                                              MIDI_MIDICHANNEL, dev->midiChannel());
                else
                    QLCIOPlugin::unSetParameter(universe, inLine, Input, MIDI_MIDICHANNEL);

                if (dev->mode() != MidiDevice::ControlChange)
                    QLCIOPlugin::setParameter(universe, inLine, Input,
                                              MIDI_MODE, MidiDevice::modeToString(dev->mode()));
                else
                    QLCIOPlugin::unSetParameter(universe, inLine, Input, MIDI_MODE);

                if (dev->midiTemplateName().isEmpty() == false)
                    QLCIOPlugin::setParameter(universe, inLine, Input,
                                              MIDI_INITMESSAGE, dev->midiTemplateName());
                else
                    QLCIOPlugin::unSetParameter(universe, inLine, Input, MIDI_INITMESSAGE);
            }
            else
                qDebug() << "[MIDI] couldn't find device for line:" << inLine;
        }

        it.value().outputParameters.clear();

        quint32 outLine = it.value().outputLine;

        if (outLine != UINT_MAX)
        {
            MidiOutputDevice *dev = outputDevice(outLine);
            if (dev != NULL)
            {
                if (dev->midiChannel() != 0)
                    QLCIOPlugin::setParameter(universe, outLine, Output,
                                              MIDI_MIDICHANNEL, dev->midiChannel());
                if (dev->mode() != MidiDevice::ControlChange)
                    QLCIOPlugin::setParameter(universe, outLine, Output,
                                              MIDI_MODE, MidiDevice::modeToString(dev->mode()));
                if (dev->midiTemplateName().isEmpty() == false)
                    QLCIOPlugin::setParameter(universe, outLine, Output,
                                              MIDI_INITMESSAGE, dev->midiTemplateName());
            }
            else
                qDebug() << "[MIDI] couldn't find device for line:" << outLine;
        }
    }
}

bool MidiPlugin::canConfigure() const
{
    qDebug() << Q_FUNC_INFO;
    return true;
}

void MidiPlugin::setParameter(quint32 universe, quint32 line, Capability type,
                              QString name, QVariant value)
{
    // DMX Total Control: a SysEx message to send now (OutputPatch::sendSysEx),
    // not a parameter: nothing is kept. Only to a port this universe opened
    if (type == Output && name == KPluginSendSysEx)
    {
        MidiOutputDevice *out = outputDevice(line);
        if (out != NULL && out->isOpen() && out->openUniverse() == universe && out->openLine() == line)
            out->writeSysEx(value.toByteArray());
        return;
    }

    MidiDevice *dev = NULL;
    if (type == Input)
        dev = qobject_cast<MidiDevice*>(inputDevice(line));
    else if (type == Output)
        dev = qobject_cast<MidiDevice*>(outputDevice(line));

    if (dev != NULL)
    {
        // DMX Total Control: a port takes the settings of the universe that
        // opened it only (not of a patch whose line it took, nor of one
        // that didn't open it: that one gives them again once it opens);
        // the plugin keeps them all, for the show
        MidiDevice *noteOff = qobject_cast<MidiDevice*>(outputDevice(line));
        if (name == "midichannel" && dev->openUniverse() == universe)
            dev->setMidiChannel(value.toInt());
        else if (name == "mode" && dev->openUniverse() == universe)
            dev->setMode(MidiDevice::stringToMode(value.toString()));
        else if (name == "initmessage" && dev->openUniverse() == universe)
            dev->setMidiTemplateName(value.toString());
        else if (name == "MIDISendNoteOff")
        {
            dev = noteOff;
            if (dev != NULL && dev->openUniverse() == universe)
                dev->setSendNoteOff(value.toBool());
        }

        QLCIOPlugin::setParameter(universe, line, type, name, value);
    }
}

/*****************************************************************************
 * Midi templates
 *****************************************************************************/

QDir MidiPlugin::userMidiTemplateDirectory() const
{
    return QLCFile::userDirectory(QString(USERMIDITEMPLATEDIR), QString(MIDITEMPLATEDIR),
                                  QStringList() << QString("*%1").arg(KExtMidiTemplate));
}

QDir MidiPlugin::systemMidiTemplateDirectory() const
{
    return QLCFile::systemDirectory(QString(MIDITEMPLATEDIR), QString(KExtMidiTemplate));
}

bool MidiPlugin::addMidiTemplate(MidiTemplate* templ)
{
    Q_ASSERT(templ != NULL);

    /* Don't add the same temlate twice */
    if (m_midiTemplates.contains(templ) == false)
    {
        m_midiTemplates.append(templ);
        return true;
    }
    else
    {
        return false;
    }
}

MidiTemplate* MidiPlugin::midiTemplate(QString name) const
{
    QListIterator <MidiTemplate*> it(m_midiTemplates);
    while (it.hasNext() == true)
    {
        MidiTemplate* templ = it.next();

        qDebug() << "[MIDI] Add template param: " << name << " templ: " << templ->name();

        if (templ->name() == name)
            return templ;
    }

    return NULL;
}

void MidiPlugin::loadMidiTemplates(const QDir& dir)
{
    qDebug() << "[MIDI] loading Midi templates from " << dir.absolutePath();
    if (dir.exists() == false || dir.isReadable() == false)
        return;

    /* Go thru all found file entries and attempt to load a midi
       template from each of them. */
    QStringListIterator it(dir.entryList());
    while (it.hasNext() == true)
    {
        QString path = dir.absoluteFilePath(it.next());
        qDebug() << "[MIDI] Loading MIDI template:" << path;

        MidiTemplate* templ;

        templ = MidiTemplate::loader(path);

        if (templ != NULL)
        {
            addMidiTemplate(templ);
        } else
        {
            qWarning() << "[MIDI] Unable to load a MIDI template from" << path;
        }
    }
}

QList <MidiTemplate*> MidiPlugin::midiTemplates() const
{
    return m_midiTemplates;
}

/*****************************************************************************
 * Hotplug
 *****************************************************************************/

void MidiPlugin::slotDeviceAdded(uint vid, uint pid)
{
    qDebug() << Q_FUNC_INFO << QString::number(vid, 16) << QString::number(pid, 16);
#if defined(WIN32) || defined(Q_OS_WIN)
    // DMX Total Control: the ports open stay open (rescan() deleted them all)
    rescanIfChanged(false);
#elif !defined(__APPLE__) && !defined(Q_OS_MAC)
    m_enumerator->rescan();
#endif
}

void MidiPlugin::slotDeviceRemoved(uint vid, uint pid)
{
    qDebug() << Q_FUNC_INFO << QString::number(vid, 16) << QString::number(pid, 16);
#if defined(WIN32) || defined(Q_OS_WIN)
    // DMX Total Control: as slotDeviceAdded()
    rescanIfChanged(false);
#elif !defined(__APPLE__) && !defined(Q_OS_MAC)
    m_enumerator->rescan();
#endif
}
