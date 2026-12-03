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
        int row;
    };

    // (the same place, or no place: by universe and address, then the id)
    bool byAddress(const Place &a, const Place &b)
    {
        if (a.address != b.address)
            return a.address < b.address;
        return a.id < b.id;
    }
}

QList<quint32> PlanOrder::readingOrder(Doc *doc, const QList<quint32> &ids)
{
    QList<Place> placed;
    QList<Place> unplaced;
    if (doc == nullptr)
        return QList<quint32>();
    MonitorProperties *monitor = doc->monitorProperties();

    QSet<quint32> seen;
    for (quint32 id : ids)
    {
        const Fixture *fixture = doc->fixture(id);
        if (fixture == nullptr || seen.contains(id))
            continue;
        seen.insert(id);
        Place place { id, fixture->universeAddress(), 0, 0, 0 };
        if (monitor != nullptr && monitor->containsFixture(id))
        {
            const QVector3D pos = monitor->fixturePosition(id, 0, 0);
            // (a broken number in a show file would break the sort too)
            place.x = qIsFinite(pos.x()) ? pos.x() : 0;
            place.y = qIsFinite(pos.y()) ? pos.y() : 0;
            placed.append(place);
        }
        else
        {
            unplaced.append(place);
        }
    }

    // the rows, from the back: each one starts at the first fixture that is
    // more than a row's depth in front of the first one of the row before.
    // Every key is fixed before the sort: a strict order whatever came first
    std::sort(placed.begin(), placed.end(), [](const Place &a, const Place &b) {
        if (a.y != b.y)
            return a.y < b.y;
        return byAddress(a, b);
    });
    int row = -1;
    float rowStart = 0;
    for (Place &place : placed)
    {
        if (row < 0 || place.y - rowStart > KRowDepth)
        {
            row++;
            rowStart = place.y;
        }
        place.row = row;
    }
    std::sort(placed.begin(), placed.end(), [](const Place &a, const Place &b) {
        if (a.row != b.row)
            return a.row < b.row;
        if (a.x != b.x)
            return a.x < b.x;
        return byAddress(a, b);
    });
    std::sort(unplaced.begin(), unplaced.end(), byAddress);

    QList<quint32> order;
    order.reserve(placed.count() + unplaced.count());
    for (const Place &place : std::as_const(placed))
        order.append(place.id);
    for (const Place &place : std::as_const(unplaced))
        order.append(place.id);
    return order;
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
