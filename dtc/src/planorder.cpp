/*
  DMX Total Control
  planorder.cpp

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

#include <QSet>
#include <QVector3D>
#include <algorithm>
#include <cmath>

#include "planorder.h"

#include "monitorproperties.h"
#include "fixture.h"
#include "doc.h"

namespace
{
    struct Place
    {
        quint32 id;
        quint32 address;
        float x;
        float y;
        /** Its row or its column (or how far from the middle) */
        int band;
        /** x and y to PlanOrder::KSamePlace: the order inside a row or a column */
        int px;
        int py;
    };

    int samePlace(float v)
    {
        return int(qBound(-1e9, std::floor(double(v) / PlanOrder::KSamePlace + 0.5), 1e9));
    }

    // (the same place, or no place: by universe and address, then the id)
    bool byAddress(const Place &a, const Place &b)
    {
        if (a.address != b.address)
            return a.address < b.address;
        return a.id < b.id;
    }

    /** The fixtures of $ids placed on the plan of $doc and those without a
     *  place (by universe and address), each one once; the ids that aren't
     *  fixtures of $doc left out. With $heights, seen from the front */
    void collect(Doc *doc, const QList<quint32> &ids, QList<Place> &placed, QList<Place> &unplaced,
                 const QHash<quint32, int> &heights = QHash<quint32, int>())
    {
        if (doc == nullptr)
            return;
        MonitorProperties *monitor = doc->monitorProperties();
        QSet<quint32> seen;
        for (quint32 id : ids)
        {
            const Fixture *fixture = doc->fixture(id);
            if (fixture == nullptr || seen.contains(id))
                continue;
            seen.insert(id);
            Place place { id, fixture->universeAddress(), 0, 0, 0, 0, 0 };
            if (monitor != nullptr && monitor->containsFixture(id))
            {
                const QVector3D pos = monitor->fixturePosition(id, 0, 0);
                // (a broken number in a show file would break the sort too)
                place.x = qIsFinite(pos.x()) ? pos.x() : 0;
                place.y = heights.isEmpty() == false ? float(-heights.value(id)) : qIsFinite(pos.y()) ? pos.y() : 0;
                place.px = samePlace(place.x);
                place.py = samePlace(place.y);
                placed.append(place);
            }
            else
            {
                unplaced.append(place);
            }
        }
        std::sort(unplaced.begin(), unplaced.end(), byAddress);
    }

    /** The rows ($rows: along the depth, from the back) or the columns (from
     *  the left): each one starts at the first fixture that is more than a
     *  row's depth past the first one of the one before. Every key is fixed
     *  before the sorts: a strict order whatever came first */
    void cut(QList<Place> &placed, bool rows)
    {
        std::sort(placed.begin(), placed.end(), [rows](const Place &a, const Place &b) {
            const float ka = rows ? a.y : a.x;
            const float kb = rows ? b.y : b.x;
            if (ka != kb)
                return ka < kb;
            return byAddress(a, b);
        });
        int band = -1;
        float start = 0;
        for (Place &place : placed)
        {
            const float key = rows ? place.y : place.x;
            if (band < 0 || key - start > PlanOrder::KRowDepth)
            {
                band++;
                start = key;
            }
            place.band = band;
        }
    }

    QList<quint32> idsOf(const QList<Place> &placed, const QList<Place> &unplaced)
    {
        QList<quint32> order;
        order.reserve(placed.count() + unplaced.count());
        for (const Place &place : placed)
            order.append(place.id);
        for (const Place &place : unplaced)
            order.append(place.id);
        return order;
    }
}

QList<quint32> PlanOrder::readingOrder(Doc *doc, const QList<quint32> &ids)
{
    return byRows(doc, ids, true, true);
}

QList<quint32> PlanOrder::readingOrder(Doc *doc)
{
    QList<quint32> ids;
    if (doc == nullptr)
        return ids;
    for (const Fixture *fixture : doc->fixtures())
        ids.append(fixture->id());
    return readingOrder(doc, ids);
}

QList<quint32> PlanOrder::byRows(Doc *doc, const QList<quint32> &ids, bool backFirst, bool leftFirst,
                                 const QHash<quint32, int> &heights)
{
    QList<Place> placed;
    QList<Place> unplaced;
    collect(doc, ids, placed, unplaced, heights);
    cut(placed, true);
    std::sort(placed.begin(), placed.end(), [backFirst, leftFirst](const Place &a, const Place &b) {
        if (a.band != b.band)
            return backFirst ? a.band < b.band : a.band > b.band;
        if (a.px != b.px)
            return leftFirst ? a.px < b.px : a.px > b.px;
        // (one over another in a row, as the lines of a matrix: by depth)
        if (a.py != b.py)
            return backFirst ? a.py < b.py : a.py > b.py;
        // (the same place: by address, the other way round too)
        return leftFirst ? byAddress(a, b) : byAddress(b, a);
    });
    return idsOf(placed, unplaced);
}

QList<quint32> PlanOrder::byColumns(Doc *doc, const QList<quint32> &ids, bool leftFirst, bool backFirst,
                                    const QHash<quint32, int> &heights)
{
    QList<Place> placed;
    QList<Place> unplaced;
    collect(doc, ids, placed, unplaced, heights);
    cut(placed, false);
    std::sort(placed.begin(), placed.end(), [leftFirst, backFirst](const Place &a, const Place &b) {
        if (a.band != b.band)
            return leftFirst ? a.band < b.band : a.band > b.band;
        if (a.py != b.py)
            return backFirst ? a.py < b.py : a.py > b.py;
        // (side by side in a column, as a straight row closer than 30 cm:
        // across)
        if (a.px != b.px)
            return leftFirst ? a.px < b.px : a.px > b.px;
        return backFirst ? byAddress(a, b) : byAddress(b, a);
    });
    return idsOf(placed, unplaced);
}

QList<quint32> PlanOrder::fromEnds(Doc *doc, const QList<quint32> &ids, bool inwards)
{
    QList<Place> placed;
    QList<Place> unplaced;
    collect(doc, ids, placed, unplaced);
    if (placed.isEmpty())
        return idsOf(placed, unplaced);
    float low = placed.first().x;
    float high = low;
    for (const Place &place : std::as_const(placed))
    {
        low = qMin(low, place.x);
        high = qMax(high, place.x);
    }
    // how far from the middle, to the centimetre (a rig placed by hand is
    // never exact: both ends of a line still go together)
    const double middle = (double(low) + double(high)) / 2;
    for (Place &place : placed)
        place.band = int(qMin(qAbs(double(place.x) - middle) / 10 + 0.5, 1e9));
    std::sort(placed.begin(), placed.end(), [inwards](const Place &a, const Place &b) {
        if (a.band != b.band)
            return inwards ? a.band > b.band : a.band < b.band;
        if (a.x != b.x)
            return a.x < b.x;
        if (a.y != b.y)
            return a.y < b.y;
        return byAddress(a, b);
    });
    return idsOf(placed, unplaced);
}
