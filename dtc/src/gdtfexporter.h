/*
  DMX Total Control
  gdtfexporter.h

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

#ifndef GDTFEXPORTER_H
#define GDTFEXPORTER_H

#include <QByteArray>
#include <QString>
#include <QColor>
#include <QPair>
#include <QList>

class Fixture;

/**
 * The way back of GdtfImporter: a definition of the library as a GDTF (DIN
 * SPEC 15800), so the rig of a show (PatchManager::sheetMvr) brings its types,
 * whatever they came from. What a definition knows goes in: the modes with
 * their channels (8 and 16 bit), the functions and their names, the colours
 * and pictures of the wheels, the heads, the beam, the travel and the size.
 * Its shape is a plain one: a box, with a yoke and a head when it moves.
 */
class GdtfExporter
{
public:
    /** The .gdtf of a model; $modes: the name of each mode in the file, and a
     *  fixture patched in it */
    static QByteArray write(const QList<QPair<QString, const Fixture *>> &modes);

    /** $text as a name of a GDTF: without the characters its links use */
    static QString plainName(const QString &text);

    /** The way back of GdtfImporter::cieToColor() */
    static QString colorToCie(const QColor &color);
};

#endif
