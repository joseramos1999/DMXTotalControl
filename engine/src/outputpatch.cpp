/*
  Q Light Controller
  outputpatch.cpp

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
#   define WIN32_LEAN_AND_MEAN
#   include <Windows.h>
#else
#   include <unistd.h>
#endif

#include <QStringList>
#include <QVariant>

#include "qlcioplugin.h"
#include "outputpatch.h"

#define GRACE_MS 1

/*****************************************************************************
 * Initialization
 *****************************************************************************/

OutputPatch::OutputPatch(QObject* parent)
    : QObject(parent)
    , m_plugin(NULL)
    , m_pluginLine(QLCIOPlugin::invalidLine())
    , m_universe(UINT_MAX)
    , m_lineNameIndex(0)
    , m_lineGone(false)
    , m_isOpen(false)
    , m_onAlias(false)
    , m_paused(false)
    , m_blackout(false)
{
}

OutputPatch::OutputPatch(quint32 universe, QObject* parent)
    : QObject(parent)
    , m_plugin(NULL)
    , m_pluginLine(QLCIOPlugin::invalidLine())
    , m_universe(universe)
    , m_lineNameIndex(0)
    , m_lineGone(false)
    , m_isOpen(false)
    , m_onAlias(false)
    , m_paused(false)
    , m_blackout(false)
{
}

OutputPatch::~OutputPatch()
{
    // (a line gone isn't this patch's: its number may be another one's now)
    if (m_plugin != NULL && m_lineGone == false)
        m_plugin->closeOutput(m_pluginLine, m_universe);
}

/****************************************************************************
 * Plugin & Output
 ****************************************************************************/

bool OutputPatch::set(QLCIOPlugin* plugin, quint32 output, const QString &expectedName)
{
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine() && m_lineGone == false)
        m_plugin->closeOutput(m_pluginLine, m_universe);

    // DMX Total Control: a patch that waited for its line had its settings
    // only kept here (setPluginParameter()): set on a line of the same
    // plugin, it gives them to that line, as reconnect() would (else they
    // would be lost, and Save would write none). Else they are not the
    // settings of the line it is set on (a line opens with its own):
    // forgotten
    const bool carry = m_lineGone && m_plugin != NULL && m_plugin == plugin;
    if (carry == false)
        m_parametersCache.clear();

    m_plugin = plugin;
    m_pluginLine = output;
    m_lineGone = false;
    m_isOpen = false;
    // (DMX Total Control: a line set anew is its own line)
    m_lineAlias.clear();
    m_onAlias = false;

    // DMX Total Control: its interface isn't there (a show opened before it
    // was plugged in): it waits for it by its name, not on the line that
    // has its number
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine() &&
        m_plugin->property(KPluginLinesByName).toBool() &&
        expectedName.isEmpty() == false && expectedName != KOutputNone &&
        m_plugin->outputs().contains(expectedName) == false)
    {
        m_lineName = expectedName;
        m_lineNameIndex = 0;
        m_lineGone = true;
        emit pluginNameChanged();
        emit outputNameChanged();
        return false;
    }
    rememberLineName();

    if (m_plugin != NULL)
    {
        emit pluginNameChanged();
        if (m_pluginLine != QLCIOPlugin::invalidLine())
            emit outputNameChanged();
    }

    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine())
        m_isOpen = m_plugin->openOutput(m_pluginLine, m_universe);

    // (DMX Total Control: the settings it kept while it waited)
    if (carry && m_isOpen)
    {
        QMap<QString, QVariant>::iterator it = m_parametersCache.begin();
        for (; it != m_parametersCache.end(); it++)
            m_plugin->setParameter(m_universe, m_pluginLine, QLCIOPlugin::Output, it.key(), it.value());
    }

    return m_isOpen;
}

void OutputPatch::rememberLineName()
{
    m_lineName.clear();
    m_lineNameIndex = 0;
    if (m_plugin == NULL || m_pluginLine == QLCIOPlugin::invalidLine())
        return;

    const QStringList lines = m_plugin->outputs();
    if (m_pluginLine >= quint32(lines.size()))
        return;
    m_lineName = lines.at(m_pluginLine);
    for (quint32 i = 0; i < m_pluginLine; i++)
    {
        if (lines.at(i) == m_lineName)
            m_lineNameIndex++;
    }
}

bool OutputPatch::lineGone() const
{
    return m_lineGone;
}

bool OutputPatch::isOpen() const
{
    return m_isOpen;
}

QString OutputPatch::lineName() const
{
    return m_lineName;
}

void OutputPatch::setLineAlias(const QString &name)
{
    m_lineAlias = name;
}

QString OutputPatch::lineAlias() const
{
    return m_onAlias && m_lineGone == false ? m_lineAlias : QString();
}

bool OutputPatch::reopen()
{
    if (m_plugin == NULL || m_pluginLine == QLCIOPlugin::invalidLine() || m_lineGone || m_isOpen == false)
        return m_isOpen;
    m_plugin->closeOutput(m_pluginLine, m_universe);
    m_isOpen = m_plugin->openOutput(m_pluginLine, m_universe);
    if (m_isOpen)
    {
        // (a port closed forgets what it was given)
        QMap<QString, QVariant>::iterator it = m_parametersCache.begin();
        for (; it != m_parametersCache.end(); it++)
            m_plugin->setParameter(m_universe, m_pluginLine, QLCIOPlugin::Output, it.key(), it.value());
    }
    return m_isOpen;
}

bool OutputPatch::reconnect()
{
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine())
    {
        // DMX Total Control: a plugin that numbers its lines anew when it
        // rescans: the line of this patch by its name (the same one of the
        // lines with that name), never the one that took its number. Not
        // there (unplugged), it waits, writing nowhere
        const bool byName = m_plugin->property(KPluginLinesByName).toBool() && m_lineName.isEmpty() == false;
        const quint32 before = m_pluginLine;
        bool wasGone = false;
        // (DMX Total Control: from the line of another name to its own one,
        // or the other way: another device, not a number that changed)
        bool switched = false;
        if (byName)
        {
            const QStringList lines = m_plugin->outputs();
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
                    m_plugin->closeOutput(quint32(alias), m_universe);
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
                    emit outputNameChanged();
                return false;
            }
            m_pluginLine = quint32(found);
            if (wasGone || switched)
                emit outputNameChanged();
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
                    m_isOpen = m_plugin->openOutput(m_pluginLine, m_universe);
                return m_isOpen;
            }
        }
        else
        {
            m_plugin->closeOutput(m_pluginLine, m_universe);
#if defined(WIN32) || defined(Q_OS_WIN)
            Sleep(GRACE_MS);
#else
            usleep(GRACE_MS * 1000);
#endif
        }
        bool ret = m_plugin->openOutput(m_pluginLine, m_universe);
        m_isOpen = ret;
        if (ret == true)
        {
            QMap<QString, QVariant>::iterator it = m_parametersCache.begin();
            for (; it != m_parametersCache.end(); it++)
                m_plugin->setParameter(m_universe, m_pluginLine, QLCIOPlugin::Output, it.key(), it.value());
            // (DMX Total Control: one set while its interface wasn't there
            // learns the name of its line now)
            if (m_lineName.isEmpty())
                rememberLineName();
        }
        return ret;
    }
    return false;
}

QString OutputPatch::pluginName() const
{
    if (m_plugin != NULL)
        return m_plugin->name();
    else
        return KOutputNone;
}

QLCIOPlugin* OutputPatch::plugin() const
{
    return m_plugin;
}

QString OutputPatch::outputName() const
{
    // (a line gone: the one it waits for, also saved with the show; and
    // while it uses another line as its own, setLineAlias())
    if (m_lineGone || m_onAlias)
        return m_lineName;
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine() &&
        m_pluginLine < quint32(m_plugin->outputs().size()))
    {
        return m_plugin->outputs()[m_pluginLine];
    }
    else
    {
        return KOutputNone;
    }
}

QString OutputPatch::outputUID() const
{
    if (m_lineGone || m_onAlias)
        return QString();
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine() &&
        m_pluginLine < quint32(m_plugin->outputs().size()))
    {
        return m_plugin->outputsUID()[m_pluginLine];
    }
    else
    {
        return KOutputNone;
    }
}

quint32 OutputPatch::output() const
{
    return m_pluginLine;
}

bool OutputPatch::isPatched() const
{
    return output() != QLCIOPlugin::invalidLine() && m_plugin != NULL;
}

void OutputPatch::setPluginParameter(QString prop, QVariant value)
{
    {
        QMutexLocker locker(&m_parametersMutex);
        m_parametersCache[prop] = value;
    }
    // (a line gone: it gets them when it comes back)
    if (m_plugin != NULL && m_lineGone == false)
        m_plugin->setParameter(m_universe, m_pluginLine, QLCIOPlugin::Output, prop, value);
}

QMap<QString, QVariant> OutputPatch::getPluginParameters()
{
    // DMX Total Control: as they were set. A plugin keeps those of one line of
    // each universe: with two of its lines in it they would get mixed (and
    // those of a line that doesn't open would be lost)
    QMutexLocker locker(&m_parametersMutex);
    return m_parametersCache;
}

void OutputPatch::unsetPluginParameter(const QString &prop)
{
    {
        QMutexLocker locker(&m_parametersMutex);
        m_parametersCache.remove(prop);
    }
    if (m_plugin != NULL && m_lineGone == false)
        m_plugin->unSetParameter(m_universe, m_pluginLine, QLCIOPlugin::Output, prop);
}

void OutputPatch::sendSysEx(const QByteArray &message)
{
    // DMX Total Control: once, now (not in m_parametersCache: reconnect()
    // doesn't send it again, and the show doesn't save it)
    if (m_plugin == NULL || m_pluginLine == QLCIOPlugin::invalidLine() || m_lineGone)
        return;
    m_plugin->setParameter(m_universe, m_pluginLine, QLCIOPlugin::Output, KPluginSendSysEx, message);
    // (a plugin without SysEx may keep any parameter it gets, and the show
    // saves those: not this one)
    m_plugin->unSetParameter(m_universe, m_pluginLine, QLCIOPlugin::Output, KPluginSendSysEx);
}

/*****************************************************************************
 * Value dump
 *****************************************************************************/
bool OutputPatch::paused() const
{
    return m_paused;
}

void OutputPatch::setPaused(bool paused)
{
    if (m_paused == paused)
        return;

    m_paused = paused;

    if (m_pauseBuffer.length())
        m_pauseBuffer.clear();

    emit pausedChanged(m_paused);
}

bool OutputPatch::blackout() const
{
    return m_blackout;
}

void OutputPatch::setBlackout(bool blackout)
{
    if (m_blackout == blackout)
        return;

    m_blackout = blackout;
    emit blackoutChanged(m_blackout);
}

void OutputPatch::dump(quint32 universe, const QByteArray& data, bool dataChanged)
{
    /* Don't do anything if there is no plugin and/or output line. */
    // (DMX Total Control: nor while its line is gone: its number may be
    // another interface's now)
    if (m_plugin != NULL && m_pluginLine != QLCIOPlugin::invalidLine() && m_lineGone == false)
    {
        if (m_paused)
        {
            if (m_pauseBuffer.isNull())
                m_pauseBuffer.append(data);

            m_plugin->writeUniverse(universe, m_pluginLine, m_pauseBuffer, dataChanged);
        }
        else
        {
            m_plugin->writeUniverse(universe, m_pluginLine, data, dataChanged);
        }
    }
}
