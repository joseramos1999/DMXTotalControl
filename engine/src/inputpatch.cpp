/*
  Q Light Controller
  inputpatch.cpp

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

#include "qlcinputchannel.h"
#include "qlcioplugin.h"
#include "inputpatch.h"
// (DMX Total Control: KPluginLinesByName, KPluginKeepsOpenLines)
#include "outputpatch.h"

#define GRACE_MS 1

/*****************************************************************************
 * Initialization
 *****************************************************************************/

InputPatch::InputPatch(QObject *parent)
    : QObject(parent)
    , m_universe(UINT_MAX)
    , m_plugin(NULL)
    , m_pluginLine(QLCIOPlugin::invalidLine())
    , m_profile(NULL)
    , m_lineNameIndex(0)
    , m_lineGone(false)
    , m_isOpen(false)
    , m_onAlias(false)
    , m_nextPageCh(USHRT_MAX)
    , m_prevPageCh(USHRT_MAX)
    , m_pageSetCh(USHRT_MAX)
{
}

InputPatch::InputPatch(quint32 inputUniverse, QObject* parent)
    : QObject(parent)
    , m_universe(inputUniverse)
    , m_plugin(NULL)
    , m_pluginLine(QLCIOPlugin::invalidLine())
    , m_profile(NULL)
    , m_lineNameIndex(0)
    , m_lineGone(false)
    , m_isOpen(false)
    , m_onAlias(false)
    , m_nextPageCh(USHRT_MAX)
    , m_prevPageCh(USHRT_MAX)
    , m_pageSetCh(USHRT_MAX)
{
}

InputPatch::~InputPatch()
{
    // (DMX Total Control: a line gone isn't this patch's: its number may be
    // another one's now)
    if (m_plugin != NULL && m_lineGone == false)
        m_plugin->closeInput(m_pluginLine, m_universe);
}

/*****************************************************************************
 * Properties
 *****************************************************************************/

bool InputPatch::set(QLCIOPlugin* plugin, quint32 input, QLCInputProfile* profile,
                     const QString &expectedName)
{
    bool result = false;

    qDebug() << "InputPatch::set - plugin:" << ((plugin == NULL)?"None":plugin->name())
             << ", line:" << input
             << ", profile:" << ((profile == NULL)?"None":profile->name());

    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine())
    {
        disconnect(m_plugin, SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)),
                   this, SLOT(slotValueChanged(quint32,quint32,quint32,uchar,QString)));
        // (DMX Total Control: not a line gone: its number may be another one's)
        if (m_lineGone == false)
            m_plugin->closeInput(m_pluginLine, m_universe);
    }

    // DMX Total Control: a patch that waited for its line had its settings
    // only kept here (setPluginParameter()): set on a line of the same
    // plugin, it gives them to that line, as reconnect() would (else they
    // would be lost, and Save would write none). Set on another plugin, they
    // are not that one's settings: forgotten
    const bool carry = m_lineGone && m_plugin != NULL && m_plugin == plugin;
    if (m_lineGone && plugin != m_plugin)
        m_parametersCache.clear();

    m_plugin = plugin;
    m_pluginLine = input;
    m_profile = profile;
    m_lineGone = false;
    m_isOpen = false;
    // (DMX Total Control: a line set anew is its own line)
    m_lineAlias.clear();
    m_onAlias = false;

    // DMX Total Control: its device isn't there (a show opened before it was
    // plugged in): it waits for it by its name, not on the line that has its
    // number (connected: its values come once reconnect() finds it)
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine() &&
        m_plugin->property(KPluginLinesByName).toBool() &&
        expectedName.isEmpty() == false && expectedName != KInputNone &&
        m_plugin->inputs().contains(expectedName) == false)
    {
        m_lineName = expectedName;
        m_lineNameIndex = 0;
        m_lineGone = true;
        connect(m_plugin, SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)),
                this, SLOT(slotValueChanged(quint32,quint32,quint32,uchar,QString)));
        emit pluginNameChanged();
        emit inputNameChanged();
        if (m_profile != NULL)
        {
            setProfilePageControls();
            emit profileNameChanged();
        }
        return false;
    }
    rememberLineName();

    if (m_plugin != NULL)
    {
        emit pluginNameChanged();
        if (m_pluginLine != QLCIOPlugin::invalidLine())
            emit inputNameChanged();
        if (m_profile != NULL)
            emit profileNameChanged();
    }

    /* Open the assigned plugin input */
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine())
    {
        connect(m_plugin, SIGNAL(valueChanged(quint32,quint32,quint32,uchar,QString)),
                this, SLOT(slotValueChanged(quint32,quint32,quint32,uchar,QString)));
        result = m_plugin->openInput(m_pluginLine, m_universe);
        m_isOpen = result;

        // (DMX Total Control: the settings it kept while it waited)
        if (carry && result)
        {
            QMap<QString, QVariant>::iterator it = m_parametersCache.begin();
            for (; it != m_parametersCache.end(); it++)
                m_plugin->setParameter(m_universe, m_pluginLine, QLCIOPlugin::Input, it.key(), it.value());
        }

        if (m_profile != NULL)
            setProfilePageControls();
    }
    return result;
}

void InputPatch::rememberLineName()
{
    m_lineName.clear();
    m_lineNameIndex = 0;
    if (m_plugin == NULL || m_pluginLine == QLCIOPlugin::invalidLine())
        return;

    const QStringList lines = m_plugin->inputs();
    if (m_pluginLine >= quint32(lines.size()))
        return;
    m_lineName = lines.at(m_pluginLine);
    for (quint32 i = 0; i < m_pluginLine; i++)
    {
        if (lines.at(i) == m_lineName)
            m_lineNameIndex++;
    }
}

bool InputPatch::lineGone() const
{
    return m_lineGone;
}

bool InputPatch::isOpen() const
{
    return m_isOpen;
}

QString InputPatch::lineName() const
{
    return m_lineName;
}

void InputPatch::setLineAlias(const QString &name)
{
    m_lineAlias = name;
}

QString InputPatch::lineAlias() const
{
    return m_onAlias && m_lineGone == false ? m_lineAlias : QString();
}

bool InputPatch::reopen()
{
    if (m_plugin == NULL || m_pluginLine == QLCIOPlugin::invalidLine() || m_lineGone || m_isOpen == false)
        return m_isOpen;
    m_plugin->closeInput(m_pluginLine, m_universe);
    m_isOpen = m_plugin->openInput(m_pluginLine, m_universe);
    if (m_isOpen)
    {
        // (a port closed forgets what it was given)
        QMap<QString, QVariant>::iterator it = m_parametersCache.begin();
        for (; it != m_parametersCache.end(); it++)
            m_plugin->setParameter(m_universe, m_pluginLine, QLCIOPlugin::Input, it.key(), it.value());
        if (m_profile != NULL)
            setProfilePageControls();
    }
    return m_isOpen;
}

bool InputPatch::set(QLCInputProfile *profile)
{
    if (m_plugin == NULL || m_pluginLine == QLCIOPlugin::invalidLine())
        return false;

    m_profile = profile;

    if (m_profile != NULL)
        setProfilePageControls();

    emit profileNameChanged();

    return true;
}

bool InputPatch::reconnect()
{
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine())
    {
        // DMX Total Control: a plugin that numbers its lines anew when it
        // rescans: the line of this patch by its name (the same one of the
        // lines with that name), never the one that took its number. Not
        // there (unplugged), it waits, taking no value (as OutputPatch)
        const bool byName = m_plugin->property(KPluginLinesByName).toBool() && m_lineName.isEmpty() == false;
        const quint32 before = m_pluginLine;
        bool wasGone = false;
        // (DMX Total Control: from the line of another name to its own one,
        // or the other way: another device, not a number that changed)
        bool switched = false;
        if (byName)
        {
            const QStringList lines = m_plugin->inputs();
            int found = -1;
            for (int i = 0, same = 0; i < lines.size() && found < 0; i++)
            {
                if (lines.at(i) == m_lineName && same++ == m_lineNameIndex)
                    found = i;
            }
            // DMX Total Control: its own line isn't there: the one it may use
            // as its own (setLineAlias()); its own line, there again, wins and
            // the other one is closed (at its number now)
            bool onAlias = false;
            if (found < 0 && m_lineAlias.isEmpty() == false)
            {
                found = int(lines.indexOf(m_lineAlias));
                onAlias = found >= 0;
            }
            if (found >= 0 && onAlias == false && m_lineAlias.isEmpty() == false)
            {
                // (its own line again: the other one is not its own any more)
                const int alias = int(lines.indexOf(m_lineAlias));
                if (m_onAlias && m_lineGone == false && alias >= 0)
                    m_plugin->closeInput(quint32(alias), m_universe);
                m_lineAlias.clear();
            }
            switched = found >= 0 && m_lineGone == false && onAlias != m_onAlias;
            m_onAlias = onAlias;
            wasGone = m_lineGone;
            m_lineGone = found < 0;
            if (m_lineGone)
            {
                m_isOpen = false;
                if (wasGone == false)
                {
                    // (what it sent before it went, not passed on yet: dropped)
                    QMutexLocker inputBufferLocker(&m_inputBufferMutex);
                    m_inputBuffer.clear();
                    inputBufferLocker.unlock();
                    emit inputNameChanged();
                }
                return false;
            }
            m_pluginLine = quint32(found);
            if (wasGone || switched)
                emit inputNameChanged();
        }

        // DMX Total Control: a plugin that keeps its lines open when it
        // rescans (KPluginKeepsOpenLines): never closed here. Still open at
        // its number, nothing at all; at another one, only opened there
        // (another device, its own line or the alias: opened)
        if (byName && m_plugin->property(KPluginKeepsOpenLines).toBool())
        {
            if (wasGone == false && m_isOpen && switched == false)
            {
                if (m_pluginLine != before)
                    m_isOpen = m_plugin->openInput(m_pluginLine, m_universe);
                return m_isOpen;
            }
        }
        else
        {
            m_plugin->closeInput(m_pluginLine, m_universe);
#if defined(WIN32) || defined(Q_OS_WIN)
            Sleep(GRACE_MS);
#else
            usleep(GRACE_MS * 1000);
#endif
        }
        bool ret = m_plugin->openInput(m_pluginLine, m_universe);
        m_isOpen = ret;
        if (ret == true)
        {
            QMap<QString, QVariant>::iterator it = m_parametersCache.begin();
            for (; it != m_parametersCache.end(); it++)
            {
                qDebug() << "[InputPatch] restoring parameter:" << it.key() << it.value();
                m_plugin->setParameter(m_universe, m_pluginLine, QLCIOPlugin::Input, it.key(), it.value());
            }
            // (DMX Total Control: back after it was gone: the settings of
            // its profile, which it couldn't get while it waited)
            if (wasGone && m_profile != NULL)
                setProfilePageControls();
            // (one set while its device wasn't there learns the name of its
            // line now)
            if (m_lineName.isEmpty())
                rememberLineName();
        }
        return ret;
    }
    return false;
}

QLCIOPlugin* InputPatch::plugin() const
{
    return m_plugin;
}

QString InputPatch::pluginName() const
{
    if (m_plugin != NULL)
        return m_plugin->name();
    else
        return KInputNone;
}

quint32 InputPatch::input() const
{
    return m_pluginLine;
}

QString InputPatch::inputName() const
{
    // (DMX Total Control: a line gone: the one it waits for, also saved with
    // the show; and while it uses another line as its own, setLineAlias())
    if (m_lineGone || m_onAlias)
        return m_lineName;
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine() &&
            m_pluginLine < quint32(m_plugin->inputs().count()))
        return m_plugin->inputs()[m_pluginLine];
    else
        return KInputNone;
}

QString InputPatch::inputUID() const
{
    if (m_lineGone || m_onAlias)
        return QString();
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine() &&
            m_pluginLine < quint32(m_plugin->inputs().count()))
        return m_plugin->inputsUID()[m_pluginLine];
    else
        return KInputNone;
}

QLCInputProfile* InputPatch::profile() const
{
    return m_profile;
}

QString InputPatch::profileName() const
{
    if (m_profile != NULL)
        return m_profile->name();
    else
        return KInputNone;
}

bool InputPatch::isPatched() const
{
    return input() != QLCIOPlugin::invalidLine();
}

void InputPatch::setPluginParameter(QString prop, QVariant value)
{
    qDebug() << "[InputPatch] caching parameter:" << prop << value;
    m_parametersCache[prop] = value;
    // (DMX Total Control: a line gone: it gets them when it comes back)
    if (m_plugin != NULL && m_lineGone == false)
        m_plugin->setParameter(m_universe, m_pluginLine, QLCIOPlugin::Input, prop, value);
}

QMap<QString, QVariant> InputPatch::getPluginParameters()
{
    // (DMX Total Control: a line gone: the ones it will get, saved with the show)
    if (m_lineGone)
        return m_parametersCache;
    if (m_plugin != NULL)
        return m_plugin->getParameters(m_universe, m_pluginLine, QLCIOPlugin::Input);

    return QMap<QString, QVariant>();
}

void InputPatch::slotValueChanged(quint32 universe, quint32 input, quint32 channel,
                                  uchar value, const QString& key)
{
    // DMX Total Control: nothing while its line is gone (its number may be
    // another device's now), nor while it isn't open: always connected to
    // the map (InputOutputMap::setInputPatch), it passes values only once
    // reconnect() opened it, as before, when only an open patch was
    if (m_lineGone || m_isOpen == false)
        return;

    // In case we have several lines connected to the same plugin, emit only
    // such values that belong to this particular patch.
    if (input == m_pluginLine)
    {
        if (universe == UINT_MAX || universe == m_universe)
        {
            QMutexLocker inputBufferLocker(&m_inputBufferMutex);
            InputValue val(value, key);
            if (m_inputBuffer.contains(channel))
            {
                InputValue const& curVal = m_inputBuffer.value(channel);
                if (curVal.value != val.value)
                {
                    // Every ON/OFF changes must pass through
                    if (curVal.value == 0 || val.value == 0)
                    {
                        emit inputValueChanged(m_universe, channel, curVal.value, curVal.key);
                    }
                    m_inputBuffer.insert(channel, val);
                }
            }
            else
            {
                m_inputBuffer.insert(channel, val);
            }
        }
    }
}

void InputPatch::setProfilePageControls()
{
    if (m_profile != NULL)
    {
        // (DMX Total Control: not on a line gone: reconnect() sends them)
        if (m_plugin != NULL && m_lineGone == false)
        {
            QMap<QString, QVariant> settings = m_profile->globalSettings();
            if (settings.isEmpty() == false)
            {
                QMapIterator <QString,QVariant> it(settings);
                while (it.hasNext() == true)
                {
                    it.next();
                    m_plugin->setParameter(m_universe, m_pluginLine, QLCIOPlugin::Input, it.key(), it.value());
                }
            }
        }
        QMapIterator <quint32,QLCInputChannel*> it(m_profile->channels());
        while (it.hasNext() == true)
        {
            it.next();
            QLCInputChannel *ch = it.value();
            if (ch != NULL)
            {
                if (m_nextPageCh == USHRT_MAX && ch->type() == QLCInputChannel::NextPage)
                    m_nextPageCh = m_profile->channelNumber(ch);
                else if (m_prevPageCh == USHRT_MAX && ch->type() == QLCInputChannel::PrevPage)
                    m_prevPageCh = m_profile->channelNumber(ch);
                else if (m_pageSetCh == USHRT_MAX && ch->type() == QLCInputChannel::PageSet)
                    m_pageSetCh = m_profile->channelNumber(ch);
            }
        }
    }
}

void InputPatch::flush(quint32 universe)
{
    if (universe == UINT_MAX || universe == m_universe)
    {
        QMutexLocker inputBufferLocker(&m_inputBufferMutex);
        for (QHash<quint32, InputValue>::const_iterator it = m_inputBuffer.begin(); it != m_inputBuffer.end(); ++it)
        {
            emit inputValueChanged(m_universe, it.key(), it.value().value, it.value().key);
        }
        m_inputBuffer.clear();
    }
}
