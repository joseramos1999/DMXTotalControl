/*
  DMX Total Control
  messagesender.cpp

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

#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QRegularExpression>
#include <QCoreApplication>
#include <QHostAddress>
#include <QUdpSocket>
#include <QtNumeric>
#include <QtEndian>
#include <QTimer>
#include <cstring>

#include "messagesender.h"
#include "dtccore.h"
#include "inputoutputmap.h"
#include "mastertimer.h"
#include "outputpatch.h"
#include "inputpatch.h"
#include "doc.h"

/** How long a note stays down */
#define NOTE_MS 100

MessageSender::MessageSender(DtcCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
    , m_udp(new QUdpSocket(this))
{
    // (from the timer thread)
    connect(core->doc()->masterTimer(), SIGNAL(functionStarted(quint32)),
            this, SLOT(slotStarted(quint32)), Qt::QueuedConnection);
    connect(core->doc()->masterTimer(), SIGNAL(functionStopped(quint32)),
            this, SLOT(slotStopped(quint32)), Qt::QueuedConnection);
    connect(core->doc(), SIGNAL(functionRemoved(quint32)), this, SLOT(slotRemoved(quint32)));
}

/*********************************************************************
 * A message
 *********************************************************************/

bool MessageSender::isMessage(const QString &target)
{
    return target == QLatin1String("sendOsc") || target == QLatin1String("sendMidi");
}

QVariantMap MessageSender::defaults(const QString &target)
{
    if (target == QLatin1String("sendOsc"))
        return { { "target", target }, { "oscHost", "127.0.0.1" }, { "oscPort", 7000 }, { "oscPath", QString() }, { "oscValue", "1" } };
    if (target == QLatin1String("sendMidi"))
        return { { "target", target }, { "midiDevice", QString() }, { "midiKind", "note" },
                 { "midiChannel", 1 }, { "midiNumber", 60 }, { "midiValue", 127 } };
    return QVariantMap();
}

QVariantMap MessageSender::clean(const QVariantMap &message)
{
    QVariantMap m = defaults(message.value("target").toString());
    for (auto it = m.begin(); it != m.end(); ++it)
    {
        const QVariant value = message.value(it.key());
        if (value.isValid() == false)
            continue;
        if (it.value().typeId() == QMetaType::QString)
        {
            it.value() = value.toString().trimmed().left(255);
            continue;
        }
        bool ok = false;
        const int number = value.toInt(&ok);
        if (ok)
            it.value() = it.key() == QLatin1String("oscPort") ? qBound(1, number, 65535)
                       : it.key() == QLatin1String("midiChannel") ? qBound(1, number, 16) : qBound(0, number, 127);
    }
    if (m.contains("oscPath"))
    {
        static const QRegularExpression spaces(QStringLiteral("\\s"));
        QString path = m.value("oscPath").toString().remove(spaces);
        if (path.isEmpty() == false && path.startsWith('/') == false)
            path.prepend('/');
        m.insert("oscPath", path);
    }
    if (m.contains("midiKind") && m.value("midiKind") != "cc" && m.value("midiKind") != "program")
        m.insert("midiKind", "note");
    return m;
}

QString MessageSender::describe(const QVariantMap &message)
{
    const QVariantMap m = clean(message);
    if (m.contains("oscPath"))
    {
        const QString path = m.value("oscPath").toString();
        return path.isEmpty() ? tr("no address")
                              : QStringLiteral("%1 %2 → %3:%4").arg(path, m.value("oscValue").toString(), m.value("oscHost").toString())
                                        .arg(m.value("oscPort").toInt());
    }
    if (m.isEmpty())
        return QString();
    const QString kind = m.value("midiKind").toString();
    const QString what = (kind == "cc" ? tr("CC %1") : kind == "program" ? tr("program %1") : tr("note %1"))
                             .arg(m.value("midiNumber").toInt());
    const QString device = m.value("midiDevice").toString().section('|', 1);
    return QStringLiteral("%1%2 · %3 → %4").arg(what, kind == "program" ? QString() : " = " + m.value("midiValue").toString(),
                                                 tr("channel %1").arg(m.value("midiChannel").toInt()),
                                                 device.isEmpty() ? tr("no device") : device);
}

QByteArray MessageSender::oscMessage(const QString &path, const QString &value)
{
    // (a text ends in a zero, and fills four bytes)
    auto text = [](const QByteArray &bytes) { return bytes + QByteArray(4 - bytes.size() % 4, '\0'); };
    auto four = [](quint32 bits) {
        const quint32 big = qToBigEndian(bits);
        return QByteArray(reinterpret_cast<const char *>(&big), 4);
    };
    const QByteArray address = text(path.toUtf8());
    if (value.isEmpty())
        return address + text(",");
    bool ok = false;
    const int whole = value.toInt(&ok);
    if (ok)
        return address + text(",i") + four(quint32(whole));
    const float decimal = QString(value).replace(',', '.').toFloat(&ok);
    if (ok == false || qIsFinite(decimal) == false)
        return address + text(",s") + text(value.toUtf8());
    quint32 bits = 0;
    memcpy(&bits, &decimal, sizeof(bits));
    return address + text(",f") + four(bits);
}

bool MessageSender::send(const QVariantMap &message)
{
    const QVariantMap m = clean(message);
    if (m.contains("oscPath"))
    {
        const QHostAddress host(m.value("oscHost").toString());
        const QString path = m.value("oscPath").toString();
        const QString value = m.value("oscValue").toString();
        const quint16 port = quint16(m.value("oscPort").toInt());
        if (host.isNull() || path.isEmpty() || m_udp->writeDatagram(oscMessage(path, value), host, port) < 0)
            return false;
        emit sent(QStringLiteral("OSC|%1:%2").arg(host.toString()).arg(port), path + ' ' + value, value.toInt());
        return true;
    }

    // the universe of its device, with its feedback on
    InputOutputMap *io = m_core->doc()->inputOutputMap();
    const QString device = m.value("midiDevice").toString();
    int universe = -1;
    for (quint32 u = 0; device.isEmpty() == false && u < io->universesCount() && universe < 0; u++)
    {
        const InputPatch *input = io->inputPatch(u);
        const OutputPatch *output = io->feedbackPatch(u);
        if (input != nullptr && input->isPatched() && input->pluginName() + '|' + input->lineName() == device &&
            output != nullptr && output->isPatched() && output->lineGone() == false)
            universe = int(u);
    }
    if (universe < 0)
        return false;

    const QString kind = m.value("midiKind").toString();
    const int number = m.value("midiNumber").toInt();
    const int value = kind == "program" ? number : m.value("midiValue").toInt();
    // the QLC+ channel: the MIDI channel in its top bits; CC 0-127, notes
    // 128-255, program change 384. The values go from 0 to 255
    const quint32 channel = quint32(m.value("midiChannel").toInt() - 1) << 12 |
                            quint32(kind == "cc" ? number : kind == "program" ? 384 : 128 + number);
    io->sendFeedBack(quint32(universe), channel, uchar(value * 2), QVariant());
    if (kind == "note" && value > 0)
        QTimer::singleShot(NOTE_MS, this, [this, universe, channel]() {
            m_core->doc()->inputOutputMap()->sendFeedBack(quint32(universe), channel, 0, QVariant());
        });
    emit sent(device, describe(m).section(QStringLiteral(" → "), 0, 0), value);
    return true;
}

/*********************************************************************
 * The messages of the scenes
 *********************************************************************/

QVariantMap MessageSender::ofScene(int functionId) const
{
    const QVariantMap lists = functionId >= 0 ? m_scenes.value(quint32(functionId)) : QVariantMap();
    return { { "start", lists.value("start").toList() }, { "stop", lists.value("stop").toList() } };
}

void MessageSender::setOfScene(int functionId, const QVariantMap &lists)
{
    if (functionId < 0 || m_core->doc()->function(quint32(functionId)) == nullptr)
        return;
    QVariantMap now;
    for (const char *when : { "start", "stop" })
    {
        QVariantList messages;
        for (const QVariant &v : lists.value(when).toList())
            if (isMessage(v.toMap().value("target").toString()))
                messages.append(clean(v.toMap()));
        if (messages.isEmpty() == false)
            now.insert(when, messages);
    }
    if (now == m_scenes.value(quint32(functionId)))
        return;
    if (now.isEmpty())
        m_scenes.remove(quint32(functionId));
    else
        m_scenes.insert(quint32(functionId), now);
    m_core->doc()->setModified();
}

void MessageSender::slotStarted(quint32 functionId)
{
    if (m_again.remove(functionId))
        return;
    for (const QVariant &v : m_scenes.value(functionId).value("start").toList())
        send(v.toMap());
}

void MessageSender::slotStopped(quint32 functionId)
{
    // (already on again: it was updated while it played)
    const Function *f = m_core->doc()->function(functionId);
    if (f != nullptr && f->stopped() == false)
    {
        m_again.insert(functionId);
        return;
    }
    for (const QVariant &v : m_scenes.value(functionId).value("stop").toList())
        send(v.toMap());
}

void MessageSender::slotRemoved(quint32 functionId)
{
    // (a function made later may get its ID)
    m_scenes.remove(functionId);
    m_again.remove(functionId);
}

/*********************************************************************
 * Load & Save
 *********************************************************************/

void MessageSender::clear()
{
    m_scenes.clear();
    m_again.clear();
    // (starts and stops still on their way: the next show has the same IDs)
    QCoreApplication::removePostedEvents(this, QEvent::MetaCall);
}

void MessageSender::saveXML(QXmlStreamWriter *doc) const
{
    if (m_scenes.isEmpty())
        return;
    QList<quint32> ids = m_scenes.keys();
    std::sort(ids.begin(), ids.end());
    doc->writeStartElement(KXMLDTCSceneMessages);
    for (quint32 id : std::as_const(ids))
    {
        for (const char *when : { "start", "stop" })
        {
            for (const QVariant &v : m_scenes.value(id).value(when).toList())
            {
                doc->writeStartElement("SceneMessage");
                doc->writeAttribute("Scene", QString::number(id));
                doc->writeAttribute("When", when);
                const QVariantMap m = v.toMap();
                for (auto it = m.cbegin(); it != m.cend(); ++it)
                    doc->writeAttribute(it.key(), it.value().toString());
                doc->writeEndElement();
            }
        }
    }
    doc->writeEndElement();
}

void MessageSender::loadXML(QXmlStreamReader &root)
{
    m_scenes.clear();
    while (root.readNextStartElement())
    {
        QVariantMap m;
        for (const QXmlStreamAttribute &attr : root.attributes())
            m.insert(attr.name().toString(), attr.value().toString());
        bool ok = false;
        const quint32 id = m.value("Scene").toUInt(&ok);
        const QString when = m.value("When").toString();
        if (ok && m_core->doc()->function(id) != nullptr && (when == "start" || when == "stop") &&
            isMessage(m.value("target").toString()))
        {
            QVariantList messages = m_scenes[id].value(when).toList();
            messages.append(clean(m));
            m_scenes[id].insert(when, messages);
        }
        root.skipCurrentElement();
    }
}
