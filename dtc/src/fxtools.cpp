/*
  DMX Total Control
  fxtools.cpp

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
#include <QJsonArray>
#include <QSaveFile>
#include <QFile>
#include <QDir>
#include <QUuid>
#include <QDebug>
#include <QTimer>
#include <QColor>
#include <QPolygonF>
#include <QFileInfo>
#include <algorithm>
#include <climits>
#include <cmath>

#include "fxtools.h"
#include "programmer.h"
#include "appsettings.h"
#include "mastertimer.h"
#include "qlcconfig.h"
#include "qlcchannel.h"
#include "efxfixture.h"
#include "curvefx.h"
#include "qlcfile.h"
#include "fixture.h"
#include "fixturegroup.h"
#include "efx.h"
#include "doc.h"

/*********************************************************************
 * Layers
 *********************************************************************/

QVariantMap FxTools::layerToMap(const FXScene::Layer &layer)
{
    QVariantList fixtures;
    for (quint32 fid : layer.fixtures)
        fixtures.append(fid);

    return {
        { "param", layer.param },
        { "panTilt", layer.isPanTilt() },
        { "mode", layer.mode },
        { "figure", layer.figure },
        { "swing", layer.swing },
        { "swingTilt", layer.swingTilt },
        { "bpm", layer.bpm },
        { "syncBpm", layer.syncBpm },
        { "multiplier", layer.multiplier },
        { "wave", layer.wave },
        { "step", layer.step },
        { "grouping", layer.grouping },
        { "groupSize", layer.groupSize },
        { "order", layer.order },
        { "seed", layer.seed },
        { "phase", layer.phase },
        { "wait", int(layer.wait) },
        { "rotate", layer.rotate },
        { "panInvert", layer.panInvert },
        { "tiltInvert", layer.tiltInvert },
        { "reverse", layer.reverse },
        // DMX Total Control: linked, and its link group
        { "linked", layer.isLinked() },
        { "link", layer.link },
        // DMX Total Control: the level of the virtual dimmer (-1: auto)
        { "virtualBase", layer.virtualBase },
        // DMX Total Control: its pattern over the plan (FXScene::Plan)
        { "plan", layer.plan },
        { "planRepeat", layer.planRepeat },
        { "planWidth", layer.planWidth },
        { "planBounce", layer.planBounce },
        { "planFront", layer.planFront },
        { "planAngle", layer.planAngle },
        { "planX", layer.planX },
        { "planY", layer.planY },
        { "fixtures", fixtures }
    };
}

FXScene::Layer FxTools::layerFromMap(const QVariantMap &map, const FXScene::Layer &base)
{
    FXScene::Layer layer = base;
    if (map.contains("param")) layer.param = map.value("param").toString().toLower();
    if (map.contains("mode")) layer.mode = qBound(1, map.value("mode").toInt(), FXScene::ModeCount);
    if (map.contains("figure")) layer.figure = qBound(0, map.value("figure").toInt(), int(FXScene::FigureCount) - 1);
    if (map.contains("swing")) layer.swing = qBound(0, map.value("swing").toInt(), 250);
    if (map.contains("swingTilt")) layer.swingTilt = qBound(0, map.value("swingTilt").toInt(), 250);
    if (map.contains("bpm")) layer.bpm = qBound(0.0, map.value("bpm").toDouble(), 600.0);
    if (map.contains("syncBpm")) layer.syncBpm = map.value("syncBpm").toBool();
    if (map.contains("multiplier")) layer.multiplier = qBound(0.0625, map.value("multiplier").toDouble(), 16.0);
    if (map.contains("wave")) layer.wave = qMax(-1, map.value("wave").toInt());
    if (map.contains("step")) layer.step = qMax(-1, map.value("step").toInt());
    if (map.contains("grouping")) layer.grouping = qBound(0, map.value("grouping").toInt(), int(FXScene::ByGroup));
    if (map.contains("groupSize")) layer.groupSize = qMax(1, map.value("groupSize").toInt());
    if (map.contains("order")) layer.order = qBound(0, map.value("order").toInt(), int(FXScene::Apart));
    if (map.contains("seed")) layer.seed = map.value("seed").toInt();
    if (map.contains("phase")) layer.phase = ((map.value("phase").toInt() % 360) + 360) % 360;
    if (map.contains("wait")) layer.wait = uint(qMax(0, map.value("wait").toInt()));
    if (map.contains("rotate")) layer.rotate = ((map.value("rotate").toInt() % 360) + 360) % 360;
    if (map.contains("panInvert")) layer.panInvert = map.value("panInvert").toBool();
    if (map.contains("tiltInvert")) layer.tiltInvert = map.value("tiltInvert").toBool();
    if (map.contains("reverse")) layer.reverse = map.value("reverse").toBool();
    // DMX Total Control: its link group; "linked" alone (older macros), the first one
    if (map.contains("link")) layer.link = qMax(0, map.value("link").toInt());
    else if (map.contains("linked")) layer.link = map.value("linked").toBool() ? qMax(1, layer.link) : 0;
    if (map.contains("virtualBase")) layer.virtualBase = qBound(-1, map.value("virtualBase").toInt(), 255);
    if (map.contains("fixtures"))
    {
        layer.fixtures.clear();
        for (const QVariant &v : map.value("fixtures").toList())
            layer.fixtures.append(v.toUInt());
    }
    if (map.contains("plan")) layer.plan = map.value("plan").toInt();
    if (map.contains("planRepeat")) layer.planRepeat = map.value("planRepeat").toInt();
    if (map.contains("planWidth")) layer.planWidth = map.value("planWidth").toInt();
    if (map.contains("planBounce")) layer.planBounce = map.value("planBounce").toBool();
    if (map.contains("planFront")) layer.planFront = map.value("planFront").toBool();
    if (map.contains("planAngle")) layer.planAngle = map.value("planAngle").toInt();
    if (map.contains("planX")) layer.planX = map.value("planX").toInt();
    if (map.contains("planY")) layer.planY = map.value("planY").toInt();
    layer.settlePlan();
    return layer;
}

FXScene::Layer FxTools::defaultLayer(const QString &param)
{
    FXScene::Layer layer;
    layer.param = param;
    layer.bpm = 30;
    if (layer.isPanTilt())
    {
        layer.figure = FXScene::Circle;
        layer.swing = 20;
        layer.swingTilt = 20;
    }
    else
    {
        layer.mode = 1;
        layer.swing = 50;
    }
    return layer;
}

int FxTools::newLink(const QList<FXScene::Layer> &layers, int after)
{
    int last = after;
    for (const FXScene::Layer &layer : layers)
        last = qMax(last, layer.link);
    return last + 1;
}

QStringList FxTools::planKeys()
{
    return { "plan", "planRepeat", "planWidth", "planBounce", "planFront", "planAngle", "planX", "planY" };
}

QStringList FxTools::timingKeys()
{
    return QStringList({ "bpm", "syncBpm", "multiplier", "wave", "step", "grouping", "groupSize", "order", "seed", "wait" }) +
           planKeys();
}

QStringList FxTools::ownKeys()
{
    return { "mode", "figure", "swing", "swingTilt", "phase", "rotate", "panInvert", "tiltInvert", "reverse" };
}

void FxTools::setOwn(FXScene::Layer &layer, const QList<quint32> &fixtures, const QVariantMap &changes)
{
    // the values as the layer would take them
    const FXScene::Layer bounded = layerFromMap(changes, layer);
    for (quint32 fixture : fixtures)
    {
        if (layer.fixtures.contains(fixture) == false)
            continue;
        FXScene::Own &own = layer.own[fixture];
        if (changes.contains("mode")) own.mode = bounded.mode;
        if (changes.contains("figure")) own.figure = bounded.figure;
        if (changes.contains("swing")) own.swing = bounded.swing;
        if (changes.contains("swingTilt")) own.swingTilt = bounded.swingTilt;
        if (changes.contains("phase")) own.phase = bounded.phase;
        if (changes.contains("rotate")) own.rotate = bounded.rotate;
        if (changes.contains("panInvert")) own.panInvert = bounded.panInvert;
        if (changes.contains("tiltInvert")) own.tiltInvert = bounded.tiltInvert;
        if (changes.contains("reverse")) own.reverse = bounded.reverse;
    }
    layer.own = layer.tidyOwn();
}

void FxTools::clearOwn(FXScene::Layer &layer, const QStringList &keys, const QList<quint32> &fixtures)
{
    for (auto it = layer.own.begin(); it != layer.own.end(); ++it)
    {
        if (fixtures.isEmpty() == false && fixtures.contains(it.key()) == false)
            continue;
        FXScene::Own &own = it.value();
        if (keys.contains("mode")) own.mode.reset();
        if (keys.contains("figure")) own.figure.reset();
        if (keys.contains("swing")) own.swing.reset();
        if (keys.contains("swingTilt")) own.swingTilt.reset();
        if (keys.contains("phase")) own.phase.reset();
        if (keys.contains("rotate")) own.rotate.reset();
        if (keys.contains("panInvert")) own.panInvert.reset();
        if (keys.contains("tiltInvert")) own.tiltInvert.reset();
        if (keys.contains("reverse")) own.reverse.reset();
        if (keys.contains("shift")) own.shift.reset();
        if (keys.contains("delay")) own.delay.reset();
    }
    layer.own = layer.tidyOwn();
}

QStringList FxTools::offsetKeys()
{
    return { "shift", "delay" };
}

void FxTools::setOffset(FXScene::Layer &layer, const QList<quint32> &fixtures, const QString &key, int value)
{
    const bool shift = key == QLatin1String("shift");
    if (shift == false && key != QLatin1String("delay"))
        return;
    // up to 4 cycles behind, up to a minute later
    value = shift ? qBound(0, value, 1440) : qBound(0, value, 60000);
    for (quint32 fixture : fixtures)
    {
        FXScene::Own &own = layer.own[fixture];
        if (shift)
            own.shift = value;
        else
            own.delay = value;
    }
    layer.own = layer.tidyOwn();
}

void FxTools::fanOffset(FXScene::Layer &layer, const QList<quint32> &inEffectOrder, const QString &key, int last)
{
    // linear, from 0 on the first; one alone gets the value of the last
    const int n = int(inEffectOrder.count());
    for (int i = 0; i < n; i++)
        setOffset(layer, { inEffectOrder.at(i) }, key, n == 1 ? last : qRound(qreal(last) * i / (n - 1)));
}

int FxTools::ownShapeCount(const FXScene::Layer &layer)
{
    const QMap<quint32, FXScene::Own> tidy = layer.tidyOwn();
    int count = 0;
    for (const FXScene::Own &own : tidy)
        count += own.hasShape() ? 1 : 0;
    return count;
}

FXScene::Own FxTools::shapeAsOwn(const FXScene::Shape &shape)
{
    FXScene::Own own;
    own.mode = shape.mode;
    own.figure = shape.figure;
    own.swing = shape.swing;
    own.swingTilt = shape.swingTilt;
    own.phase = shape.phase;
    own.rotate = shape.rotate;
    own.panInvert = shape.panInvert;
    own.tiltInvert = shape.tiltInvert;
    own.reverse = shape.reverse;
    own.shift = shape.shift;
    own.delay = shape.delay;
    return own;
}

int FxTools::offsetCount(const FXScene::Layer &layer)
{
    const QMap<quint32, FXScene::Own> tidy = layer.tidyOwn();
    int count = 0;
    for (const FXScene::Own &own : tidy)
        count += own.hasOffset() ? 1 : 0;
    return count;
}

QVariantMap FxTools::mixedKeys(const QList<FXScene::Shape> &shapes)
{
    QVariantMap mixed;
    for (const FXScene::Shape &s : shapes)
    {
        const FXScene::Shape &first = shapes.constFirst();
        auto differs = [&mixed](const char *key, bool apart) { if (apart) mixed.insert(key, true); };
        differs("mode", s.mode != first.mode);
        differs("figure", s.figure != first.figure);
        differs("swing", s.swing != first.swing);
        differs("swingTilt", s.swingTilt != first.swingTilt);
        differs("phase", s.phase != first.phase);
        differs("rotate", s.rotate != first.rotate);
        differs("panInvert", s.panInvert != first.panInvert);
        differs("tiltInvert", s.tiltInvert != first.tiltInvert);
        differs("reverse", s.reverse != first.reverse);
    }
    return mixed;
}

QVariantMap FxTools::mixedTiming(const QList<FXScene::Layer> &layers)
{
    QVariantMap mixed;
    for (const FXScene::Layer &l : layers)
    {
        const FXScene::Layer &first = layers.constFirst();
        auto differs = [&mixed](const char *key, bool apart) { if (apart) mixed.insert(key, true); };
        differs("syncBpm", l.syncBpm != first.syncBpm);
        differs("bpm", l.syncBpm != first.syncBpm || (l.syncBpm == false && qFuzzyCompare(l.bpm + 1, first.bpm + 1) == false));
        differs("multiplier", qFuzzyCompare(l.multiplier, first.multiplier) == false);
        differs("wave", l.wave != first.wave);
        differs("step", l.step != first.step);
        differs("grouping", l.grouping != first.grouping);
        differs("groupSize", l.grouping != first.grouping ||
                             (l.grouping != FXScene::NoGrouping && l.groupSize != first.groupSize));
        differs("order", l.order != first.order);
        differs("wait", l.wait != first.wait);
        differs("plan", l.plan != first.plan);
        const bool other = l.plan != first.plan;
        const bool any = other || l.plan != FXScene::NoPlan;
        differs("planRepeat", other || (any && l.planRepeat != first.planRepeat));
        differs("planWidth", other || (any && l.planWidth != first.planWidth));
        differs("planBounce", other || (any && l.planBounce != first.planBounce));
        differs("planFront", other || (any && l.planFront != first.planFront));
        differs("planAngle", other || (any && l.planAngle != first.planAngle));
    }
    return mixed;
}

bool FxTools::showsMirror(const FXScene::Layer &layer, const QList<quint32> &order)
{
    const QList<bool> twins = FXScene::mirrorTwins(layer, order);
    if (twins.contains(true) == false)
        return false;
    // backwards alone is the mirror of its twin only on some figures: on an
    // eight it goes down while its twin goes up. And only unturned (or turned
    // 180°): it goes backwards before the turn, so at 90° it is the mirror in
    // tilt («Invert pan» goes after the turn)
    const FXScene::Shape base = layer.shape();
    auto turned = [](int degrees) { return degrees % 180 != 0; };
    for (int i = 0; i < twins.count() && i < order.count(); i++)
    {
        if (twins.at(i) == false)
            continue;
        const FXScene::Shape s = layer.shapeOf(order.at(i));
        if (s.reverse != base.reverse && s.panInvert == base.panInvert && s.tiltInvert == base.tiltInvert &&
            (FXScene::reverseMirrorsPan(s.figure) == false || turned(s.rotate) || turned(base.rotate)))
            return false;
    }
    return true;
}

QVariantList FxTools::fixtureRows(const Doc *doc, const FXScene::Layer &layer, const QList<quint32> &sceneFixtures,
                                  const QList<quint32> &selected)
{
    // the sets as FXScene::positionOf finds them (DMX Total Control: «By
    // number» by the numbers of the patch; «By group», with their groups)
    const QList<quint32> order = FXScene::orderedFixtures(layer, sceneFixtures, doc);
    int sets = 1;
    QList<quint32> setGroups;
    const QList<int> setOf = FXScene::groupSets(doc, order, layer.grouping, layer.groupSize, &sets, &setGroups);
    const QList<bool> twins = FXScene::mirrorTwins(layer, order);
    // DMX Total Control: with a pattern over the plan, by where it hangs (there
    // and back it goes by twice: no one place)
    const QList<FXScene::PlanSpot> spots = FXScene::planSpots(layer, order, FXScene::patchPlaces(doc, layer.planFront));
    const int step = layer.step < 0 ? sets : layer.step;
    const int wave = layer.wave < 0 ? sets : layer.wave;

    QVariantList rows;
    for (int i = 0; i < order.count(); i++)
    {
        const quint32 fid = order.at(i);
        const FXScene::Shape shape = layer.shapeOf(fid);
        // a mirror: the place of its twin; a mode that travels back: from the last set
        int set = i < twins.count() && twins.at(i) ? setOf.at(order.count() - 1 - i) : setOf.at(i);
        const bool back = FXScene::modeReversed(shape.mode) && layer.isPanTilt() == false;
        if (back)
            set = sets - 1 - set;
        int place = step == 0 && wave > 0 ? qRound(360.0 * (set % wave) / wave) : -1;
        if (i < spots.count())
        {
            const qreal cycles = back ? spots.at(i).back : spots.at(i).ahead;
            place = layer.planBounces() ? -1 : qRound(360.0 * (cycles - std::floor(cycles))) % 360;
        }
        const Fixture *fxi = doc != nullptr ? doc->fixture(fid) : nullptr;
        const FixtureGroup *group = doc != nullptr && setOf.at(i) < setGroups.count()
                                        ? doc->fixtureGroup(setGroups.at(setOf.at(i))) : nullptr;
        rows.append(QVariantMap({
            { "group", group != nullptr ? group->name() : QString() },
            { "id", fid },
            { "name", fxi != nullptr ? fxi->name() : QString() },
            { "selected", selected.contains(fid) },
            { "place", place },
            { "step", step > 0 ? set % step + 1 : 0 },
            { "shift", shape.shift },
            { "delay", shape.delay },
            // DMX Total Control: a dimmer FX dims its colour
            { "virtual", layer.param == QLatin1String("dimmer") && FXScene::virtualDimmerChannels(fxi).isEmpty() == false }
        }));
    }
    return rows;
}

QVariantMap FxTools::virtualDimmer(const Doc *doc, const FXScene::Layer &layer, const QList<quint32> &fixtures,
                                   const QHash<QPair<quint32, quint32>, uchar> &values)
{
    // (only a dimmer FX has one: the others don't look at the fixtures)
    if (layer.param != QLatin1String("dimmer"))
        return { { "virtualCount", 0 }, { "virtualBase", layer.virtualBase },
                 { "virtualLevel", layer.virtualBase >= 0 ? layer.virtualBase : 255 } };

    const QList<quint32> order = FXScene::orderedFixtures(layer, fixtures, doc);
    int count = 0;
    if (doc != nullptr)
    {
        for (quint32 fid : order)
            count += FXScene::virtualDimmerChannels(doc->fixture(fid)).isEmpty() ? 0 : 1;
    }
    const int level = layer.virtualBase >= 0 ? layer.virtualBase : FXScene::autoVirtualBase(doc, order, values);
    return { { "virtualCount", count }, { "virtualBase", layer.virtualBase }, { "virtualLevel", level } };
}

QVariantMap FxTools::ownToMap(const FXScene::Own &own)
{
    QVariantMap map;
    if (own.mode) map.insert("mode", *own.mode);
    if (own.figure) map.insert("figure", *own.figure);
    if (own.swing) map.insert("swing", *own.swing);
    if (own.swingTilt) map.insert("swingTilt", *own.swingTilt);
    if (own.phase) map.insert("phase", *own.phase);
    if (own.rotate) map.insert("rotate", *own.rotate);
    if (own.panInvert) map.insert("panInvert", *own.panInvert);
    if (own.tiltInvert) map.insert("tiltInvert", *own.tiltInvert);
    if (own.reverse) map.insert("reverse", *own.reverse);
    if (own.shift) map.insert("shift", *own.shift);
    if (own.delay) map.insert("delay", *own.delay);
    return map;
}

FXScene::Own FxTools::ownFromMap(const QVariantMap &map)
{
    // bounded as a layer takes them; a value that isn't a number is not there
    auto number = [&map](const char *key, int low, int high) -> std::optional<int> {
        bool ok = false;
        const int value = map.value(key).toInt(&ok);
        if (map.contains(key) == false || ok == false)
            return std::nullopt;
        return qBound(low, value, high);
    };
    auto degrees = [&number](const char *key) -> std::optional<int> {
        const std::optional<int> value = number(key, INT_MIN, INT_MAX);
        if (value.has_value() == false)
            return std::nullopt;
        return ((*value % 360) + 360) % 360;
    };
    auto flag = [&map](const char *key) -> std::optional<bool> {
        if (map.contains(key) == false)
            return std::nullopt;
        return map.value(key).toBool();
    };
    FXScene::Own own;
    own.mode = number("mode", 1, FXScene::ModeCount);
    own.figure = number("figure", 0, int(FXScene::FigureCount) - 1);
    own.swing = number("swing", 0, 250);
    own.swingTilt = number("swingTilt", 0, 250);
    own.phase = degrees("phase");
    own.rotate = degrees("rotate");
    own.panInvert = flag("panInvert");
    own.tiltInvert = flag("tiltInvert");
    own.reverse = flag("reverse");
    own.shift = number("shift", 0, 1440);
    own.delay = number("delay", 0, 60000);
    return own;
}

bool FxTools::interpolates(const QString &param)
{
    // (an unknown channel spreads too)
    static const QStringList discrete = { "colorwheel", "colormacro", "gobo", "prism", "shutter" };
    return discrete.contains(param) == false;
}

int FxTools::nearestPlace(int i, int n, int m)
{
    if (n == m)
        return qBound(0, i, qMax(0, m - 1));
    if (n <= 1 || m <= 1)
        return 0;
    return qBound(0, qRound(qreal(i) * (m - 1) / (n - 1)), m - 1);
}

/** DMX Total Control: the period (2 or 3) the $m places repeat with, two
 *  times at least, as $same(a, b) compares them; 0: none (all alike too) */
static int repeatPeriod(int m, const std::function<bool(int, int)> &same)
{
    for (int p = 2; p <= 3; p++)
    {
        if (m < 2 * p)
            continue;
        bool repeats = true;
        for (int j = p; j < m && repeats; j++)
            repeats = same(j, j % p);
        bool alike = true;
        for (int j = 1; j < p && alike; j++)
            alike = same(j, 0);
        if (repeats && alike == false)
            return p;
    }
    return 0;
}

QList<FxTools::FixtureLook> FxTools::looksFor(const QList<FixtureLook> &looks, int n)
{
    const int m = int(looks.count());
    QList<FixtureLook> row;
    if (m == 0)
        return row;

    // the shape and the slots of its nearest place: a mirror stays a mirror.
    // DMX Total Control: what repeats every 2 or 3 places repeats (every
    // other one backwards stretched into N R R N R N N R, or N N R R: a mirror)
    auto shapeAt = [&looks](int j) {
        FXScene::Own own = looks.at(j).own;
        own.shift.reset();
        own.delay.reset();
        return own;
    };
    auto shiftAt = [&looks](int j) { return looks.at(j).own.shift.value_or(0); };
    auto delayAt = [&looks](int j) { return looks.at(j).own.delay.value_or(0); };
    auto baseAt = [&looks](const QString &param, int j) { return looks.at(j).bases.value(param, -1); };
    // (what repeats is the same for all of them)
    auto repeatOf = [m](const auto &value) {
        return repeatPeriod(m, [&value](int a, int b) { return value(a) == value(b); });
    };
    const int shapeRepeat = repeatOf(shapeAt), shiftRepeat = repeatOf(shiftAt), delayRepeat = repeatOf(delayAt);
    QMap<QString, int> baseRepeats;
    for (const FixtureLook &each : looks)
        for (auto it = each.bases.cbegin(); it != each.bases.cend(); ++it)
            if (baseRepeats.contains(it.key()) == false)
                baseRepeats.insert(it.key(), repeatOf([&](int j) { return baseAt(it.key(), j); }));

    for (int i = 0; i < n; i++)
    {
        const int nearest = nearestPlace(i, n, m);
        FixtureLook look;
        look.own = shapeAt(shapeRepeat > 0 ? i % shapeRepeat : nearest);

        // the numbers in between the two places around it: a fan stays a fan
        qreal t = 0;
        if (n == m)
            t = nearest;
        else if (n > 1 && m > 1)
            t = qBound(0.0, qreal(i) * (m - 1) / (n - 1), qreal(m - 1));
        const int low = int(std::floor(t));
        const int high = qMin(m - 1, int(std::ceil(t)));
        const qreal f = t - low;
        auto between = [f](int from, int to) { return qRound(from + (to - from) * f); };
        // each base: repeated, in between (a fan), or from its nearest place (a slot)
        for (auto it = baseRepeats.cbegin(); it != baseRepeats.cend(); ++it)
        {
            const QString &param = it.key();
            int v = baseAt(param, nearest);
            if (it.value() > 0)
                v = baseAt(param, i % it.value());
            else if (interpolates(param) && baseAt(param, low) >= 0 && baseAt(param, high) >= 0)
                v = between(baseAt(param, low), baseAt(param, high));
            if (v >= 0)
                look.bases.insert(param, v);
        }
        // the shift and the delay: repeated, or in between
        auto offset = [&](const auto &value, int repeat) {
            const int v = repeat > 0 ? value(i % repeat) : between(value(low), value(high));
            return v > 0 ? std::optional<int>(v) : std::nullopt;
        };
        look.own.shift = offset(shiftAt, shiftRepeat);
        look.own.delay = offset(delayAt, delayRepeat);
        row.append(look);
    }
    return row;
}

QVariantList FxTools::modeCurve(int mode, int samples)
{
    QVariantList list;
    samples = qBound(2, samples, 1000);
    for (int i = 0; i < samples; i++)
        list.append(FXScene::modeValue(mode, qreal(i) / qreal(samples)));
    return list;
}

QVariantList FxTools::figurePath(int figure, int samples)
{
    QVariantList list;
    samples = qBound(2, samples, 1000);
    for (int i = 0; i <= samples; i++)
    {
        QPointF p = FXScene::figurePoint(figure, qreal(i) / qreal(samples));
        list.append(QVariantMap({ { "x", p.x() }, { "y", p.y() } }));
    }
    return list;
}

QList<FxTools::FixtureLook> FxTools::fixtureLooks(const Doc *doc, const FXScene::Layer &layer,
                                                  const std::function<int(quint32, quint32)> &valueOf)
{
    QList<FixtureLook> looks;
    const QMap<quint32, FXScene::Own> own = layer.tidyOwn();
    const QStringList params = layer.isPanTilt() ? QStringList({ "pan", "tilt" }) : QStringList({ layer.param });
    for (quint32 fid : layer.fixtures)
    {
        FixtureLook look;
        const Fixture *fxi = doc != nullptr ? doc->fixture(fid) : nullptr;
        for (const QString &param : params)
        {
            // (none: no fixture, or past its channels)
            const quint32 c = FXScene::channelFor(fxi, param);
            const int value = fxi != nullptr && c < fxi->channels() ? valueOf(fid, c) : -1;
            if (value >= 0)
                look.bases.insert(param, qBound(0, value, 255));
        }
        look.own = own.value(fid);
        looks.append(look);
    }
    return looks;
}

QList<FXScene::Layer> FxTools::layersByParam(const Doc *doc, const QList<FXScene::Layer> &from, bool *otherTiming)
{
    if (otherTiming != nullptr)
        *otherTiming = false;
    QList<FXScene::Layer> layers;
    for (const FXScene::Layer &layer : from)
    {
        int into = -1;
        for (int i = 0; i < layers.count() && into < 0; i++)
            if (layers.at(i).param == layer.param)
                into = i;
        if (into < 0)
        {
            layers.append(layer);
            continue;
        }
        FXScene::Layer &first = layers[into];
        if (otherTiming != nullptr)
        {
            const QVariantMap a = layerToMap(first), b = layerToMap(layer);
            for (const QString &key : timingKeys())
            {
                // (what neither of them uses doesn't count)
                const bool unused = (key == QLatin1String("bpm") && first.syncBpm && layer.syncBpm) ||
                                    (key == QLatin1String("groupSize") && first.grouping == FXScene::NoGrouping &&
                                     layer.grouping == FXScene::NoGrouping) ||
                                    (key == QLatin1String("seed") && first.isRandom() == false && layer.isRandom() == false) ||
                                    (planKeys().contains(key) && first.samePlan(layer));
                *otherTiming = *otherTiming || (unused == false && a.value(key) != b.value(key));
            }
        }
        for (quint32 fid : layer.fixtures)
        {
            if (first.fixtures.contains(fid))
                continue;
            first.own.insert(fid, shapeAsOwn(layer.shapeOf(fid)));
            first.fixtures.insert(FXScene::placeByNumber(doc, first.fixtures, fid), fid);
        }
        first.own = first.tidyOwn();
    }
    return layers;
}

namespace
{
/** DMX Total Control: one fixture of a row a layer is sampled on */
struct Sampled
{
    /** its place in the row */
    int place = 0;
    FXScene::Shape shape;
    /** -1..1 around the base (not pan/tilt), or the point of the figure */
    qreal value = 0.0;
    QPointF point;
};

/** DMX Total Control: $layer (its fixtures: the places 0.. of a row) at
 *  $cyclePos, the way FXScene::previewLayer reads a stopped scene, in the
 *  order of the effect. $hung: where each one hangs, for a pattern over the
 *  plan (none: as if they hung in that row) */
QList<Sampled> sampleRow(const FXScene::Layer &layer, qreal cyclePos, qreal bpm, const QHash<quint32, QPointF> &hung = {})
{
    QList<Sampled> row;
    const QList<quint32> order = FXScene::orderedFixtures(layer, layer.fixtures, nullptr);
    int sets = 1;
    const QList<int> setOf = FXScene::groupSets(nullptr, order, layer.grouping, layer.groupSize, &sets);
    // a mirror: the ones on the other side go with their twins
    const QList<bool> twins = FXScene::mirrorTwins(layer, order);
    const QList<FXScene::PlanSpot> spots = FXScene::planSpots(layer, order, hung);
    for (int i = 0; i < order.count(); i++)
    {
        Sampled s;
        s.place = int(order.at(i));
        s.shape = layer.shapeOf(order.at(i));
        const int set = i < twins.count() && twins.at(i) ? setOf.at(order.count() - 1 - i) : setOf.at(i);
        qreal pos = FXScene::positionOf(layer, s.shape, cyclePos, set, sets, bpm, i < spots.count() ? &spots.at(i) : nullptr);
        // a fixture with a delay waits at its base when the FX starts
        if (s.shape.delay > 0 && cyclePos < FXScene::delayCycles(layer, s.shape, bpm))
            pos = -1.0;
        if (layer.isPanTilt())
            s.point = pos < 0 ? QPointF(0, 0) : FXScene::panTiltPoint(s.shape, pos);
        else
            s.value = pos < 0 ? 0.0 : FXScene::modeValue(s.shape.mode, pos);
        row.append(s);
    }
    return row;
}

/** DMX Total Control: $layer on a row of $count fixtures (IDs 0..), each
 *  one its own way ($looks: FxTools::looksFor them) */
FXScene::Layer rowLayer(const FXScene::Layer &from, const QList<FxTools::FixtureLook> &looks, int count)
{
    FXScene::Layer layer = from;
    layer.fixtures.clear();
    layer.spread.clear();
    layer.own.clear();
    for (int j = 0; j < count; j++)
    {
        layer.fixtures.append(quint32(j));
        if (looks.isEmpty() == false)
            layer.own.insert(quint32(j), looks.at(j).own);
    }
    layer.own = layer.tidyOwn();
    return layer;
}

/** DMX Total Control: the widest swing of $layer (its fixtures' own too) */
int widestSwing(const FXScene::Layer &layer)
{
    int scale = qMax(1, layer.isPanTilt() ? qMax(layer.swing, layer.swingTilt) : layer.swing);
    for (auto it = layer.own.cbegin(); it != layer.own.cend(); ++it)
        scale = qMax(scale, qMax(it->swing.value_or(0), layer.isPanTilt() ? it->swingTilt.value_or(0) : 0));
    return scale;
}
}

QVariantList FxTools::sampleLayer(const FXScene::Layer &from, const QList<FixtureLook> &looks, int count,
                                  qreal cyclePos, qreal bpm)
{
    count = qBound(0, count, 256);
    const FXScene::Layer layer = rowLayer(from, looksFor(looks, count), count);
    const QList<Sampled> row = sampleRow(layer, cyclePos, bpm);
    // pan/tilt: -1..1 is the widest swing of its fixtures, as the previews draw it
    const int scale = widestSwing(layer);
    QVariantList list;
    for (int j = 0; j < count; j++)
        list.append(QVariant());
    for (const Sampled &s : row)
    {
        if (layer.isPanTilt())
            list[s.place] = QVariantMap({ { "fixture", s.place },
                                          { "x", s.point.x() * qreal(s.shape.swing) / qreal(scale) },
                                          { "y", s.point.y() * qreal(s.shape.swingTilt) / qreal(scale) } });
        else
            list[s.place] = QVariantMap({ { "fixture", s.place }, { "value", s.value } });
    }
    return list;
}

QString FxTools::searchFold(const QString &text)
{
    // (a letter and its accents apart, the accents out: «Círculo» is «circulo»)
    const QString decomposed = text.normalized(QString::NormalizationForm_D);
    QString folded;
    folded.reserve(decomposed.size());
    for (const QChar c : decomposed)
        if (c.category() != QChar::Mark_NonSpacing)
            folded.append(c);
    return folded.toCaseFolded().simplified();
}

/** The wave per X for an old effect spread over $degrees between the first and the last of $count */
static int waveOfSpread(int degrees, int count)
{
    if (degrees == 0)
        return 0;
    if (degrees < 0 || degrees == 360)
        return -1;
    return qMax(1, int(std::round(qreal(count) * 360.0 / qreal(degrees))));
}

/** The speed of $layer from the cycle of an old effect: in ms, or in beats
 *  x 1000 when it follows the BPM (then the layer follows it too) */
static void setLayerSpeed(FXScene::Layer &layer, const Function *function)
{
    const qreal duration = qreal(function->duration());
    if (function->tempoType() == Function::Beats && duration > 0)
    {
        // cycles per beat
        layer.syncBpm = true;
        layer.multiplier = qBound(0.01, 1000.0 / duration, 64.0);
    }
    else
    {
        layer.bpm = duration > 0 ? 60000.0 / duration : 30.0;
    }
}

/** DMX Total Control: the FX figure that draws the one of a Move FX: the
 *  FX figure at $sign times the cycle of the Move FX, $phase (cycles) on,
 *  turned $rotate degrees (the FX turn counter-clockwise). $exact: the same
 *  path */
struct EfxFigure
{
    int figure;
    int sign;
    qreal phase;
    int rotate;
    bool exact;
};

static EfxFigure efxFigure(const EFX *efx)
{
    switch (efx->algorithm())
    {
        // (-sin 2a, cos a): an eight standing, the one of the FX turned
        case EFX::Eight: return { FXScene::Eight, -1, 0.25, 90, true };
        // (cos a, cos a): a diagonal
        case EFX::Line: return { FXScene::Diagonal, 1, 0.25, 0, true };
        // a ramp along the diagonal: a back and forth on it
        case EFX::Line2: return { FXScene::Diagonal, 1, 0.75, 0, false };
        // from the top, clockwise
        case EFX::Diamond: return { FXScene::Diamond, -1, 0.5, 0, true };
        // from the top left corner, clockwise
        case EFX::Square: return { FXScene::Square, -1, 0.625, 0, true };
        case EFX::SquareChoppy: return { FXScene::Square, 1, 0.25, 0, false };
        case EFX::SquareTrue: return { FXScene::Square, -1, 0.375, 0, false };
        // a thin leaf, like a circle squeezed
        case EFX::Leaf: return { FXScene::Circle, -1, 0.0, 0, false };
        case EFX::Lissajous:
            return { FXScene::Lissajous, 1, 0.0, efx->xFrequency() < efx->yFrequency() ? 90 : 0, false };
        // (-sin a, cos a): the circle of the FX the other way round
        case EFX::Circle:
        default:
            return { FXScene::Circle, -1, 0.0, 0, true };
    }
}

static void copyCommon(const Function *from, FXScene *to)
{
    to->setName(from->name());
    // fades in beats x 1000 when it follows the BPM (first: setTempoType
    // converts the times already there)
    to->setTempoType(from->tempoType());
    to->setFadeInSpeed(from->fadeInSpeed());
    to->setFadeOutSpeed(from->fadeOutSpeed());
    to->setPriority(from->priority());
    to->setPath(from->path(true));
    to->setVisible(from->isVisible());
}

FXScene *FxTools::convert(Doc *doc, const Function *function, const QSet<quint32> &excluded, int *leftOut)
{
    // DMX Total Control: the fixtures $excluded stay out (counted in $leftOut)
    QSet<quint32> left;
    auto finish = [&](FXScene *fx, const QList<quint32> &fixtures) -> FXScene * {
        if (leftOut != nullptr)
            *leftOut = int(left.count());
        if (fixtures.isEmpty() && left.isEmpty() == false)
        {
            delete fx;
            return nullptr;
        }
        return fx;
    };
    if (leftOut != nullptr)
        *leftOut = 0;

    if (const EFX *efx = qobject_cast<const EFX *>(function))
    {
        FXScene *fx = new FXScene(doc);
        copyCommon(efx, fx);

        // (DMX Total Control: the fixtures in dimmer or RGB mode stay out: a
        // pan/tilt FX would move them, or nothing. convertNotes says so)
        QList<quint32> fixtures;
        for (EFXFixture *ef : efx->fixtures())
        {
            if (excluded.contains(ef->head().fxi))
                left.insert(ef->head().fxi);
            else if (fixtures.contains(ef->head().fxi) == false && ef->mode() == EFXFixture::PanTilt)
                fixtures.append(ef->head().fxi);
        }
        fx->setFixtures(fixtures);

        // DMX Total Control: the figure that draws its path, the same way
        // round (its circle turns the other way), from where it starts. It
        // turns clockwise, the FX the other way
        const EfxFigure figure = efxFigure(efx);
        FXScene::Layer layer = defaultLayer("pantilt");
        layer.figure = figure.figure;
        // width and height are radiuses in 0-255
        layer.swing = qBound(0, int(std::round(efx->width() * 200.0 / 255.0)), 250);
        layer.swingTilt = qBound(0, int(std::round(efx->height() * 200.0 / 255.0)), 250);
        layer.rotate = ((figure.rotate - efx->rotation()) % 360 + 360) % 360;
        setLayerSpeed(layer, efx);
        if (efx->propagationMode() != EFX::Parallel)
            layer.wave = waveOfSpread(efx->phaseSpread(), fixtures.count());
        if (efx->isSymmetric())
        {
            layer.grouping = FXScene::Mirror;
            layer.groupSize = 2;
        }
        // DMX Total Control: each fixture as the Move FX moves it. One whose
        // direction is not the one of the Move FX goes backwards (on a line,
        // half a cycle on, which is the same). Its start offset is the phase,
        // and the one of each fixture its shift: the effect puts them ahead,
        // a shift goes behind (both the other way round backwards). With
        // «Symmetric», the second half inverts its pan
        struct Placed
        {
            quint32 fixture;
            bool reverse;
            int phase;
            int shift;
            bool mirrored;
        };
        QList<Placed> placed;
        const bool line = efx->algorithm() == EFX::Line;
        for (int i = 0; i < efx->fixtures().count(); i++)
        {
            const EFXFixture *ef = efx->fixtures().at(i);
            const quint32 fid = ef->head().fxi;
            bool done = false;
            for (const Placed &p : std::as_const(placed))
                done = done || p.fixture == fid;
            if (done || fixtures.contains(fid) == false)
                continue;
            const bool back = ef->direction() != efx->direction();
            const int d = back && line == false ? -1 : 1;
            const int r = figure.sign * d;
            auto degrees = [](qreal cycles) { return ((int(std::lround(cycles * 360.0)) % 360) + 360) % 360; };
            Placed p;
            p.fixture = fid;
            p.reverse = line ? back : r < 0;
            p.phase = degrees(d * (efx->startOffset() % 360) / 360.0 + r * figure.phase);
            p.shift = degrees(-d * (ef->startOffset() % 360) / 360.0);
            p.mirrored = efx->fixtureMirrored(i);
            placed.append(p);
        }
        if (placed.isEmpty() == false)
        {
            layer.reverse = placed.first().reverse;
            layer.phase = placed.first().phase;
        }
        for (const Placed &p : std::as_const(placed))
        {
            FXScene::Own &own = layer.own[p.fixture];
            if (p.reverse != layer.reverse)
                own.reverse = p.reverse;
            if (p.phase != layer.phase)
                own.phase = p.phase;
            if (p.mirrored)
                own.panInvert = true;
            if (p.shift != 0)
                own.shift = p.shift;
        }
        layer.own = layer.tidyOwn();
        QList<FXScene::Layer> layers = { layer };

        // "Control dimmer": the heads lit on the stroke, dark on the way back,
        // each with its movement (a dimmer layer at the same speed, linked)
        if (efx->dimmerControlEnabled())
        {
            FXScene::Layer dimmer = defaultLayer("dimmer");
            dimmer.mode = 9;
            dimmer.swing = 200;
            dimmer.syncBpm = layer.syncBpm;
            dimmer.multiplier = layer.multiplier;
            dimmer.bpm = layer.bpm;
            dimmer.wave = layer.wave;
            dimmer.grouping = layer.grouping;
            dimmer.groupSize = layer.groupSize;
            dimmer.reverse = efx->direction() == Function::Backward;
            // (DMX Total Control: each dimmer with the start offset of its
            // fixture: it follows the cycle, not the direction)
            for (const EFXFixture *ef : efx->fixtures())
                if (fixtures.contains(ef->head().fxi) && ef->startOffset() % 360 != 0)
                    FxTools::setOffset(dimmer, { ef->head().fxi }, "shift", (360 - ef->startOffset() % 360) % 360);
            dimmer.link = 1;
            layers.first().link = 1;
            layers.append(dimmer);
            for (quint32 fid : fixtures)
            {
                quint32 fine = QLCChannel::invalid();
                quint32 channel = FXScene::channelFor(doc->fixture(fid), "dimmer", &fine);
                if (channel != QLCChannel::invalid())
                    fx->setValue(fid, channel, 0);
            }
        }

        // the centre of the movement is its base, unless it moves around what's below
        if (efx->isRelative() == false)
        {
            for (quint32 fid : fixtures)
            {
                Fixture *fxi = doc->fixture(fid);
                quint32 fine = QLCChannel::invalid();
                quint32 pan = FXScene::channelFor(fxi, "pan", &fine);
                if (pan != QLCChannel::invalid())
                    fx->setValue(fid, pan, uchar(qBound(0, efx->xOffset(), 255)));
                quint32 tilt = FXScene::channelFor(fxi, "tilt", &fine);
                if (tilt != QLCChannel::invalid())
                    fx->setValue(fid, tilt, uchar(qBound(0, efx->yOffset(), 255)));
            }
        }
        fx->setLayers(layers);
        return finish(fx, fixtures);
    }

    if (const CurveFX *curve = qobject_cast<const CurveFX *>(function))
    {
        FXScene *fx = new FXScene(doc);
        copyCommon(curve, fx);
        QList<quint32> fixtures;
        for (quint32 fid : curve->fixtures())
        {
            if (excluded.contains(fid))
                left.insert(fid);
            else
                fixtures.append(fid);
        }
        fx->setFixtures(fixtures);

        const int low = curve->low(), high = curve->high();
        const int span = qMax(0, high - low);
        int mode = 1;
        bool fromLow = false;
        bool random = false;
        // DMX Total Control: where the wave of the FX is when the curve starts
        int phase = 0;
        switch (curve->waveform())
        {
            // (from the low value: a quarter before the middle going up)
            case CurveFX::Triangle: mode = 19; phase = 270; break;
            case CurveFX::RampUp: mode = 16; fromLow = true; break;
            case CurveFX::RampDown: mode = 15; fromLow = true; break;
            case CurveFX::Square: mode = 7; break;
            case CurveFX::Strobe: mode = 9; fromLow = true; break;
            case CurveFX::RandomStrobe: mode = 9; fromLow = true; random = true; break;
            case CurveFX::Random: mode = 9; fromLow = true; random = true; break;
            // DMX Total Control: it rises from the low value, as the up and
            // back of the FX (it went around the middle)
            default: mode = 3; fromLow = true; break;
        }

        // a layer for each parameter its channels are
        QStringList params;
        for (quint32 fid : fixtures)
        {
            Fixture *fxi = doc->fixture(fid);
            // (Parte 2 · 1: a stand-in of several channels stays in it, with
            // no value: what its channels do is unknown, Fixture::isDarkOnly)
            if (fxi == nullptr || fxi->isDarkOnly())
                continue;
            for (quint32 c = 0; c < fxi->channels(); c++)
            {
                const QLCChannel *ch = fxi->channel(c);
                if (ch == nullptr || curve->features().contains(ch->name().toLower()) == false)
                    continue;
                QString param = FXScene::fixtureParamOf(fxi, c);
                if (param.isEmpty())
                    continue;
                if (params.contains(param) == false)
                    params.append(param);
                if (curve->isRelative() == false)
                    fx->setValue(fid, c, uchar(fromLow ? low : (low + high) / 2));
            }
        }

        QList<FXScene::Layer> layers;
        for (const QString &param : std::as_const(params))
        {
            FXScene::Layer layer = defaultLayer(param);
            layer.mode = mode;
            // symmetric waves swing around the middle, the others go up from the low value
            layer.swing = qBound(0, int(std::round(span * (fromLow ? 200.0 : 100.0) / 255.0)), 250);
            setLayerSpeed(layer, curve);
            layer.phase = ((curve->phaseOffset() % 360) + phase + 360) % 360;
            layer.wave = waveOfSpread(curve->spread(), fixtures.count());
            if (random)
            {
                layer.step = -1;
                layer.wave = 0;
                layer.order = FXScene::Shuffled;
            }
            layer.link = params.count() > 1 ? 1 : 0;
            layers.append(layer);
        }
        fx->setLayers(layers);
        return finish(fx, fixtures);
    }

    return nullptr;
}

/*********************************************************************
 * Macros
 *********************************************************************/

/** DMX Total Control: what each fixture of a layer did, in a macro file:
 *  [{ bases: { param: 0-255 }, own: { ...FxTools::ownToMap } }]. ("fixtures"
 *  would be the IDs of a layer) */
static QJsonArray looksToJson(const QList<FxTools::FixtureLook> &looks)
{
    QJsonArray array;
    for (const FxTools::FixtureLook &look : looks)
    {
        QJsonObject bases;
        for (auto it = look.bases.cbegin(); it != look.bases.cend(); ++it)
            bases.insert(it.key(), it.value());
        array.append(QJsonObject({ { "bases", bases }, { "own", QJsonObject::fromVariantMap(FxTools::ownToMap(look.own)) } }));
    }
    return array;
}

static QList<FxTools::FixtureLook> looksFromJson(const QJsonArray &array)
{
    QList<FxTools::FixtureLook> looks;
    for (const QJsonValue &value : array)
    {
        const QJsonObject obj = value.toObject();
        FxTools::FixtureLook look;
        const QJsonObject bases = obj.value("bases").toObject();
        for (auto it = bases.begin(); it != bases.end(); ++it)
            look.bases.insert(it.key(), qBound(0, it.value().toInt(), 255));
        look.own = FxTools::ownFromMap(obj.value("own").toObject().toVariantMap());
        looks.append(look);
    }
    return looks;
}

FxMacros::FxMacros(Programmer *programmer, QObject *parent)
    : QObject(parent)
    , m_programmer(programmer)
    , m_doc(programmer != nullptr ? programmer->doc() : nullptr)
{
    buildFactory();
    m_path = QLCFile::userDirectory(QString(USERQLCPLUSDIR), QString(USERQLCPLUSDIR), QStringList())
                 .absoluteFilePath("FX Macros.json");
    load();

    // DMX Total Control (FX ola B): «Este show» follows the FX scenes of the
    // show, once things settle (a show that loads adds them one by one)
    m_showTimer = new QTimer(this);
    m_showTimer->setSingleShot(true);
    m_showTimer->setInterval(0);
    connect(m_showTimer, &QTimer::timeout, this, &FxMacros::slotCheckShow);
    if (m_doc != nullptr)
    {
        connect(m_doc, SIGNAL(functionAdded(quint32)), this, SLOT(slotFunctionChanged(quint32)));
        connect(m_doc, SIGNAL(functionRemoved(quint32)), this, SLOT(slotFunctionChanged(quint32)));
        // (a replaced one is changed too)
        connect(m_doc, SIGNAL(functionChanged(quint32)), this, SLOT(slotFunctionChanged(quint32)));
        connect(m_doc, SIGNAL(functionNameChanged(quint32)), this, SLOT(slotFunctionChanged(quint32)));
        connect(m_doc, SIGNAL(cleared()), this, SLOT(slotFunctionsChanged()));
        connect(m_doc, SIGNAL(loaded()), this, SLOT(slotFunctionsChanged()));
        connect(m_doc, &QObject::destroyed, this, [this]() {
            m_doc = nullptr;
            m_showTimer->stop();
        });
    }
    m_shown = showMacros();

    if (programmer != nullptr)
    {
        auto forget = [this]() { m_stages.clear(); };
        connect(programmer, &Programmer::selectionChanged, this, forget);
        connect(programmer, &Programmer::valuesChanged, this, forget);
        connect(programmer, &Programmer::channelsChanged, this, forget);
    }
}

void FxMacros::buildFactory()
{
    auto pantilt = [](int figure, int swing, int swingTilt, qreal bpm) {
        FXScene::Layer l = FxTools::defaultLayer("pantilt");
        l.figure = figure;
        l.swing = swing;
        l.swingTilt = swingTilt;
        l.bpm = bpm;
        return l;
    };
    auto wave = [](const QString &param, int mode, int swing, qreal bpm) {
        FXScene::Layer l = FxTools::defaultLayer(param);
        l.mode = mode;
        l.swing = swing;
        l.bpm = bpm;
        return l;
    };
    auto add = [this](const QString &id, const QString &name, const QString &category,
                      const QList<FXScene::Layer> &layers, const QMap<QString, int> &bases = {}) {
        Macro m;
        m.id = id;
        m.name = name;
        m.category = category;
        m.factory = true;
        m.layers = layers;
        m.bases = bases;
        m_factory.append(m);
    };
    // DMX Total Control: a rhythmic one on the BPM of the show, $multiplier
    // cycles a beat. Its own speed (120 BPM) is the one it has at 120 BPM of
    // the show, so it goes on alike without it
    auto onBeat = [&wave](const QString &param, int mode, int swing, qreal multiplier) {
        FXScene::Layer l = wave(param, mode, swing, 120);
        l.syncBpm = true;
        l.multiplier = multiplier;
        return l;
    };

    // position
    add("circle", tr("Circle"), "position", { pantilt(FXScene::Circle, 20, 20, 30) });
    FXScene::Layer circleWave = pantilt(FXScene::Circle, 20, 20, 30);
    circleWave.wave = -1;
    add("circle-wave", tr("Circle wave"), "position", { circleWave });
    add("eight", tr("Eight"), "position", { pantilt(FXScene::Eight, 25, 15, 24) });
    FXScene::Layer ballyhoo = pantilt(FXScene::Ballyhoo, 35, 30, 18);
    ballyhoo.wave = -1;
    add("ballyhoo", tr("Ballyhoo"), "position", { ballyhoo });
    FXScene::Layer sweep = pantilt(FXScene::PanLine, 40, 0, 15);
    sweep.wave = -1;
    add("pan-sweep", tr("Pan sweep"), "position", { sweep });
    FXScene::Layer cancan = pantilt(FXScene::TiltLine, 0, 25, 40);
    cancan.wave = 2;
    add("can-can", tr("Can-can"), "position", { cancan });
    // DMX Total Control: a mirror: the second half of the heads inverts its
    // pan, whatever their count (the whole FX inverted swept them all alike)
    FXScene::Layer mirror = pantilt(FXScene::PanLine, 30, 0, 20);
    add("pan-mirror", tr("Pan in mirror"), "position", { mirror });
    FxTools::FixtureLook inverted;
    inverted.own.panInvert = true;
    m_factory.last().looks = { { FxTools::FixtureLook(), inverted } };
    add("square", tr("Square"), "position", { pantilt(FXScene::Square, 20, 20, 20) });
    add("triangle", tr("Triangle"), "position", { pantilt(FXScene::Triangle, 20, 20, 20) });
    add("leaf", tr("Leaf"), "position", { pantilt(FXScene::Leaf, 25, 25, 15) });
    // DMX Total Control: more of them, each one at its own speed (a movement
    // doesn't speed up with the music)
    add("diamond", tr("Diamond"), "position", { pantilt(FXScene::Diamond, 20, 20, 20) });
    // (turned before the size: an eight standing up, taller than wide)
    FXScene::Layer eightUp = pantilt(FXScene::Eight, 15, 25, 24);
    eightUp.rotate = 90;
    add("eight-vertical", tr("Vertical eight"), "position", { eightUp });
    FXScene::Layer tiltWave = pantilt(FXScene::TiltLine, 0, 25, 20);
    tiltWave.wave = -1;
    add("tilt-wave", tr("Tilt wave"), "position", { tiltWave });
    // up slowly, back at once
    FXScene::Layer tiltSaw = wave("tilt", 16, 40, 30);
    tiltSaw.wave = -1;
    add("tilt-saw", tr("Tilt saw"), "position", { tiltSaw });
    // the second half backwards: a mirror, its wave too
    FXScene::Layer circleMirror = pantilt(FXScene::Circle, 20, 20, 30);
    circleMirror.wave = -1;
    add("circle-mirror", tr("Circle in mirror"), "position", { circleMirror });
    FxTools::FixtureLook backwards;
    backwards.own.reverse = true;
    m_factory.last().looks = { { FxTools::FixtureLook(), backwards } };
    // every other one with its pan inverted: the beams cross
    add("criss-cross", tr("Criss-cross"), "position", { pantilt(FXScene::Diagonal, 25, 25, 20) });
    m_factory.last().looks = { { FxTools::FixtureLook(), inverted, FxTools::FixtureLook(), inverted } };
    // a fan that opens and closes in mirror, the outer ones the widest
    add("breathing-fan", tr("Breathing fan"), "position", { pantilt(FXScene::PanLine, 45, 0, 15) });
    QList<FxTools::FixtureLook> fan;
    for (int swing : { 45, 27, 9, -9, -27, -45 })
    {
        FxTools::FixtureLook look;
        look.own.swing = std::abs(swing);
        if (swing < 0)
            look.own.panInvert = true;
        fan.append(look);
    }
    m_factory.last().looks = { fan };
    // a slow pan sweep with quick tilt bounces (not linked: a link would give
    // the tilt the multiplier of the pan)
    FXScene::Layer zigPan = wave("pan", 19, 35, 10);
    FXScene::Layer zigTilt = wave("tilt", 19, 15, 10);
    zigTilt.multiplier = 4;
    add("zigzag", tr("Zig-zag"), "position", { zigPan, zigTilt });
    // the light at the top of the tilt (a phase of 270: at its bottom).
    // Linked: the light goes on the clock of the movement, at its speed, and
    // only on the fixtures that move (Programmer::applyFxMacro)
    FXScene::Layer tiltLight = pantilt(FXScene::TiltLine, 0, 25, 20);
    tiltLight.wave = -1;
    tiltLight.link = 1;
    FXScene::Layer tiltLightDimmer = wave("dimmer", 3, 200, 20);
    tiltLightDimmer.wave = -1;
    tiltLightDimmer.phase = 90;
    tiltLightDimmer.link = 1;
    add("tilt-light", tr("Tilt and light"), "position", { tiltLight, tiltLightDimmer }, { { "dimmer", 0 } });

    // intensity
    FXScene::Layer dimmerWave = wave("dimmer", 3, 200, 40);
    dimmerWave.wave = -1;
    add("dimmer-wave", tr("Dimmer wave"), "intensity", { dimmerWave }, { { "dimmer", 0 } });
    FXScene::Layer chase = wave("dimmer", 9, 200, 120);
    chase.step = -1;
    add("chase", tr("Chase"), "intensity", { chase }, { { "dimmer", 0 } });
    FXScene::Layer random = chase;
    random.order = FXScene::Shuffled;
    random.bpm = 90;
    add("random", tr("Random"), "intensity", { random }, { { "dimmer", 0 } });
    add("pulse", tr("Pulse"), "intensity", { wave("dimmer", 15, 200, 60) }, { { "dimmer", 0 } });
    add("breathe", tr("Breathe"), "intensity", { wave("dimmer", 3, 200, 12) }, { { "dimmer", 0 } });
    FXScene::Layer strobe = wave("dimmer", 9, 200, 300);
    strobe.multiplier = 2;
    add("strobe", tr("Strobe"), "intensity", { strobe }, { { "dimmer", 0 } });
    FXScene::Layer inOut = wave("dimmer", 3, 200, 40);
    inOut.wave = -1;
    inOut.grouping = FXScene::Mirror;
    inOut.groupSize = 2;
    add("dimmer-mirror", tr("Outside in"), "intensity", { inOut }, { { "dimmer", 0 } });
    // DMX Total Control: more of them, on the BPM of the show. At 120 BPM:
    // odd / even 60 cycles a minute, the waves 30, inside out 40, the chases
    // 120, the strobe 480 (sixteenths)
    FXScene::Layer oddEven = onBeat("dimmer", 9, 200, 0.5);
    oddEven.wave = 2;
    add("odd-even", tr("Odd / even"), "intensity", { oddEven }, { { "dimmer", 0 } });
    FXScene::Layer snapWave = onBeat("dimmer", 9, 200, 0.25);
    snapWave.wave = -1;
    add("snap-wave", tr("Snap wave"), "intensity", { snapWave }, { { "dimmer", 0 } });
    FXScene::Layer sawWave = onBeat("dimmer", 15, 200, 0.25);
    sawWave.wave = -1;
    add("saw-wave", tr("Saw wave"), "intensity", { sawWave }, { { "dimmer", 0 } });
    // the twin of «Outside in»: the pair in the middle first
    FXScene::Layer insideOut = onBeat("dimmer", 4, 200, 1.0 / 3.0);
    insideOut.wave = -1;
    insideOut.grouping = FXScene::Mirror;
    insideOut.groupSize = 2;
    add("dimmer-inside-out", tr("Inside out"), "intensity", { insideOut }, { { "dimmer", 0 } });
    FXScene::Layer centreOut = onBeat("dimmer", 10, 200, 1);
    centreOut.step = -1;
    centreOut.grouping = FXScene::Mirror;
    centreOut.groupSize = 2;
    add("centre-out-chase", tr("Centre-out chase"), "intensity", { centreOut }, { { "dimmer", 0 } });
    // 1-4-7, then 2-5-8, then 3-6-9
    FXScene::Layer threes = onBeat("dimmer", 9, 200, 1);
    threes.step = -1;
    threes.grouping = FXScene::Every;
    threes.groupSize = 3;
    add("chase-threes", tr("Chase in threes"), "intensity", { threes }, { { "dimmer", 0 } });
    FXScene::Layer randomStrobe = onBeat("dimmer", 9, 200, 4);
    randomStrobe.step = -1;
    randomStrobe.order = FXScene::Shuffled;
    add("random-strobe", tr("Random strobe"), "intensity", { randomStrobe }, { { "dimmer", 0 } });
    // one in every eight at once, never two that hang together
    FXScene::Layer apart = onBeat("dimmer", 9, 200, 1);
    apart.step = -1;
    apart.grouping = FXScene::Divide;
    apart.groupSize = 8;
    apart.order = FXScene::Apart;
    add("random-apart", tr("Random, apart"), "intensity", { apart }, { { "dimmer", 0 } });
    // no base: down from the light under them, which is their top (a dimmer
    // at 0 in the programmer goes to full: Programmer::applyFxMacro)
    FXScene::Layer dipChase = onBeat("dimmer", 11, 200, 1);
    dipChase.step = -1;
    add("dip-chase", tr("Dip chase"), "intensity", { dipChase });
    FXScene::Layer dipWave = onBeat("dimmer", 5, 200, 0.25);
    dipWave.wave = -1;
    add("dip-wave", tr("Dip wave"), "intensity", { dipWave });

    // colour
    QList<FXScene::Layer> rainbow;
    const QStringList rgb = { "red", "green", "blue" };
    for (int i = 0; i < rgb.count(); i++)
    {
        FXScene::Layer l = wave(rgb.at(i), 3, 200, 20);
        l.phase = i * 120;
        l.wave = -1;
        l.link = 1;
        rainbow.append(l);
    }
    // DMX Total Control: and the CMY heads: their cyan, magenta and yellow
    // out where the red, the green and the blue come in (C = 255 - R). Not
    // on a fixture with red, green and blue: its cyan is a LED
    // (Programmer::applyFxMacro, for the layers of one link group)
    const QStringList cmy = { "cyan", "magenta", "yellow" };
    for (int i = 0; i < cmy.count(); i++)
    {
        FXScene::Layer l = wave(cmy.at(i), 5, 200, 20);
        l.phase = i * 120;
        l.wave = -1;
        l.link = 1;
        rainbow.append(l);
    }
    // DMX Total Control: the white, the amber and the UV out (a white below
    // made the colours pastel); a fixture without them is left alone
    const QMap<QString, int> rgbOnly = { { "red", 0 }, { "green", 0 }, { "blue", 0 },
                                         { "white", 0 }, { "amber", 0 }, { "uv", 0 } };
    // (DMX Total Control: the CMY ones from all of their colour in: black)
    QMap<QString, int> rgbAndCmy = rgbOnly;
    for (const QString &param : cmy)
        rgbAndCmy.insert(param, 255);
    add("rainbow", tr("Rainbow"), "colour", rainbow, rgbAndCmy);
    FXScene::Layer red = wave("red", 9, 200, 60);
    red.link = 1;
    FXScene::Layer blue = wave("blue", 9, 200, 60);
    blue.phase = 180;
    blue.link = 1;
    add("red-blue", tr("Red / blue"), "colour", { red, blue }, rgbOnly);
    FXScene::Layer fireRed = wave("red", 1, 20, 90);
    fireRed.order = FXScene::Shuffled;
    fireRed.wave = -1;
    FXScene::Layer fireGreen = wave("green", 1, 60, 70);
    fireGreen.order = FXScene::Shuffled;
    fireGreen.wave = -1;
    add("fire", tr("Fire"), "colour", { fireRed, fireGreen },
        { { "red", 230 }, { "green", 40 }, { "blue", 0 }, { "white", 0 }, { "amber", 0 }, { "uv", 0 } });
    FXScene::Layer cyan = wave("cyan", 13, 200, 60);
    cyan.link = 1;
    FXScene::Layer magenta = wave("magenta", 7, 200, 60);
    magenta.link = 1;
    // (DMX Total Control: and no yellow)
    add("cyan-magenta", tr("Cyan / magenta"), "colour", { cyan, magenta },
        { { "cyan", 128 }, { "magenta", 128 }, { "yellow", 0 } });
    // DMX Total Control: six colours that snap and roll (yellow, red,
    // magenta, blue, cyan, green), one a beat: three half-on pulses 120°
    // apart; on the CMY heads the same colours
    QList<FXScene::Layer> snap;
    for (int i = 0; i < rgb.count(); i++)
    {
        FXScene::Layer l = onBeat(rgb.at(i), 9, 200, 1.0 / 6.0);
        l.phase = i * 120;
        l.wave = -1;
        l.link = 1;
        snap.append(l);
    }
    for (int i = 0; i < cmy.count(); i++)
    {
        FXScene::Layer l = onBeat(cmy.at(i), 11, 200, 1.0 / 6.0);
        l.phase = i * 120;
        l.wave = -1;
        l.link = 1;
        snap.append(l);
    }
    add("colour-snap-wave", tr("Colour snap wave"), "colour", snap, rgbAndCmy);
    // DMX Total Control: each fixture to white in turn over its colour (no
    // base): the red, the green and the blue in full, the cyan, the magenta
    // and the yellow out (white on every kind: no white layer). Linked, on
    // RGB pars and CMY heads the six share the places of all of them: one
    // chase over the selection (Programmer::applyFxMacro)
    QList<FXScene::Layer> flash;
    for (const QString &param : rgb)
    {
        FXScene::Layer l = onBeat(param, 9, 200, 1);
        l.step = -1;
        l.link = 1;
        flash.append(l);
    }
    for (const QString &param : cmy)
    {
        FXScene::Layer l = onBeat(param, 11, 200, 1);
        l.step = -1;
        l.link = 1;
        flash.append(l);
    }
    add("white-flash", tr("White flash chase"), "colour", flash);

    // beam
    add("zoom", tr("Zoom"), "beam", { wave("zoom", 1, 80, 20) });
    add("iris", tr("Iris"), "beam", { wave("iris", 3, 150, 30) });
    add("focus", tr("Focus"), "beam", { wave("focus", 1, 60, 15) });
    // DMX Total Control: around the zoom and the iris there are (no base):
    // the zoom in a wave, the iris in turn on the BPM of the show (it opens
    // or closes, as the fixture has it)
    FXScene::Layer zoomWave = wave("zoom", 1, 80, 20);
    zoomWave.wave = -1;
    add("zoom-wave", tr("Zoom wave"), "beam", { zoomWave });
    FXScene::Layer irisChase = onBeat("iris", 9, 200, 0.5);
    irisChase.step = -1;
    add("iris-chase", tr("Iris chase"), "beam", { irisChase });

    // DMX Total Control (FX ola B): «Cualquier parámetro»: a shape for the
    // parameter chosen when it goes on ("*": resolveAny; never saved nor
    // played as "*"), its whole size around the base (on the pan or the tilt
    // alone a movement at the size of «Tilt saw»), slowly, in a wave
    auto any = [&wave](int mode) {
        FXScene::Layer l = wave(QStringLiteral("*"), mode, 100, 30);
        l.wave = -1;
        return l;
    };
    add("any-sine", tr("Sine", "FX macro for any parameter"), "any", { any(1) });
    add("any-bump", tr("Bump", "FX macro for any parameter"), "any", { any(3) });
    add("any-saw-up", tr("Saw up", "FX macro for any parameter"), "any", { any(16) });
    add("any-saw-down", tr("Saw down", "FX macro for any parameter"), "any", { any(15) });
    add("any-triangle", tr("Triangle", "FX macro for any parameter"), "any", { any(19) });
    add("any-pulse", tr("Pulse", "FX macro for any parameter"), "any", { any(9) });

    // DMX Total Control (FX ola C): «En el plano»: patterns over the 2D plan
    // for the parameter chosen too (resolveAny), a pass or a turn every
    // 1 / $multiplier beats of the show: soft ones (3) and hits with a tail (15)
    auto pattern = [&onBeat](int plan, int mode, int width, qreal multiplier, int repeat = 1) {
        FXScene::Layer l = onBeat(QStringLiteral("*"), mode, 100, multiplier);
        l.wave = -1;
        l.plan = plan;
        l.planWidth = width;
        l.planRepeat = repeat;
        return l;
    };
    add("plan-spiral", tr("Spiral"), "plan", { pattern(FXScene::PlanSpiral, 3, 50, 0.25, 2) });
    add("plan-burst", tr("Burst"), "plan", { pattern(FXScene::PlanCentre, 15, 30, 0.5) });
    FXScene::Layer implode = pattern(FXScene::PlanCentre, 15, 30, 0.5);
    implode.order = FXScene::Reversed;
    add("plan-implode", tr("Implosion"), "plan", { implode });
    add("plan-rings", tr("Rings"), "plan", { pattern(FXScene::PlanCentre, 3, 100, 0.25, 3) });
    FXScene::Layer bounce = pattern(FXScene::PlanLine, 15, 30, 0.25);
    bounce.planBounce = true;
    add("plan-bounce", tr("There and back"), "plan", { bounce });
    add("plan-sweep", tr("Sweep"), "plan", { pattern(FXScene::PlanLine, 15, 30, 0.5) });
    FXScene::Layer backFront = pattern(FXScene::PlanLine, 3, 50, 0.25);
    backFront.planAngle = 90;
    add("plan-back-front", tr("Back to front"), "plan", { backFront });
    FXScene::Layer diagonal = pattern(FXScene::PlanLine, 3, 100, 0.25);
    diagonal.planAngle = 45;
    add("plan-diagonal", tr("Diagonal"), "plan", { diagonal });
    add("plan-beacon", tr("Lighthouse"), "plan", { pattern(FXScene::PlanAround, 15, 30, 0.25) });
    add("plan-propeller", tr("Propeller"), "plan", { pattern(FXScene::PlanAround, 3, 50, 0.25, 3) });
    // (a colour: «Rainbow», whatever the parameter chosen)
    QList<FXScene::Layer> turning = rainbow;
    for (FXScene::Layer &l : turning)
    {
        l.bpm = 120;
        l.syncBpm = true;
        l.multiplier = 0.125;
        l.plan = FXScene::PlanSpiral;
    }
    add("plan-rainbow", tr("Rainbow spiral"), "plan", turning, rgbAndCmy);
}

QVariantMap FxMacros::recipe(const QString &id) const
{
    // (DMX Total Control: any macro: one of «Este show» too)
    Macro m;
    if (resolve(id, &m) == false)
        return QVariantMap();
    QVariantList layers;
    for (const FXScene::Layer &layer : std::as_const(m.layers))
    {
        QVariantMap map = FxTools::layerToMap(layer);
        map.remove("fixtures");
        layers.append(map);
    }
    QVariantMap bases;
    for (auto it = m.bases.cbegin(); it != m.bases.cend(); ++it)
        bases.insert(it.key(), it.value());
    QVariantList looks;
    for (const QList<FxTools::FixtureLook> &places : std::as_const(m.looks))
        looks.append(QVariant(looksToJson(places).toVariantList()));
    return { { "id", m.id }, { "category", m.category }, { "layers", layers }, { "bases", bases }, { "looks", looks } };
}

QVariantMap FxMacros::entryOf(const Macro &m) const
{
    const FXScene::Layer first = m.layers.isEmpty() ? FXScene::Layer() : m.layers.first();
    // DMX Total Control: saved fixture by fixture, on how many
    int fixtureCount = 0;
    for (const QList<FxTools::FixtureLook> &looks : m.looks)
        fixtureCount = qMax(fixtureCount, int(looks.count()));
    QStringList params;
    for (const FXScene::Layer &l : m.layers)
        params.append(l.param);
    return {
        // (a factory one with halves, «Pan in mirror», is for any selection;
        // a copy of it in «Mías» too)
        { "perFixture", fixtureCount > 0 && m.factory == false && m.rules.isEmpty() },
        { "fixtureCount", fixtureCount },
        { "id", m.id },
        { "name", m.name },
        { "category", m.category },
        { "factory", m.factory },
        { "panTilt", first.isPanTilt() },
        { "figure", first.figure },
        // (DMX Total Control: its figure turned, as it plays: «Vertical eight»)
        { "rotate", first.rotate },
        { "mode", first.mode },
        { "params", params },
        // DMX Total Control (FX ola B): the browser
        { "favourite", m.category != QLatin1String("show") && m_favourites.contains(m.id) },
        { "anyParam", anyParam(m) },
        { "onPlan", onPlan(m) },
        { "search", FxTools::searchFold(m.name) }
    };
}

QVariantList FxMacros::macros() const
{
    QVariantList list;
    for (const QList<Macro> *group : { &m_factory, &m_user })
        for (const Macro &m : *group)
            list.append(entryOf(m));
    return list;
}

QVariantList FxMacros::showMacros() const
{
    QList<Macro> found;
    const QList<Function *> functions =
        m_doc != nullptr ? m_doc->functionsByType(Function::FXSceneType) : QList<Function *>();
    for (const Function *f : functions)
    {
        Macro m;
        if (showMacro(f->id(), &m))
            found.append(m);
    }
    // by name (no case, no accents), then the oldest first
    std::sort(found.begin(), found.end(), [](const Macro &a, const Macro &b) {
        const int c = FxTools::searchFold(a.name).compare(FxTools::searchFold(b.name));
        return c != 0 ? c < 0 : a.id.mid(5).toUInt() < b.id.mid(5).toUInt();
    });
    QVariantList list;
    for (const Macro &m : std::as_const(found))
        list.append(entryOf(m));
    return list;
}

QStringList FxMacros::favourites() const
{
    QStringList list;
    for (const QString &id : m_favourites)
        if (find(id) != nullptr)
            list.append(id);
    return list;
}

void FxMacros::setSettings(AppSettings *settings)
{
    m_settings = settings;
    m_favourites = settings != nullptr ? settings->fxFavourites() : QStringList();
    emit macrosChanged();
}

bool FxMacros::setFavourite(const QString &id, bool favourite)
{
    // (never one of «Este show»: not a macro of its own)
    if (find(id) == nullptr)
        return false;
    if (favourite == m_favourites.contains(id))
        return true;
    if (favourite)
    {
        // (too many: the ones that are no macro here go first)
        if (m_favourites.count() >= 511)
        {
            QStringList kept;
            for (const QString &f : std::as_const(m_favourites))
                if (find(f) != nullptr)
                    kept.append(f);
            m_favourites = kept.mid(qMax(0, int(kept.count()) - 510));
        }
        m_favourites.append(id);
    }
    else
    {
        m_favourites.removeAll(id);
    }
    writeFavourites();
    emit macrosChanged();
    return true;
}

void FxMacros::writeFavourites()
{
    if (m_settings != nullptr)
        m_settings->setFxFavourites(m_favourites);
}

const FxMacros::Macro *FxMacros::find(const QString &id) const
{
    for (const QList<Macro> *group : { &m_factory, &m_user })
        for (const Macro &m : *group)
            if (m.id == id)
                return &m;
    return nullptr;
}

bool FxMacros::resolve(const QString &id, Macro *macro) const
{
    if (id.startsWith(QLatin1String("show:")))
    {
        bool ok = false;
        const quint32 functionId = id.mid(5).toUInt(&ok);
        return ok && showMacro(functionId, macro);
    }
    const Macro *m = find(id);
    if (m == nullptr)
        return false;
    *macro = *m;
    return true;
}

bool FxMacros::showMacro(quint32 functionId, Macro *macro) const
{
    const FXScene *scene = m_doc != nullptr ? qobject_cast<const FXScene *>(m_doc->function(functionId)) : nullptr;
    if (scene == nullptr || scene->isVisible() == false)
        return false;
    // its FX on their fixtures (one with none of its own: all of the scene's),
    // one by parameter, each fixture with its values in the scene: as a
    // macro of the user saved fixture by fixture
    const QList<quint32> sceneFixtures = scene->fixtures();
    QList<FXScene::Layer> layers = scene->layers();
    for (FXScene::Layer &l : layers)
        if (l.fixtures.isEmpty())
            l.fixtures = sceneFixtures;
    const QHash<QPair<quint32, quint32>, uchar> values = scene->values();
    auto valueOf = [&values](quint32 fixture, quint32 channel) {
        auto it = values.constFind(qMakePair(fixture, channel));
        return it == values.constEnd() ? -1 : int(it.value());
    };
    Macro m;
    m.id = QStringLiteral("show:%1").arg(functionId);
    m.name = scene->name();
    m.category = QStringLiteral("show");
    for (const FXScene::Layer &layer : FxTools::layersByParam(m_doc, layers))
        if (layer.fixtures.isEmpty() == false)
            takeLayer(m, layer, FxTools::fixtureLooks(m_doc, layer, valueOf));
    if (m.layers.isEmpty())
        return false;
    *macro = m;
    return true;
}

void FxMacros::takeLayer(Macro &m, FXScene::Layer layer, QList<FxTools::FixtureLook> looks)
{
    // (the bases of the first fixture: what an older version gives them all)
    if (looks.isEmpty() == false)
        m.bases.insert(looks.constFirst().bases);
    bool same = true;
    for (const FxTools::FixtureLook &look : std::as_const(looks))
        same = same && look.own.isEmpty() && look.bases == looks.constFirst().bases;
    if (same)
        looks.clear();
    layer.fixtures.clear();
    layer.spread.clear();
    layer.own.clear();
    m.layers.append(layer);
    m.looks.append(looks);
}

bool FxMacros::anyParam(const Macro &m)
{
    for (const FXScene::Layer &l : m.layers)
        if (l.param == QLatin1String("*"))
            return true;
    return false;
}

bool FxMacros::resolveAny(Macro &m, const QString &param) const
{
    if (anyParam(m) == false)
        return true;
    const QString on = param.isEmpty() && target() != nullptr ? target()->lastParam() : param;
    if (on.isEmpty() || on == QLatin1String("*") || on == QLatin1String("pantilt"))
        return false;
    for (FXScene::Layer &l : m.layers)
    {
        if (l.param != QLatin1String("*"))
            continue;
        l.param = on;
        // (over the plan: as the macros of intensity; or 3 to 5, 15 to 17)
        if (l.plan != FXScene::NoPlan && on == QLatin1String("dimmer"))
        {
            l.swing = 200;
            m.bases.insert(on, 0);
        }
        else if (l.plan != FXScene::NoPlan)
        {
            const QList<int> bases = stageOf({ on }).bases.value(on);
            if (std::count_if(bases.cbegin(), bases.cend(), [](int value) { return value > 128; }) * 2 > bases.count())
                l.mode += 2;
        }
        // (the pan or the tilt alone: a movement at the size of «Tilt saw»,
        // never the whole turn of the head)
        if (FXScene::isMotion(on))
            l.swing = qMin(l.swing, 40);
    }
    return true;
}

bool FxMacros::onPlan(const Macro &m)
{
    bool plan = false;
    for (const FXScene::Layer &l : m.layers)
    {
        if (l.isPanTilt())
            return false;
        plan = plan || l.plan != FXScene::NoPlan;
    }
    return plan;
}

FxMacros::Stage FxMacros::stageOf(const QStringList &params) const
{
    const auto known = m_stages.constFind(params);
    if (known != m_stages.constEnd())
        return known.value();
    Stage stage;
    if (const Programmer *programmer = target())
    {
        QSet<quint32> with;
        for (const QString &param : params)
            for (quint32 fid : programmer->selectionWith(param))
                with.insert(fid);
        for (quint32 fid : programmer->selectionIds())
            if (with.contains(fid))
                stage.fixtures.append(fid);
        QSet<QString> read(params.cbegin(), params.cend());
        for (const QSet<QString> &colour : { QSet<QString>({ "red", "green", "blue" }), QSet<QString>({ "cyan", "magenta", "yellow" }) })
            if (read.intersects(colour))
                read.unite(colour);
        for (const QString &param : std::as_const(read))
            for (quint32 fid : std::as_const(stage.fixtures))
                stage.bases[param].append(programmer->fxBase(fid, param));
    }
    m_stages.insert(params, stage);
    return stage;
}

QString FxMacros::applyBlocked(const QString &id, const QString &param) const
{
    Macro m;
    if (resolve(id, &m) == false || anyParam(m) == false)
        return QString();
    const QString on = param.isEmpty() && target() != nullptr ? target()->lastParam() : param;
    if (on.isEmpty() || on == QLatin1String("*"))
        return tr("Choose a parameter on the left first");
    if (on == QLatin1String("pantilt"))
        return tr("Not for pan/tilt: choose another parameter");
    return QString();
}

bool FxMacros::apply(const QString &id, const QVariantMap &options)
{
    Macro m;
    if (target() == nullptr || resolve(id, &m) == false ||
        resolveAny(m, options.value("param").toString()) == false)
        return false;
    // (DMX Total Control: some rules are for the ones of the factory alone:
    // one of the user goes on as it was saved, a copy of one of the factory
    // by its rules)
    const bool rules = m.factory || m.rules.isEmpty() == false;
    return target()->applyFxMacro(m.layers, m.bases, m.looks, rules, m.factory ? m.category : m.rules,
                                  options.value("onTop").toBool()) > 0;
}

Programmer *FxMacros::target() const
{
    return m_aside != nullptr ? m_aside.data() : m_programmer;
}

QVariantList FxMacros::openAside(int groupId)
{
    closeAside();
    if (m_programmer == nullptr || m_doc == nullptr)
        return QVariantList();
    m_aside = m_programmer->aside();
    if (groupId < 0)
        m_aside->selectAll();
    else if (const FixtureGroup *group = m_doc->fixtureGroup(quint32(groupId)))
    {
        QVariantList fixtures;
        for (quint32 fid : group->fixtureList())
            fixtures.append(fid);
        m_aside->selectFixtures(fixtures);
    }
    return m_aside->fxParams();
}

void FxMacros::closeAside()
{
    delete m_aside.data();
    m_stages.clear();
}

int FxMacros::createScene(const QString &id, const QString &param, const QString &name)
{
    if (m_aside == nullptr)
        return -1;
    m_aside->clear();
    if (apply(id, { { "param", param } }) == false)
        return -1;
    return m_aside->recordScene(name, -1, m_settings != nullptr ? m_settings->defaultPriority() : -1);
}

bool FxMacros::fromProgrammer(Macro &m)
{
    m_saveNote.clear();
    if (m_programmer == nullptr)
        return false;
    // DMX Total Control: one FX by parameter: another FX of a parameter (a
    // circle on some fixtures, an eight on others) joins the first one, each
    // fixture with what it did (the second one was dropped)
    bool otherTiming = false;
    const QList<FXScene::Layer> layers = m_programmer->fxLayersByParam(&otherTiming);
    if (layers.isEmpty())
        return false;
    if (otherTiming)
        m_saveNote = tr("FX of the same parameter went in as one, with the speed and the timing of the first one");
    m.layers.clear();
    m.bases.clear();
    m.looks.clear();
    m.rules.clear();
    // the macro is global: no fixtures. DMX Total Control: what each of them
    // did goes by its place in the FX (its bases, its own way, its shift and
    // delay); when they all did the same, nothing: it is for any selection
    for (const FXScene::Layer &layer : layers)
        takeLayer(m, layer, m_programmer->fxFixtureLooks(layer));
    return true;
}

/** DMX Total Control (FX ola B): the longest name of a macro */
static const int NameLimit = 128;

/** DMX Total Control (FX ola B): $name in $size characters at most (never
 *  half of a pair) */
static QString cutName(const QString &name, int size)
{
    if (name.size() <= size)
        return name;
    return name.left(name.at(size - 1).isHighSurrogate() ? size - 1 : size).trimmed();
}

/** DMX Total Control (FX ola B): a name of a macro as «Mías» keeps it,
 *  typed or read from a file (of another computer, or made by hand), the
 *  same each time: on one line, without the characters that only move or
 *  hide text (the joiners of emoji and of some scripts stay), NameLimit
 *  characters at most */
static QString cleanName(const QString &in)
{
    QString name = in;
    bool odd = false;
    for (QChar &c : name)
    {
        const QChar::Category category = c.category();
        const bool joiner = c.unicode() == 0x200C || c.unicode() == 0x200D;
        if (category == QChar::Other_Control || category == QChar::Separator_Line ||
            category == QChar::Separator_Paragraph || (category == QChar::Other_Format && joiner == false))
        {
            c = QLatin1Char(' ');
            odd = true;
        }
    }
    return cutName(odd ? name.simplified() : name.trimmed(), NameLimit);
}

bool FxMacros::mineFull()
{
    if (m_user.count() < LibraryLimit)
        return false;
    emit message(tr("You already have %1 macros of your own: delete some first").arg(LibraryLimit), true);
    return true;
}

QString FxMacros::save(const QString &name)
{
    Macro m;
    if (fromProgrammer(m) == false || mineFull())
        return QString();
    m.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString clean = cleanName(name);
    m.name = clean.isEmpty() ? tr("Macro %1").arg(m_user.count() + 1) : clean;
    m.category = "user";
    const QList<Macro> before = m_user;
    m_user.append(m);
    if (commit(before) == false)
        return QString();
    emit macrosChanged();
    return m.id;
}

QString FxMacros::saveNote() const
{
    return m_saveNote;
}

void FxMacros::rename(const QString &id, const QString &name)
{
    const int i = userIndex(id);
    const QString clean = cleanName(name);
    if (i < 0 || clean.isEmpty())
        return;
    const QList<Macro> before = m_user;
    m_user[i].name = clean;
    if (commit(before) == false)
        return;
    emit macrosChanged();
}

void FxMacros::remove(const QString &id)
{
    const int i = userIndex(id);
    if (i < 0)
        return;
    const QList<Macro> before = m_user;
    m_user.removeAt(i);
    if (commit(before) == false)
        return;
    // DMX Total Control (FX ola B): and out of the favourites (once it is
    // out of the file)
    if (m_favourites.removeAll(id) > 0)
        writeFavourites();
    emit macrosChanged();
}

bool FxMacros::commit(const QList<Macro> &before)
{
    if (write())
        return true;
    // DMX Total Control (FX ola B): nothing changes, and a toast says why
    m_user = before;
    emit message(tr("Unable to write %1").arg(QFileInfo(m_path).fileName()), true);
    return false;
}

QString FxMacros::duplicate(const QString &id, const QString &param)
{
    Macro m;
    if (resolve(id, &m) == false || resolveAny(m, param) == false || mineFull())
        return QString();
    // a copy of one of the factory goes on by its rules (one for any
    // parameter, or over the plan, has none: it is a plain FX on its
    // parameter now)
    if (m.factory)
        m.rules = m.category == QLatin1String("any") || m.category == QLatin1String("plan") ? QString() : m.category;
    m.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m.name = uniqueName(m_user, cleanName(tr("%1 (copy)").arg(m.name)));
    m.category = QStringLiteral("user");
    m.factory = false;
    const QList<Macro> before = m_user;
    m_user.append(m);
    if (commit(before) == false)
        return QString();
    emit macrosChanged();
    return m.id;
}

bool FxMacros::update(const QString &id)
{
    const int i = userIndex(id);
    if (i < 0)
        return false;
    // (its id and its name stay: the favourites, the mappings know it)
    Macro m = m_user.at(i);
    if (fromProgrammer(m) == false)
        return false;
    const QList<Macro> before = m_user;
    m_user[i] = m;
    if (commit(before) == false)
        return false;
    emit macrosChanged();
    return true;
}

QString FxMacros::swapBlocked(const QString &id, const QString &param) const
{
    Macro m;
    if (m_programmer == nullptr || resolve(id, &m) == false)
        return QString();
    if (m_programmer->selectionIds().isEmpty())
        return tr("Select fixtures first");
    const QString blocked = applyBlocked(id, param);
    if (blocked.isEmpty() == false)
        return blocked;
    resolveAny(m, param);
    for (const FXScene::Layer &l : std::as_const(m.layers))
        if (m_programmer->hasFxOn(l.param))
            return QString();
    return tr("The selection has no FX on the parameters of this macro");
}

bool FxMacros::swapShape(const QString &id, const QString &param)
{
    Macro m;
    if (m_programmer == nullptr || swapBlocked(id, param).isEmpty() == false || resolve(id, &m) == false ||
        resolveAny(m, param) == false)
        return false;
    // its shape alone: the mode, or the figure, its rotation and its inverts
    // (DMX Total Control: and its dimmer base, for a dimmer FX that no longer
    // lowers the light: Programmer::swapFxShape)
    int changed = 0;
    for (const FXScene::Layer &l : std::as_const(m.layers))
    {
        const QVariantMap shape = l.isPanTilt() ? QVariantMap({ { "figure", l.figure },
                                                                { "rotate", l.rotate },
                                                                { "panInvert", l.panInvert },
                                                                { "tiltInvert", l.tiltInvert } })
                                                : QVariantMap({ { "mode", l.mode },
                                                                { "dimmerBase", m.bases.value("dimmer", 0) } });
        changed += m_programmer->swapFxShape(l.param, shape);
    }
    return changed > 0;
}

namespace
{
/** DMX Total Control: a parameter a macro gives no base to, in a preview:
 *  the light up, the colours out, the rest in the middle */
qreal previewBase(const QString &param)
{
    static const QStringList dark = { "red", "green", "blue", "white", "amber", "uv", "cyan", "magenta", "yellow" };
    if (param == QLatin1String("dimmer"))
        return 255.0;
    return dark.contains(param) ? 0.0 : 127.5;
}

bool isMotionParam(const QString &param)
{
    return param == QLatin1String("pantilt") || param == QLatin1String("pan") || param == QLatin1String("tilt");
}
}

QVariantMap FxMacros::sample(const QString &id, qreal ms, const QString &param) const
{
    Macro m;
    if (resolve(id, &m) == false || m.layers.isEmpty())
        return QVariantMap();
    int n = PreviewCount;
    // over the plan: the fixtures it would go on, by their place in the
    // selection: where they hang, the values they have
    const bool hanging = onPlan(m);
    Stage stage;
    QHash<quint32, QPointF> hung;
    if (hanging)
    {
        // (one for any parameter that has none, or pan/tilt: as a light)
        const QString dimmer = QStringLiteral("dimmer");
        const Macro whole = m;
        if (resolveAny(m, param) == false)
            resolveAny(m, dimmer);
        QStringList params;
        for (const FXScene::Layer &l : std::as_const(m.layers))
            params.append(l.param);
        stage = stageOf(params);
        n = int(stage.fixtures.count());
        const QHash<quint32, QPointF> places = FXScene::patchPlaces(m_doc, whole.layers.constFirst().planFront);
        for (int j = 0; j < n; j++)
            if (places.contains(stage.fixtures.at(j)))
                hung.insert(quint32(j), places.value(stage.fixtures.at(j)));
        if (n == 0)
        {
            // nothing to go on: a stage of 8 x 4
            m = whole;
            resolveAny(m, dimmer);
            n = 32;
            for (int j = 0; j < n; j++)
                hung.insert(quint32(j), QPointF(1000.0 * (j % 8), 1000.0 * (j / 8)));
        }
    }
    // where each one is drawn
    QHash<quint32, QPointF> spots = hung;
    QRectF area = QPolygonF(hung.values()).boundingRect();
    if (hanging && area.width() < 50 && area.height() < 50)
    {
        // (all in one place: in a row, as FXScene::planSpots plays them)
        for (int j = 0; j < n; j++)
            spots.insert(quint32(j), QPointF(1000.0 * j, 0));
        area = QRectF(0, 0, 1000.0 * (n - 1), 0);
    }
    // the value a parameter starts from: the macro's, the one it has, the one
    // of its virtual dimmer ($virtualBase), or a likely one
    auto baseOf = [&m, &stage](const QString &on, int place, int virtualBase = -1) {
        const int now = m.bases.contains(on) ? m.bases.value(on) : stage.bases.value(on).value(place, -1);
        return now >= 0 ? qreal(now) : virtualBase >= 0 ? qreal(virtualBase) : previewBase(on);
    };
    const qreal showBpm = m_doc != nullptr && m_doc->masterTimer() != nullptr ? qMax(0.0, m_doc->masterTimer()->bpm())
                                                                             : 120.0;
    static const QStringList rgb = { "red", "green", "blue" }, cmy = { "cyan", "magenta", "yellow" };

    // each layer on a row of n, each fixture from its place
    // shortcut: all of its layers on all of the fixtures, when macros of «Mías»
    // with several parameters get used over rigs where some lack one, each on its own
    QList<FXScene::Layer> rows;
    QList<QList<FxTools::FixtureLook>> placed;
    int scale = 1;
    for (int i = 0; i < m.layers.count(); i++)
    {
        placed.append(FxTools::looksFor(m.looks.value(i), n));
        rows.append(rowLayer(m.layers.at(i), placed.last(), n));
        // (the movement: -1..1 is the widest swing of all of it)
        if (isMotionParam(rows.last().param))
            scale = qMax(scale, widestSwing(rows.last()));
    }
    bool position = false;
    QVariantList layers;
    // the channels as the engine writes them (0..1) by parameter, by place
    QHash<QString, QList<qreal>> levels;
    QString firstLevel;
    QList<QPointF> points(n);
    for (int i = 0; i < rows.count(); i++)
    {
        const FXScene::Layer &row = rows.at(i);
        const qreal bpm = row.syncBpm ? showBpm : row.bpm;
        const qreal cycle = ms / 60000.0 * bpm * row.multiplier;
        if (hanging == false)
            layers.append(QVariantMap({ { "param", row.param },
                                        { "cycle", cycle },
                                        { "values", FxTools::sampleLayer(m.layers.at(i), m.looks.value(i), n, cycle, bpm) } }));
        const QList<Sampled> sampled = sampleRow(row, cycle, bpm, hung);
        if (hanging == false && isMotionParam(row.param))
        {
            position = true;
            for (const Sampled &s : sampled)
            {
                QPointF &p = points[s.place];
                if (row.isPanTilt())
                    p += QPointF(s.point.x() * qreal(s.shape.swing), s.point.y() * qreal(s.shape.swingTilt)) / qreal(scale);
                else if (row.param == QLatin1String("pan"))
                    p.rx() += s.value * qreal(s.shape.swing) / qreal(scale);
                else
                    p.ry() += s.value * qreal(s.shape.swing) / qreal(scale);
            }
            continue;
        }
        // (one by parameter: the first one)
        if (levels.contains(row.param))
            continue;
        const int virtualBase = row.param == QLatin1String("dimmer") ? row.virtualBase : -1;
        QList<qreal> values(n, 0.0);
        for (const Sampled &s : sampled)
        {
            const FxTools::FixtureLook look = placed.at(i).value(s.place);
            const qreal base = look.bases.contains(row.param) ? qreal(look.bases.value(row.param))
                                                              : baseOf(row.param, s.place, virtualBase);
            // (as FXScene writes it: the base and the wave around it)
            values[s.place] = qBound(0.0, base + s.value * qreal(s.shape.swing) / 100.0 * 0.5 * 255.0, 255.0) / 255.0;
        }
        levels.insert(row.param, values);
        if (firstLevel.isEmpty())
            firstLevel = row.param;
    }

    bool hasRgb = false, hasCmy = false;
    for (const QString &c : rgb)
        hasRgb = hasRgb || levels.contains(c);
    for (const QString &c : cmy)
        hasCmy = hasCmy || levels.contains(c);
    const QString kind = position ? QStringLiteral("position") : hasRgb || hasCmy ? QStringLiteral("colour")
                                                                                  : QStringLiteral("level");
    // (one that is not on the plan has no dot)
    QList<int> drawn;
    for (int j = 0; j < n; j++)
        if (hanging == false || spots.contains(quint32(j)))
            drawn.append(j);
    // (many of them: one of every few, line by line, whatever the order they
    // were selected in)
    const int every = hanging ? (int(drawn.count()) + PlanDots - 1) / PlanDots : 1;
    if (every > 1)
    {
        const bool rowsFirst = area.width() >= area.height();
        auto line = [&spots, rowsFirst](int j) {
            const QPointF p = spots.value(quint32(j));
            return rowsFirst ? std::make_pair(p.y(), p.x()) : std::make_pair(p.x(), p.y());
        };
        std::sort(drawn.begin(), drawn.end(), [&line](int a, int b) { return line(a) < line(b); });
    }
    QVariantList dots;
    for (int k = 0; k < drawn.count(); k += every)
    {
        const int j = drawn.at(k);
        auto channel = [&](const QString &on) { return levels.contains(on) ? levels.value(on).at(j) : baseOf(on, j) / 255.0; };
        // the brightness: its dimmer, else (a level) its first parameter
        qreal level = 1.0;
        if (levels.contains(QStringLiteral("dimmer")))
            level = levels.value(QStringLiteral("dimmer")).at(j);
        else if (kind == QLatin1String("level") && firstLevel.isEmpty() == false)
            level = levels.value(firstLevel).at(j);
        QString colour;
        if (hasRgb)
            colour = QColor::fromRgbF(float(channel("red")), float(channel("green")), float(channel("blue"))).name();
        else if (hasCmy)
            colour = QColor::fromRgbF(float(1.0 - channel("cyan")), float(1.0 - channel("magenta")),
                                      float(1.0 - channel("yellow")))
                         .name();
        const QPointF at = hanging ? spots.value(quint32(j)) - area.topLeft() : points.at(j);
        dots.append(QVariantMap({ { "level", level },
                                  { "colour", colour },
                                  { "x", at.x() },
                                  { "y", at.y() } }));
    }
    if (hanging)
        return { { "kind", kind }, { "dots", dots }, { "width", area.width() }, { "depth", area.height() } };
    return { { "kind", kind }, { "dots", dots }, { "layers", layers } };
}

QString FxMacros::searchKey(const QString &text) const
{
    return FxTools::searchFold(text);
}

/*********************************************************************
 * The user's macros and the library
 *********************************************************************/

QString FxMacros::filePath() const
{
    return m_path;
}

void FxMacros::setFilePath(const QString &path)
{
    m_path = path;
    m_user.clear();
    load();
    emit macrosChanged();
}

void FxMacros::load()
{
    QFile file(m_path);
    if (file.open(QIODevice::ReadOnly) == false)
        return;

    QJsonArray array = QJsonDocument::fromJson(file.readAll()).object().value("macros").toArray();
    for (const QJsonValue &value : array)
    {
        Macro m;
        if (macroFromJson(value.toObject(), &m, false))
            m_user.append(m);
    }
}

QJsonObject FxMacros::macroToJson(const Macro &m)
{
    QJsonArray layers;
    for (int i = 0; i < m.layers.count(); i++)
    {
        const FXScene::Layer &l = m.layers.at(i);
        QVariantMap map = FxTools::layerToMap(l);
        map.remove("fixtures");
        map.remove("panTilt");
        // DMX Total Control: an auto virtual dimmer is the default
        if (l.param != QLatin1String("dimmer") || l.virtualBase < 0)
            map.remove("virtualBase");
        // (nor a pattern it doesn't have)
        for (const QString &key : l.plan == FXScene::NoPlan ? FxTools::planKeys() : QStringList())
            map.remove(key);
        QJsonObject layer = QJsonObject::fromVariantMap(map);
        // DMX Total Control: what each fixture did, when they didn't all do the same
        const QList<FxTools::FixtureLook> looks = m.looks.value(i);
        if (looks.isEmpty() == false)
            layer.insert("looks", looksToJson(looks));
        layers.append(layer);
    }
    QJsonObject bases;
    for (auto it = m.bases.cbegin(); it != m.bases.cend(); ++it)
        bases.insert(it.key(), it.value());
    QJsonObject obj({ { "id", m.id }, { "name", m.name }, { "layers", layers }, { "bases", bases } });
    // DMX Total Control (FX ola B): a copy of one of the factory, by its rules
    if (m.rules.isEmpty() == false)
        obj.insert("rules", m.rules);
    return obj;
}

/** DMX Total Control (FX ola B): what each fixture of a layer did, as an
 *  import reads it: objects of numbers and flags */
static bool validLooks(const QJsonValue &value)
{
    if (value.isArray() == false)
        return false;
    for (const QJsonValue &v : value.toArray())
    {
        if (v.isObject() == false)
            return false;
        const QJsonObject look = v.toObject();
        for (const char *key : { "bases", "own" })
            if (look.contains(key) && look.value(key).isObject() == false)
                return false;
        for (const QJsonValue &b : look.value("bases").toObject())
            if (b.isDouble() == false)
                return false;
        for (const QJsonValue &o : look.value("own").toObject())
            if (o.isDouble() == false && o.isBool() == false)
                return false;
    }
    return true;
}

bool FxMacros::macroFromJson(const QJsonObject &obj, Macro *macro, bool strict)
{
    static const QStringList numbers = { "mode", "figure", "swing", "swingTilt", "bpm", "multiplier", "wave",
                                         "step", "grouping", "groupSize", "order", "seed", "phase", "wait",
                                         "rotate", "link", "virtualBase", "plan", "planRepeat", "planWidth",
                                         "planAngle", "planX", "planY" };
    static const QStringList flags = { "panTilt", "syncBpm", "panInvert", "tiltInvert", "reverse", "linked", "planBounce", "planFront" };
    // (the categories of the factory with rules of their own)
    static const QStringList categories = { "position", "intensity", "colour", "beam" };
    Macro m;
    m.id = obj.value("id").toString();
    // DMX Total Control (FX ola B): the name as a save keeps it (a file made
    // by hand, or on another computer)
    m.name = cleanName(obj.value("name").toString());
    m.category = QStringLiteral("user");
    if (strict && (obj.value("id").isString() == false || m.id.trimmed().isEmpty() || m.id.size() > 128 ||
                   obj.value("name").isString() == false || m.name.trimmed().isEmpty() ||
                   obj.value("layers").isArray() == false))
        return false;
    for (const QJsonValue &value : obj.value("layers").toArray())
    {
        const QJsonObject l = value.toObject();
        if (strict)
        {
            if (value.isObject() == false || l.value("param").isString() == false)
                return false;
            for (const QString &key : numbers)
                if (l.contains(key) && l.value(key).isDouble() == false)
                    return false;
            for (const QString &key : flags)
                if (l.contains(key) && l.value(key).isBool() == false)
                    return false;
            if (l.contains("looks") && validLooks(l.value("looks")) == false)
                return false;
        }
        FXScene::Layer layer = FxTools::layerFromMap(l.toVariantMap());
        // (DMX Total Control: a macro has no fixtures; nor "*": only the
        // factory ones for any parameter, which never go into a file)
        layer.fixtures.clear();
        if (layer.param.isEmpty() || layer.param == QLatin1String("*"))
        {
            if (strict)
                return false;
            continue;
        }
        m.layers.append(layer);
        // DMX Total Control: what each fixture did (older files: nothing)
        m.looks.append(looksFromJson(l.value("looks").toArray()));
    }
    if (strict && obj.contains("bases") && obj.value("bases").isObject() == false)
        return false;
    const QJsonObject bases = obj.value("bases").toObject();
    for (auto it = bases.begin(); it != bases.end(); ++it)
    {
        if (strict && it.value().isDouble() == false)
            return false;
        m.bases.insert(it.key(), qBound(0, it.value().toInt(), 255));
    }
    const QJsonValue rules = obj.value("rules");
    if (strict && obj.contains("rules") &&
        (rules.isString() == false || (rules.toString().isEmpty() == false && categories.contains(rules.toString()) == false)))
        return false;
    if (categories.contains(rules.toString()))
        m.rules = rules.toString();
    if (m.id.isEmpty() || m.layers.isEmpty())
        return false;
    *macro = m;
    return true;
}

bool FxMacros::write() const
{
    QJsonArray array;
    for (const Macro &m : m_user)
        array.append(macroToJson(m));

    QSaveFile file(m_path);
    if (file.open(QIODevice::WriteOnly) == false)
    {
        qWarning() << "Unable to write the FX macros to" << m_path;
        return false;
    }
    file.write(QJsonDocument(QJsonObject({ { "macros", array } })).toJson());
    return file.commit();
}

int FxMacros::userIndex(const QString &id) const
{
    for (int i = 0; i < m_user.count(); i++)
        if (m_user.at(i).id == id)
            return i;
    return -1;
}

bool FxMacros::reservedId(const QString &id) const
{
    if (id.startsWith(QLatin1String("show:")))
        return true;
    for (const Macro &m : m_factory)
        if (m.id == id)
            return true;
    return false;
}

QString FxMacros::uniqueName(const QList<Macro> &among, const QString &name, bool numbered)
{
    auto used = [&among](const QString &candidate) {
        for (const Macro &m : among)
            if (m.name == candidate)
                return true;
        return false;
    };
    if (numbered == false && used(name) == false)
        return name;
    for (int i = 2;; i++)
    {
        // (DMX Total Control: NameLimit at most, with its number)
        const QString number = QStringLiteral(" (%1)").arg(i);
        const QString candidate = cutName(name, NameLimit - int(number.size())) + number;
        if (used(candidate) == false)
            return candidate;
    }
}

FxMacros::Library FxMacros::readLibrary(const QUrl &url) const
{
    Library library;
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    const QString name = QFileInfo(path).fileName();
    QFile file(path);
    if (path.isEmpty() || file.open(QIODevice::ReadOnly) == false)
    {
        library.error = tr("Unable to read %1").arg(name);
        return library;
    }
    // (a library is small: a huge file is none)
    const QString notOne = tr("%1 is not a library of FX macros").arg(name);
    if (file.size() > 16 * 1024 * 1024)
    {
        library.error = notOne;
        return library;
    }
    QJsonParseError parsed;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parsed);
    const QJsonObject root = document.object();
    if (parsed.error != QJsonParseError::NoError || document.isObject() == false ||
        root.value("format").toString() != QLatin1String("dtc-fx-library") || root.value("version").isDouble() == false)
    {
        library.error = notOne;
        return library;
    }
    const double version = root.value("version").toDouble();
    if (version > 1.0)
    {
        library.error = tr("%1 comes from a newer version: update DMX Total Control to import it").arg(name);
        return library;
    }
    if (version != 1.0 || root.value("macros").isArray() == false)
    {
        library.error = notOne;
        return library;
    }
    const QJsonArray array = root.value("macros").toArray();
    if (array.isEmpty())
    {
        library.error = tr("%1 has no macros").arg(name);
        return library;
    }
    // (a library is small: no export of «Mías» is bigger, it never holds
    // more; a file far bigger would make the import and the browser crawl)
    if (array.count() > LibraryLimit)
    {
        library.error = tr("%1 has more than %2 macros").arg(name).arg(LibraryLimit);
        return library;
    }
    // all of them or nothing: one that can't be read, two with an id
    QSet<QString> ids;
    for (const QJsonValue &value : array)
    {
        Macro m;
        if (value.isObject() == false || macroFromJson(value.toObject(), &m, true) == false || ids.contains(m.id))
        {
            library.macros.clear();
            library.error = tr("%1 has a macro that can't be read: nothing was imported").arg(name);
            return library;
        }
        ids.insert(m.id);
        library.macros.append(m);
    }
    return library;
}

FxMacros::Fate FxMacros::fateOf(const QList<Macro> &user, const Macro &m) const
{
    if (reservedId(m.id))
    {
        // (one of the factory as it is, whatever its name: it is there)
        const Macro *factory = find(m.id);
        if (factory != nullptr)
        {
            QJsonObject a = macroToJson(*factory), b = macroToJson(m);
            for (const char *key : { "name", "rules" })
            {
                a.remove(key);
                b.remove(key);
            }
            if (a == b)
                return Fate::Same;
        }
        // (DMX Total Control: a copy of it in «Mías», as the file has it,
        // from an import before: there)
        QJsonObject incoming = macroToJson(m);
        incoming.remove("id");
        for (const Macro &u : user)
        {
            QJsonObject had = macroToJson(u);
            had.remove("id");
            if (had == incoming)
                return Fate::Same;
        }
        return Fate::Copy;
    }
    for (const Macro &u : user)
        if (u.id == m.id)
            return macroToJson(u) == macroToJson(m) ? Fate::Same : Fate::Conflict;
    return Fate::New;
}

QVariantMap FxMacros::checkImport(const QUrl &url) const
{
    const Library library = readLibrary(url);
    int added = 0, same = 0;
    QVariantList conflicts;
    for (const Macro &m : library.macros)
    {
        switch (fateOf(m_user, m))
        {
            case Fate::New:
            case Fate::Copy:
                added++;
                break;
            case Fate::Same:
                same++;
                break;
            case Fate::Conflict:
                conflicts.append(QVariantMap({ { "id", m.id },
                                               { "name", m.name },
                                               { "existing", m_user.at(userIndex(m.id)).name } }));
                break;
        }
    }
    // (DMX Total Control: the new ones past what «Mías» holds: none; the
    // ones that differ are counted by the answer, at the import)
    QString error = library.error;
    if (error.isEmpty() && added > 0 && m_user.count() + added > LibraryLimit)
        error = tr("You can have at most %1 macros of your own: nothing was imported").arg(LibraryLimit);
    return { { "ok", error.isEmpty() },
             { "error", error },
             { "count", int(library.macros.count()) },
             { "added", added },
             { "same", same },
             { "conflicts", conflicts } };
}

QVariantMap FxMacros::importMacros(const QUrl &url, const QVariantMap &choices)
{
    auto failed = [this](const QString &error) {
        emit message(error, true);
        return QVariantMap({ { "ok", false }, { "error", error }, { "added", 0 }, { "replaced", 0 },
                             { "skipped", 0 }, { "same", 0 }, { "text", error } });
    };
    const Library library = readLibrary(url);
    if (library.error.isEmpty() == false)
        return failed(library.error);

    // on a copy: all of it goes in, or nothing
    QList<Macro> user = m_user;
    int added = 0, replaced = 0, skipped = 0, same = 0;
    for (Macro m : library.macros)
    {
        const Fate fate = fateOf(user, m);
        if (fate == Fate::Same)
        {
            same++;
            continue;
        }
        const QString choice = choices.value(m.id).toString();
        if (fate == Fate::Conflict && choice == QLatin1String("replace"))
        {
            for (Macro &u : user)
                if (u.id == m.id)
                    u = m;
            replaced++;
            continue;
        }
        if (fate == Fate::Conflict && choice != QLatin1String("both"))
        {
            skipped++;
            continue;
        }
        // a new one; a copy of one of the factory, or both: an id of its own
        if (fate != Fate::New)
            m.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        if (fate == Fate::Conflict)
            m.name = uniqueName(user, m.name, true);
        user.append(m);
        added++;
    }
    // (DMX Total Control: «Mías» stops at LibraryLimit, so any export of it
    // comes in again; the ones already there don't count)
    if (added > 0 && user.count() > LibraryLimit)
        return failed(tr("You can have at most %1 macros of your own: nothing was imported").arg(LibraryLimit));
    if (added + replaced > 0)
    {
        const QList<Macro> before = m_user;
        m_user = user;
        if (write() == false)
        {
            m_user = before;
            return failed(tr("Unable to write %1").arg(QFileInfo(m_path).fileName()));
        }
        emit macrosChanged();
    }
    QStringList parts;
    if (added > 0)
        parts.append(tr("%n macro(s) added", "", added));
    if (replaced > 0)
        parts.append(tr("%n macro(s) replaced", "", replaced));
    if (skipped > 0)
        parts.append(tr("%n macro(s) skipped", "", skipped));
    // (the ones already there go silently: said only when nothing else came)
    if (same > 0 && parts.isEmpty())
        parts.append(tr("%n macro(s) you already had", "", same));
    const QString text = parts.join(QStringLiteral(", "));
    emit message(text, false);
    return { { "ok", true }, { "error", QString() }, { "added", added }, { "replaced", replaced },
             { "skipped", skipped }, { "same", same }, { "text", text } };
}

bool FxMacros::exportMacros(const QStringList &ids, const QUrl &url)
{
    // the user's alone (all of them: none given)
    QJsonArray array;
    for (const Macro &m : std::as_const(m_user))
        if (ids.isEmpty() || ids.contains(m.id))
            array.append(macroToJson(m));
    if (array.isEmpty())
    {
        emit message(tr("No macros of your own to export"), true);
        return false;
    }
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    const QString name = QFileInfo(path).fileName();
    QSaveFile file(path);
    const QByteArray bytes =
        QJsonDocument(QJsonObject({ { "format", "dtc-fx-library" }, { "version", 1 }, { "macros", array } })).toJson();
    if (path.isEmpty() || file.open(QIODevice::WriteOnly) == false || file.write(bytes) != bytes.size() ||
        file.commit() == false)
    {
        emit message(tr("Unable to write %1").arg(name), true);
        return false;
    }
    emit message(tr("%n macro(s) exported to %1", "", int(array.count())).arg(name), false);
    return true;
}

void FxMacros::slotFunctionsChanged()
{
    if (m_showTimer != nullptr)
        m_showTimer->start();
}

void FxMacros::slotFunctionChanged(quint32 id)
{
    // (an FX scene, or one «Este show» had: gone, or no FX scene now)
    const Function *f = m_doc != nullptr ? m_doc->function(id) : nullptr;
    const QString key = QStringLiteral("show:%1").arg(id);
    bool listed = false;
    for (const QVariant &entry : std::as_const(m_shown))
        listed = listed || entry.toMap().value("id").toString() == key;
    if ((listed || (f != nullptr && f->type() == Function::FXSceneType)) && m_showTimer != nullptr)
        m_showTimer->start();
}

void FxMacros::slotCheckShow()
{
    const QVariantList now = showMacros();
    if (now == m_shown)
        return;
    m_shown = now;
    emit showMacrosChanged();
}
