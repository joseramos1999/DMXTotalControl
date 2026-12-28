/*
  DMX Total Control
  ledcolours.cpp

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

#include <QColor>
#include <QHash>
#include <QStringList>
#include <cmath>

#include "ledcolours.h"

/** The palette of the RGB pads, by velocity (as the controllers' manuals
 *  give it; not tried on them) */
static const QStringList &palette()
{
    static const QStringList colours = QStringLiteral(
        "000000 1e1e1e 7f7f7f ffffff ff4c4c ff0000 590000 190000 ffbd6c ff5400 591d00 271b00 ffff4c ffff00 595900 191900 "
        "88ff4c 54ff00 1d5900 142b00 4cff4c 00ff00 005900 001900 4cff5e 00ff19 00590d 001902 4cff88 00ff55 00591d 001f12 "
        "4cffb7 00ff99 005935 001912 4cc3ff 00a9ff 004152 001019 4c88ff 0055ff 001d59 000819 4c4cff 0000ff 000059 000019 "
        "874cff 5400ff 190064 0f0030 ff4cff ff00ff 590059 190019 ff4c87 ff0054 59001d 220013 ff1500 993500 795100 436400 "
        "033900 005735 00547f 0000ff 00454f 2500cc 7f7f7f 202020 ff0000 bdff2d afed06 64ff09 108b00 00ff87 00a9ff 002aff "
        "3f00ff 7a00ff b21a7d 402100 ff4a00 88e106 72ff15 00ff00 3bff26 59ff71 38ffcc 5b8aff 3151c6 877fe9 d31dff ff005d "
        "ff7f00 b9b000 90ff00 835d07 392b00 144c10 0d5038 15152a 16205a 693c1c a8000a de513d d86a1c ffe126 9ee12f 67b50f "
        "1e1e30 dcff6b 80ffbd 9a99ff 8e66ff 404040 757575 e0ffff a00000 350000 1ad000 074200 b9b000 3f3100 b35f00 4b1502")
        .split(' ', Qt::SkipEmptyParts);
    return colours;
}

/** The families of the palette: 4-59, four each (light, full, ~35 %, ~10 %) */
static constexpr int FIRST_FAMILY = 4;
static constexpr int LAST_FAMILY = 59;
static constexpr int WHITE = 3;
static constexpr int GREY = 2;
static constexpr int DARK_GREY = 1;

/** The colours the SHOW saves (its swatches, the colours of the groups):
 *  their velocity, chosen by hand to look like them on the pads */
static const QHash<QString, int> &savedColours()
{
    static const QHash<QString, int> velocities = {
        { "#e5484d", 5 },   // red
        { "#d63939", 5 },   // red (groups)
        { "#f76707", 9 },   // orange
        { "#f5a524", 13 },  // yellow
        { "#f59f00", 8 },   // amber (groups)
        { "#30a46c", 21 },  // green
        { "#2fb344", 21 },  // green (groups)
        { "#74b816", 16 },  // lime (groups)
        { "#17a2b8", 37 },  // cyan
        { "#3d8bfd", 41 },  // blue
        { "#ae3ec9", 48 },  // violet
        { "#d6336c", 56 },  // pink
        { "#e7e9ef", WHITE },
        { "#5d6475", GREY },
    };
    return velocities;
}

/** The same colours on the first APC mini: 1 green, 3 red, 5 yellow, -1 none */
static const QHash<QString, int> &savedMiniColours()
{
    static const QHash<QString, int> colours = {
        { "#e5484d", 3 }, { "#d63939", 3 }, { "#d6336c", 3 },
        { "#f76707", 5 }, { "#f5a524", 5 }, { "#f59f00", 5 },
        { "#30a46c", 1 }, { "#2fb344", 1 }, { "#74b816", 1 },
        { "#17a2b8", -1 }, { "#3d8bfd", -1 }, { "#ae3ec9", -1 }, { "#e7e9ef", -1 }, { "#5d6475", -1 },
    };
    return colours;
}

namespace
{
struct Lab
{
    double L;
    double a;
    double b;
};

double toLinear(double c)
{
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

/** OKLab of an sRGB colour (0..1 each) */
Lab oklab(double r, double g, double b)
{
    r = toLinear(r);
    g = toLinear(g);
    b = toLinear(b);
    const double l = std::cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b);
    const double m = std::cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b);
    const double s = std::cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
    return { 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s,
             1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s,
             0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s };
}

Lab oklab(const QColor &c)
{
    return oklab(c.redF(), c.greenF(), c.blueF());
}

/** $colour as the SHOW saves it: "#rrggbb", lower case ("" invalid) */
QString saved(const QString &colour)
{
    const QColor c(colour);
    return c.isValid() ? c.name() : QString();
}
}

QString LedColours::paletteColour(int velocity)
{
    const QStringList &colours = palette();
    if (velocity < 0 || velocity >= colours.count())
        return QString();
    return "#" + colours.at(velocity);
}

QString LedColours::miniColour(int velocity)
{
    switch (velocity)
    {
        case 1: case 2: return QStringLiteral("#00ff00");
        case 3: case 4: return QStringLiteral("#ff0000");
        case 5: case 6: return QStringLiteral("#ffff00");
        default: return QString();
    }
}

/** The velocity of the full or light colour of the family nearest to $name
 *  ("#rrggbb"), or white or grey (velocityOf) */
static int nearestVelocity(const QString &name);

int LedColours::velocityOf(const QString &colour)
{
    const QString name = saved(colour);
    if (name.isEmpty())
        return WHITE;
    const auto known = savedColours().constFind(name);
    if (known != savedColours().constEnd())
        return known.value();
    // (the colours already matched: the LEDs of the playbacks ask on every
    // tick of the feedback. The GUI thread only; a few colours in a show)
    static QHash<QString, int> matched;
    const auto before = matched.constFind(name);
    if (before != matched.constEnd())
        return before.value();
    if (matched.count() >= 256)
        matched.clear();
    const int velocity = nearestVelocity(name);
    matched.insert(name, velocity);
    return velocity;
}

static int nearestVelocity(const QString &name)
{
    // matched at full brightness: a dark red is a red (the pads light it at
    // their own brightness)
    const QColor c(name);
    const double top = qMax(c.redF(), qMax(c.greenF(), c.blueF()));
    // (black: shown white, never dark like a pad that is off)
    if (top <= 0.0)
        return WHITE;
    const Lab full = oklab(c.redF() / top, c.greenF() / top, c.blueF() / top);
    // (no hue to speak of: white or grey, by how light it is)
    if (std::hypot(full.a, full.b) < 0.05)
        return oklab(c).L > 0.8 ? WHITE : GREY;

    // the light and the full colour of each family
    int best = WHITE;
    double nearest = 1e9;
    for (int v = FIRST_FAMILY; v <= LAST_FAMILY; v += 4)
    {
        for (int candidate : { v, v + 1 })
        {
            const Lab p = oklab(QColor(LedColours::paletteColour(candidate)));
            const double d = std::hypot(full.L - p.L, std::hypot(full.a - p.a, full.b - p.b));
            if (d < nearest)
            {
                nearest = d;
                best = candidate;
            }
        }
    }
    return best;
}

int LedColours::dimOf(int velocity)
{
    if (velocity >= FIRST_FAMILY && velocity <= LAST_FAMILY)
        return FIRST_FAMILY + 4 * ((velocity - FIRST_FAMILY) / 4) + 2;
    if (velocity == WHITE || velocity == GREY)
        return DARK_GREY;
    return velocity;
}

int LedColours::miniOf(const QString &colour)
{
    const QString name = saved(colour);
    if (name.isEmpty())
        return -1;
    const auto known = savedMiniColours().constFind(name);
    if (known != savedMiniColours().constEnd())
        return known.value();

    // by its hue: red (and the pinks), yellow (and the oranges), green
    const QColor c(name);
    const int hue = c.hsvHue();
    if (hue < 0 || c.hsvSaturationF() < 0.25 || c.valueF() <= 0.0)
        return -1;
    if (hue >= 300 || hue < 20)
        return 3;
    if (hue < 70)
        return 5;
    if (hue < 170)
        return 1;
    return -1;
}

QVariantMap LedColours::valuesFor(const QString &controller, const QString &colour)
{
    if (controller == QLatin1String("apcmini2") || controller == QLatin1String("smcpad") ||
        controller == QLatin1String("apc40mk2"))
    {
        // on, paused (pulsing) and fading: the colour; off: the colour dim
        // (the APC mini mk2 dims it on the MIDI channel of the state, 10 %;
        // the APC40 mkII with a darker colour of the same family)
        const int v = velocityOf(colour);
        const int off = controller == QLatin1String("apc40mk2") ? dimOf(v) : v;
        return { { "onValue", v }, { "pausedValue", v }, { "offValue", off }, { "fadeValue", v } };
    }
    if (controller == QLatin1String("apcmini"))
    {
        // its colour, blinking when paused and while it fades; off: dark
        const int c = miniOf(colour);
        if (c < 0)
            return QVariantMap();
        return { { "onValue", c }, { "pausedValue", c + 1 }, { "offValue", 0 }, { "fadeValue", c + 1 } };
    }
    return QVariantMap();
}

QString LedColours::functionColour(const QString &type)
{
    // (Theme.functionBaseColor)
    static const QHash<QString, QString> colours = {
        { "Scene", "#3d8bfd" }, { "Chaser", "#f59f00" }, { "Sequence", "#f76707" }, { "EFX", "#ae3ec9" },
        { "RGBMatrix", "#2fb344" }, { "CurveFX", "#e8590c" }, { "FXScene", "#be4bdb" },
        { "Collection", "#17a2b8" }, { "Show", "#d6336c" }, { "Cuelist", "#f03e3e" },
        { "Audio", "#74b816" }, { "Video", "#74b816" } };
    return colours.value(type, QStringLiteral("#868e96"));
}
