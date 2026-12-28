/*
  DMX Total Control
  padlights.cpp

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
#include <QColor>
#include <QEvent>
#include <QThread>
#include <qmath.h>

#include "padlights.h"
#include "ledcolours.h"
#include "sessionlog.h"

// The commands of the pad, and two of its regions
#define CMD_DONE 0x00
#define CMD_IDENTITY 0x11
#define CMD_WRITE 0x22
#define CMD_READ 0x23
#define REGION_STATE 4
#define REGION_CONFIG 5

// Its state: 12 bytes; the ones used here
#define STATE_SIZE 12
#define STATE_OCTAVE 6
#define STATE_SHIFT 7
#define STATE_PRESET 10
#define STATE_BANK 11

// Its configuration: 8 presets, each with its buttons and knobs and 128 pads
// (what it is, MIDI channel, note, from, to, red, green, blue...)
#define PRESETS 8
#define PRESET_SIZE 3539
#define FIRST_PAD 211
#define PAD_SIZE 26
#define PAD_COLOUR 5
#define PADS 128
// (PAD BANK lit shows these; else 16 that go with its octave)
#define BANK_PAD 112

// (its answer has to fit in an input buffer of the MIDI plugin: 256 bytes)
#define READ_SIZE 200

// How long it is waited for (ms), and how often it is asked for its state
#define ANSWER_MS 300
#define MAX_MISSES 3
#define RETRY_MS 2000
#define STATE_MS 500
#define TICK_MS 100

#define PULSE_MS 1600
#define BLINK_MS 600

static QByteArray littleEndian(int number, int bytes)
{
    QByteArray out;
    for (int i = 0; i < bytes; i++)
        out.append(char((number >> (8 * i)) & 0xFF));
    return out;
}

/** A place in a region: how it is read, and how its answer begins */
static QByteArray place(int region, int address, int size)
{
    return QByteArray(1, char(region)) + littleEndian(address, 4) + littleEndian(size, 3);
}

static uchar checksum(const QByteArray &data)
{
    uint sum = 0;
    for (char c : data)
        sum += uchar(c);
    return uchar(~sum);
}

/** $bytes, of $from bits each, as bytes of $to bits (the lowest bits first) */
static QByteArray repacked(const QByteArray &bytes, int from, int to, bool rest)
{
    QByteArray out;
    uint held = 0;
    int bits = 0;
    for (char c : bytes)
    {
        held |= uint(uchar(c)) << bits;
        bits += from;
        while (bits >= to)
        {
            out.append(char(held & ((1u << to) - 1)));
            held >>= to;
            bits -= to;
        }
    }
    if (rest && bits > 0)
        out.append(char(held));
    return out;
}

PadLights::PadLights(const Send &send, QObject *parent)
    : QObject(parent)
    , m_send(send)
    , m_step(Off)
    , m_request(Nothing)
    , m_askHeader(false)
    , m_misses(0)
    , m_writing(-1)
    , m_writingColour(0)
    , m_preset(0)
    , m_first(BANK_PAD)
    , m_now(0)
{
    m_clock.start();
    m_timer.setInterval(TICK_MS);
    connect(&m_timer, &QTimer::timeout, this, &PadLights::tick);
}

/*********************************************************************
 * Messages
 *********************************************************************/

QByteArray PadLights::message(int command, const QByteArray &data)
{
    const QByteArray packet = QByteArray("\x00\x59", 2) + char(command) + littleEndian(int(data.size()), 3) + data +
                              char(checksum(data));
    return char(0xF0) + repacked(packet, 8, 7, true) + char(0xF7);
}

bool PadLights::parse(const QByteArray &message, int &command, QByteArray &data)
{
    if (message.size() < 10 || message.startsWith(char(0xF0)) == false || message.endsWith(char(0xF7)) == false)
        return false;
    const QByteArray packet = repacked(message.mid(1, message.size() - 2), 7, 8, false);
    if (packet.size() < 7 || packet.startsWith(QByteArray("\x00\x59", 2)) == false)
        return false;
    const int size = uchar(packet.at(3)) | (uchar(packet.at(4)) << 8) | (uchar(packet.at(5)) << 16);
    if (packet.size() < 7 + size || uchar(packet.at(6 + size)) != checksum(packet.mid(6, size)))
        return false;
    command = uchar(packet.at(2));
    data = packet.mid(6, size);
    return true;
}

/*********************************************************************
 * The conversation
 *********************************************************************/

void PadLights::start(bool again)
{
    if (again == false && m_step != Off && m_misses < MAX_MISSES)
        return;
    m_step = Identity;
    m_request = Nothing;
    m_misses = 0;
    m_askHeader = true;
    m_read.clear();
    m_timer.start();
    next();
}

bool PadLights::isReady() const
{
    return m_step == Ready;
}

void PadLights::ask(Request request, int command, const QByteArray &data)
{
    m_request = request;
    m_asked = data;
    m_sentAt.start();
    m_send(message(command, data));
}

void PadLights::next()
{
    if (m_request != Nothing || m_step == Off)
        return;
    // (it doesn't answer: now and then)
    if (m_misses >= MAX_MISSES && m_sentAt.elapsed() < RETRY_MS)
        return;

    if (m_step == Identity)
    {
        ask(AskIdentity, CMD_IDENTITY, QByteArray());
    }
    else if (m_askHeader)
    {
        m_askHeader = false;
        m_headerAt.start();
        ask(AskHeader, CMD_READ, place(REGION_STATE, 0, STATE_SIZE));
    }
    else if (m_step == Reading)
    {
        const int left = PRESETS * PRESET_SIZE - int(m_read.size());
        ask(AskConfig, CMD_READ, place(REGION_CONFIG, int(m_read.size()), qMin(READ_SIZE, left)));
    }
    else
    {
        const int pad = nextPad();
        if (pad < 0)
            return;
        m_writing = pad;
        m_writingColour = target(pad);
        const int address = pad / PADS * PRESET_SIZE + FIRST_PAD + pad % PADS * PAD_SIZE + PAD_COLOUR;
        QByteArray colour;
        colour.append(char(qRed(m_writingColour)));
        colour.append(char(qGreen(m_writingColour)));
        colour.append(char(qBlue(m_writingColour)));
        // (never without bytes: that is the order that saves)
        ask(Write, CMD_WRITE, place(REGION_CONFIG, address, int(colour.size())) + colour);
    }
}

void PadLights::receive(const QByteArray &message)
{
    int command = 0;
    QByteArray data;
    if (m_request == Nothing || parse(message, command, data) == false)
        return;

    switch (m_request)
    {
        case AskIdentity:
            if (command != CMD_IDENTITY)
                return;
            m_step = Reading;
            m_read.clear();
            break;
        case AskHeader:
        {
            if (command != CMD_READ || data.startsWith(m_asked) == false || data.size() < 8 + STATE_SIZE)
                return;
            const QByteArray state = data.mid(8);
            m_preset = qBound(0, int(uchar(state.at(STATE_PRESET))), PRESETS - 1);
            m_first = state.at(STATE_BANK) != 0 ? BANK_PAD
                                                : uchar(state.at(STATE_OCTAVE)) * 16 + qint8(state.at(STATE_SHIFT));
            break;
        }
        case AskConfig:
            if (command != CMD_READ || data.startsWith(m_asked) == false || data.size() <= 8)
                return;
            m_read.append(data.mid(8));
            if (m_read.size() >= PRESETS * PRESET_SIZE)
                m_step = readConfig() ? Ready : Off;
            break;
        case Write:
            if (command != CMD_DONE || data.isEmpty() || data.at(0) != 0)
                return;
            m_shown[m_writing] = m_writingColour;
            m_writing = -1;
            break;
        case Nothing:
            break;
    }
    m_request = Nothing;
    m_misses = 0;
    if (m_step == Off)
        m_timer.stop();
    next();
}

void PadLights::tick()
{
    if (m_request != Nothing && m_sentAt.elapsed() > ANSWER_MS)
    {
        // no answer: the same again; its state first, so that an answer
        // that comes late isn't taken for the one of the next message
        m_request = Nothing;
        m_askHeader = true;
        m_misses++;
        if (m_misses >= MAX_MISSES)
            m_step = Identity;
    }
    if (m_step == Ready)
    {
        if (m_headerAt.elapsed() >= STATE_MS)
            m_askHeader = true;
        // (the pulses go on once every pad has its colour: as fast as it can)
        if (nextPad() < 0)
            m_now = m_clock.elapsed();
    }
    next();
}

bool PadLights::readConfig()
{
    const bool first = m_own.isEmpty();
    QList<Pad> pads;
    QList<QRgb> colours;
    for (int i = 0; i < PRESETS * PADS; i++)
    {
        const int at = i / PADS * PRESET_SIZE + FIRST_PAD + i % PADS * PAD_SIZE;
        Pad pad;
        pad.plain = m_read.at(at) == 0;
        pad.channel = uchar(m_read.at(at + 1));
        pad.note = uchar(m_read.at(at + 2));
        // (another version, with its pads elsewhere: not touched)
        if (pad.channel > 15 || pad.note > 127)
        {
            qCWarning(lcDtc) << "SMC-PAD: unknown configuration, its colours are left alone";
            return false;
        }
        pads << pad;
        colours << qRgb(uchar(m_read.at(at + PAD_COLOUR)), uchar(m_read.at(at + PAD_COLOUR + 1)),
                        uchar(m_read.at(at + PAD_COLOUR + 2)));
    }
    m_read.clear();
    m_pads = pads;
    if (first)
    {
        m_own = colours;
    }
    else
    {
        // looked at again: the colours put here are not its own; any other is
        // (it was unplugged, or another program changed it)
        for (int i = 0; i < colours.count(); i++)
        {
            if (colours.at(i) != m_shown.at(i) && (i != m_writing || colours.at(i) != m_writingColour))
                m_own[i] = colours.at(i);
        }
    }
    m_shown = colours;
    m_writing = -1;
    qCInfo(lcDtc) << "SMC-PAD: its pads are ready, preset" << m_preset + 1;
    return true;
}

/*********************************************************************
 * The colours
 *********************************************************************/

void PadLights::light(int channel, int note, int velocity, int way)
{
    const int key = channel * 128 + note;
    const auto known = m_wanted.constFind(key);
    if (known != m_wanted.constEnd() && known->velocity == velocity && known->way == way)
        return;
    m_wanted.insert(key, { velocity, way });
    next();
}

void PadLights::clear()
{
    m_wanted.clear();
    next();
}

int PadLights::level(int way, qint64 ms)
{
    if (way >= 12)
        return ms % BLINK_MS < BLINK_MS / 2 ? 100 : 0;
    if (way >= 8)
        return qRound(56 + 44 * qCos(2 * M_PI * (ms % PULSE_MS) / PULSE_MS));
    static const int levels[] = { 12, 25, 50, 65, 75, 90, 100 };
    return levels[qBound(1, way, 7) - 1];
}

bool PadLights::inSight(int pad) const
{
    return pad / PADS == m_preset && pad % PADS >= m_first && pad % PADS < m_first + 16;
}

QRgb PadLights::target(int pad) const
{
    if (m_wanted.isEmpty())
        return m_own.at(pad);
    const Pad &its = m_pads.at(pad);
    if (pad / PADS != m_preset || its.plain == false)
        return m_shown.at(pad);
    const Light light = m_wanted.value(its.channel * 128 + its.note);
    const QColor colour(light.velocity > 0 ? LedColours::paletteColour(light.velocity) : QString());
    if (colour.isValid() == false)
        return qRgb(0, 0, 0);
    const int percent = level(light.way, light.way >= 8 && inSight(pad) ? m_now : 0);
    return qRgb(colour.red() * percent / 100, colour.green() * percent / 100, colour.blue() * percent / 100);
}

int PadLights::nextPad() const
{
    for (int i = m_first; i < m_first + 16; i++)
    {
        const int pad = m_preset * PADS + i;
        if (i >= 0 && i < PADS && target(pad) != m_shown.at(pad))
            return pad;
    }
    for (int pad = 0; pad < m_shown.count(); pad++)
    {
        if (target(pad) != m_shown.at(pad))
            return pad;
    }
    return -1;
}

bool PadLights::restore(QObject *port, int ms)
{
    m_wanted.clear();
    QElapsedTimer clock;
    clock.start();
    // (being read again, painted: once it is; not one that doesn't answer)
    while (m_own.isEmpty() == false && m_step != Off && m_misses < MAX_MISSES && clock.elapsed() < ms &&
           (m_step != Ready || m_request != Nothing || nextPad() >= 0))
    {
        tick();
        QCoreApplication::sendPostedEvents(port, QEvent::MetaCall);
        QThread::yieldCurrentThread();
    }
    return m_shown == m_own;
}
