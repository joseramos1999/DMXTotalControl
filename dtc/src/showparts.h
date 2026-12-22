/*
  DMX Total Control
  showparts.h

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

#ifndef SHOWPARTS_H
#define SHOWPARTS_H

#include <QByteArray>
#include <QHash>
#include <QSet>
#include <QString>

/**
 * The palettes, the playback pages, the SHOW pages and the mappings of another
 * show, as its file has them, for this one: each names functions, groups,
 * fixtures and palettes by their IDs there. Translated to the IDs here, each
 * manager adds them to what it has (loadXML with $add).
 */
namespace ShowParts
{
    /** What the IDs of the other show are in this one (what isn't there has
     *  nothing here) */
    struct Ids
    {
        QHash<int, int> functions, fixtures, groups, zones, palettes;
        /** The pages of its SHOW that are here too, though its SHOW doesn't come */
        QHash<QString, QString> pages;
        /** The device its mappings go to (empty: the one each says) */
        QString device;
        /** The functions copied from it now, not some of this show with their
         *  name: what the show says of them comes too */
        QSet<int> copied;
        /** The fixtures there that are the same type here: the same channels */
        QSet<int> sameType;
        /** The palettes that come: the others are already here */
        QSet<int> newPalettes;
        /** Added to its playback pages, and to the IDs of its SHOW pages and
         *  sections (-1: its SHOW pages don't come) */
        int firstPlaybackPage = 0;
        int surfaceShift = -1;
        /** The controls of its SHOW ("section cell") that are something else here */
        QSet<QString> otherCells;
        /** How many times something it names has nothing here */
        int missing = 0;
    };

    /** The «Palettes», «Playbacks», «Surface» and «Mappings» of the show $path,
     *  each by its name; $zones: the name of each of its groups of scenes */
    QHash<QString, QByteArray> read(const QString &path, QHash<int, QString> *zones);

    /** $part (one of those) with the IDs of this show */
    QByteArray translated(const QByteArray &part, Ids &ids);
}

#endif
