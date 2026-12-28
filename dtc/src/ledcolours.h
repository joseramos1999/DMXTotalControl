/*
  DMX Total Control
  ledcolours.h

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

#ifndef LEDCOLOURS_H
#define LEDCOLOURS_H

#include <QString>
#include <QVariantMap>

/**
 * The colours of the SHOW on the LEDs of the pads (no texts here).
 *
 * The RGB pads of the APC mini mk2 and of the APC40 mkII take a colour of a
 * palette of 128 (the velocity of the note). From 4 to 59 the palette goes
 * in families of four: light, full, about 35 % and about 10 % of one hue.
 * The pads of the first APC mini have three colours: 1 green, 3 red, 5
 * yellow (and one more, blinking: 2, 4, 6).
 *
 * The colours the SHOW saves (the first palette of its swatches and the
 * colours of the groups) have their velocity chosen by hand; any other
 * colour takes the full colour of the family nearest to it (in OKLab, its
 * brightness set aside: a dark red is a red), the white or the grey.
 */
namespace LedColours
{
    /** The colour of velocity $velocity (0-127) of the palette of the RGB
     *  pads, "#rrggbb" (lower case); "" out of the palette */
    QString paletteColour(int velocity);
    /** The colour of velocity $velocity of a pad of the first APC mini (1-6:
     *  green, red, yellow; the even ones blink), "" for the others (dark) */
    QString miniColour(int velocity);

    /** The velocity of the palette that shows $colour ("#rrggbb", any case)
     *  on an RGB pad: 2 (grey) to 59; 3 (white) for an invalid colour */
    int velocityOf(const QString &colour);
    /** The same velocity, dim, for an "off" that stays lit on the APC40 mkII
     *  (it has no brightness of its own): the one of about 35 % of its
     *  family, white and grey the darkest grey (1). Any other velocity:
     *  itself */
    int dimOf(int velocity);
    /** The colour of a pad of the first APC mini for $colour: 1 green, 3 red,
     *  5 yellow; -1: none of its three (blue, cyan, violet, white, grey) */
    int miniOf(const QString &colour);

    /** The LED keys of a pad of $controller ("apcmini2", "smcpad",
     *  "apc40mk2", "apcmini") that shows $colour: onValue, pausedValue, offValue (its
     *  colour dim; 0 on the first APC mini, which has no dim one) and
     *  fadeValue. Empty for another controller, and on the first APC mini
     *  for a colour it doesn't have */
    QVariantMap valuesFor(const QString &controller, const QString &colour);

    /** The colour a function shows by its type ("Scene", "Chaser"...): the
     *  same as Theme.functionBaseColor in QML */
    QString functionColour(const QString &type);
}

#endif
