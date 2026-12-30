/*
  DMX Total Control
  patchplan.cpp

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

/* PatchManager: LED matrices, the tools of the 2D plan and what the plan
 * shows live */

#include <QFileInfo>
#include <QVector3D>
#include <QColor>
#include <QUrl>
#include <qmath.h>
#include <cmath>

#include "patchmanager.h"
#include "monitorproperties.h"
#include "qlcfixturemode.h"
#include "qlcfixturedef.h"
#include "inputoutputmap.h"
#include "qlccapability.h"
#include "fixturegroup.h"
#include "qlcchannel.h"
#include "universe.h"
#include "fixture.h"
#include "qlcphysical.h"
#include "programmer.h"
#include "planorder.h"
#include "doc.h"

/* Distance between the pixels of a matrix in the plan, in millimeters */
#define MATRIX_PITCH 100.0
/* Default distance between fixtures placed by the plan tools */
#define ARRANGE_SPACING 600.0

/*********************************************************************
 * LED matrices and strips
 *********************************************************************/

QString PatchManager::addMatrix(const QString &name, int columns, int rows, const QString &components,
                                int universe, int address, const QString &wiring, const QString &start)
{
    static const QStringList componentNames = { "RGB", "BGR", "BRG", "GBR", "GRB", "RGBW", "RBG" };
    int componentIndex = componentNames.indexOf(components.toUpper());
    if (componentIndex < 0)
        return tr("Unknown colour order %1").arg(components);
    Fixture::Components comp = Fixture::Components(componentIndex);
    int perPixel = comp == Fixture::RGBW ? 4 : 3;

    columns = qMax(1, columns);
    rows = qMax(1, rows);
    bool vertical = wiring.startsWith("columns") || wiring == "snakeColumns";
    bool snake = wiring.startsWith("snake");
    bool fromRight = start.endsWith("Right");
    bool fromBottom = start.startsWith("bottom");

    // one fixture per line of pixels, in wiring order
    int lines = vertical ? columns : rows;
    int length = vertical ? rows : columns;
    if (length * perPixel > UNIVERSE_SIZE)
        return tr("A line of %1 pixels needs %2 channels: more than one universe").arg(length).arg(length * perPixel);

    InputOutputMap *ioMap = m_doc->inputOutputMap();
    QString baseName = name.trimmed().isEmpty() ? (rows == 1 ? tr("LED strip") : tr("LED matrix")) : name.trimmed();

    // where each line goes, checked before patching any: all of them or none
    const int lineChannels = length * perPixel;
    QList<QPair<quint32, quint32>> places;
    {
        quint32 uniIdx = quint32(qMax(0, universe));
        quint32 addr = quint32(qMax(1, address) - 1);
        for (int line = 0; line < lines; line++)
        {
            if (addr + quint32(lineChannels) > UNIVERSE_SIZE)
            {
                // the next line starts on the next universe
                uniIdx++;
                addr = 0;
            }
            if (isRangeFree(int(uniIdx), int(addr), lineChannels, Fixture::invalidId()) == false)
                return tr("Addresses %1-%2 of universe %3 are used by another fixture")
                    .arg(addr + 1).arg(addr + quint32(lineChannels)).arg(uniIdx + 1);
            places.append(qMakePair(uniIdx, addr));
            addr += quint32(lineChannels);
        }
    }

    const auto step = record(tr("Add an LED matrix"));
    FixtureGroup *group = new FixtureGroup(m_doc);
    group->setName(baseName);
    group->setSize(QSize(columns, rows));
    if (m_doc->addFixtureGroup(group) == false)
    {
        delete group;
        return tr("Unable to create the group");
    }

    // the plan: the matrix in the middle of the stage, one pixel every
    // MATRIX_PITCH; below the matrices already there, if there is room
    MonitorProperties *monitor = m_doc->monitorProperties();
    QSizeF stage = stageSize();
    qreal x0 = qMax(MATRIX_PITCH / 2, stage.width() / 2 - (columns - 1) * MATRIX_PITCH / 2);
    qreal y0 = qMax(MATRIX_PITCH / 2, stage.height() / 2 - (rows - 1) * MATRIX_PITCH / 2);
    {
        QList<QPointF> spots;
        for (Fixture *other : m_doc->fixtures())
            if (monitor->containsFixture(other->id()))
                spots.append(position(other->id()));
        auto isFree = [&](qreal top) {
            QRectF area(x0 - MATRIX_PITCH / 2, top - MATRIX_PITCH / 2, columns * MATRIX_PITCH, rows * MATRIX_PITCH);
            for (const QPointF &p : std::as_const(spots))
                if (area.contains(p))
                    return false;
            return true;
        };
        for (qreal top = y0; top + (rows - 1) * MATRIX_PITCH <= stage.height(); top += (rows + 1) * MATRIX_PITCH)
        {
            if (isFree(top))
            {
                y0 = top;
                break;
            }
        }
    }

    QLCFixtureDef *def = nullptr;
    QLCFixtureMode *mode = nullptr;
    QList<quint32> added;
    for (int line = 0; line < lines; line++)
    {
        Fixture *fxi = new Fixture(m_doc);
        if (def == nullptr)
        {
            def = fxi->genericRGBPanelDef(length, comp, false);
            mode = fxi->genericRGBPanelMode(def, comp, false, quint32(length * MATRIX_PITCH), quint32(MATRIX_PITCH));
        }
        fxi->setFixtureDefinition(def, mode);

        const quint32 uniIdx = places.at(line).first;
        while (uniIdx >= ioMap->universesCount())
        {
            ioMap->addUniverse();
            ioMap->startUniverses();
        }
        fxi->setUniverse(uniIdx);
        fxi->setAddress(places.at(line).second);
        fxi->setName(lines > 1 ? tr("%1 - %2").arg(baseName).arg(line + 1) : baseName);
        if (m_doc->addFixture(fxi) == false)
        {
            // (checked above: Doc refuses it all the same) the lines patched
            // and the group go too
            delete fxi;
            for (quint32 id : std::as_const(added))
                m_doc->deleteFixture(id);
            m_doc->deleteFixtureGroup(group->id());
            m_doc->refreshChannelCapabilities();
            notifyFixtures();
            emit groupsChanged();
            return tr("Unable to patch line %1").arg(line + 1);
        }
        added.append(fxi->id());

        // where its pixels are: the line, and the direction of its pixels
        int across = vertical ? (fromRight ? columns - 1 - line : line) : (fromBottom ? rows - 1 - line : line);
        bool backwards = vertical ? fromBottom : fromRight;
        if (snake && line % 2 == 1)
            backwards = !backwards;
        for (int h = 0; h < fxi->heads(); h++)
        {
            int along = backwards ? length - 1 - h : h;
            QLCPoint point = vertical ? QLCPoint(across, along) : QLCPoint(along, across);
            group->assignHead(point, GroupHead(fxi->id(), h));
        }

        // in the plan, a bar of pixels turned to the way they run
        qreal cx = vertical ? x0 + across * MATRIX_PITCH : x0 + (columns - 1) * MATRIX_PITCH / 2;
        qreal cy = vertical ? y0 + (rows - 1) * MATRIX_PITCH / 2 : y0 + across * MATRIX_PITCH;
        qreal rotation = vertical ? (backwards ? 270 : 90) : (backwards ? 180 : 0);
        monitor->setFixturePosition(fxi->id(), 0, 0, QVector3D(float(cx), float(cy), 0));
        monitor->setFixtureRotation(fxi->id(), 0, 0, QVector3D(0, 0, float(rotation)));
    }

    m_doc->setModified();
    notifyFixtures();
    emit groupsChanged();
    return QString();
}

/*********************************************************************
 * 2D plan tools
 *********************************************************************/

QPointF PatchManager::position(quint32 id, bool front) const
{
    MonitorProperties *monitor = m_doc->monitorProperties();
    if (monitor->containsFixture(id) == false)
        return QPointF();
    QVector3D p = monitor->fixturePosition(id, 0, 0);
    return QPointF(p.x(), front ? -heightOf(id) : p.y());
}

void PatchManager::setPositions(const QHash<quint32, QPointF> &positions, bool front)
{
    const auto step = record(tr("Move %n fixture(s)", "", int(positions.count())));
    MonitorProperties *monitor = m_doc->monitorProperties();
    QSizeF stage = stageSize();
    for (auto it = positions.cbegin(); it != positions.cend(); ++it)
    {
        qreal x = qBound(0.0, it.value().x(), stage.width());
        // (from the front, the depth stays, also off the stage)
        qreal y = front ? position(it.key()).y() : qBound(0.0, it.value().y(), stage.height());
        monitor->setFixturePosition(it.key(), 0, 0, QVector3D(float(x), float(y), 0));
        // (moved to a side only: one without a height still has none)
        const int height = qBound(0, qRound(-it.value().y()), 100000);
        if (front && height != heightOf(it.key()))
            m_aims[it.key()].height = height;
    }
    if (positions.isEmpty() == false)
    {
        m_doc->setModified();
        notifyFixtures();
    }
}

static QList<quint32> existing(Doc *doc, const QVariantList &ids)
{
    QList<quint32> list;
    for (const QVariant &v : ids)
        if (doc->fixture(v.toUInt()) != nullptr && list.contains(v.toUInt()) == false)
            list.append(v.toUInt());
    return list;
}

/** From the front: none of $positions under the floor, all of them higher */
static void offTheFloor(QHash<quint32, QPointF> &positions)
{
    qreal under = 0;
    for (const QPointF &p : std::as_const(positions))
        under = qMax(under, p.y());
    for (QPointF &p : positions)
        p.ry() -= under;
}

void PatchManager::arrange(const QVariantList &ids, const QString &shape, const QVariantMap &options)
{
    QList<quint32> fixtures = existing(m_doc, ids);
    int n = fixtures.count();
    if (n == 0)
        return;

    // around the centre of the fixtures, where they are now
    const bool front = options.value("front").toBool();
    QPointF centre;
    for (quint32 id : fixtures)
        centre += position(id, front);
    centre /= n;

    qreal spacing = options.value("spacing", ARRANGE_SPACING).toDouble();
    QHash<quint32, QPointF> positions;
    if (shape == "circle")
    {
        qreal radius = options.value("radius", qMax(spacing * n / (2 * M_PI), spacing)).toDouble();
        for (int i = 0; i < n; i++)
        {
            // the first one at the top, clockwise
            qreal angle = -M_PI / 2 + 2 * M_PI * i / n;
            positions.insert(fixtures.at(i), centre + QPointF(radius * qCos(angle), radius * qSin(angle)));
        }
    }
    else if (shape == "grid")
    {
        int columns = qMax(1, options.value("columns", qCeil(qSqrt(n))).toInt());
        int rows = (n + columns - 1) / columns;
        QString order = options.value("order", "rows").toString();
        bool byColumns = order.endsWith("olumns");
        bool snake = order.startsWith("snake");
        int lineLength = byColumns ? rows : columns;
        for (int i = 0; i < n; i++)
        {
            int line = i / lineLength;
            int along = i % lineLength;
            if (snake && line % 2 == 1)
                along = lineLength - 1 - along;
            int col = byColumns ? line : along;
            int row = byColumns ? along : line;
            positions.insert(fixtures.at(i), centre + QPointF((col - (columns - 1) / 2.0) * spacing,
                                                              (row - (rows - 1) / 2.0) * spacing));
        }
    }
    else
    {
        // a line, left to right or front to back
        bool vertical = options.value("vertical").toBool();
        for (int i = 0; i < n; i++)
        {
            qreal offset = (i - (n - 1) / 2.0) * spacing;
            positions.insert(fixtures.at(i), centre + (vertical ? QPointF(0, offset) : QPointF(offset, 0)));
        }
    }
    if (front)
        offTheFloor(positions);
    setPositions(positions, front);
}

void PatchManager::placeAlong(const QVariantList &ids, const QPointF &from, const QPointF &to)
{
    const QList<quint32> fixtures = existing(m_doc, ids);
    // along the part of the line on the stage: off it, they would pile up on
    // its side
    const QPointF way = to - from;
    qreal first = 0, last = 1;
    const auto within = [&first, &last](qreal start, qreal step, qreal most) {
        if (qFuzzyIsNull(step))
            return;
        first = qMax(first, qMin(-start / step, (most - start) / step));
        last = qMin(last, qMax(-start / step, (most - start) / step));
    };
    within(from.x(), way.x(), stageSize().width());
    within(from.y(), way.y(), stageSize().height());
    if (last <= first)
    {
        first = 0;
        last = 1;
    }
    QHash<quint32, QPointF> positions;
    for (int i = 0; i < fixtures.count(); i++)
        positions.insert(fixtures.at(i), from + way * (first + (last - first) * ((i + 0.5) / fixtures.count())));
    setPositions(positions);
}

void PatchManager::align(const QVariantList &ids, const QString &how, bool front)
{
    QList<quint32> fixtures = existing(m_doc, ids);
    if (fixtures.count() < 2)
        return;

    bool horizontal = how == "left" || how == "right" || how == "centerX";
    qreal target = how == "left" || how == "top" ? 1e9 : (how == "right" || how == "bottom" ? -1e9 : 0);
    for (quint32 id : fixtures)
    {
        qreal v = horizontal ? position(id).x() : position(id, front).y();
        if (how == "left" || how == "top")
            target = qMin(target, v);
        else if (how == "right" || how == "bottom")
            target = qMax(target, v);
        else
            target += v / fixtures.count();
    }

    QHash<quint32, QPointF> positions;
    for (quint32 id : fixtures)
    {
        QPointF p = position(id, front);
        positions.insert(id, horizontal ? QPointF(target, p.y()) : QPointF(p.x(), target));
    }
    setPositions(positions, front);
}

void PatchManager::distribute(const QVariantList &ids, const QString &axis, bool front)
{
    QList<quint32> fixtures = existing(m_doc, ids);
    if (fixtures.count() < 3)
        return;

    bool horizontal = axis != "vertical";
    std::sort(fixtures.begin(), fixtures.end(), [&](quint32 a, quint32 b) {
        return horizontal ? position(a).x() < position(b).x() : position(a, front).y() < position(b, front).y();
    });
    qreal first = horizontal ? position(fixtures.first()).x() : position(fixtures.first(), front).y();
    qreal last = horizontal ? position(fixtures.last()).x() : position(fixtures.last(), front).y();
    qreal step = (last - first) / (fixtures.count() - 1);

    QHash<quint32, QPointF> positions;
    for (int i = 0; i < fixtures.count(); i++)
    {
        QPointF p = position(fixtures.at(i), front);
        qreal v = first + step * i;
        positions.insert(fixtures.at(i), horizontal ? QPointF(v, p.y()) : QPointF(p.x(), v));
    }
    setPositions(positions, front);
}

QVariantList PatchManager::planOrder(const QVariantList &ids, bool columns, bool leftFirst, bool backFirst, bool front) const
{
    QList<quint32> list;
    QHash<quint32, int> heights;
    for (const QVariant &v : ids)
    {
        list.append(v.toUInt());
        if (front)
            heights.insert(v.toUInt(), heightOf(v.toUInt()));
    }
    // (the rows and columns of the tools of «Programar»: one copy)
    const QList<quint32> order = columns ? PlanOrder::byColumns(m_doc, list, leftFirst, backFirst, heights)
                                         : PlanOrder::byRows(m_doc, list, backFirst, leftFirst, heights);
    QVariantList out;
    for (quint32 id : order)
        out.append(id);
    return out;
}

void PatchManager::rotate(const QVariantList &ids, qreal degrees, bool front)
{
    QList<quint32> fixtures = existing(m_doc, ids);
    if (fixtures.isEmpty())
        return;

    QPointF centre;
    for (quint32 id : fixtures)
        centre += position(id, front);
    centre /= fixtures.count();

    const auto step = record(tr("Rotate %n fixture(s)", "", int(fixtures.count())));
    qreal rad = qDegreesToRadians(degrees);
    MonitorProperties *monitor = m_doc->monitorProperties();
    QHash<quint32, QPointF> positions;
    for (quint32 id : fixtures)
    {
        QPointF d = position(id, front) - centre;
        positions.insert(id, centre + QPointF(d.x() * qCos(rad) - d.y() * qSin(rad),
                                              d.x() * qSin(rad) + d.y() * qCos(rad)));
        // each one turns on itself too (its turn is the one seen from above)
        if (front)
            continue;
        QVector3D rot = monitor->fixtureRotation(id, 0, 0);
        float z = float(std::fmod(rot.z() + degrees + 360.0, 360.0));
        monitor->setFixtureRotation(id, 0, 0, QVector3D(rot.x(), rot.y(), z));
    }
    if (front)
        offTheFloor(positions);
    setPositions(positions, front);
}

void PatchManager::placeBeside(const QList<QPair<quint32, quint32>> &made, int count)
{
    MonitorProperties *monitor = m_doc->monitorProperties();
    const QSizeF stage = stageSize();
    // (between two fixtures side by side, mm)
    const qreal gap = 1000.0;
    QList<QPointF> taken;
    for (const Fixture *fxi : m_doc->fixtures())
        if (monitor->containsFixture(fxi->id()))
            taken.append(position(fxi->id()));
    QRectF box;
    for (int i = 0; i < qMin(count, int(made.count())); i++)
    {
        if (monitor->containsFixture(made.at(i).second) == false)
            continue;
        const QPointF p = position(made.at(i).second);
        box = box.isNull() ? QRectF(p, QSizeF(0.001, 0.001)) : box.united(QRectF(p, QSizeF(0.001, 0.001)));
    }
    const QSizeF step(box.width() + gap, box.height() + gap);
    QHash<quint32, QPointF> positions;
    for (int row = 0; row * count < made.count(); row++)
    {
        const QList<QPair<quint32, quint32>> copies = made.mid(row * count, count);
        bool placed = false;
        for (int away = 1; away <= row + 1 && placed == false; away++)
        {
            for (const QPointF &way : { QPointF(1, 0), QPointF(-1, 0), QPointF(0, 1), QPointF(0, -1) })
            {
                QHash<quint32, QPointF> spots;
                const bool fits = std::all_of(copies.cbegin(), copies.cend(), [&](const QPair<quint32, quint32> &pair) {
                    if (monitor->containsFixture(pair.second) == false)
                        return true;
                    const QPointF p = position(pair.second) + QPointF(way.x() * away * step.width(), way.y() * away * step.height());
                    spots.insert(pair.first, p);
                    return QRectF(QPointF(0, 0), stage).contains(p) &&
                           std::none_of(taken.cbegin(), taken.cend(), [&p, gap](const QPointF &other) {
                               return QLineF(p, other).length() < gap / 3.0;
                           });
                });
                if (fits == false)
                    continue;
                positions.insert(spots);
                taken.append(spots.values());
                placed = true;
                break;
            }
        }
    }
    setPositions(positions);
    // (the others: where there is room)
    autoLayout(false);
}

void PatchManager::moveFixtures(const QVariantList &ids, qreal dx, qreal dy, qreal snap, bool front)
{
    const QList<quint32> fixtures = existing(m_doc, ids);
    // all of them as far as the first one that gets to an edge (from the
    // front, to the floor): they keep their places among them
    const QSizeF stage = stageSize();
    const qreal low = front ? -100000.0 : 0.0, high = front ? 0.0 : stage.height();
    for (quint32 id : fixtures)
    {
        const QPointF p = position(id, front);
        dx = qBound(qMin(0.0, -p.x()), dx, qMax(0.0, stage.width() - p.x()));
        dy = qBound(qMin(0.0, low - p.y()), dy, qMax(0.0, high - p.y()));
    }
    QHash<quint32, QPointF> positions;
    for (quint32 id : fixtures)
    {
        QPointF p = position(id, front) + QPointF(dx, dy);
        if (snap > 0)
            p = QPointF(qRound(p.x() / snap) * snap, qRound(p.y() / snap) * snap);
        positions.insert(id, p);
    }
    setPositions(positions, front);
}

void PatchManager::setFixtureShape(const QVariantList &ids, const QString &shape)
{
    const auto step = record(tr("Look on the plan"));
    for (quint32 id : existing(m_doc, ids))
    {
        if (shape == "square" || shape == "rectangle")
            m_shapes.insert(id, shape);
        else
            m_shapes.remove(id);
    }
    m_doc->setModified();
    notifyFixtures();
}

void PatchManager::clearPlan()
{
    m_shapes.clear();
    m_icons.clear();
    m_importIcons.clear();
    m_importTypes.clear();
    m_aims.clear();
    m_importIds.clear();
    // (until the fixtures go, each one is protected as its kind says)
    m_effects.clear();
    m_effectKinds.clear();
}

/*********************************************************************
 * Follow
 *********************************************************************/

// a moving head: it has pan or tilt (not just a rotation or a speed)
static bool aimable(const Fixture *fxi)
{
    if (fxi == nullptr)
        return false;
    for (quint32 c = 0; c < fxi->channels(); c++)
    {
        if (Programmer::isPositionChannel(fxi->channel(c)))
            return true;
    }
    return false;
}

AimMount PatchManager::aimMount(quint32 id, bool *guessed, const Fixture *as) const
{
    AimMount mount;
    AimSetup setup = m_aims.value(id);
    // (as another model: what was set for this one says nothing of it)
    if (as != nullptr && sameModel(as, m_doc->fixture(id)) == false)
        setup.panRange = setup.tiltRange = 0;
    MonitorProperties *monitor = m_doc->monitorProperties();
    if (monitor != nullptr && monitor->containsFixture(id))
    {
        const QVector3D pos = monitor->fixturePosition(id, 0, 0);
        mount.position = QVector3D(pos.x(), pos.y(), 0);
        mount.facing = monitor->fixtureRotation(id, 0, 0).z();
    }
    mount.hanging = setup.standing == false;
    mount.position.setZ(heightOf(id));

    // the travel: its own, its definition's, or the usual one of a moving head
    int panDefinition = 0, tiltDefinition = 0;
    const Fixture *fxi = as != nullptr ? as : m_doc->fixture(id);
    if (fxi != nullptr && fxi->fixtureMode() != nullptr)
    {
        const QLCPhysical physical = fxi->fixtureMode()->physical();
        panDefinition = physical.focusPanMax();
        tiltDefinition = physical.focusTiltMax();
        mount.mirror = physical.focusType() == QLatin1String("Mirror");
    }
    mount.panRange = setup.panRange > 0 ? setup.panRange : (panDefinition > 0 ? panDefinition : 540);
    mount.tiltRange = setup.tiltRange > 0 ? setup.tiltRange : (tiltDefinition > 0 ? tiltDefinition : 270);
    mount.panInverted = setup.panInverted;
    mount.tiltInverted = setup.tiltInverted;
    if (guessed != nullptr)
        *guessed = (setup.panRange <= 0 && panDefinition <= 0) || (setup.tiltRange <= 0 && tiltDefinition <= 0);
    return mount;
}

int PatchManager::heightOf(quint32 id) const
{
    const AimSetup setup = m_aims.value(id);
    return setup.height >= 0 ? setup.height : setup.standing ? 0 : defaultHeight();
}

bool PatchManager::aimHeightGuessed(quint32 id) const
{
    const AimSetup setup = m_aims.value(id);
    return setup.standing == false && setup.height < 0;
}

QVariantMap PatchManager::aimSettings(const QVariantList &ids) const
{
    QVariantMap settings;
    QStringList mixed;
    auto add = [&settings, &mixed](const QVariantMap &one, bool first) {
        for (auto it = one.cbegin(); it != one.cend(); ++it)
        {
            if (first)
                settings.insert(it.key(), it.value());
            else if (settings.value(it.key()) != it.value() && mixed.contains(it.key()) == false)
                mixed.append(it.key());
        }
    };
    int heights = 0, count = 0;
    for (quint32 id : existing(m_doc, ids))
    {
        const Fixture *fxi = m_doc->fixture(id);
        add({ { "height", heightOf(id) } }, heights++ == 0);
        if (aimable(fxi) == false)
            continue;
        const AimSetup setup = m_aims.value(id);
        const AimMount mount = aimMount(id);
        const QLCPhysical physical = fxi->fixtureMode() != nullptr ? fxi->fixtureMode()->physical() : QLCPhysical();
        add({
            { "standing", setup.standing },
            { "facing", qRound(std::fmod(std::fmod(mount.facing, 360.0) + 360.0, 360.0)) % 360 },
            { "panRange", setup.panRange },
            { "tiltRange", setup.tiltRange },
            { "panDefinition", physical.focusPanMax() },
            { "tiltDefinition", physical.focusTiltMax() },
            { "panInverted", setup.panInverted },
            { "tiltInverted", setup.tiltInverted },
            { "mirror", mount.mirror },
        }, count++ == 0);
    }
    settings.insert("heights", heights);
    settings.insert("count", count);
    settings.insert("mixed", mixed);
    return settings;
}

void PatchManager::setAimSetting(const QVariantList &ids, const QString &key, const QVariant &value)
{
    const auto step = record(tr("Height and orientation of %n fixture(s)", "", int(ids.count())), ids, "aim " + key);
    MonitorProperties *monitor = m_doc->monitorProperties();
    bool changed = false;
    for (quint32 id : existing(m_doc, ids))
    {
        if (key != "height" && aimable(m_doc->fixture(id)) == false)
            continue;
        // the way it faces is its turn in the plan
        if (key == "facing")
        {
            if (monitor == nullptr || monitor->containsFixture(id) == false)
                continue;
            QVector3D rotation = monitor->fixtureRotation(id, 0, 0);
            rotation.setZ(std::fmod(std::fmod(value.toDouble(), 360.0) + 360.0, 360.0));
            monitor->setFixtureRotation(id, 0, 0, rotation);
            changed = true;
            continue;
        }
        AimSetup setup = m_aims.value(id);
        if (key == "height")
            setup.height = qBound(0, value.toInt(), 100000);
        else if (key == "standing")
            setup.standing = value.toBool();
        else if (key == "panRange")
            setup.panRange = qBound(0, value.toInt(), 1080);
        else if (key == "tiltRange")
            setup.tiltRange = qBound(0, value.toInt(), 1080);
        else if (key == "panInverted")
            setup.panInverted = value.toBool();
        else if (key == "tiltInverted")
            setup.tiltInverted = value.toBool();
        else
            return;
        if (setup.isDefault())
            m_aims.remove(id);
        else
            m_aims.insert(id, setup);
        changed = true;
    }
    if (changed)
    {
        m_doc->setModified();
        notifyFixtures();
    }
}

/*********************************************************************
 * What the plan shows live
 *********************************************************************/

QVariantList PatchManager::liveStates() const
{
    QList<Universe *> universes = m_doc->inputOutputMap()->claimUniverses();
    // what each universe sends: dimmer limits, grand master and the output
    // stage included (a protected special effect disarmed sends 0, parks,
    // the show stop), before the pan/tilt swaps. Read once each
    QVector<QByteArray> sent(universes.count());
    for (int u = 0; u < universes.count(); u++)
        sent[u] = universes.at(u)->finalValues();
    m_doc->inputOutputMap()->releaseUniverses(false);
    return statesOf(sent);
}

QVariantList PatchManager::statesOf(const QVector<QByteArray> &sent) const
{
    QVariantList list;
    for (Fixture *fxi : m_doc->fixtures())
    {
        if (fxi->universe() >= quint32(sent.count()))
            continue;
        const QByteArray &values = sent.at(int(fxi->universe()));
        auto value = [&](quint32 channel) -> int {
            if (channel == QLCChannel::invalid())
                return -1;
            const int address = int(fxi->address() + channel);
            return address < values.size() ? uchar(values.at(address)) : 0;
        };
        auto level = [&](quint32 channel) { return qMax(0, value(channel)) / 255.0; };

        // the dimmer of the fixture and of each head
        quint32 master = fxi->masterIntensityChannel();
        qreal dimmer = master != QLCChannel::invalid() ? level(master) : 1.0;

        // channels by group: the first coarse one (colour wheel, gobo, shutter)
        quint32 wheel = QLCChannel::invalid(), gobo = QLCChannel::invalid(), shutter = QLCChannel::invalid();
        for (quint32 c = 0; c < fxi->channels(); c++)
        {
            const QLCChannel *ch = fxi->channel(c);
            if (ch == nullptr || ch->controlByte() != QLCChannel::MSB)
                continue;
            if (ch->group() == QLCChannel::Colour && wheel == QLCChannel::invalid())
                wheel = c;
            else if (ch->group() == QLCChannel::Gobo && gobo == QLCChannel::invalid())
                gobo = c;
            else if (ch->group() == QLCChannel::Shutter && shutter == QLCChannel::invalid())
                shutter = c;
        }

        // a colour wheel slot with its colour
        QColor wheelColour;
        if (wheel != QLCChannel::invalid())
        {
            QLCCapability *cap = fxi->channel(wheel)->searchCapability(uchar(value(wheel)));
            if (cap != nullptr && (cap->presetType() == QLCCapability::SingleColor ||
                                   cap->presetType() == QLCCapability::DoubleColor))
                wheelColour = cap->resource(0).value<QColor>();
        }

        QVariantList colors;
        qreal brightest = 0;
        int heads = qMax(1, fxi->heads());
        for (int h = 0; h < heads; h++)
        {
            qreal headDimmer = dimmer;
            quint32 intensity = fxi->channelNumber(QLCChannel::Intensity, QLCChannel::MSB, h);
            if (intensity != QLCChannel::invalid() && intensity != master)
                headDimmer *= level(intensity);
            else if (intensity == QLCChannel::invalid() && master == QLCChannel::invalid())
                headDimmer = 1.0;

            qreal r = 1, g = 1, b = 1;
            QVector<quint32> rgb = fxi->rgbChannels(h);
            QVector<quint32> cmy = fxi->cmyChannels(h);
            if (rgb.count() == 3)
            {
                r = level(rgb.at(0)); g = level(rgb.at(1)); b = level(rgb.at(2));
                // a white led adds to the three
                for (quint32 c : fxi->head(h).channels())
                {
                    const QLCChannel *ch = fxi->channel(c);
                    if (ch != nullptr && ch->group() == QLCChannel::Intensity && ch->colour() == QLCChannel::White)
                    {
                        qreal w = level(c);
                        r = qMin(1.0, r + w); g = qMin(1.0, g + w); b = qMin(1.0, b + w);
                    }
                }
                // RGB without a dimmer: the colour is the light
                if (master == QLCChannel::invalid() && intensity == QLCChannel::invalid())
                    headDimmer = 1.0;
            }
            else if (cmy.count() == 3)
            {
                r = 1 - level(cmy.at(0)); g = 1 - level(cmy.at(1)); b = 1 - level(cmy.at(2));
            }
            else if (wheelColour.isValid())
            {
                r = wheelColour.redF(); g = wheelColour.greenF(); b = wheelColour.blueF();
            }
            else if (master == QLCChannel::invalid() && intensity == QLCChannel::invalid())
            {
                // no dimmer at all (smoke, scanners without one): nothing to show
                headDimmer = 0;
            }

            r *= headDimmer; g *= headDimmer; b *= headDimmer;
            brightest = qMax(brightest, qMax(r, qMax(g, b)));
            colors.append(QColor::fromRgbF(float(r), float(g), float(b)).name());
        }

        bool strobe = false;
        if (shutter != QLCChannel::invalid())
        {
            QLCCapability *cap = fxi->channel(shutter)->searchCapability(uchar(value(shutter)));
            strobe = cap != nullptr && ((cap->preset() >= QLCCapability::StrobeSlowToFast &&
                                         cap->preset() <= QLCCapability::PulseFreqRange) ||
                                        cap->name().contains("strobe", Qt::CaseInsensitive));
        }

        QString goboName, goboImage;
        if (gobo != QLCChannel::invalid())
        {
            QLCCapability *cap = fxi->channel(gobo)->searchCapability(uchar(value(gobo)));
            bool open = cap == nullptr || cap->name().contains("open", Qt::CaseInsensitive) ||
                        cap->name().contains("abiert", Qt::CaseInsensitive) || cap->preset() == QLCCapability::GoboMacro;
            if (open == false)
            {
                goboName = cap->name();
                QString path = cap->resource(0).toString();
                if (cap->presetType() == QLCCapability::Picture)
                {
                    goboImage = m_goboImages.value(path);
                    if (goboImage.isEmpty() && QFileInfo::exists(path))
                        m_goboImages.insert(path, goboImage = QUrl::fromLocalFile(path).toString());
                }
            }
        }

        QVariantMap state;
        state.insert("id", fxi->id());
        state.insert("dimmer", brightest);
        state.insert("colors", colors);
        state.insert("strobe", strobe && brightest > 0.02);
        state.insert("gobo", goboName);
        state.insert("goboImage", goboImage);
        list.append(state);
    }
    return list;
}
