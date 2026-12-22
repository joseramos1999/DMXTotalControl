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

#include <QHash>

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
    /** Inside a row or a column, two fixtures this close across (mm, each
     *  position rounded to it) are in the same place there: the other way
     *  across decides, then the address. The lines of a matrix (10 cm) never
     *  are; one fixture hung on another (1 cm) is */
    constexpr float KSamePlace = 50;

    /** $ids in the reading order of the plan: the fixtures placed on it by
     *  rows from the back, left to right in a row (one over another: the
     *  back one first; the same place: by universe and address); then the
     *  ones without a place, by universe and address. Ids that aren't
     *  fixtures of $doc are left out, repeats too */
    QList<quint32> readingOrder(Doc *doc, const QList<quint32> &ids);
    /** Every fixture of $doc in that order */
    QList<quint32> readingOrder(Doc *doc);

    /** $ids by rows, the rows cut as readingOrder cuts them (from the back):
     *  the row at the back first ($backFirst) or the one at the front, each
     *  one left to right ($leftFirst) or right to left (one over another in
     *  a row: from the back, $backFirst, or from the front). So the reading
     *  order turned round is this with both false, always the same rows. The
     *  ones without a place last, by universe and address. With $heights (mm,
     *  by fixture) as the plan seen from the front: the highest row is the one
     *  at the back */
    QList<quint32> byRows(Doc *doc, const QList<quint32> &ids, bool backFirst, bool leftFirst,
                          const QHash<quint32, int> &heights = QHash<quint32, int>());
    /** $ids by columns, cut from the left as the rows are from the back (up
     *  to 30 cm right of the first fixture of a column): the column on the
     *  left first ($leftFirst) or the one on the right, each one from the
     *  back ($backFirst) or from the front (side by side in a column: from
     *  the left, $leftFirst, or from the right). The ones without a place
     *  last. $heights: as byRows */
    QList<quint32> byColumns(Doc *doc, const QList<quint32> &ids, bool leftFirst, bool backFirst,
                             const QHash<quint32, int> &heights = QHash<quint32, int>());
    /** $ids from both ends of the plan to the middle ($inwards), or from the
     *  middle to both ends: by how far each one is (to the centimetre) from
     *  the middle of their width, the one on the left first when two are as
     *  far, then the one at the back. The ones without a place last */
    QList<quint32> fromEnds(Doc *doc, const QList<quint32> &ids, bool inwards);
}

#endif
