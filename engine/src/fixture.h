/*
  Q Light Controller Plus
  fixture.h

  Copyright (C) Heikki Junnila
                Massimo Callegari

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

#ifndef FIXTURE_H
#define FIXTURE_H

#include <QObject>
#include <QMutex>
#include <QList>
#include <QIcon>
#include <QMap>

#include "qlcchannel.h"
#include "qlcfixturedef.h"

class QString;

class QLCFixtureDefCache;
class ChannelModifier;
class QLCFixtureMode;
class QLCFixtureHead;
class FixtureConsole;
class SceneValue;
class Doc;

/** @addtogroup engine Engine
 * @{
 */

#define KXMLFixture                 QStringLiteral("Fixture")
#define KXMLFixtureName             QStringLiteral("Name")
#define KXMLFixtureUniverse         QStringLiteral("Universe")
#define KXMLFixtureCrossUniverse    QStringLiteral("CrossUniverse")
#define KXMLFixtureAddress          QStringLiteral("Address")
#define KXMLFixtureID               QStringLiteral("ID")
#define KXMLFixtureGeneric          QStringLiteral("Generic")
#define KXMLFixtureRGBPanel         QStringLiteral("RGBPanel")
#define KXMLFixtureChannels         QStringLiteral("Channels")
#define KXMLFixtureDimmer           QStringLiteral("Dimmer")
#define KXMLFixtureExcludeFade      QStringLiteral("ExcludeFade")
#define KXMLFixtureForcedHTP        QStringLiteral("ForcedHTP")
#define KXMLFixtureForcedLTP        QStringLiteral("ForcedLTP")
// DMX Total Control
#define KXMLFixtureDimmerExceptions QStringLiteral("DimmerExceptions")
#define KXMLFixtureSwapPanTilt      QStringLiteral("SwapPanTilt")
#define KXMLFixtureNoGrandMaster    QStringLiteral("ProtectedFromGrandMaster")

#define KXMLFixtureChannelModifier  QStringLiteral("Modifier")
#define KXMLFixtureChannelIndex     QStringLiteral("Channel")
#define KXMLFixtureModifierName     QStringLiteral("Name")

typedef struct
{
    bool m_hasAlias;        /** Flag to enable/disable aliases check */
    QLCCapability *m_currCap; /** The current capability in use */
} ChannelAlias;

class Fixture final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY(Fixture)

    Q_PROPERTY(quint32 id READ id CONSTANT)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY changed)
    Q_PROPERTY(int type READ type CONSTANT)
    Q_PROPERTY(quint32 universe READ universe WRITE setUniverse NOTIFY changed)
    Q_PROPERTY(quint32 address READ address WRITE setAddress NOTIFY changed)
    Q_PROPERTY(quint32 channels READ channels WRITE setChannels NOTIFY changed)

    /*********************************************************************
     * Initialization
     *********************************************************************/
public:
    /** Create a new fixture instance with the given QObject parent. */
    Fixture(QObject* parent = 0);

    /** Destructor */
    ~Fixture();

    /** Less-than operator for qSort() */
    bool operator<(const Fixture& fxi) const;

signals:
    /** Emitted whenever a Fixture property is changed */
    void changed(quint32);

    /*********************************************************************
     * Fixture ID
     *********************************************************************/
public:
    /**
     * Change the fixture instance's fixture ID. This is generally VERY
     * dangerous, since all functions (using this fixture) will cease to
     * work unless their fixture references are changed as well. Also, the
     * fixture will have to be moved within Doc's fixture array to reflect
     * the new ID, which is essentially the fixture's position in the array.
     *
     * @param id The new fixture id
     */
    void setID(quint32 id);

    /**
     * Get the fixture instance's fixture ID.
     *
     * @return The instance's fixture ID
     */
    quint32 id() const;

    /**
     * Get the invalid fixture ID (for comparison etc...)
     */
    static quint32 invalidId();

protected:
    /** Fixture ID */
    quint32 m_id;

    /*********************************************************************
     * Name
     *********************************************************************/
public:
    /**
     * Change the fixture instance's friendly name.
     *
     * @param name The new name to assign for the instance
     */
    void setName(const QString& name);

    /**
     * Get the fixture instance's friendly name.
     *
     * @return The instance's friendly name
     */
    QString name() const;

protected:
    /** Friendly name */
    QString m_name;

    /*********************************************************************
     * Fixture type
     *********************************************************************/
public:
    /**
     * Get the fixture's type as a string.
     *
     * @return Fixture type
     */
    QString typeString() const;

    QLCFixtureDef::FixtureType type() const;

    /*********************************************************************
     * Universe
     *********************************************************************/
public:
    /**
     * Set the fixture instance's DMX universe
     *
     * @param universe A zero-based DMX universe (i.e. 0-7; not 1-8)
     */
    void setUniverse(quint32 universe);

    /**
     * Get the fixture instance's DMX universe
     *
     * @return A zero-based DMX address (i.e. 0-511; not 1-512)
     */
    quint32 universe() const;

    /** Set if this Fixture crosses a DMX universe
     *
     *  @param cross-universe enable flag
     */
    void setCrossUniverse(bool enable);

    /**
     * Get the fixture cross universe flag
     *
     * @return true if this Fixture crosses a universe
     */
    bool crossUniverse() const;

    /*********************************************************************
     * Address
     *********************************************************************/
public:
    /**
     * Set the fixture instance's DMX address
     *
     * @param address A zero-based DMX address (i.e. 0-511; not 1-512)
     */
    void setAddress(quint32 address);

    /**
     * Get the fixture instance's DMX address
     *
     * @return A zero-based DMX address (i.e. 0-511; not 1-512)
     */
    quint32 address() const;

public:
    /**
     * Get the fixture instance's DMX address & universe as one
     *
     * @return The fixture's address & universe
     */
    quint32 universeAddress() const;

    /*********************************************************************
     * Channels
     *********************************************************************/
public:
    /**
     * Change the number of channels. Valid only for generic dimmers, whose
     * $fixtureDef == NULL && $fixtureMode == NULL.
     *
     * @param channels The new number of channels
     */
    void setChannels(quint32 channels);

    /**
     * Get the number of channels occupied by this fixture instance.
     * This takes also the selected mode into account, as different modes
     * can have different channel sets.
     *
     * @return Number of channels
     */
    quint32 channels() const;

    /**
     * Get a specific channel object by the channel's number. For generic
     * dimmers, the returned QLCChannel is the same for all channel numbers.
     *
     * @param channel The channel number to get
     * @return A QLCChannel* instance that should not be modified
     */
    const QLCChannel* channel(quint32 channel) const;

    /**
     * Get a fixture's channel's DMX address.
     *
     */
    quint32 channelAddress(quint32 channel) const;

    /**
     * Get a channel from the given group of channels and by its primary color
     *
     * @param group Group name of the channel
     * @param colour Primary color to search for
     * @return The first matching channel number
     */
    quint32 channel(QLCChannel::Group group,
        QLCChannel::PrimaryColour color = QLCChannel::NoColour) const;

    /**
     * Get a set of channels from the given group of channels and by their primary color
     *
     * @param group Group name of the channel
     * @param color Primary color to search for
     * @return A QSet containing the matching channel numbers
     */
    QSet <quint32> channels(
                    QLCChannel::Group group,
                    QLCChannel::PrimaryColour color = QLCChannel::NoColour) const;

    /** @see QLCFixtureHead */
    quint32 channelNumber(int type, int controlByte, int head = 0) const;

    /** @see QLCFixtureMode */
    quint32 masterIntensityChannel() const;

    /** @see QLCFixtureHead */
    QVector <quint32> rgbChannels(int head = 0) const;

    /** @see QLCFixtureHead */
    QVector <quint32> cmyChannels(int head = 0) const;

    /** Return a list of DMX values based on the given position degrees
     *  and the provided type (Pan or Tilt) */
    QList<SceneValue> positionToValues(int type, float degrees, bool isRelative = false);

    /** Return a list of DMX values based on the given zoom degrees */
    QList<SceneValue> zoomToValues(float degrees, bool isRelative);

    /** Set a list of channel indices to exclude from fade transitions */
    void setExcludeFadeChannels(QList<int> indices);

    /** Get the list of channel indices to exclude from fade transitions */
    QList<int> excludeFadeChannels();

    /** Add a channel index to exclude from fade transitions */
    void setChannelCanFade(int idx, bool canFade);

    /** Check if a channel can be faded or not */
    bool channelCanFade(int index) const;

    /** Set a list of channel indices that are forced to be HTP */
    void setForcedHTPChannels(QList<int> indices);

    /** Get a list of channel indices that are forced to be HTP */
    QList<int> forcedHTPChannels();

    /** Set a list of channel indices that are forced to be LTP */
    void setForcedLTPChannels(QList<int> indices);

    /** Get a list of channel indices that are forced to be LTP */
    QList<int> forcedLTPChannels();

    /** Set a ChannelModifier to the channel with the given $idx */
    void setChannelModifier(quint32 idx, ChannelModifier *mod);

    /** Get the ChannelModifier for the channel with the given $idx.
     *  Returns NULL if no modifier has been assigned */
    ChannelModifier *channelModifier(quint32 idx);

    /** DMX Total Control: whether the master dimmers (group masters, scene
     *  dimmer; the grand master, see channelFollowsGrandMaster) scale the
     *  channel $idx. By default the intensity channels (dimmer, colours)
     *  follow them, the others don't. Every channel of a stand-in of several
     *  channels does (isDarkOnly()) */
    void setChannelFollowsDimmer(int idx, bool follows);
    bool channelFollowsDimmer(int idx) const;

    /** DMX Total Control: whether the grand master scales the channel $idx:
     *  only the amount of light. Never a channel that doesn't follow the
     *  dimmer, nor a colour mixing one (cyan, magenta, yellow, hue,
     *  saturation), nor the colours of a head (or fixture) with a dimmer of
     *  its own that follows the masters: its dimmer does it (the light
     *  would go down twice), nor any channel of a fixture protected from it
     *  (see setProtectedFromGrandMaster) */
    bool channelFollowsGrandMaster(int idx) const;

    /** DMX Total Control: whether the channel $idx is the amount of light
     *  of the fixture by the rules above, protected from the grand master
     *  or not (the dimmer FX of a fixture without a dimmer moves these) */
    bool channelCarriesLight(int idx) const;

    /** DMX Total Control: the grand master never lowers the fixture (house
     *  lights, a media server, a hazer). The masters of the groups, the
     *  scene dimmers, Blackout and the fade to black still do */
    void setProtectedFromGrandMaster(bool protect);
    bool protectedFromGrandMaster() const;

    /** DMX Total Control: swap pan and tilt at the output (a fixture hung
     *  turned by 90 degrees) */
    void setSwapPanTilt(bool swap);
    bool swapPanTilt() const;

    /** DMX Total Control: the channel that gets the value of channel $idx
     *  at the output: the same channel, or its pan/tilt pair when swapped */
    quint32 outputChannel(quint32 idx) const;

protected:
    /** Find and store channel numbers (pan, tilt, intensity) */
    void findChannels() const;

protected:
    /** DMX address & universe */
    quint32 m_address;

    /** Flag that indicates if this fixture crosses a DMX Universe */
    bool m_crossUniverse;

    /** Number of channels (ONLY for dimmer fixtures!) */
    quint32 m_channels;

    /** List holding the channels indices to exlude from fade transitions */
    QList<int> m_excludeFadeIndices;

    /** List holding the LTP channels indices that are forced to be HTP */
    QList<int> m_forcedHTPIndices;

    /** List holding the HTP channels indices that are forced to be LTP */
    QList<int> m_forcedLTPIndices;

    /** Hash holding the pair <channel index, modifier pointer>
     *  This is basically the place to store them to be saved/loaded
     *  on the project XML file */
    QMap<quint32, ChannelModifier*> m_channelModifiers;

    /** DMX Total Control: the channels whose dimmer behaviour isn't the
     *  default one, the pan/tilt swap and the protection from the grand
     *  master */
    QList<int> m_dimmerSwappedIndices;
    bool m_swapPanTilt;
    bool m_noGrandMaster;

    /*********************************************************************
     * Channel info
     *********************************************************************/
public:
    /** Store DMX values for this fixture. If values have changed,
     * it returns true, otherwise false */
    bool setChannelValues(const QByteArray &values);

    /** Return the current DMX values of this fixture */
    QByteArray channelValues();

    /** Retrieve the DMX value of the given channel index */
    uchar channelValueAt(int idx);

    /** Check if some alias has changed on channel $chIndex for $value */
    void checkAlias(int chIndex, uchar value);

signals:
    void valuesChanged();
    void aliasChanged();

protected:
    /** Runtime array to store DMX values and check for changes */
    QByteArray m_values;

    /** Runtime array to check for alias changes */
    QVector<ChannelAlias> m_aliasInfo;
    QMutex m_channelsInfoMutex;

    /*********************************************************************
     * Fixture definition
     *********************************************************************/
public:
    /**
     * Change the fixture's definition & mode. Use this when changing an
     * existing fixture to use another def.
     *
     * @param fixtureDef The new fixture definition
     * @param fixtureMode The new fixture mode (member of $fixtureDef)
     */
    void setFixtureDefinition(QLCFixtureDef *fixtureDef,
                              QLCFixtureMode *fixtureMode);

    /**
     * Get the fixture definition that this fixture instance is based on.
     *
     * @return A QLCFixture definition
     */
    QLCFixtureDef *fixtureDef() const;

    /**
     * Get the fixture mode that this fixture instance is based on.
     *
     * @return A QLCFixtureMode definition
     */
    QLCFixtureMode* fixtureMode() const;

    /**
     * Return the number of heads used by the fixture. If the fixture is a
     * generic dimmer, this returns the number of channels (assuming each one
     * controls one lamp == head). Otherwise returns the number of heads defined
     * in fixtureMode().
     *
     * @return Number of heads
     */
    int heads() const;

    /**
     * Get the fixture head at the given index. If $index is invalid, returns NULL.
     * Each fixture has at least one head. Dimmer fixtures have no heads since each
     * channel can be treated as a head.
     *
     * @param index The index of the head to return
     * @return The head at the given index or NULL
     */
    QLCFixtureHead head(int index) const;

    Q_INVOKABLE QString iconResource(bool svg = false) const;

    QIcon getIconFromType() const;

    QRectF degreesRange(int head) const;

protected:
    /** The fixture definition that this instance is based on */
    QLCFixtureDef* m_fixtureDef;

    /** The mode within the fixture definition that this instance uses */
    QLCFixtureMode* m_fixtureMode;

    /*********************************************************************
     * Generic Dimmer
     *********************************************************************/
public:
    /** Creates and returns a definition for a generic dimmer pack */
    QLCFixtureDef *genericDimmerDef(int channels);

    /** Creates and returns a fixture mode for a generic dimmer pack */
    QLCFixtureMode *genericDimmerMode(QLCFixtureDef *def, int channels);

    /*********************************************************************
     * Generic RGB panel
     *********************************************************************/
public:
    enum Components {
        RGB = 0,
        BGR,
        BRG,
        GBR,
        GRB,
        RGBW,
        RBG
    };
    Q_ENUM(Components)

protected:
    static QString componentsToString(Components comp, bool is16bit);
    static Components stringToComponents(const QString& str, bool &is16bit);

public:
    /** Creates and returns a definition for a generic RGB panel row */
    QLCFixtureDef *genericRGBPanelDef(int columns, Components components, bool is16bit);

    /** Creates and returns a fixture mode for a generic RGB panel row */
    QLCFixtureMode *genericRGBPanelMode(QLCFixtureDef *def, Components components, bool is16bit,
                                        quint32 width, quint32 height);

    /*********************************************************************
     * DMX Total Control: stand-ins
     *********************************************************************/
public:
    /** DMX Total Control: a fixture whose definition wasn't found when it was
     *  loaded (the model, its mode, or with strictChannelCount() the mode
     *  with the channel count the show saved) stands in as a generic dimmer
     *  of the channels the show saved. It keeps the manufacturer, model and
     *  mode it was saved with, writes them back on save (never "Generic"),
     *  and its mode is called as the original one. Patched as something else
     *  (setFixtureDefinition) it stops being one. QLC+ never makes one */
    bool isStandIn() const;
    QString standInManufacturer() const;
    QString standInModel() const;
    QString standInMode() const;
    /** Make it the stand-in of $manufacturer, $model and $mode: its own
     *  generic definition is kept, its mode takes the name $mode */
    void setStandIn(const QString &manufacturer, const QString &model, const QString &mode);
    /** A stand-in of more than one channel is only there to be darkened:
     *  what its channels do is unknown (pan, strobe, a gobo...). Each of
     *  them is an intensity that everything that darkens takes down
     *  (Blackout, the grand master, the masters, the fade to black, Stop
     *  all), whatever options the show saved for them (they were for the
     *  channels of its definition: no forced LTP, no dimmer exception), and
     *  nothing but its own scenes and cues gives it a value: no FX finds a
     *  channel of it (FXScene), no EFX, RGB matrix nor curve plays on it. A
     *  stand-in of one channel is a plain dimmer */
    bool isDarkOnly() const;
    // (setFixtureDefinition) a stand-in given the mode it stands in for (a
    // mode of that name with its channel count) keeps the options of its
    // channels by their number, as the show saved them for that mode: the
    // limits, the forced HTP/LTP, the fades, the dimmer exceptions. Any
    // other mode takes them by the names of the channels, as always

    /** DMX Total Control: the type of the fixture: the manufacturer, model
     *  and mode of its definition, the original ones for a stand-in */
    QString typeManufacturer() const;
    QString typeModel() const;
    QString typeMode() const;
    /** "manufacturer/model/mode" of the type of the fixture */
    QString typeKey() const;

    /** DMX Total Control: loading with this on (off by default, as QLC+)
     *  makes a stand-in of a fixture whose mode has another channel count
     *  than the one the show saved, instead of using that mode: fewer
     *  channels lose the values of its scenes and cues on the others, more
     *  overlap the next fixture (which is then left out) */
    static void setStrictChannelCount(bool strict);
    static bool strictChannelCount();

protected:
    QString m_standInManufacturer;
    QString m_standInModel;
    QString m_standInMode;

    /*********************************************************************
     * Load & Save
     *********************************************************************/
public:
    /**
     * Load a fixture from the given XML node and attempt to add it to
     * the given QLC Doc instance.
     *
     * @param root The Fixture node to load from
     * @param doc The doc that owns all fixtures
     */
    static bool loader(QXmlStreamReader &root, Doc* doc);

    /**
     * Load a fixture's contents from the given XML node.
     *
     * @param root An XML subtree containing a single fixture instance
     * @return true if the fixture was loaded successfully, otherwise false
     */
    bool loadXML(QXmlStreamReader &xmlDoc, Doc* doc,
                 QLCFixtureDefCache* fixtureDefCache);

    /**
     * Save the fixture instance into an XML document, under the given
     * XML element (tag).
     *
     * @param doc The master XML document to save to.
     * @param wksp_root The workspace root element
     */
    bool saveXML(QXmlStreamWriter *doc) const;
};

/** @} */

#endif

