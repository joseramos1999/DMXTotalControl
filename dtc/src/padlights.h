/*
  DMX Total Control
  padlights.h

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
#ifndef PADLIGHTS_H
#define PADLIGHTS_H

#include <QElapsedTimer>
#include <QObject>
#include <QHash>
#include <QList>
#include <QRgb>
#include <QTimer>
#include <functional>

/**
 * The colours of the pads of an SMC-PAD on its USB port.
 *
 * It ignores notes and controls sent to it: its colours are in its
 * configuration (8 presets of 128 pads, each with its note and its colour),
 * read and written with SysEx messages of its own. A colour written shows at
 * once and lasts until it is unplugged; the order that saves the
 * configuration in the pad is never sent.
 *
 * It hears one message at a time: the next one goes when it answers, and one
 * without an answer goes again. What light() asks for is kept, so the last
 * colour of a pad is the one that arrives, however fast they change.
 *
 * (The messages were checked on a pad; https://github.com/spectalive/smc-pad,
 * Apache 2.0, describes them.)
 */
class PadLights : public QObject
{
    Q_OBJECT

public:
    typedef std::function<void(const QByteArray &message)> Send;

    /** $send sends a SysEx to the pad; what the pad says goes to receive() */
    explicit PadLights(const Send &send, QObject *parent = nullptr);

    /** Asks the pad for its configuration, then lights it. Nothing when it
     *  is at it already, unless $again (it was unplugged, maybe) */
    void start(bool again);
    /** Its configuration is read: it takes colours */
    bool isReady() const;

    /** The pads that send $note on MIDI channel $channel (0-15) light with
     *  the colour $velocity of LedColours::paletteColour(), 0 dark. $way is
     *  the one of an RGB pad of the APC mini mk2: 1-7 its brightness, 8-11
     *  pulsing, 12-16 blinking. The pads never named here are dark; with
     *  none named, the pad has its own colours */
    void light(int channel, int note, int velocity, int way);
    /** None named any more */
    void clear();

    /** A SysEx from its port */
    void receive(const QByteArray &message);

    /** Its own colours back, waiting for them $ms at most. What the pad says
     *  comes through queued calls of $port. @return whether it has them all */
    bool restore(QObject *port, int ms);

    /** A message to the pad, and one read: false when $message is not one */
    static QByteArray message(int command, const QByteArray &data);
    static bool parse(const QByteArray &message, int &command, QByteArray &data);

    /** How much a pad lights (%) the way $way, $ms into its pulse or blink */
    static int level(int way, qint64 ms);

private slots:
    void tick();

private:
    enum Step { Off, Identity, Reading, Ready };
    enum Request { Nothing, AskIdentity, AskHeader, AskConfig, Write };

    /** What a pad sends, and whether it is a plain note */
    struct Pad
    {
        bool plain = false;
        int note = 0;
        int channel = 0;
    };
    struct Light
    {
        int velocity = 0;
        int way = 0;
    };

    /** The next message, when the pad has answered the last one */
    void next();
    void ask(Request request, int command, const QByteArray &data);
    /** The whole configuration came. @return whether it is one this knows */
    bool readConfig();
    QRgb target(int pad) const;
    /** The first pad with another colour than its own, those in sight first;
     *  -1 for none */
    int nextPad() const;
    bool inSight(int pad) const;

    Send m_send;
    QTimer m_timer;
    Step m_step;
    Request m_request;
    /** What the last read asked for: its answer begins with it */
    QByteArray m_asked;
    QElapsedTimer m_sentAt;
    QElapsedTimer m_headerAt;
    bool m_askHeader;
    int m_misses;

    QByteArray m_read;
    /** The pads of its 8 presets, their own colours and the ones they have */
    QList<Pad> m_pads;
    QList<QRgb> m_own;
    QList<QRgb> m_shown;
    /** The pad whose colour was sent and not answered yet, and that colour */
    int m_writing;
    QRgb m_writingColour;

    /** Its preset, and the first of the 16 pads its buttons show */
    int m_preset;
    int m_first;

    QHash<int, Light> m_wanted;
    QElapsedTimer m_clock;
    /** The moment of the pulses and blinks being sent */
    qint64 m_now;
};

#endif
