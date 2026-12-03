/*
  DMX Total Control
  planorder.h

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

#ifndef PLANORDER_H
#define PLANORDER_H

#include <QList>

class Doc;

/**
 * The order of fixtures on the 2D plan, as it is read: the row at the back
 * first, each row left to right. One copy for every tool that orders by the
 * plan («Invertir», ½ ⅓ ¼ and ◀ ▶ of «Programar», later the FX).
 *
 * A row is the fixtures up to 30 cm in front of its first (backmost) one:
 * a raked or diagonal truss is cut into rows from the back, never chained
 * (each fixture compared with its neighbour only would make the order
 * depend on the order the fixtures came in, and break a sort). A position
 * that isn't a number counts as 0
 */
namespace PlanOrder
{
    /** How far in front of the first fixture of a row another one is still
     *  on that row (mm) */
    constexpr float KRowDepth = 300;

    /** $ids in the reading order of the plan: the fixtures placed on it by
     *  rows from the back, left to right in a row (the same place: by
     *  universe and address); then the ones without a place, by universe and
     *  address. Ids that aren't fixtures of $doc are left out, repeats too */
    QList<quint32> readingOrder(Doc *doc, const QList<quint32> &ids);
    /** Every fixture of $doc in that order */
    QList<quint32> readingOrder(Doc *doc);
}

#endif
