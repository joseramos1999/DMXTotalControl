/*
  Q Light Controller Plus
  universe.h

  Copyright (c) Massimo Callegari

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


#ifndef UNIVERSE_H
#define UNIVERSE_H

#include <QScopedPointer>
#include <QSemaphore>
#include <QByteArray>
#include <QThread>
#include <QSet>
#include <QVector>
#include <QSharedPointer>
#include <QElapsedTimer>
#include <QMutex>
#include <atomic>
#include <memory>

#include "inputpatch.h"
#include "qlcchannel.h"

// DMX Total Control: the output stage (outputlayer.h)
struct OutputLayer;
class OutputStage;

class QXmlStreamReader;
class QLCInputProfile;
class ChannelModifier;
class InputOutputMap;
class GenericFader;
class FadeChannel;
class QLCIOPlugin;
class GrandMaster;
class OutputPatch;
class InputPatch;
class Doc;

/** @addtogroup engine Engine
 * @{
 */

#define UNIVERSE_SIZE 512

// DMX Total Control: the zero of a relative value (writeRelative), shared
// with the faders
#define RELATIVE_ZERO_8BIT   0x7F
#define RELATIVE_ZERO_16BIT  0x7F00

#define KXMLQLCUniverse             QStringLiteral("Universe")
#define KXMLQLCUniverseName         QStringLiteral("Name")
#define KXMLQLCUniverseID           QStringLiteral("ID")
#define KXMLQLCUniversePassthrough  QStringLiteral("Passthrough")

#define KXMLQLCUniverseInputPatch    QStringLiteral("Input")
#define KXMLQLCUniverseOutputPatch   QStringLiteral("Output")
#define KXMLQLCUniverseFeedbackPatch QStringLiteral("Feedback")

#define KXMLQLCUniversePlugin           QStringLiteral("Plugin")
#define KXMLQLCUniverseLine             QStringLiteral("Line")
#define KXMLQLCUniverseLineName         QStringLiteral("Name")
#define KXMLQLCUniverseLineUID          QStringLiteral("UID")
#define KXMLQLCUniverseProfileName      QStringLiteral("Profile")
#define KXMLQLCUniversePluginParameters QStringLiteral("PluginParameters")

/**
 * DMX Total Control: one fixture under the live mixer. The mixer works on
 * what leaves the universe, frame by frame, on top of every scene and edit.
 */
struct MixerUnit
{
    struct Head
    {
        int r = -1, g = -1, b = -1, w = -1;
        int c = -1, m = -1, y = -1;
    };
    /** Dimmer channels (universe addresses); without them the colour channels give the light */
    QVector<int> dimmers;
    QVector<Head> heads;

    qreal dimmer = 1.0;      // scale of the light
    bool colour = false;     // hue and saturation replace the colour
    qreal hue = 0.0;         // 0..1
    qreal saturation = 1.0;  // 0..1
    bool full = false;       // light at full
    bool blackout = false;   // no light
    bool flash = false;      // light at full, in white
    qreal strobeHz = 0.0;    // > 0: the light blinks
};
typedef QVector<MixerUnit> MixerLayer;

/**
 * DMX Total Control: DMX that comes in, mixed with what the universe plays:
 * below the live mixer, the grand master, Blackout, the parks and the show
 * stop. It never moves a protected special effect.
 */
struct InputLayer
{
    /** The 512 values that came in */
    QByteArray values;
    /** 512 bytes: 1 where what comes in rules. Empty: the highest wins, in
     *  the whole universe */
    QByteArray rules;
    /** Mixed in or not, and how long it takes to come and go */
    bool on = false;
    int fadeMs = 0;
};

/** Universe class contains input/output data for one DMX universe
 */
class Universe : public QThread
{
    Q_OBJECT
    Q_DISABLE_COPY(Universe)

    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(quint32 id READ id CONSTANT)
    Q_PROPERTY(bool passthrough READ passthrough WRITE setPassthrough NOTIFY passthroughChanged)
    Q_PROPERTY(InputPatch *inputPatch READ inputPatch NOTIFY inputPatchChanged)
    Q_PROPERTY(int outputPatchesCount READ outputPatchesCount NOTIFY outputPatchesCountChanged)
    Q_PROPERTY(bool hasFeedback READ hasFeedback NOTIFY hasFeedbackChanged)

public:
    /** Construct a new Universe */
    Universe(quint32 id = invalid(), GrandMaster *gm = NULL, QObject *parent = 0);

    /** Destructor */
    virtual ~Universe();

    /**
     * Channel types.
     * This is a bit mask to facilitate easy AND-mode type filtering
     */
    enum ChannelType
    {
        Undefined  = 0,
        LTP        = 1 << 0,
        HTP        = 1 << 1,
        Intensity  = 1 << 2,
        // DMX Total Control: the grand master never scales it, in any mode
        NoGrandMaster = 1 << 3,
        // DMX Total Control: the amount of light (Fixture::channelCarriesLight,
        // protected from the grand master or not): what a fade to black lowers
        CarriesLight = 1 << 4
    };

    static quint32 invalid() { return UINT_MAX; }

    /**
     * Set a friendly name for this universe
     */
    void setName(QString name);

    /**
     * Retrieve the universe friendly name
     */
    QString name() const;

    /**
     * Set the universe ID (or index)
     */
    void setID(quint32 id);

    /**
     * Retrieve the universe ID
     */
    quint32 id() const;

    /**
     * Returns the number of channels used in this universe
     */
    ushort usedChannels() const;

    /**
     * Returns the total number of channels in this universe
     */
    ushort totalChannels() const;

    /**
     * Returns if the universe has changed since the last MasterTimer tick
     */
    bool hasChanged() const;

    /**
     * Enable or disable the passthrough mode for this universe
     */
    void setPassthrough(bool enable);

    /**
     * Returns if the universe is in passthrough mode
     */
    bool passthrough() const;

    /**
     * Enable or disable the monitor mode for this universe
     */
    void setMonitor(bool enable);

    /**
     * Returns if the universe is in monitor mode
     */
    bool monitor() const;

    uchar applyPassthrough(int channel, uchar value);

protected slots:
    /**
     * Called every time the Grand Master changed value
     */
    void slotGMValueChanged();

protected:
    /**
     * Apply Grand Master to the value.
     *
     * @param channel The channel to apply Grand Master to
     * @param value The value to write
     *
     * @return Value filtered through grand master (if applicable)
     */
    uchar applyGM(int channel, uchar value);

    uchar applyModifiers(int channel, uchar value);
    void updatePostGMValue(int channel);
    /** DMX Total Control: a coarse channel with a range (setChannelFine) and
     *  its fine channel, as one 16-bit value */
    bool updatePostGMPair(int coarse);

signals:
    void nameChanged();
    void passthroughChanged();

protected:
    /** The universe ID */
    quint32 m_id;
    /** The universe friendly name */
    QString m_name;
    /** Reference to the Grand Master to perform values scaling */
    GrandMaster *m_grandMaster;
    /** Variable that determine if a universe is in passthrough mode */
    bool m_passthrough;
    /** Flag to monitor the universe changes */
    bool m_monitor;

    /** Priority of the fader being written, and the priority that set the
     *  current value of each HTP channel during this tick: a fader with a
     *  higher priority replaces HTP values instead of merging with them
     *  (DMX Total Control) */
    int m_currentFaderPriority;
    QVector<int> m_htpPriority;
    bool htpWins(int address, quint32 value, quint32 currentValue);

    /** DMX Total Control: «Fijar»: how much of a movement goes over the
     *  position of each address (1: all of it, 0: a scene holds it still), as
     *  this frame has it so far and at the end of the last one, and the
     *  function priority of the scene that holds it: the movements above
     *  that one go on ($was: in the last frame, for what goes on after it) */
    struct Hold
    {
        qreal free = 1.0;
        qreal last = 1.0;
        int priority = -1;
        int was = -1;
    };
    QVector<Hold> m_holds = QVector<Hold>(UNIVERSE_SIZE);
    /** Whether any address isn't free (none: nothing to work out) */
    bool m_holding = false;

public:
    /** DMX Total Control: the fader that writes now sends $fc, a position, to
     *  $address: a scene that holds it still ($held), or one that lets it
     *  move, as far as its fade is ($progress, 0 to 1). $leaving: on its way
     *  out, to what the faders below left. $level: how much of it is mixed
     *  with them. Returns how much of a movement goes over it */
    qreal holdPosition(quint32 address, FadeChannel &fc, bool held, bool leaving, qreal progress, qreal level = 1.0);
    /** DMX Total Control: how much of its movement (0 to 1) the fader that
     *  writes now may add to $address */
    qreal moveLevel(quint32 address) const;

    /************************************************************************
     * Patches
     ************************************************************************/
public:
    /** Returns true if this universe is patched with an input, output OR feedback
     *  otherwise returns false */
    bool isPatched() const;

    /** Sets an input patch for this Universe, and connect to it to receive
     *  signals. DMX Total Control: $expectedName as in InputPatch::set() */
    bool setInputPatch(QLCIOPlugin *plugin, quint32 input,
                       QLCInputProfile *profile = NULL,
                       const QString &expectedName = QString());

    /** Add/Remove/Replace an output patch on this Universe. DMX Total
     *  Control: $expectedName as in OutputPatch::set(); $blackout: the
     *  blackout is on now (one added is dark from its first frame) */
    bool setOutputPatch(QLCIOPlugin *plugin, quint32 output, int index = 0,
                        const QString &expectedName = QString(), bool blackout = false);

    /** Sets a feedback patch for this Universe. DMX Total Control:
     *  $expectedName as in OutputPatch::set() */
    bool setFeedbackPatch(QLCIOPlugin *plugin, quint32 output,
                          const QString &expectedName = QString());

    /** Flag that indicates if this Universe has a patched feedback line */
    bool hasFeedback() const;

    /**
     * Get the reference to the input plugin associated to this universe.
     * If not present NULL is returned.
     */
    InputPatch *inputPatch() const;

    /**
     * Get the reference to the output plugin associated to this universe.
     * If not present NULL is returned.
     */
    Q_INVOKABLE OutputPatch *outputPatch(int index) const;

    /** Return the number of output patches associated to this Universe */
    int outputPatchesCount() const;

    /**
     * Get the reference to the feedback plugin associated to this universe.
     * If not present NULL is returned.
     */
    Q_INVOKABLE OutputPatch *feedbackPatch() const;

    // DMX Total Control: no dumpOutput(): every frame goes through the
    // output stage (sendFrame, requestFrame), never around its gate

    /** DMX Total Control: the values the outputs get, with the swapped
     *  channels (pan/tilt). $blackout: without light (the other channels
     *  through their modifiers: limits, invert) */
    QByteArray outputValues(bool blackout) const;
    /** DMX Total Control: for another thread than the universe's (the 3D
     *  visualizer link), under the output lock, a copy. $blackout false: the
     *  normal frame sent last (512 bytes, the base of universeWritten);
     *  true: outputValues(true). Never with that lock held */
    QByteArray outputValuesLocked(bool blackout);
    /** DMX Total Control: $values (512 bytes) through the modifiers of its
     *  channels: limits, invert. $dark: not the ones of the light (blackout) */
    QByteArray modified(const QByteArray &values, bool dark = false) const;
    /** DMX Total Control: Blind: the outputs for its preview
     *  (OutputPatch::blindPreview) get $values instead (before the pan/tilt
     *  swaps); empty: like the others. Never the protected special effects,
     *  nor in a blackout or a show stop */
    void setPreview(const QByteArray &values);

    void flushInput();

    /************************************************************************
     * DMX Total Control: patches asked for and not made
     ************************************************************************/
public:
    /** A patch the show (or the defaults) asked for that this computer
     *  couldn't make as asked: its plugin isn't installed (no patch at all),
     *  or a plugin without lines found by name had no line of that name or
     *  UID and fell back to the line number (another device, or none).
     *  InputOutputMap keeps them (setInputPatch(), setOutputPatch()); a
     *  patch set without a name or a UID (a choice by hand) drops its own.
     *  Saved in its place until then (saveXML(): the show keeps the output
     *  it had) */
    struct RequestedPatch
    {
        enum Role { Input = 0, Output = 1, Feedback = 2 };
        int role = Output;
        /** Of the outputs: its place among them in the show (0 for the
         *  input and the feedback) */
        int index = 0;
        QString plugin;
        QString name;
        QString uid;
        quint32 line = UINT_MAX;
        QString profile;
        /** Its <PluginParameters>, as the show had them */
        QMap<QString, QVariant> parameters;
        bool pluginMissing = false;
        /** The plugin has a line with that number (the patch fell back on it) */
        bool lineValid = false;
    };
    /** The one of the same role and index replaced */
    void setRequestedPatch(const RequestedPatch &patch);
    /** @return whether there was one */
    bool clearRequestedPatch(int role, int index);
    void clearRequestedPatches();
    QList<RequestedPatch> requestedPatches() const;
    /** The live patch a request of an output fell back on: the one at its
     *  place, counting no place for the requests whose plugin is missing
     *  (they made no patch). Null for none */
    OutputPatch *fallbackOutputPatch(int index) const;
    /** The place in the show of the live output patch at $live: the other
     *  way of fallbackOutputPatch() (the requests whose plugin is missing
     *  made no patch: the outputs after them are one place further in the
     *  show). The same $live without such requests */
    int requestIndexOfLive(int live) const;

private:
    QList<RequestedPatch> m_requested;
    RequestedPatch *requested(int role, int index);

protected slots:
    /** Slot called every time an input patch sends data */
    void slotInputValueChanged(quint32 universe, quint32 channel, uchar value, const QString& key = 0);

signals:
    /** Everyone interested in input data should connect to this signal */
    void inputValueChanged(quint32 universe, quint32 channel, uchar value, const QString& key = 0);

    /** Notify the listeners that the input patch has changed */
    void inputPatchChanged();

    /** Notify the listeners that one output patch has changed */
    void outputPatchChanged();

    /** Notify the listeners that the number of output patches has changed */
    void outputPatchesCountChanged();

    /** Notify the listeners that a feedback line has been patched/unpatched */
    void hasFeedbackChanged();

private:
    /** Reference to the input patch associated to this universe. */
    InputPatch *m_inputPatch;

    /** List of references to the output patches associated to this universe. */
    QList<OutputPatch*> m_outputPatchList;

    /** Reference to the feedback patch associated to this universe. */
    OutputPatch *m_fbPatch;

private:
    // Connect to inputPatch's valueChanged signal
    void connectInputPatch();
    // Disconnect from inputPatch's valueChanged signal
    void disconnectInputPatch();

    /************************************************************************
     * Channels capabilities and modifiers
     ************************************************************************/
public:
    /**
     * Define the capabilities of a channel in this universe
     *
     * @param channel The channel absolute index in the universe
     * @param group The group this channel belongs to
     * @param isHTP Flag to force HTP/LTP behaviour
     */
    void setChannelCapability(ushort channel, QLCChannel::Group group, ChannelType forcedType = Undefined);

    /** Retrieve the capability mask of the given channel index
     *
     * @param channel The channel absolute index in the universe
     */
    uchar channelCapabilities(ushort channel) const;

    /**
     * Set the default value of a DMX channel to be considered on reset
     *
     * @param channel The channel absolute index in the universe
     * @param value the default DMX value
     */
    void setChannelDefaultValue(ushort channel, uchar value);

    /** Assign a Channel Modifier to the given channel index
      * $modifier can be NULL if the channel has no modifier */
    void setChannelModifier(ushort channel, ChannelModifier *modifier);

    /** Return the Channel Modifier assigned to the given channel
      * or NULL if none or not valid */
    ChannelModifier *channelModifier(ushort channel);

    /** DMX Total Control: whether the grand master scales the channel
     *  (call it after setChannelCapability) */
    void setChannelFollowsDimmer(ushort channel, bool follows);

    /** DMX Total Control: the grand master never scales the channel, not
     *  even when it acts on all the channels (a fixture protected from it;
     *  call it after setChannelCapability) */
    void setChannelProtectedFromGrandMaster(ushort channel, bool protect);

    /** DMX Total Control: whether the channel is the amount of light (the
     *  fade to black lowers it; call it after setChannelCapability) */
    void setChannelCarriesLight(ushort channel, bool carries);

    /** DMX Total Control: the output $channel sends the value of $source
     *  instead of its own (pan/tilt swap). -1: its own value */
    void setOutputSource(ushort channel, int source);

    /** DMX Total Control: $fine is the fine channel of the coarse $coarse (a
     *  pan or a tilt of 16 bit; -1: none). With a range of the Patch limits on
     *  the coarse channel (a modifier of two points, 0 and 255), it goes on the
     *  16-bit value of the two, so a slow move never steps back; the modifier
     *  of the fine channel is not used then. Call it after setChannelModifier,
     *  which forgets the pair */
    void setChannelFine(ushort coarse, int fine);
    /** DMX Total Control: $value (16 bit) through the range of $modifier, when
     *  it is one of two points (0 and 255); else -1 */
    static int rangeOf16(const ChannelModifier *modifier, int value);

    /** DMX Total Control: forget the capabilities, modifiers and swaps of
     *  every patched channel, before setting them again (after fixtures
     *  move or go away) */
    void resetChannelCapabilities();

protected:
    /** DMX Total Control: output channel -> source channel, -1 for none */
    QVector<int> m_outputSource;
    int m_outputSourceCount;
    /** DMX Total Control: the fine channel of a coarse channel with a range,
     *  and the coarse one of that fine channel (setChannelFine), -1: none */
    QVector<short> m_rangeFine;
    QVector<short> m_rangeCoarse;
    /** DMX Total Control: forget the pair $channel is in */
    void dropRangePair(int channel);

protected:
    /** An array of each channel's capabilities. This helps to optimize HTP/LTP/Relative checks */
    QScopedPointer<QByteArray> m_channelsMask;

    /** Vector of pointer to ChannelModifier classes. If not NULL, they will modify
     *  a DMX value right before HTP/LTP check and before being assigned to preGM */
    QVector<ChannelModifier*> m_modifiers;

    /** Modified channels with the non-modified value at 0.
     *  This is used for ranged initialization operations. */
    QScopedPointer<QByteArray> m_modifiedZeroValues;

    /************************************************************************
     * Faders
     ************************************************************************/
public:
    enum FaderPriority
    {
        Auto = 0,
        Override,
        Flashing, /** Priority to override slider values and running chasers by flash scene */
        SimpleDesk
    };

    /** Request a new GenericFader used to compose the final values of
     *  this Universe. The caller is in charge of adding/removing
     *  FadeChannels and eventually dismiss a fader when no longer needed.
     *  If a fade out transition is needed, this Universe
     *  is in charge of completing it and dismissing the fader. */
    QSharedPointer<GenericFader> requestFader(FaderPriority priority = Auto, int functionPriority = 0,
                                              bool afterEqualPriority = false);

    /** Combine a FaderPriority with a Function priority (0-10) into the
     *  value faders are sorted by: the FaderPriority always prevails.
     *  $afterEqualPriority places the fader after (above) the ones with the
     *  same priority: live edits beat the scenes of their own priority
     *  (DMX Total Control) */
    static int faderSortPriority(FaderPriority priority, int functionPriority, bool afterEqualPriority = false);

    /** Dismiss a fader requested with requestFader, which is no longer needed */
    void dismissFader(QSharedPointer<GenericFader> fader);

    /** Request a new priority for a fader with the provided intance */
    void requestFaderPriority(QSharedPointer<GenericFader> fader, FaderPriority priority);

    /** Give a running fader a new function priority (0-10), keeping its
     *  FaderPriority: it moves to its new place (DMX Total Control) */
    void setFaderFunctionPriority(QSharedPointer<GenericFader> fader, int functionPriority);

    /** DMX Total Control: no fader of the same priority comes after $fader
     *  (it writes last of them: its LTP values win). The faders in $ignore,
     *  and the ones fading out or deleted, don't count. False when $fader
     *  isn't in this universe */
    bool isTopOfPriority(const QSharedPointer<GenericFader> &fader,
                         const QList<QSharedPointer<GenericFader>> &ignore = QList<QSharedPointer<GenericFader>>());

    /** DMX Total Control: which function of $among shows the channel of a
     *  fixture: the one that writes it last, or the highest of its priority
     *  (HTP). Function::invalidId(): none has it */
    quint32 topFunction(quint32 fixtureID, quint32 channel, const QSet<quint32> &among);

    /** DMX Total Control: $fader goes after the other faders of its priority */
    void raiseFader(const QSharedPointer<GenericFader> &fader);

private:
    /** Set the sort priority of a fader and move it after the faders of
     *  the same or a lower priority. Call with m_fadersMutex locked */
    void moveFaderLocked(QSharedPointer<GenericFader> fader, int sortPriority);

public:

    /** Retrieve a modifiable list of the currently active faders */
    QList<QSharedPointer<GenericFader> > faders();

    /** DMX Total Control: a function (a scene playing, or one fading out
     *  after it stopped) still writes in this universe */
    bool hasFunctionFaders();

    /** DMX Total Control: the fixtures moved or changed: the channels of the
     *  faders follow them (see GenericFader::refreshFixtures) */
    void refreshFaderFixtures(const Doc *doc);

    /** Set every running fader with $functionID as parent,
     *  to the requested pause state */
    void setFaderPause(quint32 functionID, bool enable);

    /** Set a fade out time to every fader of this universe.
     *  This is used from the fadeAndStopAll functionality */
    void setFaderFadeOut(int fadeTime);

public slots:
    void tick();

public:
    /** DMX Total Control: health counters (the health pilot). The frames
     *  dropped by tick() (the universe was still busy with the last one)
     *  and the live frames its thread made (run(), never renderFrame).
     *  Monotonic, any thread */
    quint64 droppedFrames() const { return m_droppedFrames.load(std::memory_order_relaxed); }
    quint64 framesDone() const { return m_framesDone.load(std::memory_order_relaxed); }
private:
    std::atomic<quint64> m_droppedFrames { 0 };
    std::atomic<quint64> m_framesDone { 0 };

public:
    /** DMX Total Control: process the faders now, without the universe thread (offline rendering) */
    void renderFrame(uint elapsedMs);

    /** DMX Total Control: the live mixer of this universe (null: none) */
    void setMixerLayer(const QSharedPointer<const MixerLayer> &layer);

    /** DMX Total Control: the DMX that comes in for this universe (null:
     *  none, at once) */
    void setInputLayer(const QSharedPointer<const InputLayer> &layer);

private:
    void applyMixerLayer(const MixerLayer &layer);

    /** What the input wrote in the last frame, back to its rest value (no
     *  fader writes it back) */
    void giveInputBack();
    void applyInputLayer(uint elapsedMs);

    QSharedPointer<const MixerLayer> m_mixerLayer;
    QSharedPointer<const InputLayer> m_inputLayer;
    /** Of the two layers */
    QMutex m_mixerMutex;
    /** How much of the input is in now, 0 to 1, and the channels it wrote
     *  that aren't HTP (the thread of the frames) */
    double m_inputLevel = 0.0;
    QVector<int> m_inputWrote;
    QElapsedTimer m_mixerClock;

    /*********************************************************************
     * Output stage (DMX Total Control): the protected special effects, the
     * parked channels, the show stop and the fade to black, above every
     * source (outputlayer.h, outputlayer.cpp)
     *********************************************************************/
public:
    /** The output layer of this universe, from its next frame. Null: none */
    void setOutputLayer(const QSharedPointer<const OutputLayer> &layer);
    QSharedPointer<const OutputLayer> outputLayer() const;

    /** The last normal frame sent, with the output stage, before the
     *  pan/tilt swaps (what each channel really sends) */
    QByteArray finalValues() const;
    uchar finalValue(int address) const;

    /** The serial of the layer the last frame sent was made with */
    quint32 sentLayerSerial() const { return m_sentSerial.load(); }

    /** A frame now, sent to every output even if unchanged: by the thread
     *  of the universe when it runs, else here (offline: only what the
     *  output stage changes, nothing fires) */
    void requestFrame();

    /** The frame of the watchdog, when no frame comes: the effects that fire
     *  are cut at their time, no other byte changes (tests call it offline) */
    void watchdogFrame(uint elapsedMs);

    /** A patch edit (PatchManager::applyPatch): the frame under way ends
     *  first, and none starts until unlockFrames(). The faders and the layer
     *  then move between two frames: none has the layer of before with the
     *  faders of after (a held CO2 written on its new address, which that
     *  layer doesn't protect). Not from a frame of this universe */
    void lockFrames();
    void unlockFrames();

    /** GenericFader only (thread of the universe): the channel it writes now
     *  may fire a protected special effect */
    void setWriteMayFire(bool mayFire) { m_writeMayFire = mayFire; }

    /** Stop all with a fade: every fader of a function fades out in $ms
     *  (one fading out already too, from where it is), but those of the
     *  functions in $keep (what a fader of the SHOW holds up, and what it
     *  plays). Called before the functions stop */
    void fadeOutFunctionFaders(uint ms, const QSet<quint32> &keep);
    /** A second Stop all during that fade: the faders of the functions that
     *  fade out end now (their channels at rest from the next frame), but
     *  those of $keep. @return how many */
    int cutFadeOuts(const QSet<quint32> &keep);

signals:
    /** A protected special effect fired, stopped or was refused
     *  (OutputLayer::EventKind and EventReason). From the thread of the
     *  universe */
    void effectEvent(quint32 universe, quint32 fixture, int kind, int reason, uint durationMs);

private:
    /** A write to a protected channel from a source that may not fire it */
    bool writeDenied(int address) const
    {
        return m_frameRoles != nullptr && m_frameRoles[address] != 0 && m_writeMayFire == false;
    }
    /** The latest layer becomes the one of the frame */
    void takeFrameLayer();
    /** base (postGM, or the blackout values) + parks, ramp, show stop and
     *  gate, then the swaps. $preSwap gets the frame before the swaps */
    QByteArray composeFrame(bool blackout, const OutputLayer *layer, QByteArray *preSwap = nullptr) const;
    /** $values with the swapped channels (pan/tilt) sending each other's
     *  value; a channel protected by $layer never sends one that is not */
    QByteArray swapped(const QByteArray &values, const OutputLayer *layer) const;
    /** Steps the output stage and sends the frame (end of processFaders) */
    void sendFrame(uint elapsedMs);
    /** Composes with $layer and sends both frames (m_outputMutex held).
     *  $written gets the normal frame when it changed (universeWritten) */
    void sendComposedLocked(const OutputLayer *layer, bool forced, QByteArray *written);
    /** $preSwap with the values of setPreview() (m_outputMutex held); empty:
     *  no preview now */
    QByteArray previewFrame(const QByteArray &preSwap, const OutputLayer *layer) const;
    void watchdog(bool live, uint elapsedMs);

    QSharedPointer<const OutputLayer> m_outputLayer;    // under m_outputLayerMutex
    mutable QMutex m_outputLayerMutex;                  // (a leaf)
    QRecursiveMutex m_frameMutex;                       // a whole frame, from its layer to its send (lockFrames)
    QSharedPointer<const OutputLayer> m_frameLayer;     // the one of this frame (its roles: m_frameRoles); processFaders only
    const char *m_frameRoles = nullptr;                 // into m_frameLayer->roles; null: nothing protected
    bool m_writeMayFire = false;
    QMutex m_outputMutex;                               // the stage, the composition and the dump
    std::unique_ptr<OutputStage> m_stage;
    QByteArray m_lastSent[3];                           // normal, blackout, preview (after the swaps)
    QByteArray m_preview;                               // setPreview()
    bool m_previewed = false;                           // whether the last frame had it
    QByteArray m_finalFrame;                            // the normal frame before the swaps
    mutable QMutex m_finalMutex;                        // (a leaf)
    std::atomic<bool> m_forceDump { false };
    std::atomic<quint32> m_sentSerial { 0 };
    QElapsedTimer m_gateTimer;                          // the clock of the gate, in the thread
    qint64 m_gateNowMs = 0;                             // offline: the sum of the frames' ms
    bool m_liveFrame = false;

public:

protected:
    /** DMX Total Control: $live, a frame of the universe thread (the gate
     *  counts real time); offline frames count $elapsedMs */
    void processFaders(uint elapsedMs, bool live = false);

    /** DMX writer thread worker method */
    void run() override;

signals:
    void universeWritten(quint32 universeID, const QByteArray& universeData);

protected:
    QSemaphore m_semaphore;

    /** Indicated if the DMX writer worker thread is running */
    std::atomic<bool> m_running;

    /** IMPORTANT: this is the list of faders that will compose
     *  the Universe values. The order is very important ! */
    QList<QSharedPointer<GenericFader>> m_faders;

    /** Mutex used to protect the access to the m_faders array */
#if QT_VERSION < QT_VERSION_CHECK(5, 14, 0)
    QMutex m_fadersMutex;
#else
    QRecursiveMutex m_fadersMutex;
#endif

    /************************************************************************
     * Values
     ************************************************************************/
public:
    /**
     * Reset all values to 0.
     */
    void reset();

    /**
     * Unapplies Grand Master to the given address range and resets values to 0.
     *
     * @param address Starting address
     * @param range Number of channels, starting from address, to reset
     */
    void reset(int address, int range);

    /**
     * Get the current post-Grand-Master value (used by functions and everyone
     * else INSIDE QLC+) at specified address.
     *
     * @return The current value at address
     */
    uchar postGMValue(int address) const;

    /**
     * Get the current post-Grand-Master values (to be written to output HW)
     * Don't write to the returned array to prevent copying. Not that it would
     * do anything to UniverseArray's internal values, but it would be just
     * pointless waste of CPU time.
     *
     * @return The current values
     */
    const QByteArray *postGMValues() const;

    /**
     * Get the current pre-Grand-Master values (used by functions and everyone
     * else INSIDE QLC). Don't write to the returned array to prevent copying.
     * Not that it would do anything to UniverseArray's internal values, but it
     * would be just pointless waste of CPU time.
     *
     * @return The current values
     */
    const QByteArray preGMValues() const;

    /**
     * Get the current pre-Grand-Master value (used by functions and everyone
     * else INSIDE QLC+) at specified address.
     *
     * @return The current value at address
     */
    uchar preGMValue(int address) const;

    /** DMX Total Control: the value under the fader that is writing now.
     *  What the faders below wrote in this tick or, for a patched LTP
     *  channel that none of them wrote, its rest (default) value */
    uchar valueBelow(int address) const;

    /** Set all intensity channel values to zero */
    void zeroIntensityChannels();

    /** DMX Total Control: patched LTP channels that no fader wrote in this
     *  tick go back to their rest (default) value: a released
     *  move effect or position scene doesn't leave the heads where it was */
    void restUnwrittenChannels();

    /** Return a list with intensity channels and their values */
    QHash <int, uchar> intensityChannels();

protected:
    void applyPassthroughValues(int address, int range);

protected:
    /**
     * Number of channels used in this universe to optimize the dump to plugins.
     * This is a dynamic counter that can only increase depending on the
     * channels used in this universe starting from when a workspace
     * is loaded
     */
    ushort m_usedChannels;
    /**
     * Total number of channels used in this Universe.
     * This is set only when a Universe is instructed about Fixture
     * channel capabilities. Basically just set once if loading an
     * existing workspace, or several times when adding/removing
     * Fixtures
     */
    ushort m_totalChannels;
    /**
     *  Flag that holds if the total number of channels have changed.
     *  This is used to inform the output patch (if present) how many
     *  channels to expect
     */
    bool m_totalChannelsChanged;
    /** A list of intensity channels to optimize operations on HTP/LTP channels */
    QVector<int> m_intensityChannels;
    /** A flag set to know when m_intensityChannelsRanges must be updated */
    bool m_intensityChannelsChanged;
    /**
     * Intensity channels sorted as ranges, to further optimize ranged operations
     * (ie set all to zero)
     */
    QVector<int> m_intensityChannelsRanges;
    /** A list of non-intensity channels to optimize operations on HTP/LTP channels */
    QVector<int> m_nonIntensityChannels;
    /** Array of values BEFORE the Grand Master changes */
    QScopedPointer<QByteArray> m_preGMValues;
    /** Array of values AFTER the Grand Master changes (applyGM) */
    QScopedPointer<QByteArray> m_postGMValues;
    /** Array of the last preGM values written before the zeroIntensityChannels call  */
    QScopedPointer<QByteArray> m_lastPostGMValues;
    /** Array of non-intensity only values */
    QScopedPointer<QByteArray> m_blackoutValues;

    /** DMX Total Control: the rest value of each channel, whether it has
     *  one (it belongs to a fixture) and whether a fader wrote it in the
     *  current tick. Fixed size: the universe thread reads them unlocked */
    QScopedPointer<QByteArray> m_restValues;
    QScopedPointer<QByteArray> m_restMask;
    QScopedPointer<QByteArray> m_writtenChannels;

    /** Array of values from input line, when passtrhough is enabled */
    QScopedPointer<QByteArray> m_passthroughValues;

    /* impl speedup */
    void updateIntensityChannelsRanges();

    /************************************************************************
     * Blend mode
     ************************************************************************/
public:
    enum BlendMode {
        NormalBlend = 0,
        MaskBlend,
        AdditiveBlend,
        SubtractiveBlend
    };

    /** Return a blend mode from a string */
    static BlendMode stringToBlendMode(QString mode);

    /** Return a string from a blend mode, to be saved into a XML */
    static QString blendModeToString(BlendMode mode);

    /************************************************************************
     * Writing
     ************************************************************************/
public:
    /**
     * Write a value to a DMX channel, taking Grand Master and HTP into
     * account, if applicable.
     *
     * @param address The DMX start address to write to
     * @param value The value to write
     * @param forceLTP Force to skip the HTP check
     *
     * @return true if successful, otherwise false
     */
    bool write(int address, uchar value, bool forceLTP = false);

    /**
     * Write a value representing one or multiple channels
     *
     * @param address The DMX start address to write to
     * @param value the DMX value(s) to set
     * @param channelCount number of channels that value represents
     *
     * @return always true
     */
    bool writeMultiple(int address, quint32 value, int channelCount);

    /**
     * Write a relative value to a DMX channel, taking Grand Master and HTP into
     * account, if applicable.
     *
     * @param address The DMX start address to write to
     * @param value The value to write
     * @param channelCount number of channels that value represents
     *
     * @return true if successful, otherwise false
     */
    bool writeRelative(int address, quint32 value, int channelCount);

    /**
     * Write DMX values with the given blend mode.
     * If blend == NormalBlend the generic write method is called
     * and all the HTP/LTP checks are performed
     *
     * @param address The DMX start address to write to
     * @param value The value to write
     * @param channelCount The number of channels that value represents
     * @param blend The blend mode to be used on $value
     *
     * @return true if successful, otherwise false
     */
    bool writeBlended(int address, quint32 value, int channelCount, BlendMode blend);

    /*********************************************************************
     * Load & Save
     *********************************************************************/
public:

    enum PatchTagType { InputPatchTag, OutputPatchTag, FeedbackPatchTag };

    /**
     * Load a universe contents from the given XML node.
     *
     * @param root An XML subtree containing the universe contents
     * @param index The QLC+ Universe index
     * @param ioMap Reference to the QLC+ Input/Output map class
     * @return true if the Universe was loaded successfully, otherwise false
     */
    bool loadXML(QXmlStreamReader &root, int index, InputOutputMap *ioMap);

    /**
     * Load an optional tag defining the plugin specific parameters
     * @param root An XML subtree containing the plugin parameters contents
     * @param currentTag The type of Patch where the parameters should be set
     * @param patchIndex Index of the patch to configure (ATM used only for output)
     * @return true if the parameters were loaded successfully, otherwise false
     */
    bool loadXMLPluginParameters(QXmlStreamReader &root, PatchTagType currentTag, int patchIndex);

    /**
     * Save the universe instance into an XML document, under the given
     * XML element (tag).
     *
     * @param doc The master XML document to save to.
     * @param wksp_root The workspace root element
     */
    bool saveXML(QXmlStreamWriter *doc) const;

    /**
     * Save one patch (input/output/feedback)
     *
     * @param doc
     * @param tag
     * @param pluginName
     * @param line
     * @param profileName
     * @param parameters
     */
    void savePatchXML(QXmlStreamWriter *doc,
        QString const & tag,
        QString const & pluginName,
        const QString &lineName,
        const QString &lineUID,
        quint32 line,
        QString profileName,
        QMap<QString, QVariant>parameters) const;

    /**
     * Save a plugin custom parameters (if available) into a tag nested
     * to the related Input/Output patch
     *
     * @param doc The master XML document to save to.
     * @param wksp_root The workspace root element
     * @param parameters The map of custom parameters to save
     */
    bool savePluginParametersXML(QXmlStreamWriter *doc,
                                 QMap<QString, QVariant>parameters) const;
};

/** @} */

#endif
