/*
  DMX Total Control
  temposource.cpp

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

#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QSettings>
#include <QSysInfo>

#include <cmath>

#ifdef Q_OS_WIN
#include <windows.h>
#include <windns.h>
#endif

#include "temposource.h"
#include "mdnsresponder.h"
#include "drivecontrol.h"
#include "mastertimer.h"
#include "sessionlog.h"
#include "clockout.h"
#include "doc.h"

#define KSettingTempoSource QStringLiteral("live/tempoSource")
// the port of the OS2L plugin too
#define KOs2lPort 9996
// the input channel of the beats of a MIDI clock (midiprotocol.h)
#define KMidiBeatChannel 530

namespace
{

#ifdef Q_OS_WIN
void WINAPI announced(DWORD status, PVOID, PDNS_SERVICE_INSTANCE instance)
{
    if (status != ERROR_SUCCESS)
        qCWarning(lcDtc) << "OS2L: Windows can't announce it on the network:" << status;
    if (instance != nullptr)
        DnsServiceFreeInstance(instance);
}

DNS_SERVICE_REGISTER_REQUEST *announcement = nullptr;
#endif

/** Say on the network where the DJ programs find it (port 0: no longer) */
void announce(quint16 port)
{
#ifdef Q_OS_WIN
    if (announcement != nullptr)
        DnsServiceDeRegister(announcement, nullptr);
    // shortcut: the last request is never freed (Windows may still be on it),
    // free it in its callback if the source ever changes by itself
    announcement = nullptr;
    if (port == 0)
        return;
    const std::wstring host = (QSysInfo::machineHostName() + QStringLiteral(".local")).toStdWString();
    PDNS_SERVICE_INSTANCE instance = DnsServiceConstructInstance(L"DMX Total Control._os2l._tcp.local", host.c_str(),
                                                                 nullptr, nullptr, port, 0, 0, 0, nullptr, nullptr);
    if (instance == nullptr)
        return;
    announcement = new DNS_SERVICE_REGISTER_REQUEST();
    announcement->Version = DNS_QUERY_REQUEST_VERSION1;
    announcement->pServiceInstance = instance;
    announcement->pRegisterCompletionCallback = announced;
    DnsServiceRegister(announcement, nullptr);
#else
    Q_UNUSED(port)
#endif
}

}

TempoSource::TempoSource(Doc *doc, DriveControl *drive, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
    , m_drive(drive)
    , m_clockOut(new ClockOut(doc->masterTimer(), this))
    , m_source(QStringLiteral("tap"))
    , m_held(false)
    , m_midi(false)
    , m_count(0)
    , m_every(1)
    , m_phase(0.0)
{
    m_clock.start();
    m_lost.setSingleShot(true);
    m_lost.setInterval(3000);
    connect(&m_lost, &QTimer::timeout, this, [this]() {
        m_times.clear();
        m_locked = false;
        emit changed();
    });
    // in the threads they come in: a busy window doesn't move the beat
    connect(m_drive, &DriveControl::audioBeat, this, &TempoSource::beat, Qt::DirectConnection);
    connect(m_doc->inputOutputMap(), SIGNAL(inputValueChanged(quint32,quint32,uchar,QString)),
            this, SLOT(slotInputValueChanged(quint32,quint32,uchar,QString)), Qt::DirectConnection);
    // (once everything is there)
    QTimer::singleShot(0, this, [this]() { setSource(QSettings().value(KSettingTempoSource).toString()); });
}

QVariantList TempoSource::sources() const
{
    const auto one = [](const char *id, const QString &name) {
        return QVariantMap({ { "id", QString::fromLatin1(id) }, { "name", name } });
    };
    return { one("tap", tr("By hand (Tap)")), one("audio", tr("Listen to the music")),
             one("midi", tr("MIDI clock")), one("os2l", tr("DJ program (OS2L)")) };
}

QString TempoSource::source() const
{
    return m_source;
}

void TempoSource::setSource(const QString &source)
{
    static const QStringList known({ "tap", "audio", "midi", "os2l" });
    if (source == m_source || known.contains(source) == false)
        return;
    QSettings().setValue(KSettingTempoSource, source);
    qCInfo(lcDtc) << "the tempo of the show comes from:" << source;

    if (m_server != nullptr)
    {
        announce(0);
        delete m_server;
        m_server = nullptr;
    }
    m_source = source;
    m_midi = source == QLatin1String("midi");
    m_drive->setBeatsWanted(source == QLatin1String("audio"));
    m_held = false;
    m_every = 1;
    m_phase = 0.0;
    m_factor = 1.0;
    m_times.clear();
    m_lost.stop();
    m_locked = false;
    if (source == QLatin1String("os2l"))
        listen();
    emit changed();
}

bool TempoSource::locked() const
{
    return m_locked;
}

bool TempoSource::held() const
{
    return m_held;
}

void TempoSource::setHeld(bool held)
{
    if (held == m_held)
        return;
    m_held = held;
    emit changed();
}

void TempoSource::hold()
{
    if (m_source != QLatin1String("tap"))
        setHeld(true);
}

QString TempoSource::status() const
{
    if (m_source == QLatin1String("tap"))
        return tr("The BPM you tap or write");
    if (m_held)
        return tr("Held: it doesn't follow the beats");
    if (m_locked)
        return tr("Following the beats");
    if (m_source == QLatin1String("audio"))
        return m_drive->beatsWanted() ? tr("Listening: no beats yet") : tr("There is no audio input");
    if (m_source == QLatin1String("midi"))
        return tr("No MIDI clock: turn its device on in Mappings");
    return port() > 0 ? tr("Waiting for the DJ program (port %1)").arg(port()) : tr("The network port can't be opened");
}

void TempoSource::scale(bool twice)
{
    const double by = twice ? 2.0 : 0.5;
    InputOutputMap *io = m_doc->inputOutputMap();
    const double bpm = io->bpm() * by;
    if (bpm < 20.0 || bpm > 300.0)
        return;
    if (m_source != QLatin1String("tap"))
    {
        m_factor *= by;
        m_every = m_factor < 1.0 ? qRound(1.0 / m_factor) : 1;
    }
    io->setBpm(bpm);
    m_doc->setModified();
}

void TempoSource::halfBeat()
{
    MasterTimer *timer = m_doc->masterTimer();
    m_phase = m_phase > 0.0 ? 0.0 : 0.5;
    timer->anchorBeat(false, std::fmod(timer->beatPosition() + 0.5, 1.0));
}

void TempoSource::sendClockTo(const QHash<quint32, QObject *> &targets)
{
    m_clockOut->setTargets(targets);
}

quint16 TempoSource::port() const
{
    return m_server != nullptr ? m_server->serverPort() : 0;
}

void TempoSource::beat(double bpm)
{
    const qint64 at = m_clock.nsecsElapsed();
    if (m_count.fetch_add(1) % m_every == 0 && m_held == false)
        m_doc->masterTimer()->anchorBeat(false, m_phase);
    QMetaObject::invokeMethod(this, [this, at, bpm]() { heard(at, bpm); }, Qt::QueuedConnection);
}

void TempoSource::heard(qint64 at, double bpm)
{
    // (one that was on its way when the source changed)
    if (m_source == QLatin1String("tap"))
        return;
    // the average of its last 16 beats: a MIDI clock comes a ms early or
    // late. A beat far off them (a missed one, the next track) starts again
    const auto spacing = [this]() { return double(m_times.last() - m_times.first()) / qMax(1, int(m_times.count()) - 1); };
    if (m_times.count() > 1 && qAbs(double(at - m_times.last()) - spacing()) > spacing() * 0.15)
        m_times = { m_times.last() };
    m_times.append(at);
    if (m_times.count() > 17)
        m_times.removeFirst();
    if (bpm <= 0.0 && m_times.count() > 3)
        bpm = 60e9 / spacing();

    m_lost.start();
    if (m_locked == false)
    {
        m_locked = true;
        emit changed();
    }
    // to a tenth, and only when it moved: the number on screen stays still
    bpm *= m_factor;
    InputOutputMap *io = m_doc->inputOutputMap();
    if (m_held == false && bpm >= 20.0 && bpm <= 300.0 && qAbs(bpm - io->bpm()) > 0.07)
        io->setBpm(qRound(bpm * 10.0) / 10.0);
}

void TempoSource::slotInputValueChanged(quint32 universe, quint32 channel, uchar value, const QString &key)
{
    // (never its own clock, that a virtual port gives back)
    if (m_midi && channel == KMidiBeatChannel && value > 0 && key == QLatin1String("beat")
        && m_clockOut->sendsTo(universe) == false)
        beat(0.0);
}

void TempoSource::listen()
{
    // (the tests: nothing on the network)
    const bool network = MdnsResponder::networkEnabled();
    const QHostAddress address(network ? QHostAddress::Any : QHostAddress::LocalHost);
    m_server = new QTcpServer(this);
    // (its port taken: any other, the announcement says which)
    if ((network == false || m_server->listen(address, KOs2lPort) == false) && m_server->listen(address, 0) == false)
    {
        qCWarning(lcDtc) << "OS2L: no port to listen on:" << m_server->errorString();
        return;
    }
    connect(m_server, &QTcpServer::newConnection, this, [this]() {
        while (QTcpSocket *socket = m_server->nextPendingConnection())
        {
            connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { readBeats(socket); });
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
            // (a DJ program or two: one that left without saying so goes)
            const QList<QTcpSocket *> sockets = m_server->findChildren<QTcpSocket *>();
            if (sockets.count() > 4)
                delete sockets.first();
        }
    });
    if (network)
        announce(port());
}

void TempoSource::readBeats(QTcpSocket *socket)
{
    // flat JSON objects, one after another
    QByteArray text = socket->property("rest").toByteArray() + socket->readAll();
    for (int end = int(text.indexOf('}')); end >= 0; end = int(text.indexOf('}')))
    {
        const QJsonObject message = QJsonDocument::fromJson(text.left(end + 1)).object();
        text.remove(0, end + 1);
        if (message.value("evt").toString() == QLatin1String("beat"))
            beat(message.value("bpm").toDouble());
    }
    // (no message is that long)
    if (text.size() > 4096)
        socket->abort();
    else
        socket->setProperty("rest", text);
}
