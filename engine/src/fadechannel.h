/*
  Q Light Controller
  fadechannel.h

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

#ifndef FADECHANNEL_H
#define FADECHANNEL_H

#include <QtGlobal>

#include "doc.h"

/** @addtogroup engine Engine
 * @{
 */

/**
 * FadeChannel represents one fixture channel that is to be faded from $start to
 * $target, with X steps between, determined by $fadeTime. The actual fading process
 * is controlled by GenericFader, but the $current value is calculated each time
 * by FadeChannel.
 */
class FadeChannel final
{
    /************************************************************************
     * Initialization
     ************************************************************************/
public:
    enum ChannelFlag
    {
        HTP         = (1 << 0),     /** Highest takes precedence */
        LTP         = (1 << 1),     /** Latest takes precedence */
        Fine        = (1 << 2),     /** LSB channel for 16bit fade (DMX Total Control: of a relative movement, by itself) */
        Intensity   = (1 << 3),     /** Intensity channel (dimmer, RGB, CMY, etc) */
        CanFade     = (1 << 4),     /** Subject to fade transitions */
        Flashing    = (1 << 5),     /** Is flashing */
        Relative    = (1 << 6),     /** Relative position */
        Override    = (1 << 7),     /** Override the current universe value */
        SetTarget   = (1 << 8),     /** Set target to current universe value */
        AutoRemove  = (1 << 9),     /** Automatically remove the channel once target is reached */
        CrossFade   = (1 << 10),    /** Channel subject to crossfade */
        ForceLTP    = (1 << 11),    /** Force LTP for flashing scenes */
        Modulated   = (1 << 12),    /** DMX Total Control: an FX adds an offset to the value */
        Manual      = (1 << 13),    /** DMX Total Control: a hand crossfade (the A/B fader) sets its elapsed time: no clock */
        MixBelow    = (1 << 14),    /** DMX Total Control: the level of the fader mixes the value with what's below (an Override cuelist) */
        NoFire      = (1 << 15),    /** DMX Total Control: an FX layer fading out: it never fires a protected special effect */
        Position    = (1 << 16)     /** DMX Total Control: a pan or a tilt (QLCChannel::isPosition) */
    };

    /** DMX Total Control: how a fade moves from start to target over its time */
    enum Curve
    {
        CurveLinear = 0,    /** the same speed all along (default) */
        CurveSmooth,        /** slow at both ends */
        CurveSlowStart,     /** slow at first, fast at the end */
        CurveFastStart      /** fast at first, slow at the end */
    };

    /** Create a new FadeChannel with empty/invalid values */
    FadeChannel();

    /** Copy constructor */
    FadeChannel(const FadeChannel& ch);

    /** Create a new FadeChannel and set fixture ID and channel */
    FadeChannel(const Doc *doc, quint32 fxi, quint32 channel);

    /** Destructor */
    virtual ~FadeChannel();

    FadeChannel& operator=(const FadeChannel& fc);

    /** Comparison operator (true if fixture & channel match) */
    bool operator==(const FadeChannel& fc) const;

    /** Get/Set the channel flags listed in ChannelFlag */
    int flags() const;
    void setFlags(int flags);

    /** Add/Remove a single flag */
    void addFlag(int flag);
    void removeFlag(int flag);

    /** Get the Fixture that is being controlled. */
    quint32 fixture() const;

    /** Get the universe of the Fixture that is being controlled. */
    quint32 universe() const;

    /** Add another channel to be handled by this fader */
    void addChannel(quint32 num);

    /** Get the number of channels handled by this fader */
    int channelCount() const;

    /** Get the first (or master) channel handled by this fader */
    quint32 channel() const;

    /** Get the index of the provided $channel. This is useful only
     *  when multiple channels are handled and caller doesn't know
     *  if it is targeting primary or secondary */
    int channelIndex(quint32 channel) const;

    /** Get (if present) the index of the primary channel this fader relate to */
    quint32 primaryChannel() const;

    /** Get the absolute address for this channel. */
    quint32 address() const;

    /** Get the absolute address in its universe for this channel. */
    quint32 addressInUniverse() const;

    /** DMX Total Control: its fixture moved or changed: the address and the
     *  type follow it (the flags set by the functions stay). False when the
     *  channel has no place in a fader of $universeID any more (the fixture
     *  is gone, has no such channel or is in another universe) */
    bool refreshFixture(const Doc *doc, quint32 universeID);

protected:
    void autoDetect(const Doc *doc);

private:
    /** Bitmask representing all the channel specificities
      * such as fading, overriding, flashing, etc. */
    int m_flags;

    quint32 m_fixture;
    quint32 m_universe;
    quint32 m_primaryChannel;
    QVector<quint32> m_channels;
    quint32 m_address;

    /** Cache channel reference for faster lookup */
    const QLCChannel *m_channelRef;

    /************************************************************************
     * Values
     ************************************************************************/
public:

    /** Set starting value. */
    void setStart(uchar value, int index);
    void setStart(quint32 value);

    /** Get starting value. */
    uchar start(int index) const;
    quint32 start() const;

    /** Set target value. */
    void setTarget(uchar value, int index);
    void setTarget(quint32 value);

    /** Get target value. */
    uchar target(int index) const;
    quint32 target() const;

    /** Set the current value. */
    void setCurrent(uchar value, int index);
    void setCurrent(quint32 value);

    /** Get the current value. */
    uchar current(int index) const;
    quint32 current() const;

    /** Get the current value, modified by $intensity. */
    uchar current(qreal intensity, int index) const;
    quint32 current(qreal intensity) const;

    /** Mark this channel as ready (useful for writing LTP values only once). */
    void setReady(bool rdy);

    /** Check if this channel is ready. Default is false. */
    bool isReady() const;

    /** Returns if a channel can be faded or not */
    bool canFade() const;

    /** Set the fade time in milliseconds. */
    void setFadeTime(uint ms);

    /** Get the fade time in milliseconds. */
    uint fadeTime() const;

    /** Set the elapsed time for this channel. */
    void setElapsed(uint time);

    /** Get the elapsed time for this channel. */
    uint elapsed() const;

    /**
     * Increment elapsed() by $ms milliseconds, calculate the next step and
     * return the new current() value.
     */
    uchar nextStep(uint ms);

    /**
     * Calculate current value based on fadeTime and elapsedTime. Basically:
     * "what m_current should be, if you were given $fadeTime ticks to fade
     * from m_start to m_target when $elapsedTime ticks have already passed."
     *
     * Also, if a channel has been marked ready (isReady() == true), this method
     * returns the target value.
     *
     * @param fadeTime Number of ms to fade from start to target
     * @param elapsedTime Number of ms already spent
     * @return New current value
     */
    uchar calculateCurrent(uint fadeTime, uint elapsedTime);

    /** DMX Total Control: wait $ms before fading (staggered fades, one fixture after the other) */
    void setDelay(uint ms);
    uint delay() const;
    /** DMX Total Control: how far its fade is in time, 0 to 1 */
    qreal progress() const;

    /** DMX Total Control: «Fijar» (Universe::holdPosition): how much of a
     *  movement goes over this position, $now and at the $start of its fade.
     *  A fade that begins (setStart) goes from what it has then, as its value
     *  does; below 0, it isn't known yet: from where the head is */
    void setMove(qreal start, qreal now);
    qreal moveStart() const;

    /** DMX Total Control: the Curve of the fade (linear by default). The
     *  whole value takes it, both bytes of a 16-bit pair */
    void setCurve(int curve);
    int curve() const;

    /** DMX Total Control: FX. A Modulated channel sends its value (or, when
     *  $onBelow, what the faders below send) plus $offset. With the address
     *  in the universe of its fine channel, the values are 16 bit and it
     *  sends the fine channel too (fixtures with the fine channels apart).
     *  DMX Total Control: $scale (0..1) dims what it sends, as a dimmer would
     *  (the virtual dimmer of a fixture without one); 1 leaves it as it is */
    void setModulation(qint32 offset, bool onBelow, quint32 fineAddress = UINT_MAX, qreal scale = 1.0);
    qint32 modulationOffset() const;
    bool modulatesBelow() const;
    quint32 modulationFine() const;
    qreal modulationScale() const;
    /** The last value a Modulated channel sent (where its fade out starts) */
    void setModulatedOutput(quint32 value);
    quint32 modulatedOutput() const;

    /** DMX Total Control: a Modulated channel that leaves its FX goes on
     *  moving while it fades to what's below, over $ms after $delay ms (the
     *  fader counts the time, $elapsed so far), then it leaves the fader */
    void setModulationFade(uint ms, uint delay, uint elapsed = 0);
    /** It stays: no fade to what's below any more */
    void cancelModulationFade();
    bool modulationLeaving() const;
    uint modulationFadeTime() const;
    uint modulationFadeDelay() const;
    uint modulationFadeElapsed() const;
    /** How much of its own value it sends: 1, down to 0 as it leaves */
    qreal modulationLevel() const;
    /** Its fade goes on by $ms: whether it is over */
    bool advanceModulationFade(uint ms);

private:
    quint32 m_start;
    quint32 m_target;
    quint32 m_current;
    bool m_ready;

    uint m_fadeTime;
    uint m_elapsed;
    uint m_delay;
    /** DMX Total Control: a Curve */
    int m_curve;
    /** DMX Total Control: setMove() */
    qreal m_moveStart;
    qreal m_moveNow;

    qint32 m_modOffset;
    quint32 m_modOutput;
    bool m_modBelow;
    quint32 m_modFine;
    /** DMX Total Control: the virtual dimmer of an FX (setModulation) */
    qreal m_modScale;
    /** DMX Total Control: its fade as it leaves its FX (setModulationFade) */
    bool m_modLeaving;
    uint m_modFadeTime;
    uint m_modFadeDelay;
    uint m_modFadeElapsed;
};

/** @} */

#endif
