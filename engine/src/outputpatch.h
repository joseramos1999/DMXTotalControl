/*
  Q Light Controller
  outputpatch.h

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

#ifndef OUTPUTPATCH_H
#define OUTPUTPATCH_H

#include <QObject>
#include <atomic>
#include <QMutex>
#include <QMap>

class QLCIOPlugin;

/** @addtogroup engine Engine
 * @{
 */

#define KOutputNone QObject::tr("None")

/** DMX Total Control: a plugin with this property (true) numbers its lines
 *  anew when it rescans its devices (DMX USB: an interface plugged in or
 *  out): its patches find their line again by its name, never the line that
 *  took its number, and wait while it isn't there */
#define KPluginLinesByName "linesByName"

/** DMX Total Control: a plugin with KPluginLinesByName whose rescans keep
 *  the lines still there open (and the network plugins, whose lines never
 *  change their number in a session). Its patches never close their line
 *  in reconnect(): a line still open at its number is not touched at all;
 *  open at another number, it is only opened there (the plugin learns its
 *  new number); back after it was gone, or not open, it is opened */
#define KPluginKeepsOpenLines "keepsOpenLines"

/** DMX Total Control: the plugin parameter that sends a SysEx message on
 *  a line (MIDI) at once. It is never kept: see OutputPatch::sendSysEx() */
#define KPluginSendSysEx "DTCSendSysEx"

/** DMX Total Control: the parameter of an output that sends what is programmed
 *  while Blind is on (Universe::setPreview). Kept and saved with the ones of
 *  its plugin, which never gets it */
#define KOutputBlindPreview "blindPreview"

#define KXMLQLCOutputPatch          QStringLiteral("Patch")
#define KXMLQLCOutputPatchUniverse  QStringLiteral("Universe")
#define KXMLQLCOutputPatchPlugin    QStringLiteral("Plugin")
#define KXMLQLCOutputPatchOutput    QStringLiteral("Output")

class OutputPatch : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY(OutputPatch)

    Q_PROPERTY(QString outputName READ outputName NOTIFY outputNameChanged)
    Q_PROPERTY(QString pluginName READ pluginName NOTIFY pluginNameChanged)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)
    Q_PROPERTY(bool blackout READ blackout WRITE setBlackout NOTIFY blackoutChanged)

    /********************************************************************
     * Initialization
     ********************************************************************/
public:
    OutputPatch(QObject* parent = 0);
    OutputPatch(quint32 universe, QObject* parent = 0);
    virtual ~OutputPatch();

    /********************************************************************
     * Plugin & output
     ********************************************************************/
public:
    /**
     * Set the plugin to use and the plugin line number to output data on.
     * DMX Total Control: $expectedName, the name of the line saved with it
     * (a show, the defaults): with a plugin with KPluginLinesByName, a line
     * of that name that isn't there is waited for (lineGone()), and the
     * line with that number isn't opened
     */
    bool set(QLCIOPlugin* plugin, quint32 output, const QString &expectedName = QString());

    /**
     * If a valid plugin and line have been set, close
     * the output line and re-open it again
     */
    bool reconnect();

    /** The plugin instance that has been assigned to a patch */
    QLCIOPlugin* plugin() const;

    /** Friendly name of the plugin assigned to a patch ("None" if none) */
    QString pluginName() const;

    /** An output line provided by the assigned plugin */
    quint32 output() const;

    /** Friendly name of the assigned output line */
    QString outputName() const;

    /** Stable UID of the assigned output line, used for project XML persistence */
    QString outputUID() const;

    /** Returns true if a valid plugin line has been set */
    bool isPatched() const;

    /** Set a parameter specific to the patched plugin */
    void setPluginParameter(QString prop, QVariant value);

    /** Retrieve the map of custom parameters set to the patched plugin */
    QMap<QString, QVariant> getPluginParameters();

    /** DMX Total Control: forget the parameter $prop */
    void unsetPluginParameter(const QString &prop);

    /** DMX Total Control: send a SysEx $message on the line (a controller
     *  put in a mode). Unlike setPluginParameter() it is not kept: not sent
     *  again on reconnect(), never saved with the show (a plugin that keeps
     *  any parameter forgets it at once). A line gone or none: nothing */
    void sendSysEx(const QByteArray &message);

signals:
    void outputNameChanged();
    void pluginNameChanged();

public:
    /** DMX Total Control: its line is gone (a plugin with KPluginLinesByName
     *  rescanned without it: an interface unplugged). It writes nowhere, and
     *  outputName() is the name of that line, until reconnect() finds it */
    bool lineGone() const;

    /** DMX Total Control: the result of its last open (set(), reconnect()):
     *  false while its line is gone, and for a line there that didn't open */
    bool isOpen() const;

    /** DMX Total Control: the name of its line as it last saw it (the one it
     *  waits for while it is gone), without asking the plugin: empty when it
     *  never knew it (set by number while that line wasn't there) */
    QString lineName() const;

    /** DMX Total Control: the line of another name it may use as its own
     *  when its own isn't there (the LEDs of a controller that came back
     *  under a name Windows numbered anew), at the next reconnect():
     *  outputName() stays the name it waits for (saved, with an empty UID),
     *  and its own line, when it comes, wins again (the other one is closed
     *  and forgotten). Empty: none. set() forgets it
     *  (InputPatch::setLineAlias()) */
    void setLineAlias(const QString &name);
    /** DMX Total Control: the name of the line it uses as its own now, empty
     *  when it is on its own line or waits */
    QString lineAlias() const;

    /** DMX Total Control: its line, there and open, closed and opened again
     *  at once, its parameters given again (a handle that died while its
     *  port is still listed). Nothing for a line gone or not open.
     *  @return whether it is open */
    bool reopen();

private:
    /** The reference of the plugin associated by this Output patch */
    QLCIOPlugin* m_plugin;
    /** The plugin line open by this Output patch */
    quint32 m_pluginLine;
    /** The universe that this Output patch is attached to */
    quint32 m_universe;
    /** The patch parameters cache */
    QMap<QString, QVariant>m_parametersCache;
    /** DMX Total Control: the thread of the universe sets one of them too */
    QMutex m_parametersMutex;

    /** DMX Total Control: the name of the line, and which one of the lines
     *  with that name it is (identical interfaces), for reconnect() */
    QString m_lineName;
    int m_lineNameIndex;
    bool m_lineGone;
    bool m_isOpen;
    void rememberLineName();
    /** DMX Total Control: the parameters kept, given to its line */
    void giveParameters();
    /** DMX Total Control: the alias offered (setLineAlias()) and whether the
     *  patch is on it now */
    QString m_lineAlias;
    bool m_onAlias;

    /********************************************************************
     * Value dump
     ********************************************************************/
public:
    /** Get/Set the output patch pause state */
    bool paused() const;
    void setPaused(bool paused);

    /** Get/Set the output patch blackout state */
    bool blackout() const;
    void setBlackout(bool blackout);

    /** DMX Total Control: with Blind on, it sends what is programmed
     *  (KOutputBlindPreview) */
    bool blindPreview() const { return m_blindPreview; }

    /** Write the contents of a 512 channel value buffer to the plugin.
      * Called periodically by OutputMap. No need to call manually. */
    void dump(quint32 universe, const QByteArray &data, bool dataChanged);

signals:
    void pausedChanged(bool paused);
    void blackoutChanged(bool blackout);

private:
    /** A buffer used when this output patch is paused */
    QByteArray m_pauseBuffer;
    bool m_paused;
    bool m_blackout;
    std::atomic<bool> m_blindPreview { false };
};

/** @} */

#endif
