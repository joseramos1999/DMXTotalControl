/*
  DMX Total Control
  messagesender.h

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

#ifndef MESSAGESENDER_H
#define MESSAGESENDER_H

#include <QVariantMap>
#include <QObject>
#include <QHash>
#include <QSet>

class QXmlStreamReader;
class QXmlStreamWriter;
class QUdpSocket;
class DtcCore;

#define KXMLDTCSceneMessages QStringLiteral("SceneMessages")

/**
 * OSC and MIDI messages to another program (the video, the sound), as a
 * mapping target: { target "sendOsc", oscHost, oscPort, oscPath, oscValue } or
 * { target "sendMidi", midiDevice (a device of Mappings with its feedback on),
 * midiKind "note", "cc" or "program", midiChannel 1-16, midiNumber and
 * midiValue 0-127 }. A mapping, a SHOW button, a cue, or a scene when it
 * starts or stops (kept here, saved in the show) sends them.
 */
class MessageSender : public QObject
{
    Q_OBJECT

public:
    explicit MessageSender(DtcCore *core, QObject *parent = nullptr);

    static bool isMessage(const QString &target);
    /** A new message of $target, with all its keys ({}: not a message) */
    Q_INVOKABLE static QVariantMap defaults(const QString &target);
    /** $message with its own keys only, each one in its range */
    static QVariantMap clean(const QVariantMap &message);
    /** What $message sends and where, in a line */
    static QString describe(const QVariantMap &message);
    /** The OSC packet: $value is a whole number, a decimal, a text, or
     *  nothing (no argument) */
    static QByteArray oscMessage(const QString &path, const QString &value);

    /** @return false: nothing sent (no path, a wrong IP, its device off) */
    Q_INVOKABLE bool send(const QVariantMap &message);

    /** What scene $functionId sends: { start: [messages], stop: [messages] } */
    Q_INVOKABLE QVariantMap ofScene(int functionId) const;
    Q_INVOKABLE void setOfScene(int functionId, const QVariantMap &lists);

    void clear();
    void saveXML(QXmlStreamWriter *doc) const;
    void loadXML(QXmlStreamReader &root);

signals:
    /** $text sent to $device ("OSC|127.0.0.1:7000"), for the monitor */
    void sent(const QString &device, const QString &text, int value);

private slots:
    void slotStarted(quint32 functionId);
    void slotStopped(quint32 functionId);
    void slotRemoved(quint32 functionId);

private:
    DtcCore *m_core;
    QUdpSocket *m_udp;
    QHash<quint32, QVariantMap> m_scenes;
    /** Stopped to start again at once: its start sends nothing either */
    QSet<quint32> m_again;
};

#endif
