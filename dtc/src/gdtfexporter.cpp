/*
  DMX Total Control
  gdtfexporter.cpp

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

#include <QRegularExpression>
#include <QXmlStreamWriter>
#include <QPainter>
#include <QBuffer>
#include <QImage>
#include <QUuid>
#include <QHash>
#include <QMap>
#include <QSet>
#include <algorithm>
#include <cmath>

// (it moved from QtGui to QtCore, as the reader)
#if __has_include(<QtCore/private/qzipwriter_p.h>)
#include <QtCore/private/qzipwriter_p.h>
#else
#include <QtGui/private/qzipwriter_p.h>
#endif

#include "gdtfexporter.h"

#include "qlcfixturemode.h"
#include "qlcfixturedef.h"
#include "qlccapability.h"
#include "qlcphysical.h"
#include "qlcchannel.h"
#include "fixture.h"
#include "fxscene.h"

namespace
{

/** A channel in a mode of the file */
struct Channel
{
    const QLCChannel *coarse = nullptr;
    const QLCChannel *fine = nullptr;
    QString offset;
    QString geometry;
    QString attribute;
    /** The wheel its capabilities are the slots of, and the slot of each */
    QString wheel;
    QHash<const QLCCapability *, int> slots_;
};

struct Mode
{
    QString name;
    const Fixture *fixture = nullptr;
    /** What tells its geometries from those of the other modes */
    QString suffix;
    int beams = 1;
    bool moves = false;
    QStringList extras;
    QList<Channel> channels;

    QString part(const char *name) const { return QLatin1String(name) + suffix; }
    QString root() const { return part(moves ? "Base" : "Body"); }
    QString beam(int head) const { return beams > 1 ? QStringLiteral("Beam %1").arg(head + 1) + suffix : part("Beam"); }
};

struct Slot
{
    QString name;
    QColor color;
    QString media;
};

/** What GDTF calls what a channel does */
QString attributeOf(const QLCChannel *ch)
{
    // (the fine part of nothing its mode says)
    if (ch->controlByte() == QLCChannel::LSB)
        return QStringLiteral("NoFeature");
    static const QHash<int, const char *> byPreset = {
        { QLCChannel::IntensityHue, "HSB_Hue" },
        { QLCChannel::IntensitySaturation, "HSB_Saturation" },
        { QLCChannel::IntensityLightness, "HSB_Brightness" },
        { QLCChannel::IntensityValue, "HSB_Brightness" },
        { QLCChannel::ColorMacro, "ColorMacro1" },
        { QLCChannel::ColorRGBMixer, "ColorMacro1" },
        { QLCChannel::ColorWheel, "Color1" },
        { QLCChannel::ColorCTOMixer, "CTO" },
        { QLCChannel::ColorCTCMixer, "CTC" },
        { QLCChannel::ColorCTBMixer, "CTB" },
        { QLCChannel::GoboWheel, "Gobo1" },
        { QLCChannel::GoboIndex, "Gobo1Pos" },
        { QLCChannel::ShutterIrisMinToMax, "Iris" },
        { QLCChannel::ShutterIrisMaxToMin, "Iris" },
        { QLCChannel::BeamFocusNearFar, "Focus1" },
        { QLCChannel::BeamFocusFarNear, "Focus1" },
        { QLCChannel::BeamZoomSmallBig, "Zoom" },
        { QLCChannel::BeamZoomBigSmall, "Zoom" },
        { QLCChannel::PrismRotationSlowFast, "Prism1PosRotate" },
        { QLCChannel::PrismRotationFastSlow, "Prism1PosRotate" },
        { QLCChannel::NoFunction, "NoFeature" },
    };
    if (const char *attribute = byPreset.value(ch->preset()))
        return QLatin1String(attribute);

    const QString name = ch->name().toLower();
    auto says = [&name](std::initializer_list<const char *> words) {
        return std::any_of(words.begin(), words.end(), [&name](const char *word) { return name.contains(QLatin1String(word)); });
    };
    const bool turns = says({ "rot", "index", "spin" });
    switch (ch->group())
    {
        case QLCChannel::Intensity:
            switch (ch->colour())
            {
                case QLCChannel::Red: return QStringLiteral("ColorAdd_R");
                case QLCChannel::Green: return QStringLiteral("ColorAdd_G");
                case QLCChannel::Blue: return QStringLiteral("ColorAdd_B");
                case QLCChannel::Cyan: return QStringLiteral("ColorSub_C");
                case QLCChannel::Magenta: return QStringLiteral("ColorSub_M");
                case QLCChannel::Yellow: return QStringLiteral("ColorSub_Y");
                case QLCChannel::Amber: return QStringLiteral("ColorAdd_RY");
                case QLCChannel::White: return says({ "warm" }) ? QStringLiteral("ColorAdd_WW")
                                             : says({ "cold", "cool" }) ? QStringLiteral("ColorAdd_CW") : QStringLiteral("ColorAdd_W");
                case QLCChannel::UV: return QStringLiteral("ColorAdd_UV");
                case QLCChannel::Lime: return QStringLiteral("ColorAdd_GY");
                case QLCChannel::Indigo: return QStringLiteral("ColorAdd_BM");
                default: return QStringLiteral("Dimmer");
            }
        case QLCChannel::Pan: return QStringLiteral("Pan");
        case QLCChannel::Tilt: return QStringLiteral("Tilt");
        case QLCChannel::Speed: return says({ "pan", "tilt", "move" }) ? QStringLiteral("PositionMSpeed") : QStringLiteral("Effects1Rate");
        case QLCChannel::Colour: return says({ "cto" }) ? QStringLiteral("CTO") : says({ "ctb" }) ? QStringLiteral("CTB")
                                      : says({ "macro" }) ? QStringLiteral("ColorMacro1") : QStringLiteral("Color1");
        case QLCChannel::Gobo: return turns ? QStringLiteral("Gobo1Pos") : QStringLiteral("Gobo1");
        case QLCChannel::Shutter: return says({ "iris" }) ? QStringLiteral("Iris") : QStringLiteral("Shutter1");
        case QLCChannel::Prism: return turns ? QStringLiteral("Prism1PosRotate") : QStringLiteral("Prism1");
        case QLCChannel::Beam: return says({ "focus" }) ? QStringLiteral("Focus1") : says({ "zoom" }) ? QStringLiteral("Zoom")
                                    : says({ "iris" }) ? QStringLiteral("Iris") : says({ "frost" }) ? QStringLiteral("Frost1")
                                    : QStringLiteral("Effects1");
        case QLCChannel::Effect: return says({ "haze" }) ? QStringLiteral("Haze1") : says({ "fog", "smoke" }) ? QStringLiteral("Fog1")
                                      : QStringLiteral("Effects1");
        case QLCChannel::Maintenance: return QStringLiteral("Control1");
        default: return QStringLiteral("NoFeature");
    }
}

/** Whether $cap keeps what it moves turning */
bool turns(const QLCCapability *cap)
{
    return cap->preset() >= QLCCapability::RotationClockwise &&
           cap->preset() <= QLCCapability::RotationCounterClockwiseFastToSlow;
}

/** What a part of a channel of $attribute does: a strobe on the shutter, a
 *  turn or a shake of a wheel; else, the same */
QString attributeOf(const QString &attribute, const QLCCapability *cap)
{
    static const QRegularExpression still(QStringLiteral("^(Pan|Tilt|Gobo\\d+Pos)$"));
    static const QRegularExpression prism(QStringLiteral("^Prism\\d+$"));
    if (turns(cap) && still.match(attribute).hasMatch())
        return attribute + QLatin1String("Rotate");
    if (turns(cap) && prism.match(attribute).hasMatch())
        return attribute + QLatin1String("PosRotate");
    if (attribute.startsWith(QLatin1String("Shutter")))
    {
        switch (cap->preset())
        {
            case QLCCapability::StrobeSlowToFast: case QLCCapability::StrobeFastToSlow:
            case QLCCapability::StrobeFrequency: case QLCCapability::StrobeFreqRange:
                return attribute + QLatin1String("Strobe");
            case QLCCapability::StrobeRandom: case QLCCapability::StrobeRandomSlowToFast: case QLCCapability::StrobeRandomFastToSlow:
                return attribute + QLatin1String("StrobeRandom");
            case QLCCapability::PulseSlowToFast: case QLCCapability::PulseFastToSlow:
            case QLCCapability::PulseFrequency: case QLCCapability::PulseFreqRange:
                return attribute + QLatin1String("StrobePulse");
            case QLCCapability::RampUpSlowToFast: case QLCCapability::RampUpFastToSlow:
            case QLCCapability::RampUpFrequency: case QLCCapability::RampUpFreqRange:
                return attribute + QLatin1String("StrobePulseOpen");
            case QLCCapability::RampDownSlowToFast: case QLCCapability::RampDownFastToSlow:
            case QLCCapability::RampDownFrequency: case QLCCapability::RampDownFreqRange:
                return attribute + QLatin1String("StrobePulseClose");
            case QLCCapability::Custom:
                return cap->name().contains(QLatin1String("strobe"), Qt::CaseInsensitive) &&
                       cap->name().contains(QLatin1String("no strobe"), Qt::CaseInsensitive) == false
                           ? attribute + QLatin1String("Strobe") : attribute;
            default:
                return attribute;
        }
    }
    static const QRegularExpression wheel(QStringLiteral("^(Color|Gobo)\\d+$"));
    if (wheel.match(attribute).hasMatch())
    {
        if (turns(cap))
            return attribute + QLatin1String("WheelSpin");
        if (cap->preset() == QLCCapability::GoboShakeMacro)
            return attribute + QLatin1String("SelectShake");
    }
    return attribute;
}

/** "Position.PanTilt": where the attributes are listed */
QString featureOf(const QString &attribute)
{
    auto starts = [&attribute](std::initializer_list<const char *> with) {
        return std::any_of(with.begin(), with.end(), [&attribute](const char *w) { return attribute.startsWith(QLatin1String(w)); });
    };
    if (attribute == QLatin1String("Dimmer"))
        return QStringLiteral("Dimmer.Dimmer");
    if (starts({ "Pan", "Tilt", "Position" }))
        return QStringLiteral("Position.PanTilt");
    if (starts({ "ColorAdd_", "ColorSub_" }))
        return QStringLiteral("Color.RGB");
    if (starts({ "HSB_" }))
        return QStringLiteral("Color.HSB");
    if (starts({ "Color", "CT" }))
        return QStringLiteral("Color.Color");
    if (starts({ "Gobo" }))
        return QStringLiteral("Gobo.Gobo");
    if (starts({ "Focus", "Zoom" }))
        return QStringLiteral("Focus.Focus");
    if (starts({ "Control", "NoFeature" }))
        return QStringLiteral("Control.Control");
    return QStringLiteral("Beam.Beam");
}

QString unitOf(const QString &attribute)
{
    if (attribute == QLatin1String("Pan") || attribute == QLatin1String("Tilt") || attribute == QLatin1String("Zoom") ||
        attribute.endsWith(QLatin1String("Pos")))
        return QStringLiteral("Angle");
    if (attribute.contains(QLatin1String("Strobe")))
        return QStringLiteral("Frequency");
    if (attribute.endsWith(QLatin1String("Spin")) || attribute.endsWith(QLatin1String("Rotate")))
        return QStringLiteral("AngularSpeed");
    if (attribute.startsWith(QLatin1String("ColorAdd_")) || attribute.startsWith(QLatin1String("ColorSub_")))
        return QStringLiteral("ColorComponent");
    return attribute == QLatin1String("Dimmer") ? QStringLiteral("LuminousIntensity") : QStringLiteral("None");
}

/** What $attribute goes from and to, in its unit, in $cap of $ch */
QPair<double, double> rangeOf(const QString &attribute, const QLCChannel *ch, const QLCCapability *cap, const QLCPhysical &physical)
{
    if (attribute == QLatin1String("Pan") || attribute == QLatin1String("Tilt"))
    {
        const bool pan = attribute == QLatin1String("Pan");
        const int travel = pan ? physical.focusPanMax() : physical.focusTiltMax();
        const double half = (travel > 0 ? travel : pan ? 540 : 270) / 2.0;
        // (the heads of Follow, in Aim, move the other way round the axes of a GDTF)
        return { half, -half };
    }
    const QLCCapability::Preset preset = cap->preset();
    auto either = [](bool back, double from, double to) { return back ? qMakePair(to, from) : qMakePair(from, to); };
    if (attribute == QLatin1String("Zoom"))
    {
        const bool known = physical.lensDegreesMax() > physical.lensDegreesMin();
        return either(ch->preset() == QLCChannel::BeamZoomBigSmall || preset == QLCCapability::BigToSmall,
                      known ? physical.lensDegreesMin() : 10, known ? physical.lensDegreesMax() : 60);
    }
    if (attribute == QLatin1String("Iris") || attribute.startsWith(QLatin1String("Focus")))
        return either(ch->preset() == QLCChannel::ShutterIrisMaxToMin || ch->preset() == QLCChannel::BeamFocusFarNear ||
                      preset == QLCCapability::BigToSmall || preset == QLCCapability::FarToNear, 0, 1);
    if (attribute.contains(QLatin1String("Strobe")))
    {
        // (Hz)
        const double from = cap->resource(0).toDouble(), to = cap->resource(1).toDouble();
        if (from > 0)
            return { from, to > 0 ? to : from };
        return either(ch->preset() == QLCChannel::ShutterStrobeFastSlow || preset == QLCCapability::StrobeFastToSlow ||
                      preset == QLCCapability::StrobeRandomFastToSlow || preset == QLCCapability::PulseFastToSlow ||
                      preset == QLCCapability::RampUpFastToSlow || preset == QLCCapability::RampDownFastToSlow, 1, 20);
    }
    if (attribute.startsWith(QLatin1String("Shutter")))
    {
        // (a part without a preset says it with its name; all of it is one that opens)
        if (preset == QLCCapability::Custom && cap->min() == 0 && cap->max() == 255)
            return { 0, 1 };
        const bool closed = preset == QLCCapability::ShutterClose ||
                            (preset == QLCCapability::Custom && (cap->name().contains(QLatin1String("close"), Qt::CaseInsensitive) ||
                                                                 cap->name().contains(QLatin1String("blackout"), Qt::CaseInsensitive)));
        return closed ? qMakePair(0.0, 0.0) : qMakePair(1.0, 1.0);
    }
    if (attribute.endsWith(QLatin1String("Pos")))
        return { 0, 360 };
    if (attribute.endsWith(QLatin1String("Spin")) || attribute.endsWith(QLatin1String("Rotate")))
    {
        // (degrees each second)
        if (preset == QLCCapability::RotationStop || cap->name().contains(QLatin1String("stop"), Qt::CaseInsensitive))
            return { 0, 0 };
        if (turns(cap) == false)
            return either(ch->preset() == QLCChannel::PrismRotationFastSlow, 0, 360);
        const double way = preset >= QLCCapability::RotationCounterClockwise ? -1 : 1;
        if (preset == QLCCapability::RotationClockwise || preset == QLCCapability::RotationCounterClockwise)
            return { way * 180, way * 180 };
        return either(preset == QLCCapability::RotationClockwiseFastToSlow || preset == QLCCapability::RotationCounterClockwiseFastToSlow,
                      way * 20, way * 360);
    }
    return { 0, 1 };
}

QString number(double value)
{
    return QString::number(value, 'f', 6);
}

QString place(double x, double y, double z)
{
    return QStringLiteral("{1.000000,0.000000,0.000000,%1}{0.000000,1.000000,0.000000,%2}{0.000000,0.000000,1.000000,%3}{0,0,0,1}")
        .arg(number(x), number(y), number(z));
}

/** The size of the box of a fixture, in metres */
struct Size
{
    explicit Size(const QLCPhysical &physical)
        : x(physical.width() > 0 ? physical.width() / 1000.0 : 0.3)
        , y(physical.depth() > 0 ? physical.depth() / 1000.0 : 0.3)
        , z(physical.height() > 0 ? physical.height() / 1000.0 : 0.3)
    {
    }
    double x, y, z;
};

void writeGeometry(QXmlStreamWriter &xml, const Mode &mode)
{
    const QLCPhysical physical = mode.fixture->fixtureMode()->physical();
    const Size size(physical);
    auto start = [&xml](const QString &tag, const QString &name, const QString &model, const QString &at) {
        xml.writeStartElement(tag);
        xml.writeAttribute("Name", name);
        xml.writeAttribute("Model", model);
        xml.writeAttribute("Position", at);
    };
    start(QStringLiteral("Geometry"), mode.root(), mode.root(), place(0, 0, 0));
    if (mode.moves)
    {
        start(QStringLiteral("Axis"), mode.part("Yoke"), mode.part("Yoke"), place(0, 0, -size.z * 0.3));
        start(QStringLiteral("Axis"), mode.part("Head"), mode.part("Head"), place(0, 0, -size.z * 0.4));
    }
    // the heads in the grid the definition says, or in a row
    const int columns = physical.layoutSize().width() * physical.layoutSize().height() >= mode.beams
                            ? qMax(1, physical.layoutSize().width()) : mode.beams;
    const int rows = (mode.beams + columns - 1) / columns;
    const double angle = physical.lensDegreesMax() > 0 ? physical.lensDegreesMax() : 25;
    static const char *const lamps[] = { "Discharge", "Tungsten", "Halogen" };
    QString lamp = QStringLiteral("LED");
    for (const char *l : lamps)
        if (physical.bulbType().contains(QLatin1String(l), Qt::CaseInsensitive))
            lamp = QLatin1String(l);
    const bool spot = std::any_of(mode.channels.cbegin(), mode.channels.cend(),
                                  [](const Channel &c) { return c.attribute.startsWith(QLatin1String("Gobo")); });
    for (int b = 0; b < mode.beams; b++)
    {
        const double x = (b % columns - (columns - 1) / 2.0) * size.x / columns;
        const double y = ((rows - 1) / 2.0 - b / columns) * size.y / rows;
        start(QStringLiteral("Beam"), mode.beam(b), QString(), place(x, y, mode.moves ? -size.z * 0.15 : -size.z));
        xml.writeAttribute("LampType", lamp);
        // (what the definition says is of all of them)
        xml.writeAttribute("PowerConsumption", number(double(physical.powerConsumption()) / mode.beams));
        xml.writeAttribute("LuminousFlux", number((physical.bulbLumens() > 0 ? physical.bulbLumens() : 10000.0) / mode.beams));
        xml.writeAttribute("ColorTemperature", number(physical.bulbColourTemperature() > 0 ? physical.bulbColourTemperature() : 6000));
        xml.writeAttribute("BeamAngle", number(angle));
        xml.writeAttribute("FieldAngle", number(angle));
        xml.writeAttribute("BeamRadius", number(qMin(size.x / columns, size.y / rows) * 0.4));
        xml.writeAttribute("BeamType", spot ? "Spot" : "Wash");
        xml.writeAttribute("ColorRenderingIndex", "100");
        xml.writeEndElement();
    }
    if (mode.moves)
    {
        xml.writeEndElement();
        xml.writeEndElement();
    }
    for (const QString &extra : mode.extras)
    {
        start(QStringLiteral("Geometry"), extra, QString(), place(0, 0, 0));
        xml.writeEndElement();
    }
    xml.writeEndElement();
}

void writeChannel(QXmlStreamWriter &xml, const Channel &c, const QLCPhysical &physical)
{
    // its functions: the parts that do the same go together, as its sets
    struct Function
    {
        QString attribute;
        QList<const QLCCapability *> caps;
        QString name;
    };
    QList<QLCCapability *> caps = c.coarse->capabilities();
    std::sort(caps.begin(), caps.end(), [](const QLCCapability *a, const QLCCapability *b) { return a->min() < b->min(); });
    const QLCCapability whole(0, 255, c.coarse->name());
    QList<Function> functions;
    for (const QLCCapability *cap : std::as_const(caps))
    {
        const QString attribute = attributeOf(c.attribute, cap);
        // (a reader may only look at the functions: the parts of a shutter and
        // the turns, one each)
        if (functions.isEmpty() || functions.last().attribute != attribute || attribute != c.attribute || turns(cap) ||
            attribute.startsWith(QLatin1String("Shutter")))
            functions.append({ attribute, {}, QString() });
        functions.last().caps.append(cap);
    }
    if (functions.isEmpty())
        functions.append({ c.attribute, { &whole }, QString() });

    const int level = c.coarse->defaultValue();
    int initial = 0;
    QSet<QString> names;
    for (int f = 0; f < functions.count(); f++)
    {
        Function &function = functions[f];
        QString base = function.caps.count() == 1 && functions.count() > 1 ? GdtfExporter::plainName(function.caps.first()->name()) : QString();
        if (base.isEmpty())
            base = function.attribute + QLatin1String(" 1");
        function.name = base;
        for (int n = 2; names.contains(function.name); n++)
            function.name = QStringLiteral("%1 %2").arg(base).arg(n);
        names.insert(function.name);
        if (function.caps.first()->min() <= level)
            initial = f;
    }

    // (in the steps of its two bytes: "192/1" is 192 in both)
    auto dmx = [&c](int value) { return c.fine != nullptr ? QStringLiteral("%1/2").arg(value * 256) : QStringLiteral("%1/1").arg(value); };
    xml.writeStartElement("DMXChannel");
    xml.writeAttribute("DMXBreak", "1");
    xml.writeAttribute("Offset", c.offset);
    xml.writeAttribute("InitialFunction", QStringLiteral("%1_%2.%2.%3").arg(c.geometry, c.attribute, functions.at(initial).name));
    xml.writeAttribute("Highlight", c.attribute == QLatin1String("Dimmer") ? "255/1" : "None");
    xml.writeAttribute("Geometry", c.geometry);
    xml.writeStartElement("LogicalChannel");
    xml.writeAttribute("Attribute", c.attribute);
    xml.writeAttribute("Snap", "No");
    xml.writeAttribute("Master", c.attribute == QLatin1String("Dimmer") ? "Grand" : "None");
    for (int f = 0; f < functions.count(); f++)
    {
        const Function &function = functions.at(f);
        const int from = f == 0 ? 0 : function.caps.first()->min();
        const int to = f + 1 < functions.count() ? functions.at(f + 1).caps.first()->min() - 1 : 255;
        const QPair<double, double> range = rangeOf(function.attribute, c.coarse, function.caps.count() == 1 ? function.caps.first() : &whole, physical);
        xml.writeStartElement("ChannelFunction");
        xml.writeAttribute("Name", function.name);
        xml.writeAttribute("Attribute", function.attribute);
        xml.writeAttribute("OriginalAttribute", "");
        xml.writeAttribute("DMXFrom", dmx(from));
        xml.writeAttribute("Default", f != initial ? dmx(from)
                                      : c.fine != nullptr ? QStringLiteral("%1/2").arg(level * 256 + c.fine->defaultValue())
                                                          : dmx(level));
        xml.writeAttribute("PhysicalFrom", number(range.first));
        xml.writeAttribute("PhysicalTo", number(range.second));
        xml.writeAttribute("RealFade", "0");
        if (c.wheel.isEmpty() == false)
            xml.writeAttribute("Wheel", c.wheel);
        // (one part alone: the function says it all, but its name when it is
        // the second "Open")
        const bool sets = function.caps.count() > 1 || c.slots_.value(function.caps.first()) > 0 ||
                          (functions.count() > 1 && function.name != GdtfExporter::plainName(function.caps.first()->name()));
        for (const QLCCapability *cap : function.caps)
        {
            if (sets == false)
                break;
            QPair<double, double> r = rangeOf(function.attribute, c.coarse, cap, physical);
            // (a part of a travel, "Center": what the function has there)
            if (cap->preset() == QLCCapability::Custom && function.caps.count() > 1 && to > from)
            {
                const double step = (range.second - range.first) / (to - from);
                r = { range.first + step * (cap->min() - from), range.first + step * (cap->max() - from) };
            }
            xml.writeStartElement("ChannelSet");
            xml.writeAttribute("Name", GdtfExporter::plainName(cap->name()));
            xml.writeAttribute("DMXFrom", dmx(cap->min()));
            xml.writeAttribute("PhysicalFrom", number(r.first));
            xml.writeAttribute("PhysicalTo", number(r.second));
            xml.writeAttribute("WheelSlotIndex", QString::number(c.slots_.value(cap)));
            xml.writeEndElement();
        }
        xml.writeEndElement();
    }
    xml.writeEndElement();
    xml.writeEndElement();
}

/** $picture as the light that goes through it: a drawing in black on nothing
 *  is metal, and the rest of it lets the light through */
QImage lit(const QImage &picture)
{
    const QImage plain = picture.convertToFormat(QImage::Format_ARGB32);
    int drawn = 0;
    double light = 0;
    for (int y = 0; y < plain.height(); y++)
    {
        for (int x = 0; x < plain.width(); x++)
        {
            const QColor c = plain.pixelColor(x, y);
            if (c.alpha() < 128)
                continue;
            drawn++;
            light += c.valueF();
        }
    }
    QImage out(plain.size(), QImage::Format_RGB32);
    out.fill(drawn > 0 && light >= drawn * 0.5 ? Qt::black : Qt::white);
    QPainter(&out).drawImage(0, 0, plain);
    return out;
}

} // namespace

QString GdtfExporter::plainName(const QString &text)
{
    // (a dot joins the names of a link, and the rest of them aren't allowed)
    static const QRegularExpression accents(QStringLiteral("\\p{Mn}+"));
    static const QRegularExpression others(QStringLiteral("[^A-Za-z0-9 \"#%'()*+\\-/:;<=>@_]+"));
    return text.normalized(QString::NormalizationForm_KD).remove(accents).replace(others, QStringLiteral(" ")).simplified();
}

QString GdtfExporter::colorToCie(const QColor &color)
{
    double c[3] = { color.redF(), color.greenF(), color.blueF() };
    for (double &v : c)
        v = v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    const double X = 0.4124 * c[0] + 0.3576 * c[1] + 0.1805 * c[2];
    const double Y = 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2];
    const double Z = 0.0193 * c[0] + 0.1192 * c[1] + 0.9505 * c[2];
    const double sum = X + Y + Z;
    // (black: the white point, without light)
    return sum <= 0.0 ? QStringLiteral("0.312700,0.329000,0.000000")
                      : QStringLiteral("%1,%2,%3").arg(number(X / sum), number(Y / sum), number(Y * 100));
}

QByteArray GdtfExporter::write(const QList<QPair<QString, const Fixture *>> &wanted)
{
    if (wanted.isEmpty())
        return QByteArray();
    const QLCFixtureDef *def = wanted.first().second->fixtureDef();

    QMap<QString, QList<Slot>> wheels;
    QHash<const QLCChannel *, Channel> wheelOf;
    QMap<QString, QByteArray> pictures;
    QHash<QString, QString> pictureOf;
    QSet<QString> attributes;
    QList<Mode> modes;
    static const QRegularExpression digits(QStringLiteral("\\d+"));
    for (const auto &one : wanted)
    {
        Mode mode;
        mode.name = one.first;
        mode.fixture = one.second;
        mode.suffix = modes.isEmpty() ? QString() : QStringLiteral(" (%1)").arg(modes.count() + 1);
        const Fixture *fixture = one.second;
        const quint32 count = fixture->channels();
        mode.beams = qMax(1, fixture->heads());
        QHash<quint32, int> inHeads;
        for (int h = 0; h < fixture->heads(); h++)
            for (quint32 c : fixture->head(h).channels())
                inHeads[c]++;
        QHash<QString, int> times;
        QSet<quint32> fines;
        QHash<quint32, quint32> fineOf;
        for (quint32 c = 0; c < count; c++)
        {
            const QLCChannel *ch = fixture->channel(c);
            mode.moves = mode.moves || ch->group() == QLCChannel::Pan || ch->group() == QLCChannel::Tilt;
            times[attributeOf(ch)]++;
            const quint32 fine = FXScene::fineChannelOf(fixture, c);
            if (fine == QLCChannel::invalid() || fines.contains(fine))
                continue;
            fineOf.insert(c, fine);
            fines.insert(fine);
        }
        QSet<QString> taken;
        for (quint32 c = 0; c < count; c++)
        {
            if (fines.contains(c))
                continue;
            Channel channel;
            channel.coarse = fixture->channel(c);
            channel.offset = QString::number(c + 1);
            if (fineOf.contains(c))
            {
                channel.fine = fixture->channel(fineOf.value(c));
                channel.offset += QStringLiteral(",%1").arg(fineOf.value(c) + 1);
            }
            // (one of several heads is of the whole fixture; heads with a pan
            // or a tilt each: on their light, without an axis)
            const int head = inHeads.value(c) > 1 ? -1 : FXScene::headOf(fixture, c);
            const QString attribute = attributeOf(channel.coarse);
            const bool arm = head < 0 || times.value(attribute) == 1;
            const QString geometry = arm && attribute == QLatin1String("Pan") ? mode.part("Yoke")
                                   : arm && attribute == QLatin1String("Tilt") ? mode.part("Head")
                                   : head >= 0 ? mode.beam(head)
                                   : mode.beams == 1 ? mode.beam(0) : mode.moves ? mode.part("Head") : mode.root();
            // each geometry has an attribute once: the next one of its kind
            // ("Gobo2") or, without numbers, a part of its own
            channel.geometry = geometry;
            channel.attribute = attribute;
            for (int n = 2; taken.contains(channel.geometry + QLatin1Char('/') + channel.attribute); n++)
            {
                if (attribute.contains(digits))
                    channel.attribute = QString(attribute).replace(digits, QString::number(n));
                else
                    channel.geometry = QStringLiteral("%1 part %2").arg(geometry).arg(n);
            }
            taken.insert(channel.geometry + QLatin1Char('/') + channel.attribute);
            if (channel.geometry != geometry && mode.extras.contains(channel.geometry) == false)
                mode.extras.append(channel.geometry);

            // the colours and the pictures of its parts, as a wheel (the modes
            // share their channels: once)
            if (wheelOf.contains(channel.coarse) == false)
            {
                Channel &known = wheelOf[channel.coarse];
                QList<Slot> list;
                QSet<QString> slotNames;
                for (const QLCCapability *cap : channel.coarse->capabilities())
                {
                    Slot slot;
                    slot.name = plainName(cap->name());
                    const QVariant what = cap->resource(0);
                    if (cap->preset() == QLCCapability::ColorMacro || cap->preset() == QLCCapability::ColorDoubleMacro)
                    {
                        slot.color = what.value<QColor>();
                    }
                    else if (cap->preset() == QLCCapability::GoboMacro || cap->preset() == QLCCapability::GoboShakeMacro)
                    {
                        // (the open one has no picture; the same one twice, once)
                        const QString path = what.toString();
                        const bool open = path.endsWith(QLatin1String("open.svg"), Qt::CaseInsensitive);
                        if (open == false && pictureOf.contains(path) == false)
                        {
                            const QImage picture(path);
                            QBuffer png;
                            if (picture.isNull() || png.open(QIODevice::WriteOnly) == false ||
                                lit(picture.scaled(256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation)).save(&png, "PNG") == false)
                                continue;
                            pictureOf.insert(path, QStringLiteral("picture%1").arg(pictures.count() + 1));
                            pictures.insert(pictureOf.value(path), png.data());
                        }
                        slot.media = open ? QString() : pictureOf.value(path);
                    }
                    else
                    {
                        continue;
                    }
                    // (each slot, a name of its own)
                    const QString base = slot.name.isEmpty() ? QStringLiteral("Slot") : slot.name;
                    slot.name = base;
                    for (int n = 2; slotNames.contains(slot.name); n++)
                        slot.name = QStringLiteral("%1 %2").arg(base).arg(n);
                    slotNames.insert(slot.name);
                    list.append(slot);
                    known.slots_.insert(cap, int(list.count()));
                }
                if (list.isEmpty() == false)
                {
                    known.wheel = channel.attribute;
                    for (int n = 2; wheels.contains(known.wheel); n++)
                        known.wheel = QStringLiteral("%1 (%2)").arg(channel.attribute).arg(n);
                    wheels.insert(known.wheel, list);
                }
            }
            const Channel known = wheelOf.value(channel.coarse);
            channel.wheel = known.wheel;
            channel.slots_ = known.slots_;

            attributes.insert(channel.attribute);
            for (const QLCCapability *cap : channel.coarse->capabilities())
                attributes.insert(attributeOf(channel.attribute, cap));
            mode.channels.append(channel);
        }
        modes.append(mode);
    }

    QByteArray description;
    QXmlStreamWriter xml(&description);
    xml.setAutoFormatting(true);
    xml.setAutoFormattingIndent(1);
    xml.writeStartDocument();
    xml.writeStartElement("GDTF");
    xml.writeAttribute("DataVersion", "1.2");
    xml.writeStartElement("FixtureType");
    // (a name without a plain letter: the long one says it)
    const QString plain = plainName(def->model()), manufacturer = def->manufacturer();
    const QString model = plain.isEmpty() ? QStringLiteral("Fixture") : plain;
    xml.writeAttribute("Name", model);
    xml.writeAttribute("ShortName", model.left(12).trimmed());
    xml.writeAttribute("LongName", def->model());
    xml.writeAttribute("Manufacturer", manufacturer);
    xml.writeAttribute("Description", "Written by DMX Total Control");
    // (always the same for a model)
    static const QUuid ours(QStringLiteral("{6f0a7d3e-51c2-4b0e-9a55-2d1f6a4c8b17}"));
    xml.writeAttribute("FixtureTypeID", QUuid::createUuidV5(ours, manufacturer + QLatin1Char('@') + def->model()).toString(QUuid::WithoutBraces).toUpper());
    xml.writeAttribute("CanHaveChildren", "No");

    xml.writeStartElement("AttributeDefinitions");
    xml.writeEmptyElement("ActivationGroups");
    xml.writeStartElement("FeatureGroups");
    QMap<QString, QStringList> groups;
    QStringList listed(attributes.cbegin(), attributes.cend());
    listed.sort();
    for (const QString &attribute : std::as_const(listed))
    {
        const QStringList feature = featureOf(attribute).split(QLatin1Char('.'));
        if (groups[feature.first()].contains(feature.last()) == false)
            groups[feature.first()].append(feature.last());
    }
    for (auto it = groups.cbegin(); it != groups.cend(); ++it)
    {
        xml.writeStartElement("FeatureGroup");
        xml.writeAttribute("Name", it.key());
        xml.writeAttribute("Pretty", it.key());
        for (const QString &feature : it.value())
        {
            xml.writeEmptyElement("Feature");
            xml.writeAttribute("Name", feature);
        }
        xml.writeEndElement();
    }
    xml.writeEndElement();
    xml.writeStartElement("Attributes");
    for (const QString &attribute : std::as_const(listed))
    {
        xml.writeEmptyElement("Attribute");
        xml.writeAttribute("Name", attribute);
        xml.writeAttribute("Pretty", attribute);
        xml.writeAttribute("Feature", featureOf(attribute));
        xml.writeAttribute("PhysicalUnit", unitOf(attribute));
    }
    xml.writeEndElement();
    xml.writeEndElement();

    xml.writeStartElement("Wheels");
    for (auto it = wheels.cbegin(); it != wheels.cend(); ++it)
    {
        xml.writeStartElement("Wheel");
        xml.writeAttribute("Name", it.key());
        for (const Slot &slot : it.value())
        {
            xml.writeEmptyElement("Slot");
            xml.writeAttribute("Name", slot.name);
            xml.writeAttribute("Color", colorToCie(slot.color.isValid() ? slot.color : QColor(Qt::white)));
            if (slot.media.isEmpty() == false)
                xml.writeAttribute("MediaFileName", slot.media);
        }
        xml.writeEndElement();
    }
    xml.writeEndElement();
    xml.writeEmptyElement("PhysicalDescriptions");

    xml.writeStartElement("Models");
    for (const Mode &mode : std::as_const(modes))
    {
        const Size size(mode.fixture->fixtureMode()->physical());
        auto box = [&](const QString &name, const char *type, double x, double y, double z) {
            xml.writeEmptyElement("Model");
            xml.writeAttribute("Name", name);
            xml.writeAttribute("Length", number(x));
            xml.writeAttribute("Width", number(y));
            xml.writeAttribute("Height", number(z));
            xml.writeAttribute("PrimitiveType", QLatin1String(type));
        };
        // (the size of a definition is that of the whole fixture, and it is
        // read back from its root)
        box(mode.root(), mode.moves ? "Base" : "Cube", size.x, size.y, size.z);
        if (mode.moves)
        {
            box(mode.part("Yoke"), "Yoke", size.x, size.y * 0.5, size.z * 0.6);
            box(mode.part("Head"), "Head", size.x * 0.7, size.y * 0.7, size.z * 0.5);
        }
    }
    xml.writeEndElement();

    xml.writeStartElement("Geometries");
    for (const Mode &mode : std::as_const(modes))
        writeGeometry(xml, mode);
    xml.writeEndElement();

    xml.writeStartElement("DMXModes");
    for (const Mode &mode : std::as_const(modes))
    {
        xml.writeStartElement("DMXMode");
        xml.writeAttribute("Name", mode.name);
        xml.writeAttribute("Geometry", mode.root());
        xml.writeStartElement("DMXChannels");
        for (const Channel &channel : mode.channels)
            writeChannel(xml, channel, mode.fixture->fixtureMode()->physical());
        xml.writeEndElement();
        xml.writeEmptyElement("Relations");
        xml.writeEmptyElement("FTMacros");
        xml.writeEndElement();
    }
    xml.writeEndElement();

    xml.writeStartElement("Revisions");
    xml.writeEmptyElement("Revision");
    xml.writeAttribute("Text", "DMX Total Control");
    xml.writeAttribute("Date", "2026-01-01T00:00:00");
    xml.writeEndElement();
    xml.writeEmptyElement("FTPresets");
    xml.writeEmptyElement("Protocols");
    xml.writeEndElement();
    xml.writeEndElement();
    xml.writeEndDocument();

    QBuffer out;
    out.open(QIODevice::WriteOnly);
    QZipWriter zip(&out);
    zip.addFile(QStringLiteral("description.xml"), description);
    for (auto it = pictures.cbegin(); it != pictures.cend(); ++it)
        zip.addFile(QStringLiteral("wheels/%1.png").arg(it.key()), it.value());
    zip.close();
    return out.data();
}
