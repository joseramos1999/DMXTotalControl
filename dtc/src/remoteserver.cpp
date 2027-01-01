/*
  DMX Total Control
  remoteserver.cpp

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

#include <QMessageAuthenticationCode>
#include <QNetworkInterface>
#include <QHostInfo>
#include <QWebSocketServer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTcpServer>
#include <QTcpSocket>
#include <QWebSocket>
#include <QFileInfo>
#include <QCollator>
#include <QRegularExpression>
#include <QSettings>
#include <QUrlQuery>
#include <QTimer>
#include <QUuid>
#include <QFile>
#include <QUrl>
#include <QDebug>
#include <QColor>
#include <functional>
#include <algorithm>

#include "remoteserver.h"
#include "playbackmanager.h"
#include "mdnsresponder.h"
#include "qrcode.h"
#include "showsurface.h"
#include "zonemanager.h"
#include "controlmapper.h"
#include "drivecontrol.h"
#include "livemixer.h"
#include "iomanager.h"
#include "dtccore.h"
#include "zone.h"

#include "inputoutputmap.h"
#include "mastertimer.h"
#include "function.h"
#include "doc.h"

#define KSettingRemoteEnabled QStringLiteral("remote/enabled")
#define KSettingRemotePort    QStringLiteral("remote/port")
#define KSettingRemotePin     QStringLiteral("remote/pin")
#define KSettingRemoteName    QStringLiteral("remote/name")
#define KSettingRemoteProfiles QStringLiteral("remote/profiles")
#define KSettingRemoteFocus   QStringLiteral("remote/focusPage")

// the biggest message a phone may send (its commands are a few hundred bytes)
static const qint64 KMaxMessageBytes = 64 * 1024;
// wrong PINs from one address before it waits, and how long
static const int KPinTries = 5;
static const qint64 KPinWaitMs = 60000;

/** Does a phone get the page to focus the lights? */
static bool mayFocus(const QVariantMap &access)
{
    return access.value("focus").toBool() && (access.value("all").toBool() || access.value("touch").toBool());
}

static bool isFocusPage(const QVariant &page)
{
    return page.toMap().value("root").toMap().value("type").toString() == "focus";
}

RemoteServer::RemoteServer(DtcCore *core, QObject *parent)
    : QObject(parent)
    , m_core(core)
    , m_server(nullptr)
    , m_ws(nullptr)
    , m_tick(new QTimer(this))
    , m_network(new QTimer(this))
    , m_mdns(new MdnsResponder(this))
    , m_instance(QUuid::createUuid().toString(QUuid::WithoutBraces))
    , m_imageSecret(QUuid::createUuid().toRfc4122())
    , m_layoutDirty(false)
{
    m_tick->setInterval(120);
    connect(m_tick, &QTimer::timeout, this, &RemoteServer::slotTick);
    m_network->setInterval(5000);
    connect(m_network, &QTimer::timeout, this, &RemoteServer::slotNetworkCheck);
    connect(m_mdns, &MdnsResponder::hostChanged, this, &RemoteServer::slotHostChanged);
    connect(m_core->surface(), &ShowSurface::pagesChanged, this, &RemoteServer::slotLayoutChanged);
    connect(m_core->surface(), &ShowSurface::cleared, this, &RemoteServer::slotShowCleared);
    connect(m_core, &DtcCore::functionsChanged, this, &RemoteServer::slotLayoutChanged);
    // (the palettes and the fixture groups: what the layout has of them)
    connect(m_core->palettes(), &PaletteManager::palettesChanged, this, &RemoteServer::slotPalettesChanged);
    connect(m_core->patch(), &PatchManager::groupsChanged, this, &RemoteServer::slotPalettesChanged);
    // (ola 4) what the palettes sections show is read again after a change of
    // the programmer, the palettes or the patch (another show too)
    connect(m_core->palettes(), &PaletteManager::statesChanged, this, &RemoteServer::slotPaletteStatesChanged);
    connect(m_core->palettes(), &PaletteManager::palettesChanged, this, &RemoteServer::slotPaletteStatesChanged);
    connect(m_core->patch(), &PatchManager::groupsChanged, this, &RemoteServer::slotPaletteStatesChanged);
    connect(m_core->patch(), &PatchManager::fixturesChanged, this, &RemoteServer::slotPaletteStatesChanged);
    connect(m_core->patch(), &PatchManager::protectionChanged, this, &RemoteServer::slotPaletteStatesChanged);
    connect(m_core->surface(), &ShowSurface::cleared, this, &RemoteServer::slotPaletteStatesChanged);
    // the focus page follows the programmer, whoever moves it
    Programmer *programmer = m_core->programmer();
    connect(programmer, &Programmer::selectionChanged, this, &RemoteServer::slotFocusChanged);
    connect(programmer, &Programmer::channelsChanged, this, &RemoteServer::slotFocusChanged);
    connect(programmer, &Programmer::valuesChanged, this, &RemoteServer::slotFocusChanged);
    connect(programmer, &Programmer::highlightChanged, this, &RemoteServer::slotFocusChanged);
    connect(programmer, &Programmer::blindChanged, this, &RemoteServer::slotFocusChanged);
    connect(m_core->palettes(), &PaletteManager::statesChanged, this, &RemoteServer::slotFocusChanged);
    connect(m_core->palettes(), &PaletteManager::palettesChanged, this, &RemoteServer::slotFocusChanged);
    connect(m_core->patch(), &PatchManager::fixturesChanged, this, &RemoteServer::slotFocusChanged);
    connect(m_core->patch(), &PatchManager::protectionChanged, this, &RemoteServer::slotFocusChanged);
    connect(m_core, &DtcCore::fileNameChanged, this, &RemoteServer::slotLayoutChanged);
    // the theme of the program is the theme of the remote
    connect(m_core->settings(), &AppSettings::themeChanged, this, &RemoteServer::slotLayoutChanged);
    // the page of the playbacks comes and goes with them, and has a strip per slot
    connect(m_core->playbacks(), &PlaybackManager::pagesChanged, this, &RemoteServer::slotLayoutChanged);
    connect(m_core->playbacks(), &PlaybackManager::assignmentsChanged, this, &RemoteServer::slotLayoutChanged);
    // the flashes the phones hold on a page that moves
    connect(m_core->playbacks(), &PlaybackManager::pagesRenumbered, this, &RemoteServer::slotPlaybackPagesRenumbered);
    // the groups and their scenes (added, deleted, renamed, moved)
    connect(m_core->zones(), &ZoneManager::countChanged, this, &RemoteServer::slotZonesChanged);
    connect(m_core->zones(), &ZoneManager::modelReset, this, &RemoteServer::slotZonesChanged);
    connect(m_core->zones(), &ZoneManager::rowsMoved, this, &RemoteServer::slotZonesChanged);
    slotZonesChanged();
    // the mixers (fixture groups added, deleted, renamed, fixtures patched)
    connect(m_core->mixer(), &LiveMixer::mixersChanged, this, &RemoteServer::slotMixersChanged);
    slotMixersChanged();
    slotPalettesChanged();
}

RemoteServer::~RemoteServer()
{
    stop();
}

/*********************************************************************
 * Settings
 *********************************************************************/

bool RemoteServer::enabled() const
{
    return QSettings().value(KSettingRemoteEnabled, false).toBool();
}

void RemoteServer::setEnabled(bool enable)
{
    if (enable == enabled())
        return;
    QSettings().setValue(KSettingRemoteEnabled, enable);
    emit settingsChanged();
    apply();
}

int RemoteServer::port() const
{
    return QSettings().value(KSettingRemotePort, 8800).toInt();
}

void RemoteServer::setPort(int port)
{
    port = qBound(1024, port, 65535);
    if (port == this->port())
        return;
    QSettings().setValue(KSettingRemotePort, port);
    emit settingsChanged();
    // on the new port, also when it couldn't start on the old one (in use)
    if (enabled())
    {
        stop();
        apply();
    }
}

QString RemoteServer::pin() const
{
    return QSettings().value(KSettingRemotePin).toString();
}

void RemoteServer::setPin(const QString &pin)
{
    // (the same PIN with a space: nothing changes, nobody goes out)
    const QString wanted = pin.trimmed();
    if (wanted == this->pin())
        return;
    QSettings().setValue(KSettingRemotePin, wanted);
    checkPhones();
    emit settingsChanged();
}

QVariantList RemoteServer::profiles() const
{
    return QJsonDocument::fromJson(QSettings().value(KSettingRemoteProfiles).toByteArray()).array().toVariantList();
}

void RemoteServer::setProfiles(const QVariantList &profiles)
{
    QVariantList wanted;
    for (const QVariant &v : profiles)
    {
        const QVariantMap given = v.toMap();
        QVariantMap profile({ { "name", given.value("name").toString().trimmed() },
                              { "pin", given.value("pin").toString().trimmed() },
                              { "pages", given.value("pages").toStringList() } });
        for (const char *key : { "touch", "stops", "arm", "allPages", "playbacks", "focus" })
            profile.insert(key, given.value(key).toBool());
        wanted.append(profile);
    }
    const QByteArray json = QJsonDocument(QJsonArray::fromVariantList(wanted)).toJson(QJsonDocument::Compact);
    if (json == QSettings().value(KSettingRemoteProfiles).toByteArray())
        return;
    QSettings().setValue(KSettingRemoteProfiles, json);
    checkPhones();
    emit settingsChanged();
}

bool RemoteServer::focusPage() const
{
    return QSettings().value(KSettingRemoteFocus, false).toBool();
}

void RemoteServer::setFocusPage(bool on)
{
    if (on == focusPage())
        return;
    QSettings().setValue(KSettingRemoteFocus, on);
    checkPhones();
    emit settingsChanged();
}

bool RemoteServer::needsPin() const
{
    if (pin().isEmpty() == false)
        return true;
    for (const QVariant &v : profiles())
        if (v.toMap().value("pin").toString().isEmpty() == false)
            return true;
    return false;
}

QVariantMap RemoteServer::accessOf(const QString &typed) const
{
    const QVariantMap all({ { "all", true }, { "pin", typed }, { "focus", focusPage() } });
    if (needsPin() == false)
        return all;
    if (typed.isEmpty())
        return QVariantMap();
    // (two with the same PIN: the whole remote, then the first profile)
    if (typed == pin())
        return all;
    for (const QVariant &v : profiles())
        if (v.toMap().value("pin").toString() == typed)
            return v.toMap();
    return QVariantMap();
}

void RemoteServer::checkPhones()
{
    const QList<QWebSocket *> sockets = m_sockets;
    for (QWebSocket *socket : sockets)
    {
        const QVariantMap before = m_authorized.value(socket);
        const QVariantMap now = before.isEmpty() ? before : accessOf(before.value("pin").toString());
        if (now.isEmpty())
        {
            // (it comes back by itself with the PIN it knows)
            m_authorized.remove(socket);
            socket->close();
            continue;
        }
        if (now == before)
            continue;
        // (what it holds down may not be its any more)
        releaseFlashes(socket);
        releasePresses(socket);
        releaseMixerFlashes(socket);
        releaseShowStop(socket);
        watchLevels(socket, QVariantList());
        m_authorized.insert(socket, now);
        send(socket, layoutFor(now, layoutMessage()));
        send(socket, stateFor(now, stateMessage()));
    }
}

QString RemoteServer::name() const
{
    return QSettings().value(KSettingRemoteName, QStringLiteral("dmxtotalcontrol")).toString();
}

/** $text as a name of the network can be (a label of DNS: letters, digits
 *  and '-', 63 at most) */
static QString networkName(const QString &text)
{
    QString name;
    for (const QChar c : text.toLower())
    {
        if (c == ' ' || c == '_' || c == '-')
            name.append('-');
        else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            name.append(c);
    }
    static const QRegularExpression ends("^-+|-+$");
    name.remove(ends);
    name.truncate(63);
    return name.remove(ends);
}

void RemoteServer::setName(const QString &name)
{
    const QString kept = networkName(name);
    if (kept == this->name())
        return;
    QSettings().setValue(KSettingRemoteName, kept);
    emit settingsChanged();
    // the phones find it by the new name (none: by the addresses only)
    if (running())
        startDiscovery();
}

QString RemoteServer::hostName() const
{
    return running() ? m_mdns->hostName() : QString();
}

QString RemoteServer::discoveryError() const
{
    if (running() == false)
        return QString();
    if (m_mdns->failed())
        return tr("Phones can't find it by name: the network port 5353 isn't available");
    // (the name and name-2 … name-9 are taken: until the networks change)
    if (m_mdns->gaveUp())
        return tr("Phones can't find it by name: %1 and %1-2 … %1-9 are used by other computers").arg(m_mdns->name());
    return QString();
}

MdnsResponder *RemoteServer::discovery() const
{
    return m_mdns;
}

void RemoteServer::startDiscovery()
{
    if (name().isEmpty())
        m_mdns->stop();
    else
        m_mdns->start(name());
}

void RemoteServer::slotHostChanged()
{
    readAddresses();
    emit addressesChanged();
    // (the layout has the name: a phone on an address can go to it now)
    slotLayoutChanged();
}

bool RemoteServer::running() const
{
    return m_server != nullptr && m_server->isListening();
}

QStringList RemoteServer::urls() const
{
    QStringList list;
    if (running() == false)
        return list;
    for (const QVariant &address : m_addresses)
        list.append(address.toMap().value("url").toString());
    if (list.isEmpty())
        list.append(QString("http://127.0.0.1:%1/").arg(m_server->serverPort()));
    return list;
}

QVariantList RemoteServer::addresses() const
{
    return m_addresses;
}

bool RemoteServer::onNetwork() const
{
    return running() == false || m_addresses.isEmpty() == false;
}

QVariantList RemoteServer::describeAddresses(const QList<NetworkAddress> &found, int port, const QString &host)
{
    // (the names Windows gives the adapters of virtual machines, WSL and
    // VPNs; a wrong guess only changes the order)
    static const QRegularExpression virtualName(
        "vethernet|virtualbox|vmware|hyper-v|wsl|vpn|tap|tun|zerotier|tailscale|hamachi",
        QRegularExpression::CaseInsensitiveOption);
    auto rank = [](const NetworkAddress &address) {
        if (address.name.contains(virtualName))
            return 2;
        if (address.type == QNetworkInterface::Wifi)
            return 0;
        if (address.type == QNetworkInterface::Ethernet)
            return 1;
        return 2;
    };

    QList<NetworkAddress> usable;
    for (const NetworkAddress &address : found)
    {
        if (address.ip.protocol() != QAbstractSocket::IPv4Protocol || address.ip.isLoopback() || address.ip.isLinkLocal())
            continue;
        usable.append(address);
    }
    // (by name with the numbers as numbers, "Ethernet 2" before "Ethernet
    // 10"; stable: the addresses of one network as the system gives them)
    QCollator byName;
    byName.setNumericMode(true);
    byName.setCaseSensitivity(Qt::CaseInsensitive);
    std::stable_sort(usable.begin(), usable.end(), [&rank, &byName](const NetworkAddress &a, const NetworkAddress &b) {
        if (rank(a) != rank(b))
            return rank(a) < rank(b);
        return byName.compare(a.name, b.name) < 0;
    });

    static const char *const kinds[] = { "wifi", "ethernet", "other" };
    QVariantList list;
    for (const NetworkAddress &address : std::as_const(usable))
        list.append(QVariantMap({ { "url", QString("http://%1:%2/").arg(address.ip.toString()).arg(port) },
                                  { "label", address.name },
                                  { "kind", QString::fromLatin1(kinds[rank(address)]) } }));
    // the name first: it opens the computer on any of them, whatever its
    // address there (none on no network: nothing would answer it)
    if (host.isEmpty() == false && list.isEmpty() == false)
        list.prepend(QVariantMap({ { "url", QString("http://%1:%2/").arg(host).arg(port) },
                                   { "label", tr("By name") },
                                   { "kind", QStringLiteral("name") } }));
    return list;
}

/** The addresses of the networks this computer is on now */
static QList<RemoteServer::NetworkAddress> networkAddresses()
{
    QList<RemoteServer::NetworkAddress> found;
    for (const QNetworkInterface &network : QNetworkInterface::allInterfaces())
    {
        const QNetworkInterface::InterfaceFlags flags = network.flags();
        if (flags.testFlag(QNetworkInterface::IsUp) == false || flags.testFlag(QNetworkInterface::IsRunning) == false
            || flags.testFlag(QNetworkInterface::IsLoopBack))
            continue;
        for (const QNetworkAddressEntry &entry : network.addressEntries())
            found.append({ network.humanReadableName(), network.type(), entry.ip() });
    }
    return found;
}

bool RemoteServer::readAddresses()
{
    QVariantList addresses;
    if (running())
        addresses = describeAddresses(networkAddresses(), m_server->serverPort(), m_mdns->hostName());
    if (addresses == m_addresses)
        return false;
    m_addresses = addresses;
    return true;
}

void RemoteServer::slotNetworkCheck()
{
    m_mdns->refreshInterfaces();
    if (readAddresses())
        emit addressesChanged();
}

int RemoteServer::clients() const
{
    return m_sockets.count();
}

QString RemoteServer::lastError() const
{
    return m_lastError;
}

QStringList RemoteServer::qrCode(const QString &text) const
{
    return QrCode::encode(text.toUtf8()).rows();
}

QString RemoteServer::shareUrl(const QString &url, const QString &pin) const
{
    const QString given = pin.isEmpty() ? this->pin() : pin;
    if (given.isEmpty())
        return url;
    return url + "#pin=" + QString::fromLatin1(QUrl::toPercentEncoding(given));
}

void RemoteServer::apply()
{
    if (enabled() == false)
    {
        stop();
        return;
    }
    if (running())
        return;

    m_server = new QTcpServer(this);
    m_ws = new QWebSocketServer(QStringLiteral("DMX Total Control"), QWebSocketServer::NonSecureMode, this);
    connect(m_server, &QTcpServer::newConnection, this, &RemoteServer::slotNewConnection);
    connect(m_ws, &QWebSocketServer::newConnection, this, &RemoteServer::slotWebSocket);
    if (m_server->listen(QHostAddress::Any, quint16(port())) == false)
    {
        m_lastError = tr("Port %1 is in use: choose another one").arg(port());
        qWarning() << "[Remote]" << m_server->errorString();
        delete m_server;
        m_server = nullptr;
        delete m_ws;
        m_ws = nullptr;
    }
    else
    {
        m_lastError.clear();
        m_tick->start();
        m_network->start();
        startDiscovery();
    }
    readAddresses();
    emit runningChanged();
    emit addressesChanged();
}

void RemoteServer::startOn(int port)
{
    stop();
    m_server = new QTcpServer(this);
    m_ws = new QWebSocketServer(QStringLiteral("DMX Total Control"), QWebSocketServer::NonSecureMode, this);
    connect(m_server, &QTcpServer::newConnection, this, &RemoteServer::slotNewConnection);
    connect(m_ws, &QWebSocketServer::newConnection, this, &RemoteServer::slotWebSocket);
    if (m_server->listen(QHostAddress::Any, quint16(port)))
    {
        m_tick->start();
        m_network->start();
        startDiscovery();
    }
    else
        qWarning() << "[Remote]" << m_server->errorString();
    readAddresses();
    emit runningChanged();
    emit addressesChanged();
}

void RemoteServer::stop()
{
    m_tick->stop();
    m_network->stop();
    for (QWebSocket *socket : std::as_const(m_sockets))
    {
        socket->disconnect(this);
        socket->close();
        socket->deleteLater();
    }
    m_sockets.clear();
    m_authorized.clear();
    m_pinTries.clear();
    m_watch.clear();
    m_sentLevels.clear();
    // (the flashes and the SHOW buttons the phones held go up)
    const QList<QWebSocket *> holding = m_flashes.keys();
    for (QWebSocket *socket : holding)
        releaseFlashes(socket);
    m_flashes.clear();
    const QList<QWebSocket *> pressing = m_presses.keys();
    for (QWebSocket *socket : pressing)
        releasePresses(socket);
    m_presses.clear();
    const QList<QWebSocket *> flashing = m_mixerFlashes.keys();
    for (QWebSocket *socket : flashing)
        releaseMixerFlashes(socket);
    const QList<QWebSocket *> stopping = m_showStopHolds.values();
    for (QWebSocket *socket : stopping)
        releaseShowStop(socket);
    delete m_server;
    m_server = nullptr;
    delete m_ws;
    m_ws = nullptr;
    // (the name too: a goodbye)
    m_mdns->stop();
    // (an error of a start that failed: stopped, or trying again)
    m_lastError.clear();
    m_addresses.clear();
    emit runningChanged();
    emit addressesChanged();
    emit clientsChanged();
}

/*********************************************************************
 * HTTP
 *********************************************************************/

void RemoteServer::slotNewConnection()
{
    while (m_server != nullptr && m_server->hasPendingConnections())
    {
        QTcpSocket *socket = m_server->nextPendingConnection();
        connect(socket, &QTcpSocket::readyRead, this, &RemoteServer::slotHttpReadyRead);
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    }
}

void RemoteServer::slotHttpReadyRead()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
    if (socket == nullptr)
        return;

    // the whole request head first; it stays in the socket for the WebSocket handshake
    QByteArray head = socket->peek(16384);
    if (head.contains("\r\n\r\n") == false)
    {
        if (head.size() >= 16384)
            socket->abort();
        return;
    }
    if (head.toLower().contains("upgrade: websocket"))
    {
        // only from the page of this computer: a page of another site open
        // on any machine of the network never drives the console
        auto header = [&head](const QByteArray &name) {
            for (const QByteArray &line : head.split('\n'))
                if (line.toLower().startsWith(name))
                    return QString::fromLatin1(line.mid(name.size()).trimmed());
            return QString();
        };
        const QString origin = header("origin:");
        // nor a foreign name pointed at this computer ("DNS rebinding"): only an
        // address, a name of one word or .local, or this computer's own name
        // shortcut: "<this pc>.foreign.example" passes, the attacker must know the name
        const QString host = QUrl("http://" + header("host:")).host().toLower();
        const QString pc = QHostInfo::localHostName().toLower();
        const bool ours = QHostAddress(host).isNull() == false || host.contains('.') == false
                          || host.endsWith(".local") || host.startsWith(pc + '.');
        if (ours == false || (origin.isEmpty() == false && QUrl(origin).authority().compare(header("host:"), Qt::CaseInsensitive) != 0))
        {
            socket->abort();
            return;
        }
        disconnect(socket, nullptr, this, nullptr);
        disconnect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        if (m_ws != nullptr)
            m_ws->handleConnection(socket);
        return;
    }
    serveHttp(socket, socket->readAll());
}

static QByteArray contentType(const QString &path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == "html") return "text/html; charset=utf-8";
    if (suffix == "js") return "application/javascript; charset=utf-8";
    if (suffix == "css") return "text/css; charset=utf-8";
    if (suffix == "otf") return "font/otf";
    if (suffix == "webmanifest") return "application/manifest+json";
    if (suffix == "png") return "image/png";
    if (suffix == "jpg" || suffix == "jpeg") return "image/jpeg";
    if (suffix == "gif") return "image/gif";
    if (suffix == "svg") return "image/svg+xml";
    if (suffix == "webp") return "image/webp";
    if (suffix == "bmp") return "image/bmp";
    return "application/octet-stream";
}

void RemoteServer::serveHttp(QTcpSocket *socket, const QByteArray &request)
{
    const QList<QByteArray> line = request.left(request.indexOf("\r\n")).split(' ');
    QByteArray status = "200 OK";
    QByteArray type;
    QByteArray body;
    QByteArray headers = "Cache-Control: no-cache\r\n";

    QUrl url(line.size() >= 2 ? QString::fromUtf8(line.at(1)) : QString("/"));
    const QString path = url.path();
    QString file;
    if (line.value(0) != "GET")
        status = "405 Method Not Allowed";
    else if (path == "/whoami")
    {
        // which computer answers here: the page opened by an address asks it
        // by the name (another origin), and never from a cache
        body = whoAmI();
        type = "application/json";
        headers = "Cache-Control: no-store\r\nAccess-Control-Allow-Origin: *\r\n";
    }
    else if (path == "/" || path == "/index.html")
        file = ":/remote/index.html";
    else if (path == "/remote.js")
        file = ":/remote/remote.js";
    else if (path == "/remote.css")
        file = ":/remote/remote.css";
    else if (path == "/icons.otf")
        file = ":/FontAwesome7-Free-Solid-900.otf";
    else if (path == "/manifest.webmanifest")
        file = ":/remote/manifest.webmanifest";
    // the icon of the application: the tab, the home screen of the phone
    else if (path == "/apple-touch-icon.png")
        file = ":/icons/dtc-180.png";
    else if (path == "/favicon.ico" || path == "/icon-32.png")
        file = ":/icons/dtc-32.png";
    else if (path == "/icon-16.png" || path == "/icon-64.png" || path == "/icon-192.png" || path == "/icon-512.png")
        file = QStringLiteral(":/icons/dtc-%1.png").arg(path.mid(6, path.length() - 10));
    else if (path == "/image")
    {
        // only the pictures the SHOW shows; with a PIN, only by an address of
        // the layout, which a phone gets once it is in
        QUrlQuery query(url);
        file = imagePath(query.queryItemValue("page").toInt(), query.queryItemValue("section"),
                         query.queryItemValue("cell").isEmpty() ? -1 : query.queryItemValue("cell").toInt());
        if (needsPin() && query.queryItemValue("key") != imageKey(file))
            status = "403 Forbidden";
    }

    // (a file, when it isn't answered already)
    if (status == "200 OK" && type.isEmpty())
    {
        QFile f(file);
        if (file.isEmpty() || f.open(QIODevice::ReadOnly) == false)
        {
            status = "404 Not Found";
            body = "Not found";
            type = "text/plain";
        }
        else
        {
            body = f.readAll();
            type = contentType(file);
        }
    }

    QByteArray response = "HTTP/1.1 " + status + "\r\n"
                          "Content-Type: " + (type.isEmpty() ? QByteArray("text/plain") : type) + "\r\n"
                          "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                          + headers +
                          "Connection: close\r\n\r\n";
    socket->write(response + body);
    socket->disconnectFromHost();
}

QByteArray RemoteServer::whoAmI() const
{
    return QJsonDocument(QJsonObject({ { "id", m_instance }, { "host", hostName() } })).toJson(QJsonDocument::Compact);
}

QString RemoteServer::imagePath(int page, const QString &section, int cell) const
{
    QVariantMap node = m_core->surface()->section(page, section);
    QString image = cell >= 0 ? itemAt(page, section, cell).value("image").toString() : node.value("image").toString();
    if (image.isEmpty())
        return QString();
    return image.startsWith("file:") ? QUrl(image).toLocalFile() : image;
}

QString RemoteServer::imageKey(const QString &path) const
{
    return QString::fromLatin1(QMessageAuthenticationCode::hash(path.toUtf8(), m_imageSecret, QCryptographicHash::Sha256).toHex());
}

/*********************************************************************
 * WebSocket
 *********************************************************************/

void RemoteServer::slotWebSocket()
{
    while (m_ws != nullptr && m_ws->hasPendingConnections())
    {
        QWebSocket *socket = m_ws->nextPendingConnection();
        // (a bigger one closes it: never gigabytes in memory)
        socket->setMaxAllowedIncomingFrameSize(KMaxMessageBytes);
        socket->setMaxAllowedIncomingMessageSize(KMaxMessageBytes);
        connect(socket, &QWebSocket::textMessageReceived, this, &RemoteServer::slotTextMessage);
        connect(socket, &QWebSocket::disconnected, this, &RemoteServer::slotSocketGone);
        m_sockets.append(socket);
        emit clientsChanged();
    }
}

void RemoteServer::slotSocketGone()
{
    QWebSocket *socket = qobject_cast<QWebSocket *>(sender());
    if (socket == nullptr)
        return;
    m_sockets.removeAll(socket);
    m_authorized.remove(socket);
    m_watch.remove(socket);
    m_sentLevels.remove(socket);
    // a phone that goes away with a finger on a flash (or on a SHOW button,
    // the Flash of a fader, a flash of the mixer): it goes up
    releaseFlashes(socket);
    releasePresses(socket);
    releaseMixerFlashes(socket);
    // (and the show stop: a hold cut short does nothing)
    releaseShowStop(socket);
    socket->deleteLater();
    emit clientsChanged();
}

bool RemoteServer::trackPress(QWebSocket *socket, const QVariantMap &message)
{
    const QString cmd = message.value("cmd").toString();
    const bool fader = cmd == "faderFlash";
    if (cmd != "press" && cmd != "release" && fader == false)
        return false;

    const bool down = fader ? message.value("down").toBool() : cmd == "press";
    const int page = message.value("page").toInt();
    const QString section = message.value("section").toString();
    const int cell = message.value("cell").toInt();
    const QString key = QString("%1/%2/%3/%4").arg(fader ? "f" : "b").arg(page).arg(section).arg(cell);
    ShowSurface *surface = m_core->surface();

    if (down)
    {
        PressHold hold = m_presses.value(socket).value(key);
        if (hold.count <= 0)
        {
            hold = PressHold();
            hold.item = itemAt(page, section, cell);
            if (hold.item.isEmpty())
                return true;
            hold.fader = fader;
        }
        hold.count++;
        // the Flash of a fader with the first finger (a second one finds it
        // there already: an A/B fader gets one flash of its playback)
        if (fader && hold.count == 1)
            hold.levels = surface->flashFader(hold.item);
        m_presses[socket].insert(key, hold);
        if (fader == false)
            surface->press(hold.item);
        return true;
    }

    // (an up of something this phone doesn't hold: not somebody else's hold)
    auto held = m_presses.find(socket);
    if (held == m_presses.end() || held.value().contains(key) == false)
        return true;
    PressHold hold = held.value().value(key);
    hold.count--;
    if (hold.count > 0)
        held.value().insert(key, hold);
    else
        held.value().remove(key);
    if (held.value().isEmpty())
        m_presses.erase(held);
    // what it pressed, wherever it is now
    if (fader == false)
        surface->release(hold.item);
    else if (hold.count <= 0)
        surface->restoreLevels(hold.item, hold.levels);
    return true;
}

void RemoteServer::releasePresses(QWebSocket *socket)
{
    const QHash<QString, PressHold> held = m_presses.take(socket);
    for (const PressHold &hold : held)
    {
        if (hold.fader)
        {
            m_core->surface()->restoreLevels(hold.item, hold.levels);
            continue;
        }
        for (int i = 0; i < hold.count; i++)
            m_core->surface()->release(hold.item);
    }
}

bool RemoteServer::trackMixerFlash(QWebSocket *socket, const QVariantMap &message)
{
    if (message.value("cmd").toString() != "mixerFlash")
        return false;
    bool ok = false;
    const int id = message.value("mixer").toInt(&ok);
    const QString key = message.value("key").toString();
    if (ok == false || (key != "flash" && key != "flashExclusive"))
        return true;
    const QString held = QString("%1/%2").arg(id).arg(key);
    LiveMixer *mixer = m_core->mixer();

    if (message.value("down").toBool())
    {
        if (mixer->hasMixer(id) == false)
            return true;
        m_mixerFlashes[socket][held]++;
        mixer->set(id, key, true);
        return true;
    }
    // (an up of something this phone doesn't hold: not somebody else's hold)
    auto holds = m_mixerFlashes.find(socket);
    if (holds == m_mixerFlashes.end() || holds.value().contains(held) == false)
        return true;
    if (--holds.value()[held] > 0)
        return true;
    holds.value().remove(held);
    if (holds.value().isEmpty())
        m_mixerFlashes.erase(holds);
    mixerFlashUp(held);
    return true;
}

void RemoteServer::releaseMixerFlashes(QWebSocket *socket)
{
    const QHash<QString, int> held = m_mixerFlashes.take(socket);
    for (auto it = held.cbegin(); it != held.cend(); ++it)
        mixerFlashUp(it.key());
}

void RemoteServer::mixerFlashUp(const QString &held)
{
    // (another phone holds it too: on until that one lets go)
    for (const QHash<QString, int> &holds : std::as_const(m_mixerFlashes))
        if (holds.contains(held))
            return;
    const int slash = int(held.lastIndexOf('/'));
    const int id = held.left(slash).toInt();
    // (its fixture group deleted meanwhile: nothing to put off)
    if (m_core->mixer()->hasMixer(id))
        m_core->mixer()->set(id, held.mid(slash + 1), false);
}

bool RemoteServer::trackShowStop(QWebSocket *socket, const QVariantMap &message)
{
    if (message.value("cmd").toString() != "global" || message.value("action").toString() != "showStop")
        return false;
    SafetyManager *safety = m_core->safety();
    if (safety == nullptr)
        return true;
    // (a second down of the same phone, an up of a phone that doesn't hold it: nothing)
    if (message.value("down").toBool())
    {
        if (m_showStopHolds.contains(socket) == false)
        {
            m_showStopHolds.insert(socket);
            safety->holdShowStop(true);
        }
    }
    else if (m_showStopHolds.remove(socket))
    {
        safety->holdShowStop(false);
    }
    return true;
}

void RemoteServer::releaseShowStop(QWebSocket *socket)
{
    if (m_showStopHolds.remove(socket) && m_core->safety() != nullptr)
        m_core->safety()->holdShowStop(false);
}

bool RemoteServer::trackFlash(QWebSocket *socket, QVariantMap &message)
{
    if (message.value("cmd").toString() != "playback" || message.value("action").toString() != "flash")
        return true;
    const QPair<int, int> flash(message.value("pbPage", -1).toInt(), message.value("slot").toInt());
    // (nothing past the slots: the command does nothing either)
    if (flash.second < 0 || flash.second >= PlaybackManager::maxSlots())
        return true;
    if (message.value("down").toBool())
    {
        FlashHold &hold = m_flashes[socket][flash];
        if (hold.count <= 0 || hold.gone)
            hold = FlashHold{ 0, flash.first, false };
        hold.count++;
        message.insert("pbPage", hold.page);
        return true;
    }
    auto held = m_flashes.find(socket);
    if (held == m_flashes.end() || held.value().contains(flash) == false)
        return false;
    // on the page it is on now; its page deleted, the playbacks let go of it
    const FlashHold hold = held.value().value(flash);
    message.insert("pbPage", hold.page);
    // (two fingers on it: up when both are)
    if (hold.count <= 1)
        held.value().remove(flash);
    else
        held.value()[flash].count--;
    if (held.value().isEmpty())
        m_flashes.erase(held);
    return hold.gone == false;
}

void RemoteServer::slotShowCleared()
{
    // what the phones hold down belongs to the show before, and the phone's
    // up of it will do nothing: the buttons go up now (a blackout flash goes
    // off; the functions are still there), a fader flash gives back only
    // what isn't of a show (the grand master, the BPM): its scenes, groups
    // and dimmers aren't these
    ShowSurface *surface = m_core->surface();
    // (the show stop held down: let go of, the show that held it went)
    const QList<QWebSocket *> stopping = m_showStopHolds.values();
    for (QWebSocket *socket : stopping)
        releaseShowStop(socket);
    const auto presses = m_presses;
    m_presses.clear();
    for (const QHash<QString, PressHold> &held : presses)
    {
        for (const PressHold &hold : held)
        {
            if (hold.fader == false)
            {
                for (int i = 0; i < hold.count; i++)
                    surface->release(hold.item);
                continue;
            }
            const QVariantList targets = ShowSurface::faderTargets(hold.item);
            QVariantList global, levels;
            for (int i = 0; i < targets.count() && i < hold.levels.count(); i++)
            {
                const QString kind = targets.at(i).toMap().value("target").toString();
                if (kind == "grandMaster" || kind == "bpm")
                {
                    global.append(targets.at(i));
                    levels.append(hold.levels.at(i));
                }
            }
            if (global.isEmpty() == false)
                surface->restoreLevels(QVariantMap({ { "targets", global } }), levels);
        }
    }
    for (auto socket = m_flashes.begin(); socket != m_flashes.end(); ++socket)
        for (auto it = socket.value().begin(); it != socket.value().end(); ++it)
            it.value().gone = true;
    // (the mixer goes back to neutral with the show: the flashes of the
    // mixer the phones hold are forgotten, and their up does nothing)
    m_mixerFlashes.clear();
}

void RemoteServer::releaseFlashes(QWebSocket *socket)
{
    const QHash<QPair<int, int>, FlashHold> held = m_flashes.take(socket);
    for (auto it = held.cbegin(); it != held.cend(); ++it)
    {
        if (it.value().gone)
            continue;
        for (int i = 0; i < it.value().count; i++)
            m_core->playbacks()->flash(it.value().page, it.key().second, false);
    }
}

void RemoteServer::slotPlaybackPagesRenumbered(const QList<int> &newIndexes, const QHash<int, quint32> &removedSlots)
{
    Q_UNUSED(removedSlots);
    // (a flash on the current page, -1, is on whatever page that is)
    for (auto socket = m_flashes.begin(); socket != m_flashes.end(); ++socket)
    {
        for (auto it = socket.value().begin(); it != socket.value().end(); ++it)
        {
            FlashHold &hold = it.value();
            if (hold.gone || hold.page < 0 || hold.page >= newIndexes.count())
                continue;
            hold.page = newIndexes.at(hold.page);
            hold.gone = hold.page < 0;
        }
    }
}

void RemoteServer::send(QWebSocket *socket, const QVariantMap &message)
{
    socket->sendTextMessage(QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(message)).toJson(QJsonDocument::Compact)));
}

void RemoteServer::broadcast(const QVariantMap &message)
{
    const QString text = QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(message)).toJson(QJsonDocument::Compact));
    for (QWebSocket *socket : std::as_const(m_sockets))
        if (m_authorized.contains(socket))
            socket->sendTextMessage(text);
}

void RemoteServer::slotTextMessage(const QString &text)
{
    QWebSocket *socket = qobject_cast<QWebSocket *>(sender());
    if (socket == nullptr)
        return;
    QVariantMap message = QJsonDocument::fromJson(text.toUtf8()).object().toVariantMap();

    if (message.value("cmd").toString() == "hello")
    {
        // the PIN, when there is one; after KPinTries wrong ones an address
        // waits (never all the PINs tried in a few seconds)
        const QString typed = message.value("pin").toString().trimmed();
        const QVariantMap access = accessOf(typed);
        const bool ok = access.isEmpty() == false;
        const bool asked = needsPin();
        if (asked)
        {
            const QString peer = socket->peerAddress().toString();
            PinTries &tries = m_pinTries[peer];
            if (tries.wait.hasExpired() == false)
            {
                // (the page shows it is offline and comes back by itself)
                socket->close();
                return;
            }
            if (ok)
            {
                // (not that of a profile: its owner would try the others
                // without ever waiting)
                if (access.value("all").toBool())
                    m_pinTries.remove(peer);
            }
            // (no PIN, or the last wrong one again, as a page sends each time
            // it reconnects, is no new guess)
            else if (typed.isEmpty() == false && typed != tries.last)
            {
                tries.last = typed;
                if (++tries.wrong >= KPinTries)
                {
                    tries.wrong = 0;
                    tries.wait.setRemainingTime(KPinWaitMs);
                }
            }
            // (many addresses: the ones not waiting are forgotten)
            if (m_pinTries.size() > 256)
                m_pinTries.removeIf([](const std::pair<const QString &, PinTries &> &entry) { return entry.second.wait.hasExpired(); });
        }
        send(socket, { { "type", "auth" }, { "ok", ok }, { "pin", asked } });
        if (ok)
        {
            m_authorized.insert(socket, access);
            send(socket, layoutFor(access, layoutMessage()));
            send(socket, stateFor(access, stateMessage()));
        }
        return;
    }
    const QVariantMap access = m_authorized.value(socket);
    if (access.isEmpty())
        return;

    // (the DMX levels a phone shows: its own, not a command of the show)
    if (message.value("cmd").toString() == "monitor")
    {
        // (the page shown: its levels at once; a profile, those of its pages)
        QVariantList universes = message.value("universes").toList();
        if (access.value("all").toBool() == false)
        {
            QSet<int> shown;
            for (const QVariant &v : sectionsOf(access))
                if (v.toMap().value("type").toString() == "monitor")
                    shown.insert(v.toMap().value("universe").toInt());
            universes.removeIf([&shown](const QVariant &u) { return shown.contains(u.toInt()) == false; });
        }
        watchLevels(socket, universes);
        sendLevels();
    }
    else if (mayDo(access, message) == false)
    {
        return;
    }
    else if (trackPress(socket, message) == false && trackMixerFlash(socket, message) == false &&
             trackShowStop(socket, message) == false)
    {
        if (trackFlash(socket, message) == false)
            return;
        handleCommand(message);
    }
    // what changed goes back at once. The levels wait for the tick: a finger
    // on a fader sends a command at every frame; and so do the moves of the
    // focus page, whose state takes the whole programmer
    const QString action = message.value("cmd").toString() == "focus" ? message.value("action").toString() : QString();
    if (action != "position" && action != "value")
        sendState();
}

void RemoteServer::watchLevels(QWebSocket *socket, const QVariantList &universes)
{
    const int count = int(m_core->doc()->inputOutputMap()->universesCount());
    QSet<int> watched;
    for (const QVariant &v : universes)
    {
        bool ok = false;
        const int universe = v.toInt(&ok);
        if (ok == false || universe < 0 || universe >= count)
            continue;
        watched.insert(universe);
        if (watched.count() >= 4)
            break;
    }
    // (a page shown again, another page: its levels as they are now)
    m_sentLevels.remove(socket);
    if (watched.isEmpty())
        m_watch.remove(socket);
    else
        m_watch.insert(socket, watched);
}

void RemoteServer::slotLayoutChanged()
{
    m_layoutDirty = true;
}

void RemoteServer::slotZonesChanged()
{
    ZoneManager *zones = m_core->zones();
    for (int i = 0; i < zones->count(); i++)
    {
        Zone *zone = zones->zone(i);
        connect(zone, &Zone::nameChanged, this, &RemoteServer::slotZoneEdited, Qt::UniqueConnection);
        connect(zone, &Zone::colorChanged, this, &RemoteServer::slotZoneEdited, Qt::UniqueConnection);
        connect(zone, &Zone::functionsChanged, this, &RemoteServer::slotZoneEdited, Qt::UniqueConnection);
    }
    slotZoneEdited();
}

void RemoteServer::slotZoneEdited()
{
    // what the layout has of the groups: their order, names, colours and
    // scenes (a group says its functions changed when one of them starts or
    // stops too: the state carries that, the page isn't laid out again)
    QString groups;
    ZoneManager *zones = m_core->zones();
    for (int i = 0; i < zones->count(); i++)
    {
        Zone *zone = zones->zone(i);
        groups += QString::number(zone->id()) + '\x1f' + zone->name() + '\x1f' + zone->color().name() + '\x1f';
        for (quint32 id : zone->functionIDs())
            groups += QString::number(id) + ',';
        groups += '\x1e';
    }
    if (groups == m_groupsLaidOut)
        return;
    m_groupsLaidOut = groups;
    slotLayoutChanged();
}

void RemoteServer::slotMixersChanged()
{
    // what the layout has of the mixers: their order, names and fixtures
    // (the mixers say they changed with each setting too, a dimmer that
    // moves: the state carries that, the page isn't laid out again)
    QString mixers;
    for (const QVariant &v : m_core->mixer()->mixers())
    {
        const QVariantMap mixer = v.toMap();
        mixers += mixer.value("id").toString() + '\x1f' + mixer.value("name").toString() + '\x1f'
                  + mixer.value("fixtures").toString() + '\x1e';
    }
    if (mixers == m_mixersLaidOut)
        return;
    m_mixersLaidOut = mixers;
    slotLayoutChanged();
}

void RemoteServer::slotPalettesChanged()
{
    // what the layout has of the palettes (their order, classes, numbers,
    // names and colours) and of the fixture groups (their order and names).
    // A palette says it changed when a first live press gives fixtures their
    // place in its fan too: the page isn't laid out again for that
    QString laid;
    for (const QVariant &v : m_core->palettes()->briefs())
    {
        const QVariantMap palette = v.toMap();
        laid += palette.value("id").toString() + '\x1f' + palette.value("type").toString() + '\x1f'
                + palette.value("number").toString() + '\x1f' + palette.value("name").toString() + '\x1f'
                + palette.value("color").toString() + '\x1e';
    }
    laid += '\x1d';
    for (const QVariant &v : m_core->patch()->groups())
    {
        const QVariantMap group = v.toMap();
        laid += group.value("id").toString() + '\x1f' + group.value("name").toString() + '\x1e';
    }
    if (laid == m_palettesLaidOut)
        return;
    m_palettesLaidOut = laid;
    slotLayoutChanged();
}

void RemoteServer::slotPaletteStatesChanged()
{
    m_paletteStates.clear();
}

void RemoteServer::slotFocusChanged()
{
    m_focusState.clear();
}

void RemoteServer::slotTick()
{
    if (m_authorized.isEmpty())
        return;
    sendState();
    sendLevels();
}

void RemoteServer::sendState()
{
    if (m_layoutDirty)
    {
        m_layoutDirty = false;
        const QVariantMap layout = layoutMessage();
        for (QWebSocket *socket : std::as_const(m_sockets))
            if (m_authorized.contains(socket))
                send(socket, layoutFor(m_authorized.value(socket), layout));
        m_lastState.clear();
    }
    // the clock while a timer runs: when it starts, then every 10 s
    ShowSurface *surface = m_core->surface();
    if (surface->anyTimerRunning() == false)
    {
        m_clockSent.invalidate();
    }
    else if (m_clockSent.isValid() == false || m_clockSent.elapsed() >= 10000)
    {
        m_clockSent.start();
        broadcast({ { "type", "clock" }, { "now", surface->clock() } });
    }
    QVariantMap state = stateMessage();
    QByteArray json = QJsonDocument(QJsonObject::fromVariantMap(state)).toJson(QJsonDocument::Compact);
    if (json == m_lastState)
        return;
    m_lastState = json;
    const QString text = QString::fromUtf8(json);
    for (QWebSocket *socket : std::as_const(m_sockets))
    {
        const QVariantMap access = m_authorized.value(socket);
        if (access.value("all").toBool() && (mayFocus(access) || state.contains("focus") == false))
            socket->sendTextMessage(text);
        else if (access.isEmpty() == false)
            send(socket, stateFor(access, state));
    }
}

void RemoteServer::sendLevels()
{
    IOManager *io = m_core->io();
    // (a copy: a phone that goes while it is sent to leaves the list)
    const QHash<QWebSocket *, QSet<int>> watching = m_watch;
    for (auto watch = watching.cbegin(); watch != watching.cend(); ++watch)
    {
        QWebSocket *socket = watch.key();
        if (m_authorized.contains(socket) == false)
            continue;
        // (only what changed since this phone's last levels)
        QHash<int, QByteArray> &sent = m_sentLevels[socket];
        QVariantMap universes;
        for (int universe : watch.value())
        {
            const QByteArray values = io->lastValues(universe);
            auto last = sent.constFind(universe);
            if (last != sent.cend() && last.value() == values)
                continue;
            sent.insert(universe, values);
            universes.insert(QString::number(universe), QString::fromLatin1(values.toBase64()));
        }
        if (universes.isEmpty() == false)
            send(socket, { { "type", "levels" }, { "universes", universes } });
    }
}

/*********************************************************************
 * The profiles
 *********************************************************************/

/** Does a phone see the page $page of the SHOW? */
static bool seesPage(const QVariantMap &access, const QVariant &page)
{
    return page.isValid() && (access.value("allPages").toBool() ||
                              access.value("pages").toStringList().contains(page.toMap().value("name").toString()));
}

/** Does $section show a playback? (one that isn't fixed on a page goes to all) */
static bool showsPlayback(const QVariantMap &section, int page, int slot)
{
    if (section.value("type").toString() != "playbacks")
        return false;
    const int fixed = section.value("playbackPage", -1).toInt(), first = section.value("first").toInt();
    return (fixed < 0 || fixed == page) && slot >= first && slot < first + section.value("cols", 8).toInt();
}

QVariantList RemoteServer::sectionsOf(const QVariantMap &access) const
{
    QVariantList sections;
    const std::function<void(const QVariantMap &)> walk = [&](const QVariantMap &node) {
        const QString split = node.value("split").toString();
        if (split != "h" && split != "v")
        {
            sections.append(node);
            return;
        }
        walk(node.value("a").toMap());
        walk(node.value("b").toMap());
    };
    const QVariantList pages = m_core->surface()->pages();
    for (const QVariant &page : pages)
        if (seesPage(access, page))
            walk(page.toMap().value("root").toMap());
    // (the page of the playbacks: layoutMessage)
    if (access.value("allPages").toBool() || access.value("playbacks").toBool())
        sections.append(QVariantMap({ { "type", "playbacks" }, { "cols", PlaybackManager::maxSlots() } }));
    return sections;
}

bool RemoteServer::mayDo(const QVariantMap &access, const QVariantMap &message) const
{
    if (message.value("cmd").toString() == "focus")
        return mayFocus(access);
    if (access.value("all").toBool())
        return true;
    const QString cmd = message.value("cmd").toString(), action = message.value("action").toString();
    // letting go always: nothing stays held when its page is no longer the
    // profile's (an up of what the phone doesn't hold does nothing)
    const bool held = cmd == "faderFlash" || cmd == "mixerFlash" || (cmd == "global" && action == "showStop") ||
                      (cmd == "playback" && action == "flash");
    if (cmd == "release" || (held && message.value("down").toBool() == false))
        return true;
    if (access.value("touch").toBool() == false)
        return false;

    static const QStringList onPage({ "press", "level", "encoder", "faderFlash", "colour", "xy", "releaseSection",
                                      "paletteGroup", "palette", "timer" });
    if (onPage.contains(cmd))
        return seesPage(access, m_core->surface()->pages().value(message.value("page", -1).toInt()));
    if (cmd == "global" && action == "arm")
        return access.value("arm").toBool();
    static const QStringList stops({ "blackout", "stopAll", "showStop", "recall", "resume" });
    if (cmd == "global" && stops.contains(action))
        return access.value("stops").toBool();
    // the rest, from a section of its pages
    for (const QVariant &v : sectionsOf(access))
    {
        const QVariantMap section = v.toMap();
        const QString type = section.value("type").toString();
        if ((cmd == "global" && type == "bpm") || ((cmd == "mixer" || cmd == "mixerFlash") && type == "mixer"))
            return true;
        // (to another page: only from a section that follows it)
        if (cmd == "playback" && (action.startsWith("page") ? type == "playbacks" && section.value("playbackPage", -1).toInt() < 0
                                                            : showsPlayback(section, message.value("pbPage", -1).toInt(),
                                                                            message.value("slot").toInt())))
            return true;
        if ((cmd == "scene" || cmd == "groupMaster") &&
            (type == "groups" || (type == "group" && section.value("zoneId").toInt() == message.value("zone", -2).toInt())))
            return true;
    }
    return false;
}

QVariantMap RemoteServer::layoutFor(const QVariantMap &access, QVariantMap layout) const
{
    QVariantList pages = layout.value("pages").toList();
    if (mayFocus(access) == false)
        pages.removeIf(isFocusPage);
    layout.insert("pages", pages);
    if (access.value("all").toBool())
        return layout;
    const int count = m_core->surface()->pageCount();
    pages.removeIf([&](const QVariant &v) {
        if (isFocusPage(v))
            return false;
        const int page = v.toMap().value("index").toInt();
        return page < count ? seesPage(access, v) == false
                            : access.value("allPages").toBool() == false && access.value("playbacks").toBool() == false;
    });
    layout.insert("pages", pages);
    const bool touch = access.value("touch").toBool();
    layout.insert("may", QVariantMap({ { "touch", touch }, { "stops", touch && access.value("stops").toBool() },
                                       { "arm", touch && access.value("arm").toBool() } }));
    return layout;
}

QVariantMap RemoteServer::stateFor(const QVariantMap &access, QVariantMap state) const
{
    if (mayFocus(access) == false)
        state.remove("focus");
    if (access.value("all").toBool())
        return state;
    QSet<int> pages;
    const QVariantList all = m_core->surface()->pages();
    for (int p = 0; p < all.count(); p++)
        if (seesPage(access, all.at(p)))
            pages.insert(p);
    // the controls of its pages ("page/section/cell")
    for (const char *key : { "items", "colours", "xy", "palettes" })
    {
        if (state.contains(key) == false)
            continue;
        QVariantMap shown = state.value(key).toMap();
        shown.removeIf([&](const std::pair<const QString &, QVariant &> &entry) {
            return pages.contains(entry.first.section('/', 0, 0).toInt()) == false;
        });
        state.insert(key, shown);
    }
    // and what its sections show
    QSet<QString> types, ids;
    const QVariantList sections = sectionsOf(access);
    for (const QVariant &v : sections)
    {
        types.insert(v.toMap().value("type").toString());
        ids.insert(v.toMap().value("id").toString());
    }
    QVariantMap timers = state.value("timers").toMap();
    timers.removeIf([&](const std::pair<const QString &, QVariant &> &entry) { return ids.contains(entry.first) == false; });
    state.insert("timers", timers);
    QVariantMap playbacks = state.value("playbacks").toMap();
    playbacks.removeIf([&](const std::pair<const QString &, QVariant &> &entry) {
        const int page = entry.first.section('/', 0, 0).toInt(), slot = entry.first.section('/', 1, 1).toInt();
        return std::none_of(sections.cbegin(), sections.cend(),
                            [&](const QVariant &v) { return showsPlayback(v.toMap(), page, slot); });
    });
    state.insert("playbacks", playbacks);
    if (types.contains("group") == false && types.contains("groups") == false)
        state.remove("zones");
    if (types.contains("mixer") == false)
        state.remove("mixers");
    if (types.contains("running") == false)
        state.remove("running");
    if (access.value("touch").toBool() == false || access.value("stops").toBool() == false)
    {
        state.remove("recall");
        state.remove("resume");
    }
    return state;
}

/*********************************************************************
 * The focus page
 *********************************************************************/

bool RemoteServer::focusWanted() const
{
    if (focusPage())
        return true;
    const QVariantList all = profiles();
    return std::any_of(all.cbegin(), all.cend(), [](const QVariant &v) { return mayFocus(v.toMap()); });
}

QVariantMap RemoteServer::focusState() const
{
    if (m_focusState.isEmpty() == false)
        return m_focusState;
    const Programmer *programmer = m_core->programmer();
    const QList<quint32> selection = programmer->selectionIds();
    QString name;
    int number = 0;
    if (const Fixture *first = selection.isEmpty() ? nullptr : m_core->doc()->fixture(selection.first()))
    {
        name = first->name();
        number = m_core->patch()->fixtureNumber(first->id());
    }
    // the zoom, the focus, the iris (a shutter, for many definitions), the
    // gobos, the prism...: what shapes the beam. Never the ones of a protected
    // effect
    QVariantList attributes;
    for (const QVariant &v : programmer->channels())
    {
        const QVariantMap channel = v.toMap();
        static const QStringList beam({ "focus", "beam", "gobo" });
        const bool iris = channel.value("key").toString().startsWith("iris");
        if ((beam.contains(channel.value("tab").toString()) == false && iris == false) || channel.value("fine").toBool() ||
            channel.value("held").toBool())
            continue;
        // (a wheel says what it is on; the others, their percentage)
        QString text;
        const int value = channel.value("value").toInt();
        if (channel.contains("fan") == false)
            for (const QVariant &c : channel.value("capabilities").toList())
                if (value >= c.toMap().value("min").toInt() && value <= c.toMap().value("max").toInt())
                    text = c.toMap().value("name").toString();
        attributes.append(QVariantMap({ { "key", channel.value("key") }, { "name", channel.value("name") },
                                        { "value", value }, { "text", text } }));
    }
    QVariantList live;
    const QVariantMap states = m_core->palettes()->states();
    for (const QVariant &v : m_core->palettes()->briefs("position"))
        if (states.value(v.toMap().value("id").toString()).toInt() == 2)
            live.append(v.toMap().value("id"));
    QVariantMap position = programmer->position();
    position.remove("points");
    if (focusBarred())
        position.insert("available", false);
    m_focusState = QVariantMap({ { "count", int(selection.count()) }, { "number", number }, { "name", name },
                                 { "stepping", programmer->stepping() }, { "highlight", programmer->highlight() },
                                 { "blind", programmer->blind() }, { "position", position },
                                 { "attributes", attributes }, { "live", live },
                                 { "note", m_focusNote }, { "notes", m_focusNotes } });
    return m_focusState;
}

bool RemoteServer::focusBarred() const
{
    const QList<quint32> selection = m_core->programmer()->selectionIds();
    return selection.isEmpty() == false &&
           std::all_of(selection.cbegin(), selection.cend(), [this](quint32 id) { return m_core->patch()->isProtected(id); });
}

void RemoteServer::focusCommand(const QVariantMap &message)
{
    Programmer *programmer = m_core->programmer();
    PaletteManager *palettes = m_core->palettes();
    PatchManager *patch = m_core->patch();
    const QString action = message.value("action").toString();
    const auto say = [this](const QString &note) {
        m_focusNote = note;
        m_focusNotes++;
        slotFocusChanged();
    };
    // (among others, the programmer skips the protected ones)
    static const QStringList moves({ "position", "value", "step", "palette", "update" });
    if (moves.contains(action) && focusBarred())
        return;
    if (action == "fixture")
    {
        const int number = message.value("number").toInt(), id = patch->fixtureByNumber(number);
        if (id < 0)
            say(tr("There is no fixture %1").arg(number));
        else
            programmer->select(quint32(id));
    }
    else if (action == "group")
    {
        bool ok = false;
        const quint32 id = message.value("group").toUInt(&ok);
        for (const QVariant &v : patch->groups())
            if (ok && v.toMap().value("id").toUInt() == id)
                programmer->selectFixtures(v.toMap().value("fixtures").toList());
    }
    else if (action == "next" || action == "previous")
    {
        // through the selection, one at a time; with a single fixture (or
        // none), the one that follows it by its number
        const bool next = action == "next";
        if (programmer->selectionIds().count() > 1 || programmer->stepping().value("count").toInt() > 1)
        {
            if (next)
                programmer->nextFixture();
            else
                programmer->previousFixture();
            return;
        }
        const QList<quint32> all = patch->fixturesByNumber(), selected = programmer->selectionIds();
        if (all.isEmpty())
            return;
        const int count = int(all.count()), at = selected.isEmpty() ? -1 : int(all.indexOf(selected.first()));
        programmer->select(all.at(at < 0 ? (next ? 0 : count - 1) : (at + (next ? 1 : count - 1)) % count));
    }
    else if (action == "all")
        programmer->allFixtures();
    else if (action == "highlight")
        programmer->setHighlight(message.value("on").toBool());
    else if (action == "position")
    {
        bool okX = false, okY = false;
        const double x = message.value("x").toDouble(&okX), y = message.value("y").toDouble(&okY);
        if (okX && okY)
            programmer->setPosition(qBound(0.0, x, 1.0), qBound(0.0, y, 1.0));
    }
    else if (action == "release")
        programmer->resetSelected();
    else if (action == "value" || action == "step")
    {
        // (one of those the page has, nothing else of the fixture)
        const QString key = message.value("key").toString();
        const QVariantList shown = focusState().value("attributes").toList();
        if (std::none_of(shown.cbegin(), shown.cend(), [&key](const QVariant &v) { return v.toMap().value("key") == key; }))
            return;
        if (action == "value")
        {
            programmer->setChannelValue(key, message.value("value").toInt());
            return;
        }
        const int by = message.value("by").toInt() < 0 ? -1 : 1;
        for (const QVariant &v : programmer->channels())
        {
            const QVariantMap channel = v.toMap();
            if (channel.value("key") != key)
                continue;
            int value = channel.value("value").toInt() + by;
            // (a wheel goes to its next gobo)
            const QVariantList caps = channel.value("capabilities").toList();
            if (channel.contains("fan") == false && caps.isEmpty() == false)
            {
                int at = 0;
                for (int i = 0; i < caps.count(); i++)
                    if (value - by >= caps.at(i).toMap().value("min").toInt())
                        at = i;
                value = caps.at(qBound(0, at + by, int(caps.count()) - 1)).toMap().value("min").toInt();
            }
            programmer->setChannelValue(key, value);
            return;
        }
    }
    else if (action == "palette" || action == "update")
    {
        const QVariantMap palette = palettes->palette(message.value("palette", -1).toInt());
        if (palette.value("type").toString() != "position")
            return;
        const int id = palette.value("id").toInt();
        if (action == "palette")
            palettes->apply(id);
        else if (palettes->update(id))
            say(tr("“%1” updated").arg(palette.value("name").toString()));
        else
            say(tr("Nothing to update: move the lights first"));
    }
}

/*********************************************************************
 * The SHOW for the page
 *********************************************************************/

QVariantMap RemoteServer::itemAt(int page, const QString &section, int cell) const
{
    return m_core->surface()->item(page, section, cell);
}

QString RemoteServer::itemLabel(const QVariantMap &item, const QString &sectionType) const
{
    if (item.value("label").toString().isEmpty() == false)
        return item.value("label").toString();

    auto functionName = [this](const QVariant &id) {
        Function *f = m_core->doc()->function(id.toUInt());
        return f != nullptr ? f->name() : QString();
    };

    if (sectionType == "buttons")
    {
        const QString action = item.value("action").toString();
        if (action == "scene") return functionName(item.value("functionId"));
        if (action == "next") return tr("Next");
        if (action == "previous") return tr("Previous");
        if (action == "release") return tr("Release");
        if (action == "blackout") return tr("Blackout");
        if (action == "stopAll") return tr("Stop all");
        if (action == "tap") return tr("Tap");
        if (action == "one") return tr("On the 1");
        if (action == "beatgo") return QStringLiteral("BeatGO");
        // (the one that only disarms says so)
        if (action == "armEffects")
            return item.value("mode").toString() == "off" ? tr("Disarm effects") : tr("Arm effects");
        if (action == "showStop") return tr("Show stop");
        if (action == "recoverStopped") return tr("Bring back");
        if (action == "fadeToBlack") return tr("Fade to black");
        if (action == "map") return m_core->surface()->mapLabel(item.value("map").toMap());
        if (action == "palette") return m_core->palettes()->palette(item.value("paletteId").toInt()).value("name").toString();
        return QString();
    }

    QStringList names;
    for (const QVariant &v : ShowSurface::faderTargets(item))
    {
        const QVariantMap t = v.toMap();
        const QString target = t.value("target").toString();
        if (target == "grandMaster") names.append(tr("Grand master"));
        else if (target == "bpm") names.append(tr("BPM"));
        else if (target == "group")
        {
            Zone *zone = m_core->zones()->zoneById(t.value("zoneId").toUInt());
            names.append(zone != nullptr ? zone->name() : QString());
        }
        else if (target == "scene" || target == "sceneRun") names.append(functionName(t.value("functionId")));
        else if (target == "sceneDimmer") names.append(tr("Dimmer of %1").arg(functionName(t.value("functionId"))));
        else if (target == "sceneSpeed") names.append(tr("Speed of %1").arg(functionName(t.value("functionId"))));
        else if (target == "sceneSize") names.append(tr("Size of %1").arg(functionName(t.value("functionId"))));
        else if (target == "scenePhase") names.append(tr("Phase of %1").arg(functionName(t.value("functionId"))));
        else if (target == "mixerDimmer") names.append(tr("Dimmer"));
        else if (target == "moveSpeed") names.append(tr("Movement speed"));
        else if (target == "cueSpeed") names.append(tr("Cue speed"));
        else if (target == "map") names.append(m_core->mapping()->describeTarget(t.value("map").toMap()));
    }
    return names.join(" + ");
}

QVariantMap RemoteServer::describeNode(const QVariantMap &node, int page) const
{
    QVariantMap out;
    out.insert("id", node.value("id"));
    const QString split = node.value("split").toString();
    if (split == "h" || split == "v")
    {
        out.insert("split", split);
        out.insert("ratio", node.value("ratio"));
        out.insert("a", describeNode(node.value("a").toMap(), page));
        out.insert("b", describeNode(node.value("b").toMap(), page));
        return out;
    }

    const QString type = node.value("type").toString();
    const QString sid = node.value("id").toString();
    out.insert("split", "none");
    out.insert("type", type);
    out.insert("title", node.value("title"));
    for (const char *key : { "cols", "rows", "text", "fontSize", "seconds", "date", "fit", "mode", "minutes",
                             "playbackPage", "first", "showBack", "showFlash", "showCue", "background", "universe" })
        if (node.contains(key))
            out.insert(key, node.value(key));

    const QVariantMap items = node.value("items").toMap();
    QVariantMap described;
    for (auto it = items.cbegin(); it != items.cend(); ++it)
    {
        const QVariantMap item = it.value().toMap();
        QVariantMap d;
        d.insert("label", itemLabel(item, type));
        // (arming the special effects: red and a flame, as on the computer;
        // the one that only disarms, the power sign. The show stop: yellow,
        // with a hand)
        const bool arm = type == "buttons" && item.value("action").toString() == "armEffects";
        const bool stop = type == "buttons" && item.value("action").toString() == "showStop";
        const bool plain = item.value("color").toString().isEmpty();
        d.insert("color", arm && plain ? QVariant("#e5484d") : stop && plain ? QVariant("#f5a524") : item.value("color", "#3d8bfd"));
        if (type == "buttons")
        {
            const QChar armGlyph(item.value("mode").toString() == "off" ? 0xf011 : 0xf06d);
            const bool noIcon = item.value("icon").toString().isEmpty();
            // (Stop all undone: the undo arrow; the fade to black: a moon)
            const QString action = item.value("action").toString();
            const QChar recallGlyph(action == "recoverStopped" ? 0xf0e2 : action == "fadeToBlack" ? 0xf186 : 0);
            d.insert("icon", noIcon && arm ? QVariant(QString(armGlyph))
                           : noIcon && stop ? QVariant(QString(QChar(0xf256)))
                           : noIcon && recallGlyph.unicode() != 0 ? QVariant(QString(recallGlyph)) : item.value("icon"));
            // (held a second: the page shows the hold)
            if (stop)
                d.insert("hold", true);
            d.insert("flash", item.value("mode").toString() == "flash");
            // a scene: its rhythm bar follows its steps
            if (item.value("action").toString() == "scene")
                d.insert("functionId", item.value("functionId"));
            if (item.value("image").toString().isEmpty() == false)
                d.insert("image", QString("/image?page=%1&section=%2&cell=%3&key=%4").arg(page)
                                      .arg(sid, it.key(), imageKey(imagePath(page, sid, it.key().toInt()))));
        }
        else
        {
            const QVariantList targets = ShowSurface::faderTargets(item);
            d.insert("bpm", targets.count() == 1 && targets.first().toMap().value("target").toString() == "bpm");
            // a speed: x0.1 to x10 (x1 in the middle), when all its targets
            // are speeds (of the movement, of scenes, scenes played at a
            // speed), as on the SHOW; one that plays a scene first shows it
            // stopped at the end that stops it
            d.insert("speed", ShowSurface::isSpeed(item));
            // the live size (0 to 200 %) or phase (0 to 359 degrees) of an FX
            d.insert("fx", ShowSurface::fxControl(item));
            d.insert("run", targets.isEmpty() == false && targets.first().toMap().value("target").toString() == "sceneRun");
            d.insert("flash", type == "faders" && item.value("flash", true).toBool());
            d.insert("encoder", item.value("encoder", false));
            d.insert("step", item.value("step", 2));
            // the range of the fader (0..1): the text shows the value while it moves
            qreal min, max;
            bool invert;
            ControlMapper::rangeOf(item, min, max, invert);
            d.insert("min", min);
            d.insert("max", max);
            d.insert("invert", invert);
        }
        described.insert(it.key(), d);
    }
    out.insert("items", described);

    // the groups and their scenes
    auto zoneInfo = [this](Zone *zone) {
        QVariantList scenes;
        for (const QVariant &v : zone->functionsInfo())
        {
            const QVariantMap f = v.toMap();
            scenes.append(QVariantMap({ { "id", f.value("id") }, { "name", f.value("name") } }));
        }
        return QVariantMap({ { "id", zone->id() }, { "name", zone->name() }, { "color", zone->color().name() },
                             { "scenes", scenes } });
    };
    if (type == "group")
    {
        if (Zone *zone = m_core->zones()->zoneById(node.value("zoneId").toUInt()))
            out.insert("zones", QVariantList({ zoneInfo(zone) }));
    }
    else if (type == "groups")
    {
        QVariantList zones;
        for (int i = 0; i < m_core->zones()->count(); i++)
            zones.append(zoneInfo(m_core->zones()->zone(i)));
        out.insert("zones", zones);
    }
    else if (type == "image" && node.value("image").toString().isEmpty() == false)
    {
        out.insert("image", QString("/image?page=%1&section=%2&key=%3").arg(page)
                                .arg(sid, imageKey(imagePath(page, sid, -1))));
    }
    else if (type == "mixer")
    {
        // the strips of the mixers, as on the computer (their settings: the state)
        QVariantList mixers;
        for (const QVariant &v : m_core->mixer()->mixers())
        {
            const QVariantMap mixer = v.toMap();
            mixers.append(QVariantMap({ { "id", mixer.value("id") }, { "name", mixer.value("name") },
                                        { "fixtures", mixer.value("fixtures") } }));
        }
        out.insert("mixers", mixers);
    }
    else if (type == "palettes")
    {
        // (ola 4) its palettes, of its class, and the fixture groups above
        // them (the group chosen and which ones are on: the state), as its
        // buttons on the computer
        QVariantList palettes;
        for (const QVariant &v : m_core->palettes()->briefs(node.value("paletteType").toString()))
        {
            const QVariantMap palette = v.toMap();
            palettes.append(QVariantMap({ { "id", palette.value("id") }, { "type", palette.value("type") },
                                          { "name", palette.value("name") },
                                          { "color", ShowSurface::paletteColour(palette) } }));
        }
        QVariantList groups;
        for (const QVariant &v : m_core->patch()->groups())
        {
            const QVariantMap group = v.toMap();
            groups.append(QVariantMap({ { "id", group.value("id") }, { "name", group.value("name") } }));
        }
        out.insert("palettes", palettes);
        out.insert("groups", groups);
        out.insert("paletteType", node.value("paletteType").toString());
    }
    return out;
}

QVariantMap RemoteServer::layoutMessage() const
{
    QVariantList pages;
    const QVariantList surfacePages = m_core->surface()->pages();
    for (int p = 0; p < surfacePages.count(); p++)
    {
        const QVariantMap page = surfacePages.at(p).toMap();
        pages.append(QVariantMap({ { "name", page.value("name") }, { "index", p },
                                   { "root", describeNode(page.value("root").toMap(), p) } }));
    }

    // the playbacks, when they hold something: a page of their own that
    // follows the current playback page (as the Playbacks page of the computer)
    PlaybackManager *playbacks = m_core->playbacks();
    if (playbacks->hasAssigned())
    {
        const QVariantMap root({ { "id", "pb" }, { "split", "none" }, { "type", "playbacks" },
                                 { "title", QString() }, { "cols", playbacks->slotsPerPage() },
                                 { "playbackPage", -1 }, { "first", 0 }, { "showBack", true },
                                 { "showFlash", true }, { "showCue", true }, { "items", QVariantMap() } });
        pages.append(QVariantMap({ { "name", tr("Playbacks") }, { "index", int(pages.count()) }, { "root", root } }));
    }
    // the page to focus the lights, last: layoutFor takes it out of the
    // phones that don't get it
    if (focusWanted())
    {
        const auto named = [](const QVariantList &list) {
            QVariantList out;
            for (const QVariant &v : list)
                out.append(QVariantMap({ { "id", v.toMap().value("id") }, { "name", v.toMap().value("name") } }));
            return out;
        };
        pages.append(QVariantMap({ { "name", tr("Focus") }, { "index", -1 },
                                   { "root", QVariantMap({ { "id", "focus" }, { "split", "none" }, { "type", "focus" },
                                                           { "title", QString() }, { "items", QVariantMap() },
                                                           { "groups", named(m_core->patch()->groups()) },
                                                           { "palettes", named(m_core->palettes()->briefs("position")) } }) } }));
    }
    // (and the clock the timers count on, for the phone to count on it too;
    // this program and its name, for a phone on an address to go to the name)
    return { { "type", "layout" }, { "title", m_core->showTitle() }, { "theme", m_core->settings()->theme() },
             { "pages", pages }, { "clock", m_core->surface()->clock() },
             { "instance", m_instance }, { "host", hostName() },
             { "port", running() ? int(m_server->serverPort()) : port() } };
}

QVariantMap RemoteServer::stepsState() const
{
    QVariantMap steps;
    const QHash<quint32, int> all = m_core->steps();
    for (auto it = all.cbegin(); it != all.cend(); ++it)
        steps.insert(QString::number(it.key()), it.value());
    return steps;
}

QVariantMap RemoteServer::playbacksState() const
{
    PlaybackManager *playbacks = m_core->playbacks();

    // the pages shown: the current one, and the ones the sections are fixed on
    QSet<int> shown({ playbacks->currentPage() });
    std::function<void(const QVariantMap &)> walk = [&](const QVariantMap &node) {
        const QString split = node.value("split").toString();
        if (split == "h" || split == "v")
        {
            walk(node.value("a").toMap());
            walk(node.value("b").toMap());
        }
        else if (node.value("type").toString() == "playbacks" && node.value("playbackPage", -1).toInt() >= 0)
        {
            shown.insert(node.value("playbackPage").toInt());
        }
    };
    for (const QVariant &page : m_core->surface()->pages())
        walk(page.toMap().value("root").toMap());

    // the playbacks that hold something (the others are empty on the phone)
    QVariantMap map;
    for (int page : std::as_const(shown))
    {
        if (page < 0 || page >= playbacks->pageCount())
            continue;
        for (int slot = 0; slot < PlaybackManager::maxSlots(); slot++)
        {
            const QVariantMap info = playbacks->slotInfo(page, slot);
            if (info.value("empty").toBool())
                continue;
            const QString color = info.value("color").toString();
            const bool crossfade = info.value("faderMode").toString() == "crossfade";
            QVariantMap state({
                { "name", info.value("name") },
                { "type", info.value("type") },
                { "color", color },
                { "state", info.value("state") },
                // (an A/B fader: where it is, not the intensity)
                { "level", crossfade ? info.value("xfadePos") : info.value("level") },
                { "flashing", info.value("flashing") },
                { "cueNumber", info.value("cueNumber") },
                { "cueName", info.value("cueName") },
                { "nextNumber", info.value("nextNumber") },
                { "nextName", info.value("nextName") },
                // (by 5 %: the state is sent only when something changed)
                { "progress", qRound(info.value("progress").toDouble() * 20) / 20.0 } });
            // an A/B fader: the strip says «A/B» and how far its crossfade
            // is, not an intensity (only then: the state stays small)
            if (crossfade)
                state.insert("crossfade", true);
            map.insert(QString("%1/%2").arg(page).arg(slot), state);
        }
    }
    return map;
}

QVariantMap RemoteServer::mixersState() const
{
    QVariantMap mixers;
    for (const QVariant &v : m_core->mixer()->mixers())
    {
        // (its name and fixtures are in the layout)
        QVariantMap settings = v.toMap();
        const QString id = settings.take("id").toString();
        settings.remove("name");
        settings.remove("fixtures");
        mixers.insert(id, settings);
    }
    return mixers;
}

QVariantMap RemoteServer::stateMessage() const
{
    ShowSurface *surface = m_core->surface();
    QVariantMap items, colours, positions, timers, paletteSections;
    bool mixerShown = false;

    // the controls of every page: lit buttons, levels of faders and dials
    std::function<void(const QVariantMap &, int)> walk = [&](const QVariantMap &node, int page) {
        const QString split = node.value("split").toString();
        if (split == "h" || split == "v")
        {
            walk(node.value("a").toMap(), page);
            walk(node.value("b").toMap(), page);
            return;
        }
        const QString type = node.value("type").toString();
        const QString sid = node.value("id").toString();
        const QString prefix = QString("%1/%2").arg(page).arg(sid);
        const QVariantMap sectionItems = node.value("items").toMap();
        for (auto it = sectionItems.cbegin(); it != sectionItems.cend(); ++it)
        {
            const QVariantMap item = it.value().toMap();
            if (type == "buttons")
                items.insert(prefix + "/" + it.key(), QVariantMap({ { "active", surface->isActive(item) } }));
            else if (type == "faders" || type == "dials")
                items.insert(prefix + "/" + it.key(), QVariantMap({ { "level", surface->level(item) }, { "value", surface->value(item) } }));
        }
        if (type == "colour")
        {
            QColor c = surface->colour(page, sid);
            colours.insert(prefix, c.isValid() ? c.name() : QString());
        }
        else if (type == "xy")
        {
            positions.insert(prefix, surface->xy(page, sid));
        }
        else if (type == "timer")
        {
            // (running, when it started on the clock: the same while it runs)
            if (surface->timerRunning(sid))
                timers.insert(sid, QVariantMap({ { "running", true }, { "origin", surface->timerOrigin(sid) } }));
            else
                timers.insert(sid, QVariantMap({ { "running", false }, { "elapsed", qint64(surface->timerElapsed(sid)) } }));
        }
        else if (type == "mixer")
        {
            mixerShown = true;
        }
        else if (type == "palettes")
        {
            // (ola 4) the group chosen, its palettes on it, and those that go
            // on none of its fixtures: read once on each group until the
            // programmer, the palettes or the patch change (the state is made
            // every 120 ms and after each message of a phone)
            const int group = surface->paletteGroup(page, sid);
            QList<int> ids, missing;
            QHash<int, int> &states = m_paletteStates[group];
            for (const QVariant &v : m_core->palettes()->briefs(node.value("paletteType").toString()))
            {
                const int id = v.toMap().value("id").toInt();
                ids.append(id);
                if (states.contains(id) == false)
                    missing.append(id);
            }
            if (missing.isEmpty() == false)
                states.insert(m_core->palettes()->liveStates(missing, group));
            QVariantList live, off;
            for (int id : std::as_const(ids))
            {
                const int on = states.value(id, -1);
                if (on == 1)
                    live.append(id);
                else if (on < 0)
                    off.append(id);
            }
            paletteSections.insert(prefix, QVariantMap({ { "group", group }, { "live", live }, { "off", off } }));
        }
    };
    const QVariantList pages = surface->pages();
    for (int p = 0; p < pages.count(); p++)
        walk(pages.at(p).toMap().value("root").toMap(), p);

    // the groups: what plays, the masters
    QVariantMap zones;
    for (int i = 0; i < m_core->zones()->count(); i++)
    {
        Zone *zone = m_core->zones()->zone(i);
        QVariantList active;
        for (const QVariant &v : zone->functionsInfo())
            if (v.toMap().value("active").toBool())
                active.append(v.toMap().value("id"));
        zones.insert(QString::number(zone->id()), QVariantMap({ { "active", active }, { "master", zone->master() } }));
    }

    // what plays now
    QStringList running;
    for (Function *f : m_core->doc()->functions())
        if (f->isVisible() && f->isRunning())
            running.append(f->name());

    QVariantMap state({
        { "type", "state" },
        { "blackout", m_core->blackout() },
        { "grandMaster", m_core->grandMaster() / 255.0 },
        { "bpm", m_core->bpm() },
        { "tempo", m_core->exactBpm() },
        // GO and Stop of the scene buttons, and the step of each scene with steps that plays
        { "pressMode", m_core->pressMode() },
        { "steps", stepsState() },
        { "items", items },
        { "colours", colours },
        { "xy", positions },
        { "timers", timers },
        { "zones", zones },
        { "running", running },
        { "playbacks", playbacksState() },
        { "playbackPage", m_core->playbacks()->currentPage() },
        { "playbackPages", m_core->playbacks()->pageCount() },
        { "playbackPageNames", m_core->playbacks()->pageNames() }
    });
    // the settings of the mixers, only while a page shows them
    if (mixerShown)
        state.insert("mixers", mixersState());
    // (ola 4) the palettes sections, only while there is one
    if (paletteSections.isEmpty() == false)
        state.insert("palettes", paletteSections);
    // the protected special effects: armed (the banner of the phone), the
    // seconds until they disarm by themselves, what fires now
    if (SafetyManager *safety = m_core->safety())
    {
        QStringList firing;
        for (const QVariant &v : safety->firing())
            firing.append(v.toMap().value("name").toString());
        // (the show stop: its banner, and the hold of its button)
        state.insert("safety", QVariantMap({ { "hasProtected", safety->hasProtected() },
                                             { "armed", safety->armed() },
                                             { "disarmIn", safety->disarmIn() },
                                             { "firing", firing },
                                             { "showStop", safety->showStop() },
                                             { "holding", safety->holding() },
                                             { "holdMs", safety->holdMs() },
                                             { "fadingToBlack", safety->fadingToBlack() } }));
    }
    // what Stop all stopped can be brought back: the toast of the phone, with
    // the time left of its window (whole seconds: the state changes once a
    // second, not at every tick) and the take it is of (the bar again)
    if (LiveRecall *recall = m_core->recall())
        state.insert("recall", QVariantMap({ { "available", recall->available() }, { "serial", recall->serial() },
                                             { "left", (recall->msLeft() + 999) / 1000 },
                                             { "windowMs", recall->windowMs() } }));
    // (Parte 2 · 2, w2c) what played before an unexpected close can come
    // back: the bar of the phone, held a second (nothing more: no show, no
    // path, no time)
    // (w2fix: and that it waits for the changes of the show open to be saved
    // or left on the computer: its show would replace that one)
    if (LiveResume *resume = m_core->liveResume())
        state.insert("resume", QVariantMap({ { "offered", resume->offered() },
                                             { "waitsForSave", resume->offered() && m_core->modified() &&
                                                                   resume->replacesOpenShow() } }));
    // (Parte 2 · 5) the health pilot: its level, its serial (a new problem:
    // the button flashes) and five short texts at most, errors first. No
    // live number (the state isn't sent again every 2 s), never a detail,
    // never a path, an address or a device's own name
    if (HealthMonitor *health = m_core->health())
        state.insert("health", health->remoteState());
    if (focusWanted())
        state.insert("focus", focusState());
    return state;
}

/** The mixer a message of the phone is for (mixer): false for none (not a
 *  number, or a mixer that isn't there) */
static bool mixerOf(LiveMixer *mixer, const QVariantMap &message, int &id)
{
    bool ok = false;
    id = message.value("mixer").toInt(&ok);
    return ok && mixer->hasMixer(id);
}

void RemoteServer::handleCommand(const QVariantMap &message)
{
    // Parte 2 · 2 (w2a): the phone is a hand: what it starts ends the offer
    // after a crash
    const LiveResume::HandStart byHand(m_core->liveResume(), "phone");
    ShowSurface *surface = m_core->surface();
    const QString cmd = message.value("cmd").toString();
    const int page = message.value("page").toInt();
    const QString section = message.value("section").toString();
    const int cell = message.value("cell").toInt();

    if (cmd == "focus")
        focusCommand(message);
    else if (cmd == "press" || cmd == "release")
    {
        QVariantMap item = itemAt(page, section, cell);
        if (item.isEmpty())
            return;
        if (cmd == "press")
            surface->press(item);
        else
            surface->release(item);
    }
    else if (cmd == "level")
    {
        QVariantMap item = itemAt(page, section, cell);
        if (item.isEmpty() == false)
            surface->setLevel(item, qBound(0.0, message.value("value").toDouble(), 1.0));
    }
    else if (cmd == "encoder")
    {
        // an incremental wheel: notches of its step
        QVariantMap item = itemAt(page, section, cell);
        if (item.isEmpty() == false)
        {
            surface->stepLevel(item, message.value("notches").toInt());
        }
    }
    else if (cmd == "colour")
    {
        surface->setColour(page, section, QColor(message.value("color").toString()));
    }
    else if (cmd == "xy")
    {
        surface->setXY(page, section, message.value("x").toDouble(), message.value("y").toDouble());
    }
    else if (cmd == "releaseSection")
    {
        // (a colour wheel, an XY grid, a palettes section: nothing else)
        surface->releaseSection(page, section);
    }
    else if (cmd == "paletteGroup")
    {
        // (ola 4) the group the palettes of a section go on, for the
        // computer and every phone (a number: a group that is there, or -1)
        bool ok = false;
        const int group = message.value("group").toInt(&ok);
        if (ok)
            surface->setPaletteGroup(page, section, group);
    }
    else if (cmd == "palette")
    {
        // (ola 4) a palette of a palettes section, on its group or off it,
        // as its button (one of the section that goes on the group)
        bool ok = false;
        const int id = message.value("palette").toInt(&ok);
        if (ok)
            surface->pressPalette(page, section, id);
    }
    else if (cmd == "timer")
    {
        // (a timer section of the page the phone shows, nothing else)
        if (surface->section(page, section).value("type").toString() != "timer")
            return;
        const QString action = message.value("action").toString();
        if (action == "toggle")
            surface->timerToggle(section);
        else if (action == "reset")
            surface->timerReset(section);
    }
    else if (cmd == "scene")
    {
        if (Zone *zone = m_core->zones()->zoneById(message.value("zone").toUInt()))
            zone->trigger(message.value("id").toUInt());
    }
    else if (cmd == "groupMaster")
    {
        if (Zone *zone = m_core->zones()->zoneById(message.value("zone").toUInt()))
            zone->setMaster(qBound(0.0, message.value("value").toDouble(), 1.0));
    }
    else if (cmd == "mixer")
    {
        LiveMixer *mixer = m_core->mixer();
        const QString key = message.value("key").toString();
        int id = 0;
        if (mixerOf(mixer, message, id) == false)
            return;
        bool number = false;
        const double value = message.value("value").toDouble(&number);
        if (key == "resetColour")
            mixer->resetColour(id);
        else if (key == "dimmer" || key == "hue" || key == "saturation" || key == "strobeHz")
        {
            if (number)
                mixer->set(id, key, value);
        }
        // (the other way it is now: two phones that press it don't fight)
        else if ((key == "full" || key == "blackout" || key == "strobe" || key == "fullExclusive")
                 && message.value("toggle").toBool())
            mixer->set(id, key, !mixer->value(id, key).toBool());
    }
    else if (cmd == "mixerFlash")
    {
        // (the phones' go through trackMixerFlash: let go of when they go)
        const QString key = message.value("key").toString();
        int id = 0;
        if ((key == "flash" || key == "flashExclusive") && mixerOf(m_core->mixer(), message, id))
            m_core->mixer()->set(id, key, message.value("down").toBool());
    }
    else if (cmd == "grandMaster")
    {
        m_core->setGrandMaster(qRound(qBound(0.0, message.value("value").toDouble(), 1.0) * 255));
    }
    else if (cmd == "global")
    {
        const QString action = message.value("action").toString();
        if (action == "blackout")
            m_core->setBlackout(!m_core->blackout());
        else if (action == "stopAll")
            m_core->stopAll();
        else if (action == "tap")
            m_core->tapTempo();
        else if (action == "one")
            m_core->beatOne();
        else if (action == "nudge")
            m_core->nudgeBpm(qBound(-1.0, message.value("by").toDouble(), 1.0));
        else if (action == "beatgo")
            m_core->drive()->beatGo();
        // (always GO or Stop: pressing the one that is on keeps it)
        else if (action == "pressGo" || action == "pressStop")
            m_core->setPressMode(action == "pressGo" ? "go" : "stop");
        // the special effects: the state the phone asks for, not a toggle (two
        // phones, or a message late, never arm what was disarmed by mistake);
        // anything but on: true disarms
        else if (action == "arm" && m_core->safety() != nullptr)
        {
            const QVariant on = message.value("on");
            if (on.typeId() == QMetaType::Bool && on.toBool())
                m_core->safety()->arm();
            else
                m_core->safety()->disarm(QStringLiteral("hand"));
        }
        // the show stop held down (down) or let go of (a phone's go through
        // trackShowStop: let go of when it goes)
        else if (action == "showStop" && m_core->safety() != nullptr)
            m_core->safety()->holdShowStop(message.value("down").toBool());
        // what Stop all stopped plays again (nothing once its window is over)
        else if (action == "recall" && m_core->recall() != nullptr)
            m_core->recall()->recall();
        // (Parte 2 · 2, w2c) the bar of the phone held a second: what Stop all
        // stopped first, when it can, else what played before the close
        else if (action == "resume" && m_core->liveResume() != nullptr)
            m_core->liveResume()->recallOrResume();
    }
    else if (cmd == "playback")
    {
        // the phone sends the page it shows (a press acts on what it sees)
        PlaybackManager *playbacks = m_core->playbacks();
        const QString action = message.value("action").toString();
        const int pbPage = message.value("pbPage", -1).toInt();
        const int slot = message.value("slot").toInt();
        if (slot < 0 || slot >= PlaybackManager::maxSlots())
            return;
        if (action == "go")
            playbacks->go(pbPage, slot);
        else if (action == "back")
            playbacks->back(pbPage, slot);
        else if (action == "pauseBack")
            playbacks->pauseBack(pbPage, slot);
        else if (action == "goto")
            playbacks->goTo(pbPage, slot, message.value("cue").toInt());
        else if (action == "flash")
            playbacks->flash(pbPage, slot, message.value("down").toBool());
        else if (action == "release")
            playbacks->release(pbPage, slot);
        else if (action == "level")
            playbacks->setLevel(pbPage, slot, qBound(0.0, message.value("value").toDouble(), 1.0));
        else if (action == "select")
            playbacks->select(pbPage, slot);
        else if (action == "pageNext")
            playbacks->nextPage();
        else if (action == "pagePrevious")
            playbacks->previousPage();
        else if (action == "page" && pbPage >= 0 && pbPage < playbacks->pageCount())
            playbacks->setCurrentPage(pbPage);
    }
}
