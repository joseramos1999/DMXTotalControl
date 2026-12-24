/*
  DMX Total Control
  patchmanager.cpp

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

#include <QDebug>
#include <QVector3D>
#include <QTimer>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QBuffer>
#include <QSet>
#include <QLineF>
#include <QCollator>
#include <QMap>
#include <algorithm>
#include <cmath>
#include <functional>

#include "patchmanager.h"
#include "qlcfixturedefcache.h"
#include "monitorproperties.h"
#include "qlcfixturemode.h"
#include "qlcfixturedef.h"
#include "inputoutputmap.h"
#include "genericdmxsource.h"
#include "qlcmodifierscache.h"
#include "channelmodifier.h"
#include "qlccapability.h"
#include "fixturelook.h"
#include "qlcchannel.h"
#include "fixturegroup.h"
#include "universe.h"
#include "fixture.h"
#include "programmer.h"
#include "fxscene.h"
#include "fxtools.h"
#include "doc.h"

/* Spacing of the automatic 2D layout, in millimeters */
#define AUTO_LAYOUT_STEP 600.0

/* The highest fixture number a show file can give (the patch editor's too) */
static const int kMaxFixtureNumber = 99999;
static const int kMaxUniverses = 128;

PatchManager::PatchManager(Doc *doc, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
    , m_identifySource(new GenericDMXSource(doc))
    , m_blinkTimer(new QTimer(this))
    , m_fixturesTimer(new QTimer(this))
    , m_blinkOn(false)
    , m_lastSelectionId(0)
{
    // A show loading or cleared, or many fixtures patched, add or remove them
    // one by one: the list (read whole by the UI, in several places) is told
    // once, when Doc is done
    m_fixturesTimer->setSingleShot(true);
    m_fixturesTimer->setInterval(0);
    connect(m_fixturesTimer, &QTimer::timeout, this, &PatchManager::notifyFixtures);

    // first: the fixture has its number when the others hear of it
    connect(m_doc, SIGNAL(fixtureAdded(quint32)), this, SLOT(slotFixtureAdded(quint32)));
    connect(m_doc, SIGNAL(fixtureAdded(quint32)), this, SLOT(slotFixturesDirty()));
    connect(m_doc, SIGNAL(fixtureRemoved(quint32)), this, SLOT(slotFixturesDirty()));
    connect(m_doc, SIGNAL(fixtureChanged(quint32)), this, SLOT(slotFixtureChanged(quint32)));
    connect(m_doc, SIGNAL(loaded()), this, SLOT(notifyFixtures()));
    connect(m_doc, SIGNAL(cleared()), this, SLOT(notifyFixtures()));
    // the protected special effects of a show loaded (by DtcCore: once its
    // plan is read, settleProtection)
    connect(m_doc, SIGNAL(loaded()), this, SLOT(slotDocLoaded()));

    // the groups too, but once when a show is cleared or loaded (each group
    // made the lists of groups and their buttons again, for every group)
    connect(m_doc, SIGNAL(fixtureGroupAdded(quint32)), this, SLOT(slotGroupsChanged()));
    connect(m_doc, SIGNAL(fixtureGroupRemoved(quint32)), this, SLOT(slotGroupsChanged()));
    connect(m_doc, SIGNAL(fixtureGroupChanged(quint32)), this, SLOT(slotGroupsChanged()));
    connect(m_doc, SIGNAL(loaded()), this, SLOT(notifyGroups()));
    connect(m_doc, SIGNAL(cleared()), this, SLOT(notifyGroups()));
    connect(m_doc, SIGNAL(loaded()), this, SIGNAL(stageSizeChanged()));
    connect(m_doc, SIGNAL(cleared()), this, SIGNAL(stageSizeChanged()));
    // the room between the sides of the stage and the fixtures
    connect(this, &PatchManager::stageSizeChanged, this, &PatchManager::stageRoomChanged);
    connect(this, &PatchManager::fixturesChanged, this, &PatchManager::stageRoomChanged);
    connect(this, &PatchManager::fixturesChanged, this, &PatchManager::sharePlaces);

    m_identifySource->setOutputEnabled(true);
    m_blinkTimer->setInterval(350);
    connect(m_blinkTimer, &QTimer::timeout, this, &PatchManager::slotBlink);
    // DMX Total Control: a fixture identified that becomes a protected special
    // effect stops blinking (identify leaves it out)
    connect(this, &PatchManager::protectionChanged, this, [this]() {
        if (m_identified.isEmpty() == false)
            identify(identified());
    });
    connect(m_doc, SIGNAL(cleared()), this, SLOT(slotDocCleared()));
    connect(m_doc, SIGNAL(fixtureRemoved(quint32)), this, SLOT(slotFixtureRemoved()));
    connect(m_doc, SIGNAL(fixtureRemoved(quint32)), this, SLOT(slotFixtureGone(quint32)));
    connect(m_doc, SIGNAL(fixtureGroupRemoved(quint32)), this, SLOT(slotGroupRemoved(quint32)));

    // shows saved with an inverted axis need the modifier when they load
    invertModifier();
    shareOrder();
}

PatchManager::~PatchManager()
{
    FXScene::clearPatchOrder(m_doc);
    delete m_identifySource;
}

void PatchManager::shareOrder()
{
    // the groups as the patch lists them: in the order given, the new ones after
    QList<quint32> ids;
    for (const QVariant &group : groups())
        ids.append(group.toMap().value("id").toUInt());
    FXScene::setPatchOrder(m_doc, m_numbers, ids);
}

void PatchManager::sharePlaces()
{
    MonitorProperties *monitor = m_doc->monitorProperties();
    QHash<quint32, QPointF> places, fronts;
    for (const Fixture *fxi : m_doc->fixtures())
    {
        if (monitor->containsFixture(fxi->id()) == false)
            continue;
        places.insert(fxi->id(), position(fxi->id()));
        fronts.insert(fxi->id(), position(fxi->id(), true));
    }
    FXScene::setPatchPlaces(m_doc, places, fronts);
}

void PatchManager::slotFixturesDirty()
{
    m_fixturesTimer->start();
}

void PatchManager::notifyFixtures()
{
    m_fixturesTimer->stop();
    if (m_loading)
        m_fixturesHeld = true;
    else
        emit fixturesChanged();
}

void PatchManager::slotGroupsChanged()
{
    // (loaded() and cleared() tell them)
    if (m_doc->isClearingOrLoading() == false)
        notifyGroups();
}

void PatchManager::notifyGroups()
{
    if (m_loading)
        m_groupsHeld = true;
    else
        emit groupsChanged();
}

void PatchManager::beginLoading()
{
    m_loading = true;
}

void PatchManager::endLoading()
{
    m_loading = false;
    // what the show said nothing of takes what its kind says
    settleProtection();
    const bool fixtures = m_fixturesHeld;
    const bool groups = m_groupsHeld;
    m_fixturesHeld = false;
    m_groupsHeld = false;
    if (fixtures)
        notifyFixtures();
    if (groups)
        notifyGroups();
}

void PatchManager::slotFixtureChanged(quint32 id)
{
    // an identified fixture with another mode or address: the blinking
    // follows it (the channels of its old mode would stay lit, on whatever
    // is patched after it now)
    if (m_identified.contains(id))
    {
        m_identifySource->unsetAll();
        writeIdentify();
    }
    // another mode or definition may put another channel where its safety
    // channel was; another name or definition may make it a special effect
    dropLostSafety(id);
    recheckKinds({ id });
    slotFixturesDirty();
}

void PatchManager::applyPatch(Doc *doc, Fixture *fxi, QLCFixtureDef *def, QLCFixtureMode *mode,
                              quint32 universe, quint32 address)
{
    // the timer ticks with the universes claimed: none while they are here.
    // A frame may be under way still (or start now, ticked just before): it
    // ends first, and none starts until the faders and the layers have both
    // moved (one with the layer of before and the faders of after would send
    // a held CO2 on its new address, which that layer doesn't protect)
    const QList<Universe *> universes = doc->inputOutputMap()->claimUniverses();
    for (Universe *u : universes)
        u->lockFrames();
    {
        // Doc hears of it only at the end: each setter tells it, with a
        // range in between that may overlap another fixture
        const QSignalBlocker blocker(fxi);
        if (def != nullptr && mode != nullptr && (def != fxi->fixtureDef() || mode != fxi->fixtureMode()))
            fxi->setFixtureDefinition(def, mode);
        fxi->setUniverse(universe);
        fxi->setAddress(address);
    }
    // what plays follows it now, and the protected special effects are at
    // their new addresses: both before any frame (a scene that holds a CO2
    // never writes its old address, free now, nor leaves the new one unwritten
    // for a frame, which would let it go as a release)
    for (Universe *u : universes)
        u->refreshFaderFixtures(doc);
    runPatchHook(doc);
    for (Universe *u : universes)
        u->unlockFrames();
    doc->inputOutputMap()->releaseUniverses(false);

    // now Doc (the map of the addresses) and the rest hear of it, once
    fxi->setAddress(address);
}

QVariantList PatchManager::fixtures() const
{
    MonitorProperties *monitor = m_doc->monitorProperties();
    // the type of each fixture: its kind and the colour of the plan
    const QList<TypeEntry> types = typeEntries();
    QHash<quint32, int> typeOf;
    for (int t = 0; t < types.count(); t++)
    {
        for (quint32 id : types.at(t).ids)
            typeOf.insert(id, t);
    }
    QVariantList list;
    for (Fixture *fxi : m_doc->fixtures())
    {
        QVariantMap info;
        info.insert("id", fxi->id());
        info.insert("name", fxi->name());
        info.insert("number", m_numbers.value(fxi->id(), 0));
        info.insert("type", fxi->typeString());
        info.insert("universe", fxi->universe());
        info.insert("address", fxi->address() + 1);
        info.insert("channels", fxi->channels());

        QLCFixtureDef *def = fxi->fixtureDef();
        QLCFixtureMode *mode = fxi->fixtureMode();
        // generic dimmers and RGB panels are built on the fly, with a
        // "Generic - Generic" definition that says nothing to the user
        bool generic = def == nullptr || (def->manufacturer() == "Generic" && def->model() == "Generic");
        // Parte 2 · 1 (w1b): a fixture whose definition is missing (a
        // stand-in) says the model the show saved it with, its mode is the
        // one saved; of several channels it can only go dark (darkOnly)
        const bool standIn = fxi->isStandIn();
        info.insert("manufacturer", standIn ? fxi->standInManufacturer() : generic ? QString() : def->manufacturer());
        info.insert("model", standIn ? fxi->standInModel() : generic ? QString() : def->model());
        info.insert("mode", mode != nullptr ? mode->name() : QString());
        info.insert("editableMode", generic == false);
        info.insert("standIn", standIn);
        info.insert("darkOnly", fxi->isDarkOnly());

        bool hasPan = false, hasTilt = false;
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            hasPan = hasPan || (ch != nullptr && ch->group() == QLCChannel::Pan);
            hasTilt = hasTilt || (ch != nullptr && ch->group() == QLCChannel::Tilt);
        }
        info.insert("hasPan", hasPan);
        info.insert("hasTilt", hasTilt);
        info.insert("invertPan", hasPan && isInverted(fxi, QLCChannel::Pan));
        info.insert("invertTilt", hasTilt && isInverted(fxi, QLCChannel::Tilt));
        info.insert("swapPanTilt", fxi->swapPanTilt());
        // limited: a limit on the dimmer, the pan or the tilt (not just an inversion)
        auto limited = [&](int group, int colour) {
            QPair<int, int> r = channelRange(fxi, group, colour);
            return qMin(r.first, r.second) > 0 || qMax(r.first, r.second) < 255;
        };
        info.insert("limited", limited(QLCChannel::Intensity, QLCChannel::NoColour) ||
                               (hasPan && limited(QLCChannel::Pan, -1)) || (hasTilt && limited(QLCChannel::Tilt, -1)));

        // its glyph (with the icon chosen by hand)
        const QString kind = kindOf(fxi);
        // the plan draws fixtures with several heads (bars, matrices, dimmer
        // packs) as a row of cells; not a generic dimmer standing in for one
        // thing (a CO2 jet or a flame with two channels: a head each)
        info.insert("heads", fxi->heads());
        // (nor a stand-in: what its heads were isn't known)
        info.insert("cells", fxi->heads() > 1 && !(generic && kind != QLatin1String("dimmer")) && !standIn);
        info.insert("width", mode != nullptr ? mode->physical().width() : 0);

        bool positioned = monitor != nullptr && monitor->containsFixture(fxi->id());
        QVector3D pos = positioned ? monitor->fixturePosition(fxi->id(), 0, 0) : QVector3D();
        info.insert("positioned", positioned);
        info.insert("x", pos.x());
        info.insert("y", pos.y());
        info.insert("rotation", positioned ? monitor->fixtureRotation(fxi->id(), 0, 0).z() : 0.0);
        info.insert("shape", m_shapes.value(fxi->id(), "round"));
        // its glyph, the icon chosen by hand, and its type (the colour)
        const int type = typeOf.value(fxi->id(), -1);
        info.insert("kind", kind);
        info.insert("icon", m_icons.value(fxi->id()));
        info.insert("typeKey", type >= 0 ? types.at(type).key : QString());
        info.insert("colorIndex", type);
        // a protected special effect (the shield of the list and the plan),
        // and whether its kind is protected by itself («As its kind»)
        info.insert("protected", isProtected(fxi->id()));
        info.insert("kindProtected", protectedByDefault(kind));
        // the grand master doesn't lower it (the anchor of the list and the plan)
        info.insert("gmProtected", fxi->protectedFromGrandMaster());
        info.insert("crossUniverse", crossesUniverses(fxi));
        // how high it hangs (the plan seen from the front, Follow); a moving
        // head: whether it stands
        info.insert("height", heightOf(fxi->id()));
        bool aimable = false;
        for (quint32 c = 0; c < fxi->channels() && aimable == false; c++)
            aimable = Programmer::isPositionChannel(fxi->channel(c));
        info.insert("aimable", aimable);
        if (aimable)
            info.insert("standing", m_aims.value(fxi->id()).standing);
        list.append(info);
    }
    return list;
}

int PatchManager::fixturesCount() const
{
    return m_doc->fixturesCount();
}

int PatchManager::grandMasterProtectedCount() const
{
    int count = 0;
    for (Fixture *fxi : m_doc->fixtures())
        count += fxi->protectedFromGrandMaster() ? 1 : 0;
    return count;
}

QStringList PatchManager::manufacturers() const
{
    QStringList list = m_doc->fixtureDefCache()->manufacturers();
    list.removeAll("Generic");
    list.sort(Qt::CaseInsensitive);
    // the basic generic fixtures are the first thing to look at
    list.prepend("Generic");
    return list;
}

QStringList PatchManager::models(const QString &manufacturer) const
{
    QStringList list = m_doc->fixtureDefCache()->models(manufacturer);
    list.sort(Qt::CaseInsensitive);
    if (manufacturer == "Generic")
        list.prepend(KGenericDimmerModel);
    return list;
}

QVariantList PatchManager::findModels(const QString &text) const
{
    // (the generic dimmers are made on the fly: their definition says nothing)
    QSet<QPair<QString, QString>> shown;
    for (const Fixture *fxi : m_doc->fixtures())
    {
        const QLCFixtureDef *def = fxi->isStandIn() ? nullptr : fxi->fixtureDef();
        if (def != nullptr && (def->manufacturer() != "Generic" || def->model() != "Generic"))
            shown.insert({ def->manufacturer(), def->model() });
        else if (fxi->isStandIn() == false && fxi->type() == QLCFixtureDef::Dimmer)
            shown.insert({ "Generic", KGenericDimmerModel });
    }

    const QStringList words = FxTools::searchFold(text).split(' ', Qt::SkipEmptyParts);
    QVariantList first, rest;
    for (const QString &manufacturer : manufacturers())
    {
        for (const QString &model : models(manufacturer))
        {
            const bool inShow = shown.contains({ manufacturer, model });
            const QString name = FxTools::searchFold(manufacturer + ' ' + model);
            if ((words.isEmpty() && inShow == false) ||
                std::any_of(words.cbegin(), words.cend(), [&name](const QString &word) { return name.contains(word) == false; }))
                continue;
            (inShow ? first : rest).append(QVariantMap{{"manufacturer", manufacturer}, {"model", model}, {"inShow", inShow}});
        }
    }
    return (first + rest).mid(0, 300);
}

QVariantList PatchManager::modes(const QString &manufacturer, const QString &model) const
{
    QVariantList list;

    if (model == KGenericDimmerModel)
    {
        QVariantMap info;
        info.insert("name", tr("Dimmers"));
        info.insert("channels", 1);
        list.append(info);
        return list;
    }

    QLCFixtureDef *def = m_doc->fixtureDefCache()->fixtureDef(manufacturer, model);
    if (def == nullptr)
        return list;

    for (QLCFixtureMode *mode : def->modes())
    {
        QVariantMap info;
        info.insert("name", mode->name());
        info.insert("channels", mode->channels().count());
        list.append(info);
    }
    return list;
}

bool PatchManager::isRangeFree(int universe, int address, int channels, quint32 ignoreId) const
{
    return isRangeFree(universe, address, channels, QList<quint32>() << ignoreId);
}

bool PatchManager::isRangeFree(int universe, int address, int channels, const QList<quint32> &ignoreIds) const
{
    // address is 0-based here
    if (address < 0 || address + channels > UNIVERSE_SIZE)
        return false;

    for (Fixture *fxi : m_doc->fixtures())
    {
        if (ignoreIds.contains(fxi->id()) || int(fxi->universe()) != universe)
            continue;

        int start = int(fxi->address());
        int end = start + int(fxi->channels());
        if (address < end && start < address + channels)
            return false;
    }
    return true;
}

int PatchManager::nextFreeAddress(int universe, int channels) const
{
    if (channels <= 0)
        channels = 1;

    for (int address = 0; address + channels <= UNIVERSE_SIZE; address++)
    {
        if (isRangeFree(universe, address, channels, Fixture::invalidId()))
            return address + 1;
    }
    return -1;
}

int PatchManager::addFixtures(const QString &manufacturer, const QString &model,
                              const QString &mode, const QString &name,
                              int universe, int address, int quantity,
                              int gap, int channels,
                              const QString &groupName)
{
    InputOutputMap *ioMap = m_doc->inputOutputMap();
    const bool isDimmer = (model == KGenericDimmerModel);
    m_lastError.clear();

    QLCFixtureDef *def = nullptr;
    QLCFixtureMode *fxMode = nullptr;

    if (isDimmer == false)
    {
        def = m_doc->fixtureDefCache()->fixtureDef(manufacturer, model);
        fxMode = def != nullptr ? def->mode(mode) : nullptr;
        if (fxMode == nullptr && def != nullptr && def->modes().isEmpty() == false)
            fxMode = def->modes().first();
        if (def == nullptr || fxMode == nullptr)
        {
            qWarning() << Q_FUNC_INFO << "Fixture definition not found:" << manufacturer << model << mode;
            m_lastError = tr("Fixture %1 %2 not found in the library").arg(manufacturer, model);
            return 0;
        }
        channels = fxMode->channels().count();
    }

    channels = qMax(1, channels);
    gap = qMax(0, gap);
    // a fixture lives in one universe: the universe writes nothing past its end
    if (channels > UNIVERSE_SIZE)
    {
        m_lastError = tr("A fixture of %1 channels doesn't fit in a universe").arg(channels);
        return 0;
    }

    // where each one goes, checked before patching any: all of them or none
    QList<QPair<quint32, quint32>> places;
    quint32 fxAddress = quint32(qMax(1, address) - 1);
    quint32 uniIdx = quint32(qMax(0, universe));
    for (int i = 0; i < quantity; i++)
    {
        if (fxAddress + channels > UNIVERSE_SIZE)
        {
            // continue on the next universe (created when patching)
            uniIdx++;
            fxAddress = 0;
        }
        if (isRangeFree(int(uniIdx), int(fxAddress), channels, Fixture::invalidId()) == false)
        {
            m_lastError = tr("Addresses %1-%2 of universe %3 are used by another fixture")
                              .arg(fxAddress + 1).arg(fxAddress + quint32(channels)).arg(uniIdx + 1);
            return 0;
        }
        places.append(qMakePair(uniIdx, fxAddress));
        fxAddress += quint32(channels + gap);
    }

    const auto step = record(tr("Add %n fixture(s)", "", int(places.count())));
    int added = 0;
    QVariantList addedIds;
    for (int i = 0; i < places.count(); i++)
    {
        const quint32 uni = places.at(i).first;
        while (uni >= ioMap->universesCount())
        {
            ioMap->addUniverse();
            ioMap->startUniverses();
        }

        Fixture *fxi = new Fixture(m_doc);
        fxi->setAddress(places.at(i).second);
        fxi->setUniverse(uni);

        if (isDimmer)
        {
            QLCFixtureDef *dimmerDef = fxi->genericDimmerDef(channels);
            fxi->setFixtureDefinition(dimmerDef, fxi->genericDimmerMode(dimmerDef, channels));
        }
        else
        {
            fxi->setFixtureDefinition(def, fxMode);
        }

        QString baseName = name.isEmpty() ? (isDimmer ? tr("Dimmer") : model) : name;
        fxi->setName(quantity > 1 ? QString("%1 %2").arg(baseName).arg(i + 1) : baseName);

        if (m_doc->addFixture(fxi) == false)
        {
            // (checked above: Doc refuses it all the same) the others go too
            delete fxi;
            for (const QVariant &id : std::as_const(addedIds))
                m_doc->deleteFixture(id.toUInt());
            m_doc->refreshChannelCapabilities();
            m_lastError = tr("Addresses %1-%2 of universe %3 are used by another fixture")
                              .arg(places.at(i).second + 1).arg(places.at(i).second + quint32(channels)).arg(uni + 1);
            notifyFixtures();
            return 0;
        }

        added++;
        addedIds.append(fxi->id());
    }

    if (added > 0)
    {
        autoLayout(false);
        if (groupName.trimmed().isEmpty() == false)
            createGroup(groupName, addedIds);
        notifyFixtures();
    }

    return added;
}

QString PatchManager::lastError() const
{
    return m_lastError;
}

void PatchManager::removeFixture(quint32 id)
{
    const auto step = record(tr("Delete %n fixture(s)", "", 1), { id }, QString(), true);
    if (m_doc->deleteFixture(id))
    {
        m_doc->refreshChannelCapabilities();
        notifyFixtures();
    }
}

void PatchManager::renameFixture(quint32 id, const QString &name)
{
    Fixture *fxi = m_doc->fixture(id);
    if (fxi == nullptr || name.isEmpty())
        return;

    const auto step = record(tr("Edit %1").arg(fxi->name()), { id }, "edit");
    fxi->setName(name);
    m_doc->setModified();
    notifyFixtures();
}

bool PatchManager::setFixtureAddress(quint32 id, int universe, int address)
{
    Fixture *fxi = m_doc->fixture(id);
    if (fxi == nullptr)
        return false;

    int addr0 = address - 1;
    if (universe < 0 || quint32(universe) >= m_doc->inputOutputMap()->universesCount() ||
        isRangeFree(universe, addr0, int(fxi->channels()), id) == false)
        return false;

    const auto step = record(tr("Re-address %n fixture(s)", "", 1), { id });
    applyPatch(m_doc, fxi, nullptr, nullptr, quint32(universe), quint32(addr0));
    m_doc->setModified();
    m_doc->refreshChannelCapabilities();
    notifyFixtures();
    return true;
}

void PatchManager::removeFixtures(const QVariantList &ids)
{
    const auto step = record(tr("Delete %n fixture(s)", "", int(ids.count())), ids, QString(), true);
    bool changed = false;
    for (const QVariant &id : ids)
        changed |= m_doc->deleteFixture(id.toUInt());

    if (changed)
    {
        m_doc->refreshChannelCapabilities();
        notifyFixtures();
    }
}

QString PatchManager::updateFixture(quint32 id, const QString &name, const QString &mode,
                                    int universe, int address)
{
    Fixture *fxi = m_doc->fixture(id);
    if (fxi == nullptr)
        return tr("Fixture not found");

    QLCFixtureDef *def = fxi->fixtureDef();
    QLCFixtureMode *newMode = fxi->fixtureMode();
    // its definition was updated in the library since (and its new mode
    // didn't fit then): edited, it takes the new version
    QLCFixtureDef *current = def != nullptr ? m_doc->fixtureDefCache()->fixtureDef(def->manufacturer(), def->model())
                                            : nullptr;
    if (current != nullptr && current != def)
    {
        def = current;
        const QString modeName = mode.isEmpty() && newMode != nullptr ? newMode->name() : mode;
        newMode = def->mode(modeName);
        if (newMode == nullptr)
            return tr("Mode %1 not found").arg(modeName);
    }
    else if (def != nullptr && mode.isEmpty() == false && (newMode == nullptr || newMode->name() != mode))
    {
        newMode = def->mode(mode);
        if (newMode == nullptr)
            return tr("Mode %1 not found").arg(mode);
    }

    int channels = newMode != nullptr ? newMode->channels().count() : int(fxi->channels());
    if (universe < 0 || quint32(universe) >= m_doc->inputOutputMap()->universesCount())
        return tr("Universe %1 doesn't exist").arg(universe + 1);
    if (address < 1 || address - 1 + channels > UNIVERSE_SIZE)
        return tr("The fixture doesn't fit in the universe at address %1").arg(address);
    if (isRangeFree(universe, address - 1, channels, id) == false)
        return tr("Addresses %1-%2 are used by another fixture").arg(address).arg(address + channels - 1);

    const auto step = record(tr("Edit %1").arg(fxi->name()), { id }, "edit",
                             def != fxi->fixtureDef() || newMode != fxi->fixtureMode());
    retypeFixtures({ { id, def, newMode, channels, quint32(universe), quint32(address - 1), name.trimmed(), QString() } },
                   [&]() {
        if (name.trimmed().isEmpty() == false)
            fxi->setName(name.trimmed());
        applyPatch(m_doc, fxi, def, newMode, quint32(universe), quint32(address - 1));
    });

    m_doc->setModified();
    m_doc->refreshChannelCapabilities();
    notifyFixtures();
    return QString();
}

/*********************************************************************
 * Another model, or mode
 *********************************************************************/

bool PatchManager::isGenericDef(const QLCFixtureDef *def)
{
    return def == nullptr || (def->manufacturer() == KXMLFixtureGeneric && def->model() == KXMLFixtureGeneric);
}

/** Whether $fxi is that already ($def null, or generic: a dimmer of $channels;
 *  one without its definition only looks like one) */
static bool isType(const Fixture *fxi, const QLCFixtureDef *def, const QLCFixtureMode *mode, int channels)
{
    if (PatchManager::isGenericDef(def))
        return PatchManager::isGenericDef(fxi->fixtureDef()) && int(fxi->channels()) == channels &&
               (def == fxi->fixtureDef() || fxi->isStandIn() == false);
    return def == fxi->fixtureDef() && mode == fxi->fixtureMode();
}

bool PatchManager::sameModel(const Fixture *a, const Fixture *b)
{
    return a != nullptr && b != nullptr && a->typeManufacturer() == b->typeManufacturer() &&
           a->typeModel() == b->typeModel();
}

/** $fxi, not in the show: the generic definition it has goes with it */
static QSharedPointer<Fixture> outside(Fixture *fxi)
{
    if (fxi == nullptr)
        return QSharedPointer<Fixture>();
    fxi->setParent(nullptr);
    // (known now: one of the library may be gone before it)
    const QLCFixtureDef *own = PatchManager::isGenericDef(fxi->fixtureDef()) ? fxi->fixtureDef() : nullptr;
    return QSharedPointer<Fixture>(fxi, [own](Fixture *gone) {
        delete own;
        delete gone;
    });
}

QSharedPointer<Fixture> PatchManager::fixtureOf(QLCFixtureDef *def, QLCFixtureMode *mode, int channels)
{
    Fixture *fxi = new Fixture(nullptr);
    if (isGenericDef(def) || mode == nullptr)
    {
        // (each generic dimmer has a definition of its own)
        def = fxi->genericDimmerDef(channels);
        mode = fxi->genericDimmerMode(def, channels);
    }
    fxi->setFixtureDefinition(def, mode);
    return outside(fxi);
}

void PatchManager::setRetyper(const std::function<QVariantMap(const QList<NewType> &, const std::function<void()> &)> &retyper)
{
    m_retyper = retyper;
}

QString PatchManager::kindAfter(const NewType &type, bool *other) const
{
    const Fixture *fxi = m_doc->fixture(type.id);
    const QSharedPointer<Fixture> after = fixtureOf(type.def, type.mode, type.channels);
    after->setName(type.name.isEmpty() ? fxi->name() : type.name);
    const bool same = sameModel(fxi, after.data());
    // (one chosen by hand stays on another mode, not on another model)
    const QString icon = type.icon.isEmpty() && same ? m_icons.value(type.id) : type.icon;
    const QString kind = fixtureKinds().contains(icon) ? icon : kindOf(after.data());
    *other = same == false || (type.icon.isEmpty() == false && kind != kindOf(fxi));
    return kind;
}

QVariantMap PatchManager::retypeFixtures(const QList<NewType> &types, const std::function<void()> &apply)
{
    QList<NewType> changing;
    for (const NewType &type : types)
    {
        const Fixture *fxi = m_doc->fixture(type.id);
        // (or a dimmer that stands in for a special effect from now on)
        if (fxi != nullptr && (isType(fxi, type.def, type.mode, type.channels) == false ||
                               (protectedByDefault(type.icon) && protectedByDefault(kindOf(fxi)) == false)))
            changing.append(type);
    }
    const auto change = [&]() {
        struct Before { quint32 id; bool isProtected, byItsKind; QString icon; };
        QList<Before> others;
        for (const NewType &type : std::as_const(changing))
        {
            bool other = false;
            const QString kind = kindAfter(type, &other);
            if (other == false)
                continue;
            others.append({ type.id, isProtected(type.id), protectedByDefault(kindOf(m_doc->fixture(type.id))), type.icon });
            // one that becomes a special effect is protected before it is
            // one: no frame in between lets it go
            if (others.last().isProtected == false && protectedByDefault(kind))
            {
                EffectSetup setup;
                setup.protect = true;
                m_effects.insert(type.id, setup);
            }
        }
        apply();
        if (others.isEmpty())
            return;
        // another model: what was said of the one it was goes (its icon, how
        // far it moves, that the library didn't have it), and the protection
        // its kind gave it. (One protected by hand stays protected)
        QStringList protectedNow;
        for (const Before &was : std::as_const(others))
        {
            const quint32 id = was.id;
            const Fixture *fxi = m_doc->fixture(id);
            m_importTypes.remove(id);
            AimSetup aim = m_aims.take(id);
            aim.panRange = aim.tiltRange = 0;
            if (aim.isDefault() == false)
                m_aims.insert(id, aim);
            if (was.icon.isEmpty())
                m_icons.remove(id);
            else
                m_icons.insert(id, was.icon);
            const QString kind = kindOf(fxi);
            m_effectKinds.insert(id, kind);
            if (was.byItsKind && protectedByDefault(kind) == false)
                m_effects.insert(id, EffectSetup());
            else if (was.isProtected == false && protectedByDefault(kind))
                protectedNow.append(fxi->name());
        }
        emit protectionChanged();
        tellProtected(protectedNow);
    };
    if (changing.isEmpty() == false && m_retyper != nullptr)
        return m_retyper(changing, change);
    change();
    return QVariantMap();
}

bool PatchManager::planTypes(const QVariantList &ids, const QString &manufacturer, const QString &model,
                             const QString &mode, QList<NewType> *types)
{
    m_lastError.clear();
    const bool dimmer = model == KGenericDimmerModel;
    QLCFixtureDef *def = dimmer ? nullptr : m_doc->fixtureDefCache()->fixtureDef(manufacturer, model);
    QLCFixtureMode *fxMode = def != nullptr ? def->mode(mode) : nullptr;
    if (dimmer == false && fxMode == nullptr)
    {
        m_lastError = tr("Fixture %1 %2 not found in the library").arg(manufacturer, model);
        return false;
    }
    const int channels = dimmer ? 1 : int(fxMode->channels().count());
    QList<quint32> moving;
    QList<const Fixture *> fixtures;
    for (const QVariant &v : ids)
    {
        const Fixture *fxi = m_doc->fixture(v.toUInt());
        if (fxi == nullptr || moving.contains(fxi->id()) || isType(fxi, def, fxMode, channels))
            continue;
        moving.append(fxi->id());
        fixtures.append(fxi);
    }
    if (fixtures.isEmpty())
    {
        m_lastError = tr("They are that fixture already, in that mode");
        return false;
    }
    // the ones that fit where they are stay there, whatever the others need;
    // each one of these, the next free address
    std::sort(fixtures.begin(), fixtures.end(),
              [](const Fixture *a, const Fixture *b) { return a->universeAddress() < b->universeAddress(); });
    const int universes = int(m_doc->inputOutputMap()->universesCount());
    QList<int> taken;
    const auto fits = [&](int at) {
        return std::none_of(taken.cbegin(), taken.cend(),
                            [&](int other) { return at < other + channels && other < at + channels; }) &&
               isRangeFree(at / UNIVERSE_SIZE, at % UNIVERSE_SIZE, channels, moving);
    };
    const auto put = [&](const Fixture *fxi, int at) {
        types->append({ fxi->id(), def, fxMode, channels, quint32(at / UNIVERSE_SIZE), quint32(at % UNIVERSE_SIZE),
                        QString(), QString() });
        taken.append(at);
    };
    QList<const Fixture *> others;
    for (const Fixture *fxi : std::as_const(fixtures))
    {
        const int at = int(fxi->universeAddress());
        if (fits(at))
            put(fxi, at);
        else
            others.append(fxi);
    }
    for (const Fixture *fxi : std::as_const(others))
    {
        int at = int(fxi->universeAddress()) + 1;
        while (at / UNIVERSE_SIZE < universes && fits(at) == false)
            at++;
        if (at / UNIVERSE_SIZE >= universes)
        {
            m_lastError = tr("Not enough free addresses from %1").arg(fxi->address() + 1);
            return false;
        }
        put(fxi, at);
    }
    return true;
}

QVariantMap PatchManager::changeTypes(const QList<NewType> &types)
{
    QVariantList ids;
    for (const NewType &type : types)
        ids.append(type.id);
    const auto step = record(tr("Change %n fixture(s)", "", int(ids.count())), ids, QString(), true);
    const QVariantMap done = retypeFixtures(types, [this, &types]() {
        for (const NewType &type : types)
        {
            Fixture *fxi = m_doc->fixture(type.id);
            QLCFixtureDef *def = type.def;
            QLCFixtureMode *mode = type.mode;
            if (def == nullptr && isType(fxi, def, mode, type.channels) == false)
            {
                def = fxi->genericDimmerDef(type.channels);
                mode = fxi->genericDimmerMode(def, type.channels);
            }
            applyPatch(m_doc, fxi, def, mode, type.universe, type.address);
        }
    });
    m_doc->setModified();
    m_doc->refreshChannelCapabilities();
    notifyFixtures();
    return done;
}

QString PatchManager::readdressFixtures(const QVariantList &ids, int universe, int address, int gap)
{
    QList<quint32> fixtureIds;
    for (const QVariant &v : ids)
    {
        if (m_doc->fixture(v.toUInt()) != nullptr)
            fixtureIds.append(v.toUInt());
    }
    if (fixtureIds.isEmpty())
        return QString();
    if (universe < 0 || quint32(universe) >= m_doc->inputOutputMap()->universesCount())
        return tr("Universe %1 doesn't exist").arg(universe + 1);

    // check everything first, so the operation is all or nothing
    QList<QPair<quint32, int>> plan;
    int addr = address - 1;
    for (quint32 id : fixtureIds)
    {
        int channels = int(m_doc->fixture(id)->channels());
        if (isRangeFree(universe, addr, channels, fixtureIds) == false)
            return tr("Not enough free addresses from %1").arg(address);
        plan.append(qMakePair(id, addr));
        addr += channels + qMax(0, gap);
    }

    const auto recorded = record(tr("Re-address %n fixture(s)", "", int(plan.count())), ids);
    for (const auto &step : plan)
        applyPatch(m_doc, m_doc->fixture(step.first), nullptr, nullptr, quint32(universe), quint32(step.second));

    m_doc->setModified();
    m_doc->refreshChannelCapabilities();
    notifyFixtures();
    return QString();
}

static QByteArray xmlOf(const Fixture *fxi)
{
    QByteArray xml;
    QBuffer buffer(&xml);
    buffer.open(QIODevice::WriteOnly);
    QXmlStreamWriter writer(&buffer);
    fxi->saveXML(&writer);
    return xml;
}

/** A copy of $src for $doc, through its XML: definition, mode, channel options,
 *  limits (null: it can't be read there) */
static Fixture *copyOf(const Fixture *src, Doc *doc)
{
    QXmlStreamReader reader(xmlOf(src));
    reader.readNextStartElement();
    Fixture *fxi = new Fixture(doc);
    if (fxi->loadXML(reader, doc, doc->fixtureDefCache()))
        return fxi;
    delete fxi;
    return nullptr;
}

/** The options of the channels of $to (limits, fades...): each one takes the
 *  ones of the channel of $from that $source says (none: it keeps its own) */
static void giveOptions(Fixture *from, Fixture *to, const std::function<quint32(quint32)> &source)
{
    QList<int> fixed, htp, ltp;
    for (quint32 c = 0; c < to->channels(); c++)
    {
        const quint32 its = source(c);
        Fixture *owner = its < from->channels() ? from : to;
        const int channel = int(owner == from ? its : c);
        if (owner->excludeFadeChannels().contains(channel))
            fixed.append(int(c));
        if (owner->forcedHTPChannels().contains(channel))
            htp.append(int(c));
        if (owner->forcedLTPChannels().contains(channel))
            ltp.append(int(c));
        if (owner == to)
            continue;
        to->setChannelModifier(c, from->channelModifier(its));
        to->setChannelFollowsDimmer(int(c), from->channelFollowsDimmer(int(its)));
    }
    to->setExcludeFadeChannels(fixed);
    to->setForcedHTPChannels(htp);
    to->setForcedLTPChannels(ltp);
}

static quint32 itself(quint32 channel)
{
    return channel;
}

PatchManager::Kept PatchManager::keep(quint32 id) const
{
    Fixture *fxi = m_doc->fixture(id);
    Kept kept;
    kept.id = id;
    kept.xml = xmlOf(fxi);
    if (isGenericDef(fxi->fixtureDef()))
    {
        // (a definition of its own goes when it changes: the one of its copy)
        kept.options = outside(copyOf(fxi, m_doc));
        if (fxi->isStandIn())
            kept.standIn = QStringList({ fxi->standInManufacturer(), fxi->standInModel(), fxi->standInMode() });
        // (one that stands in for another says nothing of its exceptions)
        if (kept.options != nullptr)
            kept.options->setStandIn(QString(), QString(), QString());
    }
    else
    {
        // (not through its XML: the library may have another version of it)
        kept.def = fxi->fixtureDef();
        kept.mode = fxi->fixtureMode();
    }
    if (kept.options == nullptr)
    {
        kept.options = fixtureOf(kept.def, kept.mode, int(fxi->channels()));
        giveOptions(fxi, kept.options.data(), itself);
    }
    Fixture *its = kept.options.data();
    its->setName(fxi->name());
    its->setUniverse(fxi->universe());
    its->setAddress(fxi->address());
    its->setCrossUniverse(fxi->crossUniverse());
    its->setSwapPanTilt(fxi->swapPanTilt());
    its->setProtectedFromGrandMaster(fxi->protectedFromGrandMaster());
    return kept;
}

bool PatchManager::Kept::sameType(const Kept &other) const
{
    return def == other.def && mode == other.mode && standIn == other.standIn &&
           options->channels() == other.options->channels();
}

/** Whether the limits and the inversion of $group go on $ch: of the pan and the
 *  tilt, not on a rotation or a speed of them (its stop, inverted, is its full
 *  speed), unless $fxi has nothing else */
static bool takesRange(const Fixture *fxi, const QLCChannel *ch, int group)
{
    if (ch == nullptr || ch->group() != group)
        return false;
    if ((group != QLCChannel::Pan && group != QLCChannel::Tilt) || ch->isPosition())
        return true;
    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        const QLCChannel *other = fxi->channel(c);
        if (other != nullptr && other->group() == group && other->isPosition())
            return false;
    }
    return true;
}

void PatchManager::takeOptions(const Kept &was, const std::function<quint32(quint32)> &source)
{
    Fixture *fxi = m_doc->fixture(was.id);
    Fixture *old = was.options.data();
    if (fxi == nullptr || old == nullptr)
        return;
    // (one that comes from none keeps what the engine gave it by its name)
    giveOptions(old, fxi, source);
    // (the fine channel of an axis goes the way of the other one, also when
    // the fixture it was had none: setChannelRange())
    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        const QLCChannel *ch = fxi->channel(c);
        if (ch != nullptr && ch->controlByte() == QLCChannel::LSB &&
            (ch->group() == QLCChannel::Pan || ch->group() == QLCChannel::Tilt) &&
            takesRange(fxi, ch, ch->group()) && isInverted(fxi, ch->group()))
            fxi->setChannelModifier(c, invertModifier());
    }
}

void PatchManager::putBack(const Kept &was)
{
    Fixture *old = was.options.data(), *fxi = m_doc->fixture(was.id);
    const bool comes = fxi == nullptr;
    QLCFixtureDef *def = was.def;
    QLCFixtureMode *mode = was.mode;
    if (comes == false && keep(was.id).sameType(was))
    {
        def = nullptr;
        mode = nullptr;
    }
    else if (def == nullptr)
    {
        // (its definition stays: it is the fixture's now)
        const QScopedPointer<Fixture> copy(copyOf(old, m_doc));
        if (copy == nullptr)
            return;
        def = copy->fixtureDef();
        mode = copy->fixtureMode();
    }
    if (comes)
    {
        fxi = new Fixture(m_doc);
        fxi->setFixtureDefinition(def, mode);
        fxi->setUniverse(old->universe());
        fxi->setAddress(old->address());
        fxi->setCrossUniverse(old->crossUniverse());
        fxi->setProtectedFromGrandMaster(old->protectedFromGrandMaster());
    }
    else
    {
        applyPatch(m_doc, fxi, def, mode, old->universe(), old->address());
        if (fxi->protectedFromGrandMaster() != old->protectedFromGrandMaster())
            m_doc->setFixturesProtectedFromGrandMaster({ fxi }, old->protectedFromGrandMaster());
    }
    giveOptions(old, fxi, itself);
    fxi->setSwapPanTilt(old->swapPanTilt());
    fxi->setName(old->name());
    if (was.standIn.isEmpty() == false)
        fxi->setStandIn(was.standIn.at(0), was.standIn.at(1), was.standIn.at(2));
    if (comes && m_doc->addFixture(fxi, was.id, old->crossUniverse()) == false)
        delete fxi;
}

/** $name with the next number: after the highest of $names that is the same
 *  but for its number («Par 4» -> «Par 9» with a «Par 8») */
static QString nextName(const QString &name, const QStringList &names)
{
    static const QRegularExpression numbered(QStringLiteral("^(.*?)\\s*(\\d{1,6})$"));
    const QRegularExpressionMatch own = numbered.match(name);
    const QString base = own.hasMatch() ? own.captured(1) : name;
    int last = own.hasMatch() ? own.captured(2).toInt() : 1;
    for (const QString &other : names)
    {
        const QRegularExpressionMatch match = numbered.match(other);
        if (match.hasMatch() && match.captured(1) == base)
            last = qMax(last, match.captured(2).toInt());
    }
    return base.isEmpty() ? QString::number(last + 1) : base + QLatin1Char(' ') + QString::number(last + 1);
}

QList<QPair<quint32, quint32>> PatchManager::duplicateFixtures(const QVariantList &ids, int copies, int universe,
                                                               int address)
{
    m_lastError.clear();
    QList<QPair<quint32, quint32>> made;
    QList<quint32> sources;
    for (const QVariant &v : ids)
    {
        const Fixture *fxi = m_doc->fixture(v.toUInt());
        if (fxi == nullptr || sources.contains(fxi->id()))
            continue;
        // (one across universes, of a show from QLC+)
        if (fxi->channels() > UNIVERSE_SIZE)
        {
            m_lastError = tr("A fixture of %1 channels doesn't fit in a universe").arg(fxi->channels());
            return made;
        }
        sources.append(fxi->id());
    }

    // where each one goes, before anything is made
    const int rounds = qBound(1, copies, 100);
    int uni = qMax(0, universe), free = qMax(1, address) - 1;
    QList<QPair<int, int>> spots;
    for (int i = 0; i < rounds * sources.count(); i++)
    {
        const int channels = int(m_doc->fixture(sources.at(i % sources.count()))->channels());
        while (isRangeFree(uni, free, channels, Fixture::invalidId()) == false)
        {
            if (++free + channels > UNIVERSE_SIZE)
            {
                uni++;
                free = 0;
            }
        }
        if (uni >= kMaxUniverses)
        {
            m_lastError = tr("So many copies don't fit: a show has %1 universes at most").arg(kMaxUniverses);
            return made;
        }
        spots.append({ uni, free });
        free += channels;
    }

    const auto step = record(tr("Duplicate %n fixture(s)", "", int(sources.count())));
    InputOutputMap *ioMap = m_doc->inputOutputMap();
    QStringList names;
    for (const Fixture *fxi : m_doc->fixtures())
        names.append(fxi->name());
    for (int i = 0; i < spots.count(); i++)
    {
        const quint32 id = sources.at(i % sources.count());
        const Fixture *src = m_doc->fixture(id);
        Fixture *fxi = copyOf(src, m_doc);
        if (fxi == nullptr)
            continue;
        while (quint32(spots.at(i).first) >= ioMap->universesCount())
        {
            ioMap->addUniverse();
            ioMap->startUniverses();
        }
        fxi->setUniverse(quint32(spots.at(i).first));
        fxi->setAddress(quint32(spots.at(i).second));
        fxi->setCrossUniverse(false);
        fxi->setName(nextName(src->name(), names));
        if (m_doc->addFixture(fxi) == false)
        {
            delete fxi;
            continue;
        }
        names.append(fxi->name());
        made.append({ fxi->id(), id });
    }
    if (made.isEmpty())
        return made;

    MonitorProperties *monitor = m_doc->monitorProperties();
    for (const auto &[copy, id] : std::as_const(made))
    {
        for (QHash<quint32, QString> *look : { &m_shapes, &m_icons })
            if (look->contains(id))
                look->insert(copy, look->value(id));
        if (m_aims.contains(id))
            m_aims.insert(copy, m_aims.value(id));
        if (m_effects.contains(id))
            m_effects.insert(copy, m_effects.value(id));
        if (m_effectKinds.contains(id))
            m_effectKinds.insert(copy, m_effectKinds.value(id));
    }
    placeBeside(made, int(sources.count()));
    for (const auto &[copy, id] : std::as_const(made))
        if (monitor->containsFixture(id) && monitor->containsFixture(copy))
            monitor->setFixtureRotation(copy, 0, 0, monitor->fixtureRotation(id, 0, 0));

    for (const FixtureGroup *group : m_doc->fixtureGroups())
    {
        // (one with the shape of a grid, the screen of a Colour FX, would
        // lose it)
        if (isEffectGroup(group) || group->size().height() > 1)
            continue;
        QVariantList members;
        for (quint32 id : group->fixtureList())
            members.append(id);
        const qsizetype before = members.count();
        for (const auto &[copy, id] : std::as_const(made))
            if (members.contains(QVariant(id)))
                members.append(copy);
        if (members.count() > before)
            setGroupFixtures(group->id(), members);
    }
    m_doc->setModified();
    notifyFixtures();
    emit protectionChanged();
    return made;
}

int PatchManager::importFixtures(Doc *from, QHash<quint32, quint32> *copies, bool fromOurs)
{
    QList<Fixture *> sources = from->fixtures();
    std::sort(sources.begin(), sources.end(), [](Fixture *a, Fixture *b) {
        return a->universeAddress() < b->universeAddress();
    });

    InputOutputMap *ioMap = m_doc->inputOutputMap();
    MonitorProperties *monitor = m_doc->monitorProperties();
    QHash<quint32, quint32> fixtureMap;
    // (Parte 2 · 6, w6fix: where this show's own fixtures are: a copy never
    // lands on one of them)
    QList<QPointF> before;
    for (Fixture *own : m_doc->fixtures())
    {
        if (monitor->containsFixture(own->id()))
        {
            const QVector3D p = monitor->fixturePosition(own->id(), 0, 0);
            before.append(QPointF(p.x(), p.y()));
        }
    }
    for (Fixture *src : sources)
    {
        Fixture *fxi = copyOf(src, m_doc);
        if (fxi == nullptr)
            continue;

        // a fixture across universes (in a show from QLC+) longer than one: it can't be patched here
        int channels = int(fxi->channels());
        if (channels > UNIVERSE_SIZE)
        {
            delete fxi;
            continue;
        }

        // its own address when free, else the next free one from there on in
        // the universes there are; else a new universe
        const int srcUniverse = int(src->universe());
        int universe = -1;
        int address = -1;
        for (int u = srcUniverse; u < int(ioMap->universesCount()) && address < 0; u++)
        {
            for (int a = u == srcUniverse ? int(src->address()) : 0; a + channels <= UNIVERSE_SIZE; a++)
            {
                if (isRangeFree(u, a, channels, Fixture::invalidId()))
                {
                    universe = u;
                    address = a;
                    break;
                }
            }
        }
        if (address < 0)
        {
            universe = qMax(srcUniverse, int(ioMap->universesCount()));
            address = universe == srcUniverse && int(src->address()) + channels <= UNIVERSE_SIZE ? int(src->address()) : 0;
            while (quint32(universe) >= ioMap->universesCount())
            {
                ioMap->addUniverse();
                ioMap->startUniverses();
            }
        }
        fxi->setUniverse(quint32(universe));
        fxi->setAddress(quint32(address));
        // it fits in its universe now
        fxi->setCrossUniverse(false);
        if (m_doc->addFixture(fxi) == false)
        {
            delete fxi;
            continue;
        }
        fixtureMap.insert(src->id(), fxi->id());

        if (from->monitorProperties()->containsFixture(src->id()))
        {
            monitor->setFixturePosition(fxi->id(), 0, 0, from->monitorProperties()->fixturePosition(src->id(), 0, 0));
            monitor->setFixtureRotation(fxi->id(), 0, 0, from->monitorProperties()->fixtureRotation(src->id(), 0, 0));
        }
    }

    // the fixture groups, on the new fixtures (not the ones of the colour effects)
    for (FixtureGroup *src : from->fixtureGroups())
    {
        if (isEffectGroup(src))
            continue;
        FixtureGroup *group = new FixtureGroup(m_doc);
        group->setName(src->name());
        group->setSize(src->size());
        if (m_doc->addFixtureGroup(group) == false)
        {
            delete group;
            continue;
        }
        QMap<QLCPoint, GroupHead> heads = src->headsMap();
        for (auto it = heads.cbegin(); it != heads.cend(); ++it)
            if (fixtureMap.contains(it.value().fxi))
                group->assignHead(it.key(), GroupHead(fixtureMap.value(it.value().fxi), it.value().head));
    }

    if (fixtureMap.isEmpty() == false)
    {
        // (w6fix: the copies among this show's fixtures, which stay where
        // they are; a show of QLC+ spread as at its opening)
        layoutCopies(fixtureMap.values(), before, fromOurs);
        m_doc->setModified();
        notifyFixtures();
        emit groupsChanged();
    }
    if (copies != nullptr)
        *copies = fixtureMap;
    return int(fixtureMap.count());
}

/*********************************************************************
 * Fixture groups
 *********************************************************************/

QVariantList PatchManager::groups() const
{
    // in the order given; the others (new ones) after them, as they came
    QList<FixtureGroup *> ordered = m_doc->fixtureGroups();
    std::stable_sort(ordered.begin(), ordered.end(), [this](FixtureGroup *a, FixtureGroup *b) {
        const qsizetype ia = m_groupOrder.indexOf(a->id());
        const qsizetype ib = m_groupOrder.indexOf(b->id());
        return (ia < 0 ? m_groupOrder.size() : ia) < (ib < 0 ? m_groupOrder.size() : ib);
    });

    QVariantList list;
    for (FixtureGroup *grp : std::as_const(ordered))
    {
        // the groups made for colour effects belong to them, not to the user
        if (isEffectGroup(grp))
            continue;

        QVariantList fixtures;
        for (quint32 fid : grp->fixtureList())
            fixtures.append(fid);

        QVariantMap info;
        info.insert("id", grp->id());
        info.insert("name", grp->name());
        info.insert("fixtures", fixtures);
        list.append(info);
    }
    return list;
}

bool PatchManager::isEffectGroup(const FixtureGroup *group)
{
    // (the names EffectEditor gives them: «%1 (FX)», the plan's «%1 (FX 2D)»)
    return group != nullptr && (group->name().endsWith(QLatin1String(" (FX)")) ||
                                group->name().endsWith(QLatin1String(" (FX 2D)")));
}

int PatchManager::createGroup(const QString &name, const QVariantList &fixtureIds)
{
    const auto step = record(tr("New group"));
    FixtureGroup *grp = new FixtureGroup(m_doc);
    grp->setName(name.trimmed().isEmpty() ? tr("Group %1").arg(m_doc->fixtureGroups().count() + 1)
                                          : name.trimmed());
    if (m_doc->addFixtureGroup(grp) == false)
    {
        delete grp;
        return -1;
    }

    setGroupFixtures(grp->id(), fixtureIds);
    return int(grp->id());
}

void PatchManager::deleteGroup(quint32 id)
{
    const auto step = record(tr("Delete a group"));
    if (m_doc->deleteFixtureGroup(id))
    {
        // (a new group given its ID doesn't take its place)
        m_groupOrder.removeAll(id);
        shareOrder();
        emit groupsChanged();
    }
}

void PatchManager::renameGroup(quint32 id, const QString &name)
{
    FixtureGroup *grp = m_doc->fixtureGroup(id);
    if (grp == nullptr || name.trimmed().isEmpty())
        return;

    const auto step = record(tr("Edit the group %1").arg(grp->name()));
    grp->setName(name.trimmed());
    m_doc->setModified();
    emit groupsChanged();
}

void PatchManager::setGroupFixtures(quint32 id, const QVariantList &fixtureIds)
{
    FixtureGroup *grp = m_doc->fixtureGroup(id);
    if (grp == nullptr)
        return;

    const auto step = record(tr("Edit the group %1").arg(grp->name()));
    // an RGB matrix playing on the group copies its heads in the timer
    // thread: they change while it doesn't tick (the universes claimed), and
    // the group tells the others once, after
    m_doc->inputOutputMap()->claimUniverses();
    {
        const QSignalBlocker blocker(grp);
        grp->reset();
        grp->setSize(QSize(qMax(1, int(fixtureIds.count())), 1));
        for (const QVariant &v : fixtureIds)
        {
            if (m_doc->fixture(v.toUInt()) != nullptr)
                grp->assignFixture(v.toUInt());
        }
    }
    m_doc->inputOutputMap()->releaseUniverses(false);
    grp->setSize(grp->size());

    m_doc->setModified();
    emit groupsChanged();
}

void PatchManager::setGroupOrder(const QList<quint32> &ids)
{
    if (ids == m_groupOrder)
        return;
    const auto step = record(tr("Order of the groups"));
    m_groupOrder = ids;
    shareOrder();
    m_doc->setModified();
    emit groupsChanged();
}

void PatchManager::moveGroup(int from, int to)
{
    QList<quint32> ids;
    for (const QVariant &group : groups())
        ids.append(group.toMap().value("id").toUInt());
    if (from < 0 || from >= ids.count() || to < 0 || to >= ids.count() || from == to)
        return;
    ids.move(from, to);
    setGroupOrder(ids);
}

void PatchManager::sortGroups()
{
    QList<FixtureGroup *> sorted;
    for (const QVariant &group : groups())
        sorted.append(m_doc->fixtureGroup(group.toMap().value("id").toUInt()));
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::stable_sort(sorted.begin(), sorted.end(), [&collator](FixtureGroup *a, FixtureGroup *b) {
        return collator.compare(a->name(), b->name()) < 0;
    });
    QList<quint32> ids;
    for (FixtureGroup *grp : std::as_const(sorted))
        ids.append(grp->id());
    setGroupOrder(ids);
}

/*********************************************************************
 * 2D stage plan
 *********************************************************************/

QSizeF PatchManager::stageSize() const
{
    QVector3D grid = m_doc->monitorProperties()->gridSize();
    return QSizeF(grid.x() * 1000.0, grid.y() * 1000.0);
}

void PatchManager::setStageSize(qreal width, qreal height)
{
    MonitorProperties *monitor = m_doc->monitorProperties();
    QVector3D grid = monitor->gridSize();
    grid.setX(qBound(stageMinimum(), width, stageMaximum()) / 1000.0);
    grid.setY(qBound(stageMinimum(), height, stageMaximum()) / 1000.0);
    // (the same size again changes nothing)
    if (qFuzzyCompare(grid, monitor->gridSize()))
        return;
    const auto step = record(tr("Size of the stage"), {}, "stage");
    monitor->setGridSize(grid);
    m_doc->setModified();
    emit stageSizeChanged();
}

QVariantMap PatchManager::stageRoom() const
{
    MonitorProperties *monitor = m_doc->monitorProperties();
    const QSizeF stage = stageSize();
    // the positioned fixtures, where the plan shows them (their base item)
    bool any = false;
    qreal minX = 0, maxX = 0, minY = 0, maxY = 0;
    for (Fixture *fxi : m_doc->fixtures())
    {
        if (monitor->containsFixture(fxi->id()) == false)
            continue;
        const QVector3D p = monitor->fixturePosition(fxi->id(), 0, 0);
        minX = any ? qMin(minX, qreal(p.x())) : p.x();
        maxX = any ? qMax(maxX, qreal(p.x())) : p.x();
        minY = any ? qMin(minY, qreal(p.y())) : p.y();
        maxY = any ? qMax(maxY, qreal(p.y())) : p.y();
        any = true;
    }
    QVariantMap room = { { "minimum", stageMinimum() }, { "maximum", stageMaximum() } };
    room.insert("left", any ? minX : stage.width());
    room.insert("right", any ? stage.width() - maxX : stage.width());
    room.insert("top", any ? minY : stage.height());
    room.insert("bottom", any ? stage.height() - maxY : stage.height());
    return room;
}

bool PatchManager::resizeStageSide(const QString &side, qreal deltaMm)
{
    const bool left = side == QLatin1String("left");
    const bool top = side == QLatin1String("top");
    const bool across = left || side == QLatin1String("right");
    if ((across == false && top == false && side != QLatin1String("bottom")) ||
        qIsFinite(deltaMm) == false || qFuzzyIsNull(deltaMm))
        return false;

    // (the stage is kept in metres, a float: half a millimetre of slack.
    // Each way: a stage past the largest, from QLC+ or a file written by
    // hand, still shrinks back towards it)
    const QSizeF stage = stageSize();
    const qreal size = (across ? stage.width() : stage.height()) + deltaMm;
    if ((deltaMm > 0 && size > stageMaximum() + 0.5) || (deltaMm < 0 && size < stageMinimum() - 0.5))
        return false;
    // shrinking: no positioned fixture in the strip that goes, nor on its
    // inner edge (the new side of the stage)
    if (deltaMm < 0 && stageRoom().value(side).toDouble() <= -deltaMm)
        return false;

    const auto step = record(tr("Size of the stage"), {}, "stage " + side);
    // on the left or at the top, everything on the plan moves with the
    // stage: each fixture with its heads and linked items, and the items of
    // QLC+'s 3D view (its rotation, gel colour... stay as they are)
    MonitorProperties *monitor = m_doc->monitorProperties();
    const bool shifts = left || top;
    const QVector3D shift(left ? float(deltaMm) : 0.0f, top ? float(deltaMm) : 0.0f, 0.0f);
    if (shifts)
    {
        const QList<quint32> items = monitor->fixtureItemsID();
        for (quint32 fid : items)
        {
            FixturePreviewItem item = monitor->fixtureProperties(fid);
            item.m_baseItem.m_position += shift;
            for (auto it = item.m_subItems.begin(); it != item.m_subItems.end(); ++it)
                it->m_position += shift;
            monitor->setFixtureProperties(fid, item);
        }
        const QList<quint32> generic = monitor->genericItemsID();
        for (quint32 itemID : generic)
            monitor->setItemPosition(itemID, monitor->itemPosition(itemID) + shift);
    }

    QVector3D grid = monitor->gridSize();
    if (across)
        grid.setX(float(size / 1000.0));
    else
        grid.setY(float(size / 1000.0));
    monitor->setGridSize(grid);
    m_doc->setModified();
    emit stageSizeChanged();
    if (shifts)
    {
        // the point Follow aims at moves too; the heads aim where they did
        emit stageShifted(shift.x(), shift.y());
        m_shiftingStage = true;
        notifyFixtures();
        m_shiftingStage = false;
    }
    return true;
}

void PatchManager::setFixturePosition(quint32 id, qreal x, qreal y)
{
    if (m_doc->fixture(id) == nullptr)
        return;

    const auto step = record(tr("Move %n fixture(s)", "", 1));
    QSizeF stage = stageSize();
    x = qBound(0.0, x, stage.width());
    y = qBound(0.0, y, stage.height());
    m_doc->monitorProperties()->setFixturePosition(id, 0, 0, QVector3D(float(x), float(y), 0));
    m_doc->setModified();
    notifyFixtures();
}

void PatchManager::autoLayout(bool all)
{
    const auto step = all ? record(tr("Auto arrange")) : nullptr;
    autoLayoutPlaced(all);
}

QList<quint32> PatchManager::autoLayoutPlaced(bool all, bool sharedSpots)
{
    MonitorProperties *monitor = m_doc->monitorProperties();

    // A fixture counts as placed when it has a spot on the plan.
    // Parte 2 · 6: two on one spot stay there (put so by hand: a pair hung
    // together); only a show without our plan, from QLC+ ($sharedSpots),
    // spreads them: those often have every fixture on the same spot. (w6fix:
    // and only there the origin is no place: in a show of this program a
    // fixture dragged to the corner of the plan is at (0, 0), and stays)
    QHash<QPair<int, int>, int> spots;
    for (Fixture *fxi : m_doc->fixtures())
    {
        if (monitor->containsFixture(fxi->id()))
        {
            QVector3D p = monitor->fixturePosition(fxi->id(), 0, 0);
            spots[qMakePair(qRound(p.x()), qRound(p.y()))]++;
        }
    }
    auto isPlaced = [&](Fixture *fxi) {
        if (monitor->containsFixture(fxi->id()) == false)
            return false;
        QVector3D p = monitor->fixturePosition(fxi->id(), 0, 0);
        QPair<int, int> spot = qMakePair(qRound(p.x()), qRound(p.y()));
        return sharedSpots == false || (spot != qMakePair(0, 0) && spots.value(spot) == 1);
    };

    QSet<quint32> placed;
    if (all == false)
    {
        for (Fixture *fxi : m_doc->fixtures())
        {
            if (isPlaced(fxi))
                placed.insert(fxi->id());
        }
    }
    return placeOnGrid(placed);
}

QList<quint32> PatchManager::layoutCopies(const QList<quint32> &copies, const QList<QPointF> &before, bool fromOurs)
{
    // (Parte 2 · 6, w6fix) the copies of an import, laid out among this
    // show's fixtures, which never move: a copy keeps the spot of the other
    // show unless it has none, it falls on a fixture this show had there
    // (two plans laid out on the same grid: never one on top of the other),
    // or, from a show of QLC+ ($fromOurs false), it is at the origin or
    // shares its spot with another copy (often all of them on one). Copies
    // of a show of this program that share one spot among themselves keep
    // it (a pair hung together there)
    static const qreal sameSpotMm = 50.0;   // the «mismo punto» of the check: 5 cm
    MonitorProperties *monitor = m_doc->monitorProperties();
    const QSet<quint32> copied(copies.cbegin(), copies.cend());
    QHash<QPair<int, int>, int> spots;
    for (quint32 id : copies)
    {
        if (monitor->containsFixture(id))
        {
            const QVector3D p = monitor->fixturePosition(id, 0, 0);
            spots[qMakePair(qRound(p.x()), qRound(p.y()))]++;
        }
    }
    QSet<quint32> placed;
    for (Fixture *fxi : m_doc->fixtures())
    {
        if (monitor->containsFixture(fxi->id()) == false)
            continue;
        if (copied.contains(fxi->id()) == false)
        {
            placed.insert(fxi->id());
            continue;
        }
        const QVector3D p = monitor->fixturePosition(fxi->id(), 0, 0);
        const QPair<int, int> spot = qMakePair(qRound(p.x()), qRound(p.y()));
        if (fromOurs == false && (spot == qMakePair(0, 0) || spots.value(spot) > 1))
            continue;
        bool onOwn = false;
        for (const QPointF &own : before)
            onOwn = onOwn || QLineF(own, QPointF(p.x(), p.y())).length() < sameSpotMm;
        if (onOwn)
            continue;
        placed.insert(fxi->id());
    }
    return placeOnGrid(placed);
}

QList<quint32> PatchManager::placeOnGrid(const QSet<quint32> &placed)
{
    MonitorProperties *monitor = m_doc->monitorProperties();
    QSizeF stage = stageSize();
    int perRow = qMax(1, int((stage.width() - AUTO_LAYOUT_STEP / 2) / AUTO_LAYOUT_STEP));

    // fixtures are laid out in patch order, after the ones already placed
    QList<Fixture *> fixtures = m_doc->fixtures();
    std::sort(fixtures.begin(), fixtures.end(), [](Fixture *a, Fixture *b) {
        return a->universeAddress() < b->universeAddress();
    });

    // the others go to the first slots of the grid away from the ones placed
    // (after a fixture is deleted, its slot is free, not the next one)
    QList<QPointF> taken;
    for (Fixture *fxi : fixtures)
    {
        if (placed.contains(fxi->id()))
        {
            QVector3D p = monitor->fixturePosition(fxi->id(), 0, 0);
            taken.append(QPointF(p.x(), p.y()));
        }
    }
    auto isFree = [&taken](const QPointF &spot) {
        for (const QPointF &p : std::as_const(taken))
        {
            if (qAbs(p.x() - spot.x()) < AUTO_LAYOUT_STEP / 2 && qAbs(p.y() - spot.y()) < AUTO_LAYOUT_STEP / 2)
                return false;
        }
        return true;
    };

    int slot = 0;
    QList<quint32> laidOut;
    for (Fixture *fxi : fixtures)
    {
        if (placed.contains(fxi->id()))
            continue;

        QPointF spot;
        while (true)
        {
            qreal x = AUTO_LAYOUT_STEP / 2 + (slot % perRow) * AUTO_LAYOUT_STEP;
            qreal y = AUTO_LAYOUT_STEP / 2 + (slot / perRow) * AUTO_LAYOUT_STEP;
            slot++;
            spot = QPointF(x, qMin(y, stage.height()));
            // past the end of the stage: its last row, taken or not
            if (y > stage.height() || isFree(spot))
                break;
        }
        monitor->setFixturePosition(fxi->id(), 0, 0, QVector3D(float(spot.x()), float(spot.y()), 0));
        taken.append(spot);
        laidOut.append(fxi->id());
    }

    if (laidOut.isEmpty() == false)
    {
        m_doc->setModified();
        notifyFixtures();
    }
    std::sort(laidOut.begin(), laidOut.end());
    return laidOut;
}

/*********************************************************************
 * Parte 2 · 6: the plan as the check of the setup reads it
 *********************************************************************/

QList<QList<quint32>> PatchManager::fixturesOnSameSpot(qreal mm) const
{
    QList<QList<quint32>> groups;
    if (mm <= 0)
        return groups;
    MonitorProperties *monitor = m_doc->monitorProperties();
    struct Spot
    {
        quint32 id;
        QVector3D at;
    };
    QList<Spot> spots;
    QHash<QPair<qint64, qint64>, QList<int>> cells;
    auto cellOf = [mm](const QVector3D &p) {
        return qMakePair(qint64(std::floor(p.x() / mm)), qint64(std::floor(p.y() / mm)));
    };
    QList<Fixture *> fixtures = m_doc->fixtures();
    std::sort(fixtures.begin(), fixtures.end(), [](const Fixture *a, const Fixture *b) { return a->id() < b->id(); });
    for (const Fixture *fxi : std::as_const(fixtures))
    {
        if (monitor->containsFixture(fxi->id()) == false)
            continue;
        // (a matrix or a bar by its base item: its pixels are 100 mm apart;
        // one hung over another isn't on its spot)
        const QVector3D p = monitor->fixturePosition(fxi->id(), 0, 0);
        const Spot spot { fxi->id(), QVector3D(p.x(), p.y(), float(heightOf(fxi->id()))) };
        cells[cellOf(spot.at)].append(int(spots.size()));
        spots.append(spot);
    }

    // the ones closer than $mm, one group for a chain of them (A near B, B
    // near C): the cell of each one and the 8 around it
    QList<int> parent(spots.size());
    for (int i = 0; i < parent.size(); i++)
        parent[i] = i;
    std::function<int(int)> root = [&parent, &root](int i) {
        return parent[i] == i ? i : (parent[i] = root(parent[i]));
    };
    for (int i = 0; i < spots.size(); i++)
    {
        const QPair<qint64, qint64> cell = cellOf(spots.at(i).at);
        for (qint64 dx = -1; dx <= 1; dx++)
        {
            for (qint64 dy = -1; dy <= 1; dy++)
            {
                const auto nearby = cells.constFind(qMakePair(cell.first + dx, cell.second + dy));
                if (nearby == cells.constEnd())
                    continue;
                for (int j : *nearby)
                {
                    if (j <= i)
                        continue;
                    if ((spots.at(i).at - spots.at(j).at).length() < mm)
                        parent[root(j)] = root(i);
                }
            }
        }
    }
    QMap<int, QList<quint32>> byRoot;
    for (int i = 0; i < spots.size(); i++)
        byRoot[root(i)].append(spots.at(i).id);
    for (QList<quint32> &ids : byRoot)
    {
        if (ids.size() < 2)
            continue;
        std::sort(ids.begin(), ids.end());
        groups.append(ids);
    }
    std::sort(groups.begin(), groups.end(), [](const QList<quint32> &a, const QList<quint32> &b) {
        return a.first() < b.first();
    });
    return groups;
}

QList<quint32> PatchManager::fixturesOutsideStage() const
{
    QList<quint32> ids;
    MonitorProperties *monitor = m_doc->monitorProperties();
    const QSizeF stage = stageSize();
    // (half a millimetre of slack: the stage is kept in metres, a float)
    const qreal slack = 0.5;
    for (const Fixture *fxi : m_doc->fixtures())
    {
        if (monitor->containsFixture(fxi->id()) == false)
            continue;
        const QVector3D p = monitor->fixturePosition(fxi->id(), 0, 0);
        if (p.x() < -slack || p.y() < -slack || p.x() > stage.width() + slack || p.y() > stage.height() + slack)
            ids.append(fxi->id());
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

bool PatchManager::growStageToFixtures(QString *error)
{
    const QSizeF stage = stageSize();
    const QVariantMap room = stageRoom();
    // each side just enough for the ones outside it, in whole metres
    auto needed = [&room](const char *side) {
        const qreal free = room.value(side).toDouble();
        return free < -0.5 ? std::ceil(-free / 1000.0) * 1000.0 : 0.0;
    };
    const qreal left = needed("left"), right = needed("right");
    const qreal top = needed("top"), bottom = needed("bottom");
    if (left + right + top + bottom <= 0)
        return true;
    if (stage.width() + left + right > stageMaximum() + 0.5 || stage.height() + top + bottom > stageMaximum() + 0.5)
    {
        if (error != nullptr)
            *error = tr("The stage would be larger than %1 m: move those fixtures onto it instead")
                         .arg(int(stageMaximum() / 1000.0));
        return false;
    }
    const auto step = record(tr("Size of the stage"));
    // (the left and the back move everything with them: the fixtures keep
    // their place on the real stage)
    bool done = true;
    if (left > 0)
        done = resizeStageSide(QStringLiteral("left"), left) && done;
    if (right > 0)
        done = resizeStageSide(QStringLiteral("right"), right) && done;
    if (top > 0)
        done = resizeStageSide(QStringLiteral("top"), top) && done;
    if (bottom > 0)
        done = resizeStageSide(QStringLiteral("bottom"), bottom) && done;
    if (done == false && error != nullptr)
        *error = tr("The stage couldn't grow on every side");
    return done;
}

/*********************************************************************
 * Pan/tilt invert, identify
 *********************************************************************/

ChannelModifier *PatchManager::invertModifier() const
{
    ChannelModifier *mod = m_doc->modifiersCache()->modifier("Invert");
    if (mod == nullptr)
    {
        mod = new ChannelModifier();
        mod->setName("Invert");
        mod->setType(ChannelModifier::SystemTemplate);
        mod->setModifierMap(QList<QPair<uchar, uchar>>() << qMakePair(uchar(0), uchar(255))
                                                         << qMakePair(uchar(255), uchar(0)));
        m_doc->modifiersCache()->addModifier(mod);
    }
    return mod;
}

QPair<int, int> PatchManager::channelRange(Fixture *fxi, int group, int colour) const
{
    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        const QLCChannel *ch = fxi->channel(c);
        if (takesRange(fxi, ch, group) == false || ch->controlByte() != QLCChannel::MSB ||
            (colour >= 0 && ch->colour() != colour))
            continue;
        ChannelModifier *mod = fxi->channelModifier(c);
        if (mod == nullptr)
            return qMakePair(0, 255);
        return qMakePair(int(mod->getValue(0)), int(mod->getValue(255)));
    }
    return qMakePair(0, 255);
}

void PatchManager::setChannelRange(Fixture *fxi, int group, int from, int to, int colour)
{
    // the coarse channel gets the range, the fine one only follows the direction
    ChannelModifier *coarse = nullptr;
    if (from == 255 && to == 0)
        coarse = invertModifier();
    else if (from != 0 || to != 255)
        coarse = m_doc->modifiersCache()->modifier(QLCModifiersCache::rangeModifierName(from, to));
    ChannelModifier *fine = from > to ? invertModifier() : nullptr;

    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        const QLCChannel *ch = fxi->channel(c);
        if (ch == nullptr || ch->group() != group || (colour >= 0 && ch->colour() != colour))
            continue;
        // (a rotation inverted by an earlier version: none again)
        fxi->setChannelModifier(c, takesRange(fxi, ch, group) == false ? nullptr
                                   : ch->controlByte() == QLCChannel::MSB ? coarse : fine);
    }
}

bool PatchManager::isInverted(Fixture *fxi, int group) const
{
    QPair<int, int> range = channelRange(fxi, group);
    return range.first > range.second;
}

void PatchManager::setInverted(const QVariantList &ids, const QString &axis, bool inverted)
{
    setLimits(ids, QVariantMap({ { axis == "tilt" ? "invertTilt" : "invertPan", inverted } }));
}

/*********************************************************************
 * Limits and channel options
 *********************************************************************/

// the group of a channel, in the language of the app
static QString groupName(int group)
{
    switch (group)
    {
        case QLCChannel::Intensity: return PatchManager::tr("Intensity");
        case QLCChannel::Colour: return PatchManager::tr("Colour");
        case QLCChannel::Gobo: return PatchManager::tr("Gobo");
        case QLCChannel::Speed: return PatchManager::tr("Speed");
        case QLCChannel::Pan: return PatchManager::tr("Pan");
        case QLCChannel::Tilt: return PatchManager::tr("Tilt");
        case QLCChannel::Shutter: return PatchManager::tr("Shutter");
        case QLCChannel::Prism: return PatchManager::tr("Prism");
        case QLCChannel::Beam: return PatchManager::tr("Beam");
        case QLCChannel::Effect: return PatchManager::tr("Effect");
        case QLCChannel::Maintenance: return PatchManager::tr("Maintenance");
        default: return PatchManager::tr("Nothing");
    }
}

QVariantMap PatchManager::fixtureOptions(quint32 id) const
{
    QVariantMap info;
    Fixture *fxi = m_doc->fixture(id);
    if (fxi == nullptr)
        return info;

    bool hasDimmer = false, hasPan = false, hasTilt = false;
    QVariantList channels;
    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        const QLCChannel *ch = fxi->channel(c);
        if (ch == nullptr)
            continue;
        hasDimmer |= ch->group() == QLCChannel::Intensity && ch->colour() == QLCChannel::NoColour;
        hasPan |= ch->group() == QLCChannel::Pan;
        hasTilt |= ch->group() == QLCChannel::Tilt;

        QVariantMap channel;
        channel.insert("index", c);
        channel.insert("name", ch->name());
        channel.insert("group", QLCChannel::groupToString(ch->group()));
        channel.insert("groupName", groupName(ch->group()));
        channel.insert("canFade", fxi->channelCanFade(int(c)));
        channel.insert("dimmer", fxi->channelFollowsDimmer(int(c)));
        channels.append(channel);
    }

    auto percent = [](int value) { return qRound(value * 100.0 / 255.0); };
    QPair<int, int> dimmer = channelRange(fxi, QLCChannel::Intensity, QLCChannel::NoColour);
    QPair<int, int> pan = channelRange(fxi, QLCChannel::Pan);
    QPair<int, int> tilt = channelRange(fxi, QLCChannel::Tilt);

    info.insert("id", id);
    info.insert("name", fxi->name());
    info.insert("hasDimmer", hasDimmer);
    info.insert("hasPan", hasPan);
    info.insert("hasTilt", hasTilt);
    info.insert("dimmerMin", percent(qMin(dimmer.first, dimmer.second)));
    info.insert("dimmerMax", percent(qMax(dimmer.first, dimmer.second)));
    info.insert("panMin", percent(qMin(pan.first, pan.second)));
    info.insert("panMax", percent(qMax(pan.first, pan.second)));
    info.insert("tiltMin", percent(qMin(tilt.first, tilt.second)));
    info.insert("tiltMax", percent(qMax(tilt.first, tilt.second)));
    info.insert("invertPan", pan.first > pan.second);
    info.insert("invertTilt", tilt.first > tilt.second);
    info.insert("swapPanTilt", fxi->swapPanTilt());
    info.insert("gmProtected", fxi->protectedFromGrandMaster());
    info.insert("channels", channels);
    return info;
}

QVariantMap PatchManager::selectionOptions(const QVariantList &ids) const
{
    // a dimmer first in a selection with moving heads: their pan and tilt
    // are shown all the same, with the values of the first head
    QVariantMap info;
    bool dimmer = false, pan = false, tilt = false, both = false;
    // protected from the grand master: all of them, or some (mixed).
    // DMX Total Control: the inverted pan and tilt too, of the ones that have them
    int count = 0, gmProtected = 0, pans = 0, panInverted = 0, tilts = 0, tiltInverted = 0;
    for (const QVariant &v : ids)
    {
        const QVariantMap options = fixtureOptions(v.toUInt());
        if (options.isEmpty())
            continue;
        if (info.isEmpty())
            info = options;
        count++;
        gmProtected += options.value("gmProtected").toBool() ? 1 : 0;
        if (options.value("hasPan").toBool())
        {
            pans++;
            panInverted += options.value("invertPan").toBool() ? 1 : 0;
        }
        if (options.value("hasTilt").toBool())
        {
            tilts++;
            tiltInverted += options.value("invertTilt").toBool() ? 1 : 0;
        }
        auto take = [&](bool &taken, const char *has, const QStringList &keys) {
            if (taken || options.value(has).toBool() == false)
                return;
            taken = true;
            info.insert(has, true);
            for (const QString &key : keys)
                info.insert(key, options.value(key));
        };
        take(dimmer, "hasDimmer", { "dimmerMin", "dimmerMax" });
        take(pan, "hasPan", { "panMin", "panMax", "invertPan" });
        take(tilt, "hasTilt", { "tiltMin", "tiltMax", "invertTilt" });
        if (both == false && options.value("hasPan").toBool() && options.value("hasTilt").toBool())
        {
            both = true;
            info.insert("swapPanTilt", options.value("swapPanTilt"));
        }
    }
    if (count > 0)
    {
        info.insert("gmProtected", gmProtected == count);
        info.insert("gmProtectedMixed", gmProtected > 0 && gmProtected < count);
        // (as the buttons of the toolbar: on when all of them are)
        info.insert("invertPan", pans > 0 && panInverted == pans);
        info.insert("invertPanMixed", panInverted > 0 && panInverted < pans);
        info.insert("invertTilt", tilts > 0 && tiltInverted == tilts);
        info.insert("invertTiltMixed", tiltInverted > 0 && tiltInverted < tilts);
    }
    return info;
}

void PatchManager::setLimits(const QVariantList &ids, const QVariantMap &limits)
{
    auto value = [](const QVariant &percent) { return qBound(0, qRound(percent.toDouble() * 255.0 / 100.0), 255); };

    const auto step = record(tr("Options of %n fixture(s)", "", int(ids.count())), ids,
                             "limits " + QStringList(limits.keys()).join(QLatin1Char(' ')));
    for (const QVariant &v : ids)
    {
        Fixture *fxi = m_doc->fixture(v.toUInt());
        // (Parte 2 · 1: never on a stand-in of several channels: its limits
        // are the show's, by channel number, for the channels of its
        // definition; its generic channels would put a dimmer range on all)
        if (fxi == nullptr || fxi->isDarkOnly())
            continue;
        QVariantMap options = fixtureOptions(fxi->id());

        // what is not given stays exactly as it is
        auto apply = [&](int group, int colour, const QString &key, const QString &invertKey) {
            QPair<int, int> range = channelRange(fxi, group, colour);
            int lo = qMin(range.first, range.second), hi = qMax(range.first, range.second);
            bool inverted = range.first > range.second;
            if (limits.contains(key + "Min"))
                lo = value(limits.value(key + "Min"));
            if (limits.contains(key + "Max"))
                hi = value(limits.value(key + "Max"));
            if (invertKey.isEmpty() == false && limits.contains(invertKey))
                inverted = limits.value(invertKey).toBool();
            if (lo > hi)
                std::swap(lo, hi);
            setChannelRange(fxi, group, inverted ? hi : lo, inverted ? lo : hi, colour);
        };
        if (options.value("hasDimmer").toBool())
            apply(QLCChannel::Intensity, QLCChannel::NoColour, "dimmer", QString());
        if (options.value("hasPan").toBool())
            apply(QLCChannel::Pan, -1, "pan", "invertPan");
        if (options.value("hasTilt").toBool())
            apply(QLCChannel::Tilt, -1, "tilt", "invertTilt");
        if (limits.contains("swapPanTilt"))
            fxi->setSwapPanTilt(limits.value("swapPanTilt").toBool() &&
                                options.value("hasPan").toBool() && options.value("hasTilt").toBool());

        // the universe applies the modifiers and the swap: give it the new ones
        m_doc->updateFixtureChannelCapabilities(fxi->id(), fxi->forcedHTPChannels(), fxi->forcedLTPChannels());
    }
    m_doc->setModified();
    notifyFixtures();
}

void PatchManager::setChannelOptions(quint32 id, int channel, bool canFade, bool followsDimmer)
{
    Fixture *fxi = m_doc->fixture(id);
    // (Parte 2 · 1: nor on a stand-in of several channels: its options are
    // the show's for the channels of its definition, kept by number)
    if (fxi == nullptr || channel < 0 || quint32(channel) >= fxi->channels() || fxi->isDarkOnly())
        return;

    const auto step = record(tr("Options of %n fixture(s)", "", 1), { id }, "channel " + QString::number(channel));
    fxi->setChannelCanFade(channel, canFade);
    fxi->setChannelFollowsDimmer(channel, followsDimmer);
    m_doc->updateFixtureChannelCapabilities(fxi->id(), fxi->forcedHTPChannels(), fxi->forcedLTPChannels());
    m_doc->setModified();
    notifyFixtures();
}

void PatchManager::setProtectedFromGrandMaster(const QVariantList &ids, bool protect)
{
    QList<Fixture *> changed;
    for (const QVariant &v : ids)
    {
        Fixture *fxi = m_doc->fixture(v.toUInt());
        if (fxi != nullptr && fxi->protectedFromGrandMaster() != protect && changed.contains(fxi) == false)
            changed.append(fxi);
    }
    if (changed.isEmpty())
        return;
    const auto step = record(tr("Options of %n fixture(s)", "", int(changed.count())), ids);
    // the universes know it at once, between two frames: what plays goes up
    // or down from the next one
    m_doc->setFixturesProtectedFromGrandMaster(changed, protect);
    m_doc->setModified();
    notifyFixtures();
}

QVariantList PatchManager::identified() const
{
    QVariantList list;
    for (quint32 id : m_identified)
        list.append(id);
    return list;
}

bool PatchManager::isIdentified(quint32 id) const
{
    return m_identified.contains(id);
}

int PatchManager::identify(const QVariantList &ids)
{
    QList<quint32> list;
    // DMX Total Control: the protected special effects left out (their
    // intensity is what fires them)
    QList<quint32> leftOut;
    for (const QVariant &v : ids)
    {
        const quint32 id = v.toUInt();
        // (Parte 2 · 1: nor a stand-in of several channels: what they do is
        // unknown, Fixture::isDarkOnly)
        if (m_doc->fixture(id) == nullptr || m_doc->fixture(id)->isDarkOnly() || list.contains(id) ||
            leftOut.contains(id))
            continue;
        if (isProtected(id))
            leftOut.append(id);
        else
            list.append(id);
    }
    if (list == m_identified)
        return int(leftOut.count());

    m_identified = list;
    m_identifySource->unsetAll();
    m_blinkOn = true;
    writeIdentify();

    if (m_identified.isEmpty())
        m_blinkTimer->stop();
    else
        m_blinkTimer->start();
    emit identifiedChanged();
    return int(leftOut.count());
}

int PatchManager::toggleIdentify(quint32 id)
{
    QVariantList ids = identified();
    if (m_identified.contains(id))
        ids.removeAll(id);
    else
        ids.append(id);
    return identify(ids);
}

void PatchManager::stopIdentify()
{
    identify(QVariantList());
}

void PatchManager::slotDocCleared()
{
    stopIdentify();
    m_numbers.clear();
    m_shapes.clear();
    m_icons.clear();
    m_importIcons.clear();
    m_aims.clear();
    m_importIds.clear();
    m_groupOrder.clear();
    shareOrder();
    // (told always: clearPlan() may have forgotten them already)
    m_effects.clear();
    m_effectKinds.clear();
    emit protectionChanged();
}

void PatchManager::slotFixtureRemoved()
{
    QVariantList ids;
    for (quint32 id : std::as_const(m_identified))
        if (m_doc->fixture(id) != nullptr)
            ids.append(id);
    identify(ids);

    // the selections forget it too
    bool changed = false;
    for (int i = m_selections.count() - 1; i >= 0; i--)
    {
        Selection &sel = m_selections[i];
        int before = sel.fixtures.count();
        sel.fixtures.erase(std::remove_if(sel.fixtures.begin(), sel.fixtures.end(),
                                          [this](quint32 fid) { return m_doc->fixture(fid) == nullptr; }),
                           sel.fixtures.end());
        changed |= sel.fixtures.count() != before;
        if (sel.fixtures.isEmpty())
            m_selections.removeAt(i);
    }
    if (changed)
        emit selectionsChanged();
}

void PatchManager::slotBlink()
{
    m_blinkOn = !m_blinkOn;
    writeIdentify();
}

// (the one copy: the programmer, the identify, the show stop)
using FixtureLook::capabilityValue;

void PatchManager::writeIdentify()
{
    // open white light that blinks on the intensity: easy to spot among the others
    uchar level = m_blinkOn ? 255 : 0;

    for (quint32 fid : std::as_const(m_identified))
    {
        Fixture *fxi = m_doc->fixture(fid);
        if (fxi == nullptr)
            continue;
        // DMX Total Control: never a protected special effect (identify
        // leaves them out; this is a second guard), nor a stand-in of several
        // channels (Parte 2 · 1: identify leaves them out too)
        if (isProtected(fid) || fxi->isDarkOnly())
        {
            for (quint32 c = 0; c < fxi->channels(); c++)
                m_identifySource->unset(fid, c);
            continue;
        }

        bool hasDimmer = false;
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            if (ch != nullptr && ch->group() == QLCChannel::Intensity &&
                ch->colour() == QLCChannel::NoColour && ch->controlByte() == QLCChannel::MSB)
                hasDimmer = true;
        }

        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            if (ch == nullptr || ch->controlByte() != QLCChannel::MSB)
                continue;

            if (ch->group() == QLCChannel::Intensity)
            {
                switch (ch->colour())
                {
                case QLCChannel::NoColour:
                    m_identifySource->set(fid, c, level);
                    break;
                case QLCChannel::Red: case QLCChannel::Green: case QLCChannel::Blue: case QLCChannel::White:
                    m_identifySource->set(fid, c, hasDimmer ? 255 : level);
                    break;
                case QLCChannel::Cyan: case QLCChannel::Magenta: case QLCChannel::Yellow:
                    m_identifySource->set(fid, c, 0);
                    break;
                default:
                    break;
                }
            }
            else if (ch->group() == QLCChannel::Shutter)
            {
                int open = capabilityValue(ch, QStringList() << "open" << "abierto");
                if (open >= 0)
                    m_identifySource->set(fid, c, uchar(open));
            }
        }
    }
}

/*********************************************************************
 * Fixture numbers
 *********************************************************************/

int PatchManager::fixtureNumber(quint32 id) const
{
    return m_numbers.value(id, 0);
}

int PatchManager::fixtureByNumber(int number) const
{
    for (auto it = m_numbers.cbegin(); it != m_numbers.cend(); ++it)
        if (it.value() == number && m_doc->fixture(it.key()) != nullptr)
            return int(it.key());
    return -1;
}

QString PatchManager::setFixtureNumber(quint32 id, int number)
{
    if (m_doc->fixture(id) == nullptr)
        return tr("Fixture not found");
    if (number < 1)
        return tr("The number must be 1 or more");
    int other = fixtureByNumber(number);
    if (other >= 0 && quint32(other) != id)
        return tr("Number %1 is taken by %2").arg(number).arg(m_doc->fixture(quint32(other))->name());
    if (m_numbers.value(id) == number)
        return QString();
    // (with the rest of what the Edit dialog changes)
    const auto step = record(tr("Edit %1").arg(m_doc->fixture(id)->name()), { id }, "edit");
    m_numbers.insert(id, number);
    shareOrder();
    m_doc->setModified();
    notifyFixtures();
    return QString();
}

QString PatchManager::renumberFixtures(const QVariantList &ids, int start)
{
    QList<quint32> fixtures;
    for (const QVariant &v : ids)
        if (m_doc->fixture(v.toUInt()) != nullptr && fixtures.contains(v.toUInt()) == false)
            fixtures.append(v.toUInt());
    if (fixtures.isEmpty())
        return QString();
    if (start < 1)
        return tr("The number must be 1 or more");

    // the numbers must be free, except the ones of these fixtures
    for (int i = 0; i < fixtures.count(); i++)
    {
        int other = fixtureByNumber(start + i);
        if (other >= 0 && fixtures.contains(quint32(other)) == false)
            return tr("Number %1 is taken by %2").arg(start + i).arg(m_doc->fixture(quint32(other))->name());
    }
    const auto step = record(tr("Number %n fixture(s)", "", int(fixtures.count())));
    for (int i = 0; i < fixtures.count(); i++)
        m_numbers.insert(fixtures.at(i), start + i);
    shareOrder();
    m_doc->setModified();
    notifyFixtures();
    return QString();
}

QList<quint32> PatchManager::fixturesByNumber() const
{
    QList<quint32> ids;
    for (Fixture *fxi : m_doc->fixtures())
        ids.append(fxi->id());
    std::sort(ids.begin(), ids.end(), [this](quint32 a, quint32 b) {
        return m_numbers.value(a) < m_numbers.value(b);
    });
    return ids;
}

void PatchManager::slotFixtureAdded(quint32 id)
{
    // a protected special effect by its kind (a show loading: once its
    // plan is read)
    if (deferProtection() == false && decideProtection(id))
        emit protectionChanged();

    // a new fixture takes the number after the last one
    if (m_numbers.contains(id))
        return;
    int last = 0;
    for (int n : std::as_const(m_numbers))
        last = qMax(last, n);
    m_numbers.insert(id, last + 1);
    shareOrder();
}

void PatchManager::slotFixtureGone(quint32 id)
{
    m_numbers.remove(id);
    shareOrder();
    // Doc gives its ID to the next fixture patched: not its shape nor its icon
    m_shapes.remove(id);
    m_icons.remove(id);
    m_importIcons.remove(id);
    m_importTypes.remove(id);
    m_aims.remove(id);
    m_importIds.remove(id);
    m_effectKinds.remove(id);
    if (m_effects.take(id).protect)
        emit protectionChanged();
}

/*********************************************************************
 * Selections
 *********************************************************************/

QVariantList PatchManager::selections() const
{
    QVariantList list;
    for (const Selection &sel : m_selections)
    {
        QVariantList fixtures;
        for (quint32 fid : sel.fixtures)
            fixtures.append(fid);
        QVariantMap info;
        info.insert("id", sel.id);
        info.insert("name", sel.name);
        info.insert("groupId", sel.groupId);
        info.insert("fixtures", fixtures);
        list.append(info);
    }
    return list;
}

int PatchManager::addSelection(const QString &name, quint32 groupId, const QVariantList &fixtureIds)
{
    Selection sel;
    sel.id = ++m_lastSelectionId;
    sel.groupId = groupId;
    for (const QVariant &v : fixtureIds)
    {
        if (m_doc->fixture(v.toUInt()) != nullptr && sel.fixtures.contains(v.toUInt()) == false)
            sel.fixtures.append(v.toUInt());
    }
    if (sel.fixtures.isEmpty())
        return -1;
    const auto step = record(tr("Saved selections"));
    sel.name = name.trimmed().isEmpty() ? tr("Selection %1").arg(sel.id) : name.trimmed();
    m_selections.append(sel);
    m_doc->setModified();
    emit selectionsChanged();
    return sel.id;
}

void PatchManager::renameSelection(int id, const QString &name)
{
    const auto step = record(tr("Saved selections"));
    for (Selection &sel : m_selections)
    {
        if (sel.id == id && name.trimmed().isEmpty() == false)
        {
            sel.name = name.trimmed();
            m_doc->setModified();
            emit selectionsChanged();
        }
    }
}

void PatchManager::removeSelection(int id)
{
    const auto step = record(tr("Saved selections"));
    for (int i = 0; i < m_selections.count(); i++)
    {
        if (m_selections.at(i).id == id)
        {
            m_selections.removeAt(i);
            m_doc->setModified();
            emit selectionsChanged();
            return;
        }
    }
}

QVariantList PatchManager::patternSelection(const QVariantList &fixtureIds, const QString &pattern) const
{
    QVariantList out;
    int n = fixtureIds.count();
    if (pattern == "odd" || pattern == "even")
    {
        for (int i = pattern == "odd" ? 0 : 1; i < n; i += 2)
            out.append(fixtureIds.at(i));
    }
    else if (pattern == "reverse")
    {
        for (int i = n - 1; i >= 0; i--)
            out.append(fixtureIds.at(i));
    }
    else if (pattern == "firstHalf")
    {
        out = fixtureIds.mid(0, (n + 1) / 2);
    }
    else if (pattern == "secondHalf")
    {
        out = fixtureIds.mid((n + 1) / 2);
    }
    else if (pattern == "outsideIn" || pattern == "insideOut")
    {
        // both ends first, then towards the middle (or the other way)
        for (int i = 0; i < (n + 1) / 2; i++)
        {
            out.append(fixtureIds.at(i));
            if (n - 1 - i != i)
                out.append(fixtureIds.at(n - 1 - i));
        }
        if (pattern == "insideOut")
            std::reverse(out.begin(), out.end());
    }
    else
    {
        out = fixtureIds;
    }
    return out;
}

void PatchManager::clearSelections()
{
    m_selections.clear();
    m_lastSelectionId = 0;
    emit selectionsChanged();
}

void PatchManager::slotGroupRemoved(quint32 id)
{
    int before = m_selections.count();
    m_selections.erase(std::remove_if(m_selections.begin(), m_selections.end(),
                                      [id](const Selection &sel) { return sel.groupId == id; }),
                       m_selections.end());
    if (m_selections.count() != before)
        emit selectionsChanged();
}

bool PatchManager::loadXML(QXmlStreamReader &root)
{
    if (root.name() == KXMLDTCGroupOrder)
    {
        // "3,1,2"; a group that isn't there (a damaged file) is left out
        QList<quint32> ids;
        for (const QString &part : root.readElementText().split(QLatin1Char(','), Qt::SkipEmptyParts))
        {
            bool ok = false;
            const quint32 id = part.trimmed().toUInt(&ok);
            if (ok && m_doc->fixtureGroup(id) != nullptr && ids.contains(id) == false)
                ids.append(id);
        }
        m_groupOrder = ids;
        shareOrder();
        notifyGroups();
        return true;
    }

    if (root.name() == KXMLDTCNumbers)
    {
        // the saved numbers replace the ones given while loading. A number
        // given twice or out of range (a damaged file) is not taken: the
        // fixture gets a free one
        QHash<quint32, int> saved;
        QSet<int> taken;
        while (root.readNextStartElement())
        {
            bool idOk = false, numberOk = false;
            const quint32 id = root.attributes().value("ID").toUInt(&idOk);
            const int number = root.attributes().value("Number").toInt(&numberOk);
            if (root.name() == QLatin1String("Fixture") && idOk && numberOk && m_doc->fixture(id) != nullptr &&
                number > 0 && number <= kMaxFixtureNumber && saved.contains(id) == false && taken.contains(number) == false)
            {
                saved.insert(id, number);
                taken.insert(number);
            }
            root.skipCurrentElement();
        }
        int last = 0;
        for (int n : std::as_const(taken))
            last = qMax(last, n);
        // the others keep theirs when it is free, else take the next ones, in
        // the order they had (each number once)
        for (quint32 id : fixturesByNumber())
        {
            int number = saved.value(id, 0);
            if (number == 0)
            {
                number = m_numbers.value(id, 0);
                if (number <= 0 || taken.contains(number))
                    number = last + 1;
                taken.insert(number);
            }
            last = qMax(last, number);
            m_numbers.insert(id, number);
        }
        shareOrder();
        notifyFixtures();
        return true;
    }
    if (root.name() == KXMLDTCPlan)
    {
        // how the fixtures look in the plan (shape and icon), how the moving
        // heads hang, and the table row each one was imported from
        m_shapes.clear();
        m_icons.clear();
        m_importIcons.clear();
        m_importTypes.clear();
        m_aims.clear();
        m_importIds.clear();
        const QStringList kinds = fixtureKinds();
        while (root.readNextStartElement())
        {
            const QXmlStreamAttributes attrs = root.attributes();
            // (an entry without an ID, or with one that isn't a number, is
            // left out: never fixture 0, the first one)
            bool idOk = false;
            const quint32 id = attrs.value("ID").toUInt(&idOk);
            if (root.name() == QLatin1String("Fixture") && idOk && m_doc->fixture(id) != nullptr)
            {
                QString shape = attrs.value("Shape").toString();
                if (shape == "square" || shape == "rectangle")
                    m_shapes.insert(id, shape);
                // (a kind this version doesn't know: automatic)
                const QString icon = attrs.value("Icon").toString();
                if (kinds.contains(icon))
                    m_icons.insert(id, icon);
                const QString importIcon = attrs.value("ImportIcon").toString();
                if (kinds.contains(importIcon))
                    m_importIcons.insert(id, importIcon);
                const QString importId = attrs.value("ImportId").toString().trimmed();
                if (importId.isEmpty() == false)
                    m_importIds.insert(id, importId);
                // (Parte 2 · 6: the table type a generic dimmer stands in for)
                const QString importType = attrs.value("ImportType").toString().trimmed();
                if (importType.isEmpty() == false)
                    m_importTypes.insert(id, importType);
                const AimSetup setup = AimSetup::from(attrs);
                if (setup.isDefault() == false)
                    m_aims.insert(id, setup);
                // a protected special effect (after its icon: its kind)
                readEffectAttributes(id, attrs);
            }
            root.skipCurrentElement();
        }
        // the others, by their kind (the icons are known now)
        settleProtection();
        notifyFixtures();
        return true;
    }
    if (root.name() != KXMLDTCSelections)
        return false;

    m_selections.clear();
    QList<Selection> renumbered;
    while (root.readNextStartElement())
    {
        if (root.name() == QLatin1String("Selection"))
        {
            Selection sel;
            bool idOk = false, groupOk = false;
            sel.id = root.attributes().value("ID").toInt(&idOk);
            sel.name = root.attributes().value("Name").toString();
            sel.groupId = root.attributes().value("Group").toUInt(&groupOk);
            // (what a newer version puts inside is skipped)
            for (const QString &text : root.readElementText(QXmlStreamReader::SkipChildElements).split(",", Qt::SkipEmptyParts))
            {
                bool ok = false;
                const quint32 fid = text.trimmed().toUInt(&ok);
                if (ok && m_doc->fixture(fid) != nullptr && sel.fixtures.contains(fid) == false)
                    sel.fixtures.append(fid);
            }
            // a selection of a group that isn't there goes, as when its
            // group is deleted (a group made later would get its ID)
            if (sel.fixtures.isEmpty() || groupOk == false || m_doc->fixtureGroup(sel.groupId) == nullptr)
                continue;
            if (idOk == false || sel.id <= 0 || sel.id >= INT_MAX / 2 ||
                std::any_of(m_selections.cbegin(), m_selections.cend(), [&sel](const Selection &s) { return s.id == sel.id; }))
            {
                // an ID given twice: a new one, once they are all read
                renumbered.append(sel);
                continue;
            }
            m_lastSelectionId = qMax(m_lastSelectionId, sel.id);
            m_selections.append(sel);
        }
        else
        {
            root.skipCurrentElement();
        }
    }
    for (Selection &sel : renumbered)
    {
        sel.id = ++m_lastSelectionId;
        m_selections.append(sel);
    }
    emit selectionsChanged();
    return true;
}

bool PatchManager::saveXML(QXmlStreamWriter *doc) const
{
    // the protected special effects (and the effects unprotected by hand)
    QSet<quint32> effects;
    for (Fixture *fxi : m_doc->fixtures())
    {
        if (hasEffectAttributes(fxi->id()))
            effects.insert(fxi->id());
    }
    if (m_shapes.isEmpty() == false || m_aims.isEmpty() == false || m_importIds.isEmpty() == false ||
        m_icons.isEmpty() == false || m_importIcons.isEmpty() == false || m_importTypes.isEmpty() == false ||
        effects.isEmpty() == false)
    {
        doc->writeStartElement(KXMLDTCPlan);
        // by fixture: the same show is the same file (a hash has no order)
        QSet<quint32> each(m_shapes.keyBegin(), m_shapes.keyEnd());
        for (const QHash<quint32, QString> *more : { &m_icons, &m_importIcons, &m_importIds, &m_importTypes })
            each.unite(QSet<quint32>(more->keyBegin(), more->keyEnd()));
        each.unite(QSet<quint32>(m_aims.keyBegin(), m_aims.keyEnd()));
        each.unite(effects);
        QList<quint32> ids(each.cbegin(), each.cend());
        std::sort(ids.begin(), ids.end());
        for (quint32 id : std::as_const(ids))
        {
            if (m_doc->fixture(id) == nullptr)
                continue;
            doc->writeStartElement("Fixture");
            doc->writeAttribute("ID", QString::number(id));
            if (m_shapes.contains(id))
                doc->writeAttribute("Shape", m_shapes.value(id));
            // its icon, when chosen; the one a patch import gave it
            if (m_icons.contains(id))
                doc->writeAttribute("Icon", m_icons.value(id));
            if (m_importIcons.contains(id))
                doc->writeAttribute("ImportIcon", m_importIcons.value(id));
            // the row of the table it came from (a patch import)
            if (m_importIds.contains(id))
                doc->writeAttribute("ImportId", m_importIds.value(id));
            // (Parte 2 · 6: the table type a generic dimmer stands in for)
            if (m_importTypes.contains(id))
                doc->writeAttribute("ImportType", m_importTypes.value(id));
            // how a moving head hangs, what isn't the default
            const AimSetup setup = m_aims.value(id);
            if (setup.height >= 0)
                doc->writeAttribute("Height", QString::number(setup.height));
            if (setup.standing)
                doc->writeAttribute("Mount", "Standing");
            if (setup.panRange > 0)
                doc->writeAttribute("PanRange", QString::number(setup.panRange));
            if (setup.tiltRange > 0)
                doc->writeAttribute("TiltRange", QString::number(setup.tiltRange));
            if (setup.panInverted)
                doc->writeAttribute("PanInverted", "1");
            if (setup.tiltInverted)
                doc->writeAttribute("TiltInverted", "1");
            // a protected special effect: protected or not, its times, its safety channel
            writeEffectAttributes(doc, id);
            doc->writeEndElement();
        }
        doc->writeEndElement();
    }

    if (m_selections.isEmpty() == false)
    {
        doc->writeStartElement(KXMLDTCSelections);
        for (const Selection &sel : m_selections)
        {
            QStringList fixtures;
            for (quint32 fid : sel.fixtures)
                fixtures.append(QString::number(fid));
            doc->writeStartElement("Selection");
            doc->writeAttribute("ID", QString::number(sel.id));
            doc->writeAttribute("Name", sel.name);
            doc->writeAttribute("Group", QString::number(sel.groupId));
            doc->writeCharacters(fixtures.join(","));
            doc->writeEndElement();
        }
        doc->writeEndElement();
    }

    // the order of the groups, when the user gave one
    QStringList order;
    for (quint32 id : m_groupOrder)
    {
        if (m_doc->fixtureGroup(id) != nullptr)
            order.append(QString::number(id));
    }
    if (order.isEmpty() == false)
        doc->writeTextElement(KXMLDTCGroupOrder, order.join(QLatin1Char(',')));

    if (m_numbers.isEmpty() == false)
    {
        doc->writeStartElement(KXMLDTCNumbers);
        for (quint32 id : fixturesByNumber())
        {
            doc->writeStartElement("Fixture");
            doc->writeAttribute("ID", QString::number(id));
            doc->writeAttribute("Number", QString::number(m_numbers.value(id)));
            doc->writeEndElement();
        }
        doc->writeEndElement();
    }
    return true;
}
