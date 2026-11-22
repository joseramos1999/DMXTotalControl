/*
  DMX Total Control
  singleinstance.cpp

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

#include <QCoreApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QElapsedTimer>
#include <QLockFile>
#include <QFileInfo>
#include <QThread>
#include <QTimer>
#include <QDebug>
#include <QDir>

#include "singleinstance.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

// (what a second launch says first: a connection that isn't one says nothing)
#define KMessageOpen QByteArrayLiteral("DTC-OPEN\t")
// what the one running answers when it has it
#define KAnswerTaken QByteArrayLiteral("OK\n")
// how long the one running may take to read it, once reached (busy opening a show)
#define KReadTimeout 15000
// (w4fix) what a launch that gave up waiting says before it goes, once its
// line was taken: the one running opens nothing for it, whatever it answered
#define KMessageGaveUp QByteArrayLiteral("DTC-GAVE-UP\n")
// ... the time it gives that line (the pipe of the one running reads at once,
// even busy: quick), and the one it gives it behind its own line still on its
// way (taken now, it is taken right after it; never taken, both go)
#define KGaveUpGrace 1000
#define KGaveUpPendingGrace 100
// (w4fix) the last look of a launch at its line and the answer, past its wait
#define KLateLook 50
// (w4fix) the one running, once it answered: a launch that neither goes nor
// says it gave up within this is let go, its show not opened (a launch goes
// at once once it has the answer)
#define KAnsweredWait 60000

SingleInstance::SingleInstance(const QString &key, const QString &lockFile, QObject *parent)
    : QObject(parent)
    , m_key(key)
    , m_lockFile(lockFile)
    , m_lock(nullptr)
    , m_server(nullptr)
{
    QDir().mkpath(QFileInfo(lockFile).absolutePath());
    m_lock = new QLockFile(lockFile);
    // held while the program runs, for hours: only the lock of a program
    // that is gone is stale, not an old one
    m_lock->setStaleLockTime(0);
}

SingleInstance::~SingleInstance()
{
    delete m_server;
    delete m_lock;
}

QString SingleInstance::defaultKey()
{
    QString user = qEnvironmentVariable("USERNAME");
    if (user.isEmpty())
        user = qEnvironmentVariable("USER");
    return QStringLiteral("DMXTotalControl-") + user;
}

bool SingleInstance::start(int timeout)
{
    // (a lock left by a program that crashed is taken over)
    if (m_lock->tryLock(timeout) == false)
        return false;

    // (a server left by a program that is gone, where the system keeps them)
    QLocalServer::removeServer(m_key);
    m_server = new QLocalServer(this);
    // only the programs of this user reach it
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    connect(m_server, &QLocalServer::newConnection, this, &SingleInstance::slotNewConnection);
    // (it runs anyway: a second launch just can't reach it)
    if (m_server->listen(m_key) == false)
        qWarning() << "Single instance: unable to listen on" << m_key << m_server->errorString();
    // a program that quits takes no more shows: they would open nowhere
    if (QCoreApplication::instance() != nullptr)
        connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, &SingleInstance::stopListening);
    return true;
}

bool SingleInstance::holdsLock() const
{
    return m_lock != nullptr && m_lock->isLocked();
}

void SingleInstance::stopListening()
{
    // (w4fix: first, so nothing answers from inside the aborts below)
    m_closing = true;
    if (m_server != nullptr)
    {
        m_server->close();
        // a launch connected in the last moments (its line maybe not read
        // yet, read later while the program tears down) gets no answer: it
        // waits for the lock, and runs once this one has gone
        for (QLocalSocket *socket : m_server->findChildren<QLocalSocket *>())
            socket->abort();
    }
}

/*********************************************************************
 * Parte 2 · 2 (w4b) «El segundo espera y cede»
 *********************************************************************/

SingleInstance::LaunchStep SingleInstance::decideLaunch(bool handedOver, bool gotLock, qint64 elapsedMs,
                                                        bool afterFault, qint64 waitMs, bool cannotLock)
{
    // the lock first: only with it a launch runs
    if (gotLock)
        return Run;
    if (handedOver)
        return HandedOver;
    // the one running may still be starting (it reads nothing until then),
    // or quitting, or gone with its lock about to be freed
    if (elapsedMs < waitMs)
        return TryAgain;
    // never two programs on the same interfaces: this one goes, with a box
    // for the operator who opened it; the guardian's launch, unattended,
    // without one. (w4fix: a lock file that can't be made at all is said
    // as that: nothing is starting, nothing to close)
    if (afterFault)
        return GiveUpQuietly;
    return cannotLock ? GiveUpCannotLock : GiveUp;
}

bool SingleInstance::removeDeadLock()
{
    qint64 pid = 0;
    QString host, app;
    const bool known = m_lock->getLockInfo(&pid, &host, &app);
    // (a lock of a process that is gone was already taken by tryLock: one
    // that names another process that runs is that program's)
    if (known && pid != QCoreApplication::applicationPid())
        return false;
    // empty or unreadable (a power cut, a crash, between its creation and its
    // data), or naming this very process (a number given again): no answer
    // came, so nobody holds it... unless a program that holds it has it open
    // (Windows: it can't be removed then, also by this process)
    if (m_lock->removeStaleLockFile() == false)
        return false;
    qWarning("Single instance: removed a lock file nobody held (%s)", known ? "it named this process" : "unreadable");
    return true;
}

SingleInstance::LaunchStep SingleInstance::startOrHandOver(const QString &file, bool afterFault, int waitMs)
{
    QElapsedTimer clock;
    clock.start();
    auto left = [&clock, waitMs]() { return qMax<qint64>(0, waitMs - clock.elapsed()); };
    // (first at once, as before: one free is taken, one there is given the show)
    int lockWait = 0;
    int connectWait = 3000;
    for (;;)
    {
        // a lock freed by a program that quit or crashed is taken: this one runs
        bool gotLock = start(lockWait) && holdsLock();
        // (w4fix) why not: another one holds it, or it can't be made at all
        const QLockFile::LockError lockError = gotLock ? QLockFile::NoError : m_lock->error();
        bool handedOver = false;
        if (gotLock == false)
        {
            // the one there: reached at once when it runs, a moment later when
            // it starts at the same time; busy starting, it reads it later
            const qint64 now = qMax<qint64>(1, left());
            const int connect = int(qMin<qint64>(now, connectWait));
            const int read = int(qBound(qint64(1), now - connect, qint64(KReadTimeout)));
            handedOver = sendToRunning(m_key, file, connect, read);
            // (w4fix) nobody answered: a lock nobody can hold any more is
            // removed and taken (at each try: an indexer may have it open
            // a moment)
            if (handedOver == false && lockError == QLockFile::LockFailedError && removeDeadLock())
                gotLock = start(0) && holdsLock();
        }
        const bool cannotLock = lockError == QLockFile::PermissionError || lockError == QLockFile::UnknownError;
        const LaunchStep step = decideLaunch(handedOver, gotLock, clock.elapsed(), afterFault, waitMs, cannotLock);
        if (step != TryAgain)
        {
            if (step == GiveUp || (step == GiveUpQuietly && cannotLock == false))
                qWarning("Single instance: the program running neither answered nor went within %d s: "
                         "this launch quits", waitMs / 1000);
            else if (step == GiveUpCannotLock || step == GiveUpQuietly)
                qWarning() << "Single instance: the lock file can't be made in" << lockFolder()
                           << "(error" << int(lockError) << "): this launch quits";
            return step;
        }
        // (then a while for the lock, and a shorter one to reach the program)
        lockWait = int(qMin<qint64>(left(), 1000));
        connectWait = 1000;
    }
}

QString SingleInstance::stillStartingText()
{
    return tr("DMX Total Control is already starting or is not responding. Wait a moment and try again; "
              "if it stays like this, close it from the Task Manager.");
}

QString SingleInstance::cannotLockText(const QString &folder)
{
    return tr("DMX Total Control can't start: it can't write in its data folder (%1). "
              "Check that this folder exists and can be written, then try again.")
        .arg(QDir::toNativeSeparators(folder));
}

QString SingleInstance::lockFolder() const
{
    return QFileInfo(m_lockFile).absolutePath();
}

bool SingleInstance::sendToRunning(const QString &key, const QString &file, int timeout, int readTimeout)
{
    QElapsedTimer clock;
    clock.start();
    auto left = [&clock](int limit) { return int(qMax<qint64>(1, limit - clock.elapsed())); };

    // (one that starts at the same time listens a moment later)
    QLocalSocket socket;
    for (;;)
    {
        socket.connectToServer(key);
        if (socket.waitForConnected(qMin(left(timeout), 500)))
            break;
        socket.abort();
        if (clock.elapsed() >= timeout)
            return false;
        QThread::msleep(quint64(qMin(left(timeout), 100)));
    }

#ifdef Q_OS_WIN
    // the running program may come to the front: a launch from the Explorer
    // has the right to give it
    AllowSetForegroundWindow(ASFW_ANY);
#endif

    // one line: the path of the show, in UTF-8. It is taken when the one
    // running reads it (a pipe without a buffer), and it answers then. A
    // pipe reached isn't enough: a program that quits or crashed may still
    // have it, and never read
    socket.write(KMessageOpen + file.toUtf8() + '\n');
    const int limit = timeout + (readTimeout < 0 ? KReadTimeout : qMax(1, readTimeout));
    while (socket.bytesToWrite() > 0 && socket.state() == QLocalSocket::ConnectedState && clock.elapsed() < limit)
        socket.waitForBytesWritten(left(limit));
    QByteArray answer;
    while (socket.bytesToWrite() == 0 && clock.elapsed() < limit)
    {
        answer += socket.readAll();
        if (answer.contains('\n') || socket.state() != QLocalSocket::ConnectedState)
            break;
        socket.waitForReadyRead(left(limit));
    }
    answer += socket.readAll();
    if (answer.startsWith(KAnswerTaken) == false && socket.state() == QLocalSocket::ConnectedState)
    {
        // (w4fix) a wait may end a tick past its limit with the end of the
        // line's write, or the answer, already there but not yet seen: seen
        // now (an answer that came is taken: the show opens)
        if (socket.bytesToWrite() > 0)
            socket.waitForBytesWritten(KLateLook);
        if (socket.bytesToWrite() == 0 && answer.contains('\n') == false && socket.waitForReadyRead(KLateLook))
            answer += socket.readAll();
    }
    if (answer.startsWith(KAnswerTaken) == false)
    {
        // (w4fix) the one running is told this launch gave up, so it opens
        // nothing for it later, also when its answer reached it in this very
        // moment. Said after the line also while the line is still on its
        // way (it may be being taken now): the line never taken (it was busy
        // before it reached it) goes with the connection, and with it this
        if (socket.state() == QLocalSocket::ConnectedState)
        {
            const int wait = socket.bytesToWrite() == 0 ? KGaveUpGrace : KGaveUpPendingGrace;
            socket.write(KMessageGaveUp);
            QElapsedTimer grace;
            grace.start();
            while (socket.bytesToWrite() > 0 && socket.state() == QLocalSocket::ConnectedState
                   && grace.elapsed() < wait)
                socket.waitForBytesWritten(int(qMax<qint64>(1, wait - grace.elapsed())));
        }
        qWarning() << "Single instance: the program running didn't take" << file;
        return false;
    }
    return true;
}

void SingleInstance::slotNewConnection()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection())
    {
        // what came: its line (until its end, or the end of the connection),
        // then whether the launch gave up waiting or went with the answer
        auto read = [this, socket]() {
            if (socket->property("done").toBool())
                return;
            QByteArray data = socket->property("data").toByteArray() + socket->readAll();
            const bool connected = socket->state() == QLocalSocket::ConnectedState;
            // (w4fix) quitting: no answer to anyone, the launch waits for the lock
            if (m_closing)
            {
                socket->setProperty("done", true);
                socket->abort();
                return;
            }
            if (socket->property("asked").toBool() == false)
            {
                const qsizetype end = data.indexOf('\n');
                if (end < 0 && connected)
                {
                    socket->setProperty("data", data);
                    return;
                }
                // not one of ours, or gone before its line was read: nothing.
                // (w4fix) One that gave up meanwhile said so after its line
                if (end < 0 || data.startsWith(KMessageOpen) == false || connected == false
                    || data.mid(end + 1).startsWith(KMessageGaveUp))
                {
                    socket->setProperty("done", true);
                    socket->disconnectFromServer();
                    return;
                }
                socket->setProperty("asked", true);
                socket->setProperty("file", QString::fromUtf8(data.mid(KMessageOpen.size(), end - KMessageOpen.size())));
                data = data.mid(end + 1);
                // (the answer first: the launch goes while the show opens)
                socket->write(KAnswerTaken);
                // (one that neither goes nor says it gave up is let go, unopened)
                QTimer::singleShot(KAnsweredWait, socket, [socket]() {
                    if (socket->property("done").toBool())
                        return;
                    socket->setProperty("done", true);
                    socket->abort();
                });
            }
            // (w4fix) acted on once the launch has gone with its answer: one
            // that gave up waiting (it tries again, or it said so in a box)
            // said it before it went, also when the answer reached it in the
            // last moment, and its show doesn't open later. A launch of an
            // older version just goes, with the answer or without it
            if (data.contains(KMessageGaveUp))
            {
                socket->setProperty("done", true);
                qInfo("Single instance: a launch gave up waiting: its show is not opened");
                socket->disconnectFromServer();
                return;
            }
            socket->setProperty("data", data);
            if (connected == false)
            {
                socket->setProperty("done", true);
                emit activationRequested(socket->property("file").toString());
            }
        };
        connect(socket, &QLocalSocket::readyRead, this, read);
        connect(socket, &QLocalSocket::disconnected, this, read);
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        read();
    }
}
