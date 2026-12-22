/*
  DMX Total Control
  patchsheet.cpp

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

#include <QAbstractTextDocumentLayout>
#include <QRegularExpression>
#include <QXmlStreamWriter>
#include <QTextDocument>
#include <QFontMetricsF>
#include <QPdfWriter>
#include <QSaveFile>
#include <QFileInfo>
#include <QPainter>
#include <QBuffer>
#include <QLocale>
#include <QUuid>
#include <QtMath>
#include <QSet>
#include <algorithm>
#include <cmath>

// (it moved from QtGui to QtCore, as the reader)
#if __has_include(<QtCore/private/qzipwriter_p.h>)
#include <QtCore/private/qzipwriter_p.h>
#else
#include <QtGui/private/qzipwriter_p.h>
#endif

#include "patchmanager.h"
#include "gdtfexporter.h"
#include "qlcfixturemode.h"
#include "qlcfixturedef.h"
#include "qlcconfig.h"
#include "fixture.h"
#include "doc.h"

/*****************************************************************************
 * Patch sheet: the fixtures on paper (PDF) and for a spreadsheet (CSV)
 *****************************************************************************/

/** The colours of the fixture types on paper: those of the plan in the light
 *  theme (Theme.fixtureTypeColors; the test patchSheet compares them) */
static const char *const KSheetColours[] = { "#b35c00", "#1c7ed6", "#e03131", "#2b8a3e", "#9c36b5", "#8f7400",
                                             "#0c8599", "#d9480f", "#c2255c", "#5c940d", "#6741d9", "#087f5b" };

static QColor sheetColour(int type)
{
    return type < 0 ? QColor(Qt::gray) : QColor(QLatin1String(KSheetColours[type % int(std::size(KSheetColours))]));
}

/** What $fixture is: «Manufacturer Model», the kind of a generic one */
static QString sheetModel(const QVariantMap &fixture)
{
    const QString model = fixture.value("model").toString();
    return model.isEmpty() ? fixture.value("type").toString()
                           : (fixture.value("manufacturer").toString() + QLatin1Char(' ') + model).trimmed();
}

/** «2.101» */
static QString sheetAddress(const QVariantMap &fixture)
{
    return QStringLiteral("%1.%2").arg(fixture.value("universe").toInt() + 1).arg(fixture.value("address").toInt());
}

static QString sheetNumber(const QVariantMap &fixture)
{
    const int number = fixture.value("number").toInt();
    return number > 0 ? QString::number(number) : QString();
}

/** $text as a field of a CSV */
static QString csvField(QString text, QChar separator)
{
    // (a spreadsheet would run a name that starts like a formula)
    if (text.isEmpty() == false && QStringLiteral("=+-@").contains(text.at(0)))
        text.prepend(QLatin1Char('\''));
    if (text.contains(separator) || text.contains('"') || text.contains('\n') || text.contains('\r'))
        text = QLatin1Char('"') + text.replace(QLatin1String("\""), QLatin1String("\"\"")) + QLatin1Char('"');
    return text;
}

QString PatchManager::dipSwitches(int address)
{
    // (nine switches: up to 511)
    QStringList on;
    for (int i = 0; i < 9 && address < 512; i++)
    {
        if (address & (1 << i))
            on.append(QString::number(i + 1));
    }
    return on.join(QStringLiteral(" + "));
}

QVariantList PatchManager::sheetFixtures(const QVariantList &ids) const
{
    QHash<quint32, QStringList> groupsOf;
    for (const QVariant &g : groups())
    {
        const QVariantMap group = g.toMap();
        for (const QVariant &id : group.value("fixtures").toList())
        {
            QStringList &names = groupsOf[id.toUInt()];
            // (a fixture of several heads is in it once per head)
            if (names.contains(group.value("name").toString()) == false)
                names.append(group.value("name").toString());
        }
    }
    QSet<quint32> wanted;
    for (const QVariant &id : ids)
        wanted.insert(id.toUInt());
    QVariantList list;
    for (const QVariant &f : fixtures())
    {
        QVariantMap fixture = f.toMap();
        const quint32 id = fixture.value("id").toUInt();
        if (wanted.contains(id) == false)
            continue;
        fixture.insert("groups", groupsOf.value(id).join(QStringLiteral(", ")));
        list.append(fixture);
    }
    std::stable_sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
        const QVariantMap x = a.toMap(), y = b.toMap();
        return qMakePair(x.value("universe").toInt(), x.value("address").toInt()) <
               qMakePair(y.value("universe").toInt(), y.value("address").toInt());
    });
    return list;
}

QByteArray PatchManager::sheetMvr(const QVariantList &fixtures)
{
    // a layer for each group; a fixture of several, in the first one
    QStringList layers;
    QHash<quint32, int> layerOf;
    for (const QVariant &g : groups())
    {
        const QVariantMap group = g.toMap();
        for (const QVariant &id : group.value("fixtures").toList())
            if (layerOf.contains(id.toUInt()) == false)
                layerOf.insert(id.toUInt(), int(layers.count()));
        layers.append(group.value("name").toString());
    }
    layers.append(QStringLiteral("DMX Total Control"));
    auto layer = [&layers, &layerOf](const QVariant &f) {
        return layerOf.value(f.toMap().value("id").toUInt(), int(layers.count()) - 1);
    };
    QVariantList list = fixtures;
    std::stable_sort(list.begin(), list.end(), [&layer](const QVariant &a, const QVariant &b) { return layer(a) < layer(b); });

    QByteArray scene;
    QXmlStreamWriter xml(&scene);
    xml.writeStartDocument();
    xml.writeStartElement("GeneralSceneDescription");
    xml.writeAttribute("verMajor", "1");
    xml.writeAttribute("verMinor", "6");
    xml.writeAttribute("provider", "DMX Total Control");
    xml.writeAttribute("providerVersion", QStringLiteral(APPVERSION));
    xml.writeStartElement("Scene");
    xml.writeStartElement("Layers");

    static const QUuid ours(QStringLiteral("{0b9d3a52-7e64-4c1f-8f7b-5a3c9e2d1f60}"));
    // the types: a file for each model, with the modes the fixtures use
    QMap<QString, QList<QPair<QString, const Fixture *>>> types;
    QSet<QUuid> used;
    const QSizeF stage = stageSize();
    int open = -1;
    for (const QVariant &f : std::as_const(list))
    {
        const QVariantMap info = f.toMap();
        const quint32 id = info.value("id").toUInt();
        const Fixture *fxi = m_doc->fixture(id);
        if (fxi == nullptr || fxi->fixtureDef() == nullptr || fxi->fixtureMode() == nullptr)
            continue;
        // (a definition that is missing here: only its name)
        const bool standIn = fxi->isStandIn();
        static const QRegularExpression unsafe(QStringLiteral("[\\\\/:*?\"<>|@.]+"));
        const QString maker = standIn ? fxi->standInManufacturer() : fxi->fixtureDef()->manufacturer();
        const QString model = standIn ? fxi->standInModel() : fxi->fixtureDef()->model();
        const QString spec = QString(maker).replace(unsafe, QStringLiteral(" ")).simplified() + QLatin1Char('@') +
                             QString(model).replace(unsafe, QStringLiteral(" ")).simplified() + QStringLiteral(".gdtf");
        QString mode = GdtfExporter::plainName(fxi->fixtureMode()->name());
        if (standIn == false)
        {
            // (two panels of LEDs may call their modes the same)
            QList<QPair<QString, const Fixture *>> &modes = types[spec];
            const QString name = mode.isEmpty() ? QStringLiteral("Mode") : mode;
            mode = name;
            for (int n = 2;; n++)
            {
                const auto same = std::find_if(modes.cbegin(), modes.cend(), [&mode](const auto &m) { return m.first == mode; });
                if (same == modes.cend())
                    modes.append({ mode, fxi });
                else if (same->second->fixtureMode() != fxi->fixtureMode() &&
                         (fxi->fixtureDef()->manufacturer() != KXMLFixtureGeneric || same->second->channels() != fxi->channels()))
                {
                    mode = QStringLiteral("%1 (%2)").arg(name).arg(n);
                    continue;
                }
                break;
            }
        }
        // the identifier it was imported with or went with before, so that the
        // visualizer knows it, and so does the import of what comes back
        QString known = m_importIds.value(id);
        // (one of a table: not a UUID)
        if (known.isEmpty() == false && QUuid(known).isNull())
            known = QUuid::createUuidV5(ours, known).toString(QUuid::WithoutBraces).toUpper();
        if (known.isEmpty() || used.contains(QUuid(known)))
        {
            known = QUuid::createUuid().toString(QUuid::WithoutBraces).toUpper();
            m_importIds.insert(id, known);
            m_doc->setModified();
        }
        used.insert(QUuid(known));

        if (layer(f) != open)
        {
            if (open >= 0)
            {
                xml.writeEndElement();
                xml.writeEndElement();
            }
            open = layer(f);
            xml.writeStartElement("Layer");
            xml.writeAttribute("name", layers.at(open));
            // (two groups can have one name)
            xml.writeAttribute("uuid", QUuid::createUuidV5(ours, QStringLiteral("layer %1 %2").arg(layers.at(open)).arg(layers.mid(0, open).count(layers.at(open))))
                                           .toString(QUuid::WithoutBraces).toUpper());
            xml.writeStartElement("ChildList");
        }
        xml.writeStartElement("Fixture");
        xml.writeAttribute("name", info.value("name").toString());
        xml.writeAttribute("uuid", known);
        const AimMount mount = aimMount(id);
        if (info.value("positioned").toBool())
        {
            // the scene is centred, in mm, with y away from the audience; the
            // axes of a fixture as it hangs: x, its back and up
            // (one that doesn't move, on the floor, stands on it)
            const int height = heightOf(id);
            const bool hanging = mount.hanging && (height > 0 || info.value("aimable").toBool());
            const qreal turn = qDegreesToRadians(mount.facing), c = std::cos(turn), s = std::sin(turn);
            const int way = hanging ? 1 : -1;
            auto n = [](qreal v) { return QString::number(v, 'f', 6); };
            xml.writeTextElement("Matrix", QStringLiteral("{%1,%2,%3}{%4,%5,%3}{%3,%3,%6}{%7,%8,%9}")
                .arg(n(way * c), n(way * -s), n(0), n(s), n(c), n(way), n(info.value("x").toReal() - stage.width() / 2),
                     n(stage.height() / 2 - info.value("y").toReal()), n(height)));
        }
        xml.writeTextElement("GDTFSpec", spec);
        xml.writeTextElement("GDTFMode", mode);
        if (mount.panInverted)
            xml.writeTextElement("DMXInvertPan", "true");
        if (mount.tiltInverted)
            xml.writeTextElement("DMXInvertTilt", "true");
        const QString number = QString::number(info.value("number").toInt());
        xml.writeTextElement("FixtureID", number);
        xml.writeTextElement("FixtureIDNumeric", number);
        xml.writeTextElement("UnitNumber", "0");
        xml.writeStartElement("Addresses");
        xml.writeStartElement("Address");
        xml.writeAttribute("break", "0");
        // (counted from the first one of the first universe)
        xml.writeCharacters(QString::number(fxi->universeAddress() + 1));
        xml.writeEndElement();
        xml.writeEndElement();
        xml.writeEndElement();
    }

    // (it closes what is open)
    xml.writeEndDocument();

    QBuffer out;
    out.open(QIODevice::WriteOnly);
    QZipWriter zip(&out);
    zip.addFile(QStringLiteral("GeneralSceneDescription.xml"), scene);
    for (auto it = types.cbegin(); it != types.cend(); ++it)
        zip.addFile(it.key(), GdtfExporter::write(it.value()));
    zip.close();
    return out.data();
}

QByteArray PatchManager::sheetCsv(const QVariantList &fixtures, QChar separator) const
{
    auto line = [separator](const QStringList &fields) {
        QStringList out;
        for (const QString &field : fields)
            out.append(csvField(field, separator));
        return out.join(separator) + QStringLiteral("\r\n");
    };
    // (the universe and the address apart: a spreadsheet reads 1.100 as 1.1)
    QString text = line({ tr("Number"), tr("Name"), tr("Manufacturer"), tr("Fixture"), tr("Mode"), tr("Universe"),
                          tr("Address"), tr("Channels"), tr("Groups"), tr("DIP switches") });
    for (const QVariant &f : fixtures)
    {
        const QVariantMap m = f.toMap();
        const QString model = m.value("model").toString();
        text += line({ sheetNumber(m), m.value("name").toString(), m.value("manufacturer").toString(),
                       model.isEmpty() ? m.value("type").toString() : model, m.value("mode").toString(),
                       QString::number(m.value("universe").toInt() + 1), m.value("address").toString(),
                       m.value("channels").toString(), m.value("groups").toString(),
                       dipSwitches(m.value("address").toInt()) });
    }
    // (with its mark, or the spreadsheet takes the accents for another code page)
    return QByteArray("\xEF\xBB\xBF") + text.toUtf8();
}

QByteArray PatchManager::sheetPdf(const QVariantList &fixtures, const QString &title, bool labels) const
{
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    QPdfWriter pdf(&buffer);
    pdf.setTitle(title);
    pdf.setCreator(QStringLiteral("DMX Total Control"));
    pdf.setResolution(300);
    const bool letter = QLocale::system().measurementSystem() == QLocale::ImperialUSSystem;
    pdf.setPageLayout(QPageLayout(QPageSize(letter ? QPageSize::Letter : QPageSize::A4), QPageLayout::Landscape,
                                  QMarginsF(12, 12, 12, 12), QPageLayout::Millimeter));
    const qreal mm = pdf.resolution() / 25.4;
    const QRectF page(0, 0, pdf.width(), pdf.height());
    const QRectF body = page.adjusted(0, 0, 0, -7 * mm);

    QPainter painter(&pdf);
    int number = 0;
    auto font = [&painter](qreal points, bool bold = false) {
        QFont f = painter.font();
        f.setPointSizeF(points);
        f.setBold(bold);
        painter.setFont(f);
    };
    auto footer = [&]() {
        painter.save();
        font(8);
        painter.setPen(Qt::darkGray);
        painter.drawText(page, int(Qt::AlignBottom | Qt::AlignLeft), title);
        painter.drawText(page, int(Qt::AlignBottom | Qt::AlignRight), QString::number(++number));
        painter.restore();
    };

    // the table
    QString html = QStringLiteral("<h2>%1</h2><table border=\"1\" cellspacing=\"0\" cellpadding=\"3\" width=\"100%\" "
                                  "style=\"border-collapse: collapse\"><thead><tr>").arg(title.toHtmlEscaped());
    for (const QString &head : { tr("Number"), tr("Name"), tr("Fixture"), tr("Mode"), tr("Address"), tr("Channels"),
                                 tr("Groups"), tr("DIP switches") })
        html += QStringLiteral("<th align=\"left\" bgcolor=\"#e8e8e8\">%1</th>").arg(head.toHtmlEscaped());
    html += QStringLiteral("</tr></thead>");
    for (const QVariant &f : fixtures)
    {
        const QVariantMap m = f.toMap();
        const QString dip = dipSwitches(m.value("address").toInt());
        html += QStringLiteral("<tr>");
        for (const QString &cell : { sheetNumber(m), m.value("name").toString(), sheetModel(m), m.value("mode").toString(),
                                     sheetAddress(m), m.value("channels").toString(), m.value("groups").toString(),
                                     dip.isEmpty() ? QStringLiteral("–") : dip })
            html += QStringLiteral("<td>%1</td>").arg(cell.toHtmlEscaped());
        html += QStringLiteral("</tr>");
    }
    html += QStringLiteral("</table><p>%1</p>")
                .arg(tr("DIP switches: those that are ON, with switch 1 as the one worth 1. Their order changes "
                        "with the manufacturer: check it in the manual of the fixture.").toHtmlEscaped());
    QTextDocument document;
    document.documentLayout()->setPaintDevice(&pdf);
    document.setDefaultFont(QFont(painter.font().family(), 9));
    document.setPageSize(body.size());
    document.setHtml(html);
    for (int i = 0; i < document.pageCount(); i++)
    {
        if (i > 0)
            pdf.newPage();
        painter.save();
        painter.translate(0, -i * body.height());
        // (black: the theme of the program may write in white)
        QAbstractTextDocumentLayout::PaintContext context;
        context.palette.setColor(QPalette::Text, Qt::black);
        context.clip = QRectF(0, i * body.height(), body.width(), body.height());
        painter.setClipRect(context.clip);
        document.documentLayout()->draw(&painter, context);
        painter.restore();
        footer();
    }

    // the plan, seen from above, with its legend
    QVariantList placed;
    QMap<int, QPair<QString, int>> types;
    for (const QVariant &f : fixtures)
    {
        const QVariantMap m = f.toMap();
        if (m.value("positioned").toBool() == false)
            continue;
        placed.append(f);
        QPair<QString, int> &type = types[m.value("colorIndex").toInt()];
        type.first = sheetModel(m);
        type.second++;
    }
    const QSizeF stage = stageSize();
    if (placed.isEmpty() == false && stage.isEmpty() == false)
    {
        pdf.newPage();
        font(14, true);
        painter.drawText(body, int(Qt::AlignTop | Qt::AlignLeft), tr("2D plan"));
        const int columns = 4;
        const qreal row = 6 * mm;
        const qreal legend = std::ceil(types.count() / qreal(columns)) * row;
        const QRectF room = body.adjusted(0, 10 * mm, 0, -legend - 9 * mm);
        const qreal scale = qMin(room.width() / stage.width(), room.height() / stage.height());
        const QRectF floor(room.center().x() - stage.width() * scale / 2, room.top(), stage.width() * scale,
                           stage.height() * scale);
        painter.setPen(QPen(Qt::darkGray, 0.3 * mm));
        painter.drawRect(floor);
        font(8);
        painter.drawText(QRectF(floor.left(), floor.bottom() + mm, floor.width(), 5 * mm), int(Qt::AlignCenter),
                         tr("AUDIENCE"));
        // (they fit side by side if they were spread over the whole stage)
        const qreal radius = qBound(1.5 * mm, 0.3 * std::sqrt(floor.width() * floor.height() / placed.count()), 4 * mm);
        font(qBound(4.0, radius / mm * 2.2, 8.0), true);
        for (const QVariant &f : std::as_const(placed))
        {
            const QVariantMap m = f.toMap();
            const QPointF at = floor.topLeft() + QPointF(m.value("x").toReal(), m.value("y").toReal()) * scale;
            painter.setPen(QPen(Qt::white, 0.2 * mm));
            painter.setBrush(sheetColour(m.value("colorIndex").toInt()));
            painter.drawEllipse(at, radius, radius);
            painter.drawText(QRectF(at.x() - radius * 2, at.y() - radius * 2, radius * 4, radius * 4),
                             int(Qt::AlignCenter), sheetNumber(m));
        }
        font(8);
        int i = 0;
        for (auto it = types.cbegin(); it != types.cend(); ++it, ++i)
        {
            const QRectF cell(body.left() + (i % columns) * body.width() / columns,
                              body.bottom() - legend + (i / columns) * row, body.width() / columns - 2 * mm, row);
            painter.setPen(Qt::NoPen);
            painter.setBrush(sheetColour(it.key()));
            painter.drawEllipse(QPointF(cell.left() + 2 * mm, cell.center().y()), 1.7 * mm, 1.7 * mm);
            painter.setPen(Qt::black);
            const QRectF text = cell.adjusted(5 * mm, 0, 0, 0);
            painter.drawText(text, int(Qt::AlignVCenter | Qt::AlignLeft),
                             QFontMetricsF(painter.font(), &pdf)
                                 .elidedText(QStringLiteral("%1 × %2").arg(it.value().second).arg(it.value().first),
                                             Qt::ElideRight, text.width()));
        }
        footer();
    }

    // the labels, to cut out: three by six
    for (int i = 0; labels && i < fixtures.count(); i++)
    {
        const int at = i % 18;
        if (at == 0)
            pdf.newPage();
        const QVariantMap m = fixtures.at(i).toMap();
        const QRectF cell(body.left() + (at % 3) * body.width() / 3, body.top() + (at / 3) * body.height() / 6,
                          body.width() / 3, body.height() / 6);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(Qt::gray, 0.2 * mm, Qt::DashLine));
        painter.drawRect(cell);
        painter.setPen(Qt::black);
        const QString fixtureNumber = sheetNumber(m);
        QRectF text = cell.adjusted(3 * mm, 2 * mm, -3 * mm, -2 * mm);
        if (fixtureNumber.isEmpty() == false)
        {
            font(24, true);
            const qreal width = QFontMetricsF(painter.font(), &pdf).horizontalAdvance(fixtureNumber);
            painter.drawText(text, int(Qt::AlignVCenter | Qt::AlignLeft), fixtureNumber);
            text.setLeft(text.left() + width + 3 * mm);
        }
        const QString dip = dipSwitches(m.value("address").toInt());
        const QString mode = m.value("mode").toString();
        const QStringList lines({ m.value("name").toString(),
                                  mode.isEmpty() ? sheetModel(m) : sheetModel(m) + QStringLiteral(" · ") + mode,
                                  sheetAddress(m) + QStringLiteral(" · ") + m.value("channels").toString() + QStringLiteral(" ch"),
                                  dip.isEmpty() ? QString() : QStringLiteral("DIP ") + dip });
        for (int l = 0; l < lines.count(); l++)
        {
            // (the name and the address: what is looked for)
            font(l == 1 || l == 3 ? 8 : 11, l == 0 || l == 2);
            painter.drawText(QRectF(text.left(), text.top() + l * text.height() / 4, text.width(), text.height() / 4),
                             int(Qt::AlignVCenter | Qt::AlignLeft),
                             QFontMetricsF(painter.font(), &pdf).elidedText(lines.at(l), Qt::ElideRight, text.width()));
        }
        if (at == 17 || i == fixtures.count() - 1)
            footer();
    }
    painter.end();
    return bytes;
}

QString PatchManager::exportSheet(const QUrl &file, const QVariantList &ids, const QString &title, bool labels)
{
    const QString path = file.isLocalFile() ? file.toLocalFile() : file.toString();
    const QVariantList list = sheetFixtures(ids);
    // (the separator the spreadsheets of this computer expect)
    const QByteArray bytes = path.endsWith(QLatin1String(".csv"), Qt::CaseInsensitive)
                                 ? sheetCsv(list, QLocale::system().decimalPoint() == QLatin1String(",") ? ';' : ',')
                             : path.endsWith(QLatin1String(".mvr"), Qt::CaseInsensitive) ? sheetMvr(list)
                                 : sheetPdf(list, title, labels);
    QSaveFile out(path);
    if (path.isEmpty() || out.open(QIODevice::WriteOnly) == false || out.write(bytes) != bytes.size() ||
        out.commit() == false)
        return tr("Unable to write %1").arg(QFileInfo(path).fileName());
    return QString();
}
