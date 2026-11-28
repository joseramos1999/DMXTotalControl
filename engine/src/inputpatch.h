/*
  Q Light Controller
  inputpatch.h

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

#ifndef INPUTPATCH_H
#define INPUTPATCH_H

#include <QObject>
#include <QMap>
#include <QMutex>

#include "qlcinputprofile.h"

class QLCIOPlugin;

/** @addtogroup engine Engine
 * @{
 */

#define KInputNone QObject::tr("None")

#define KXMLQLCInputPatchProfile       QStringLiteral("Profile")
#define KXMLQLCInputPatchUniverse      QStringLiteral("Universe")
#define KXMLQLCInputPatchPluginNone    QStringLiteral("None")
#define KXMLQLCInputPatchPlugin        QStringLiteral("Plugin")
#define KXMLQLCInputPatchInput         QStringLiteral("Input")
#define KXMLQLCInputPatch              QStringLiteral("Patch")

/**
 * An InputPatch represents one input universe. One input universe can have
 * exactly one input line from exactly one input plugin (or none at all)
 * assigned. An additional input profile can be provided, which helps users
 * in choosing the input channels (seeing logical channel names pertaining to
 * each individual control in their input devices instead of meaningless channel
 * numbers). Each universe can also be set to block all outgoing traffic
 * (=feedback) towards input plugins.
 */
class InputPatch : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY(InputPatch)

    Q_PROPERTY(QString inputName READ inputName NOTIFY inputNameChanged)
    Q_PROPERTY(QString pluginName READ pluginName NOTIFY pluginNameChanged)
    Q_PROPERTY(QString profileName READ profileName NOTIFY profileNameChanged)

    /************************************************************************
     * Initialization
     ************************************************************************/
public:
    InputPatch(QObject* parent = 0);
    InputPatch(quint32 inputUniverse, QObject* parent);
    virtual ~InputPatch();

private:
    /** The universe that this Input patch is attached to */
    const quint32 m_universe;

    /************************************************************************
     * Properties
     ************************************************************************/
public:
    /**
     * Assign an input line in a plugin to an InputPatch.
     *
     * @param plugin A plugin to assign
     * @param input An input line within that plugin to assign
     * @param profile An input profile for a patch (NULL for none)
     * @param expectedName DMX Total Control: the name of the line saved with
     *        it (a show, the defaults): with a plugin with KPluginLinesByName
     *        (outputpatch.h), a line of that name that isn't there is waited
     *        for (lineGone()), and the line with that number isn't opened
     * @return true if successful, otherwise false
     */
    bool set(QLCIOPlugin* plugin, quint32 input, QLCInputProfile* profile,
             const QString &expectedName = QString());

    /**
     * Assign an input profile to the InputPatch
     *
     * @param profile Th reference to an input profile (NULL to unset)
     * @return true if successful, otherwise false
     */
    bool set(QLCInputProfile* profile);

    /** Close & open the current plugin-input combination (if any) */
    bool reconnect();

    /** The plugin instance that has been assigned to a patch */
    QLCIOPlugin* plugin() const;

    /** Friendly name of the plugin assigned to a patch ("None" if none) */
    QString pluginName() const;

    /** An input line provided by the assigned plugin */
    quint32 input() const;

    /** Friendly name of the assigned input line */
    QString inputName() const;

    /** Stable UID of the assigned input line, used for project XML persistence */
    QString inputUID() const;

    /** Assigned input profile instance */
    QLCInputProfile* profile() const;

    /** Name of the assigned input profile (empty if none) */
    QString profileName() const;

    /** Returns true if a valid plugin line has been set */
    bool isPatched() const;

    /** Set a parameter specific to the patched plugin */
    void setPluginParameter(QString prop, QVariant value);

    /** Retrieve the map of custom parameters set to the patched plugin */
    QMap<QString, QVariant> getPluginParameters();

    /** DMX Total Control: its line is gone (a plugin with KPluginLinesByName
     *  rescanned without it, or a show opened without it): it opens nothing,
     *  takes no value, and inputName() is the name of that line (saved with
     *  the show, with its parameters), until reconnect() finds it */
    bool lineGone() const;

    /** DMX Total Control: the result of its last open (set(), reconnect()):
     *  false while its line is gone, and for a line there that didn't open
     *  (a port another program holds) */
    bool isOpen() const;

    /** DMX Total Control: the name of its line as it last saw it (the one it
     *  waits for while it is gone), without asking the plugin: empty when it
     *  never knew it */
    QString lineName() const;

    /** DMX Total Control: the line of another name it may use as its own
     *  when its own isn't there (its device came back under a name Windows
     *  numbered anew, «2- APC mini mk2» for «APC mini mk2»), at the next
     *  reconnect(): inputName() stays the name it waits for (the show saves
     *  it, with an empty UID), and its own line, when it comes, wins again
     *  (the other one is closed and forgotten). Empty: none. set() forgets
     *  it */
    void setLineAlias(const QString &name);
    /** DMX Total Control: the name of the line it uses as its own now (see
     *  setLineAlias()), empty when it is on its own line or waits */
    QString lineAlias() const;

    /** DMX Total Control: its line, there and open, closed and opened again
     *  at once, its parameters given again (a handle that died while its
     *  port is still listed: «Rescan», «Get ready»). Nothing for a line gone
     *  or not open. @return whether it is open */
    bool reopen();

signals:
    void inputValueChanged(quint32 inputUniverse, quint32 channel,
                           uchar value, const QString& key = 0);

    void inputNameChanged();
    void pluginNameChanged();
    void profileNameChanged();

private slots:
    void slotValueChanged(quint32 universe, quint32 input,
                          quint32 channel, uchar value, const QString& key = 0);

private:
    /** The reference of the plugin associated by this Input patch */
    QLCIOPlugin* m_plugin;
    /** The plugin line open by this Input patch */
    quint32 m_pluginLine;
    /** The reference of an input profile if activated by the user (otherwise NULL) */
    QLCInputProfile* m_profile;
    /** The patch parameters cache */
    QMap<QString, QVariant>m_parametersCache;

    /** DMX Total Control: the name of the line, and which one of the lines
     *  with that name it is (identical devices), for reconnect() */
    QString m_lineName;
    int m_lineNameIndex;
    bool m_lineGone;
    bool m_isOpen;
    void rememberLineName();
    /** DMX Total Control: the alias offered (setLineAlias()) and whether the
     *  patch is on it now */
    QString m_lineAlias;
    bool m_onAlias;

    /************************************************************************
     * Pages
     ************************************************************************/
private:
    void setProfilePageControls();

private:
    ushort m_nextPageCh, m_prevPageCh, m_pageSetCh;

public:
    void flush(quint32 universe);

    struct InputValue
    {
        InputValue() {}
        InputValue(uchar v, QString const& k)
            : value(v)
            , key(k)
        {}
        uchar value;
        QString key;
    };

    QMutex m_inputBufferMutex;
    QHash<quint32, InputValue> m_inputBuffer;
};

/** @} */

#endif
