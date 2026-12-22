/*
  DMX Total Control
  showparts.cpp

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

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QScopedValueRollback>
#include <QVariantMap>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <climits>

#include "controlmapper.h"
#include "dtccore.h"
#include "palettemanager.h"
#include "playbackmanager.h"
#include "qlcexchange.h"
#include "showparts.h"
#include "showsurface.h"
#include "zonemanager.h"

QHash<QString, QByteArray> ShowParts::read(const QString &path, QHash<int, QString> *zones)
{
    QHash<QString, QByteArray> parts;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly) == false)
        return parts;
    QXmlStreamReader reader(&file);
    reader.readNextStartElement();
    while (reader.readNextStartElement())
    {
        if (reader.name() != KXMLDTCSection)
        {
            reader.skipCurrentElement();
            continue;
        }
        while (reader.readNextStartElement())
        {
            const QString name = reader.name().toString();
            if (name == KXMLDTCPalettes || name == KXMLDTCPlaybacks || name == KXMLDTCSurface || name == KXMLDTCMappings)
            {
                parts.insert(name, QlcExchange::copyElement(reader));
                continue;
            }
            while (name == KXMLDTCZones && reader.readNextStartElement())
            {
                zones->insert(reader.attributes().value("ID").toInt(), reader.attributes().value("Name").toString());
                reader.skipCurrentElement();
            }
            if (name != KXMLDTCZones)
                reader.skipCurrentElement();
        }
    }
    return parts;
}

/** What $key says in this show, when it's $value in the other one */
static QString mapped(const QString &key, const QString &value, ShowParts::Ids &ids)
{
    if (key == QLatin1String("device") && ids.device.isEmpty() == false)
        return ids.device;
    if (key == QLatin1String("showPageId") && ids.pages.contains(value))
        return ids.pages.value(value);
    // a page or a section of the SHOW («p3», «s12»)
    if (key == QLatin1String("section") || key == QLatin1String("ledSection") || key == QLatin1String("showPageId"))
    {
        bool ok = false;
        const int number = value.mid(1).toInt(&ok);
        if (ok == false || number < 0)
            return value;
        if (ids.surfaceShift < 0)
            ids.missing++;
        return value.left(1) + QString::number(ids.surfaceShift < 0 ? -1 : number + ids.surfaceShift);
    }

    bool ok = false;
    const int id = value.toInt(&ok);
    // (all of them, its own ones, the chosen one: the same in every show)
    if (ok == false || id < 0)
        return value;
    if (key == QLatin1String("pbPage") || key == QLatin1String("playbackPage"))
        return QString::number(id + ids.firstPlaybackPage);

    // (what isn't here is let go as what was deleted: a function by who loads
    // it; a group of scenes never is «all of them», under 0)
    const QHash<int, int> *map = nullptr;
    int gone = -1;
    if (key == QLatin1String("functionId"))
        map = &ids.functions, gone = INT_MAX;
    else if (key == QLatin1String("zoneId"))
        map = &ids.zones, gone = INT_MAX;
    else if (key == QLatin1String("groupId") || key == QLatin1String("mixerId"))
        map = &ids.groups, gone = -2;
    else if (key == QLatin1String("paletteId"))
        map = &ids.palettes;
    if (map == nullptr)
        return value;
    if (map->contains(id) == false)
        ids.missing++;
    return QString::number(map->value(id, gone));
}

/** The attributes $attrs of $element in this show. @return false: it is of
 *  something that isn't here, or that doesn't come */
static bool translate(const QString &element, QXmlStreamAttributes &attrs, ShowParts::Ids &ids)
{
    const bool page = element == QLatin1String("Page") || element == QLatin1String("Split") || element == QLatin1String("Section");
    auto isOther = [&](const char *section, const char *cell) {
        return ids.otherCells.contains(attrs.value(section).toString() + ' ' + attrs.value(cell).toString());
    };
    const QScopedValueRollback<int> shift(ids.surfaceShift, isOther("section", "cell") || isOther("ledSection", "ledCell")
                                                                ? -1 : ids.surfaceShift);
    QXmlStreamAttributes out;
    for (const QXmlStreamAttribute &attr : std::as_const(attrs))
    {
        const QString key = attr.name().toString();
        QString value = attr.value().toString();
        const int id = value.toInt();
        if (key == QLatin1String("Function"))
        {
            // (its dimmer and the palettes of its values: with the scene itself)
            const bool own = element == QLatin1String("SceneDimmer") || element == QLatin1String("Refs");
            if (own && ids.copied.contains(id) == false)
                return false;
            if (ids.functions.contains(id) == false)
            {
                ids.missing++;
                return false;
            }
            value = QString::number(ids.functions.value(id));
        }
        else if (key == QLatin1String("Fixture") || (element == QLatin1String("Fixture") && key == QLatin1String("ID")))
        {
            if (ids.fixtures.contains(id) == false)
                return false;
            value = QString::number(ids.fixtures.value(id));
        }
        else if (element == QLatin1String("Palette") && key == QLatin1String("ID"))
        {
            if (ids.newPalettes.contains(id) == false)
                return false;
            value = QString::number(ids.palettes.value(id));
        }
        else if (page && key == QLatin1String("ID"))
        {
            value = mapped(QStringLiteral("section"), value, ids);
        }
        // the last ID given there: what still names one deleted there never
        // names one made here (the palettes aren't: they map one by one)
        else if (key == QLatin1String("LastId"))
        {
            if (element == QLatin1String("Palettes"))
                continue;
            value = QString::number(id + ids.surfaceShift);
        }
        else if (key.startsWith(QLatin1String("led")) && ids.surfaceShift < 0 && attrs.value("ledFrom") == QLatin1String("button"))
        {
            continue;
        }
        // the target of a control brought with Alt+click
        else if (key == QLatin1String("map"))
        {
            QVariantMap map = QJsonDocument::fromJson(value.toUtf8()).object().toVariantMap();
            for (auto it = map.begin(); it != map.end(); ++it)
            {
                const QString text = mapped(it.key(), it.value().toString(), ids);
                if (text != it.value().toString())
                    it.value() = it.value().typeId() == QMetaType::QString ? QVariant(text) : QVariant(text.toInt());
            }
            value = QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(map)).toJson(QJsonDocument::Compact));
        }
        else
        {
            value = mapped(key, value, ids);
        }
        out.append(key, value);
    }
    attrs = out;
    return true;
}

QByteArray ShowParts::translated(const QByteArray &part, Ids &ids)
{
    QByteArray bytes;
    QXmlStreamReader reader(part);
    QXmlStreamWriter writer(&bytes);
    while (reader.atEnd() == false)
    {
        reader.readNext();
        if (reader.isStartElement())
        {
            const QString element = reader.name().toString();
            QXmlStreamAttributes attrs = reader.attributes();
            // (its pinned pages stay off the tab bar of this show)
            if (element == QLatin1String("Pinned") || translate(element, attrs, ids) == false)
            {
                reader.skipCurrentElement();
                continue;
            }
            writer.writeStartElement(element);
            writer.writeAttributes(attrs);
            if (element != QLatin1String("Refs"))
                continue;
            // the palettes of the values of a scene: fixture:channel:palette
            QStringList refs;
            for (const QString &ref : reader.readElementText(QXmlStreamReader::SkipChildElements).split(',', Qt::SkipEmptyParts))
            {
                const QStringList p = ref.trimmed().split(':');
                const int fixture = p.value(0).toInt(), palette = p.value(2).toInt();
                if (p.count() == 3 && ids.sameType.contains(fixture) && ids.palettes.contains(palette))
                    refs.append(QStringLiteral("%1:%2:%3").arg(ids.fixtures.value(fixture)).arg(p.at(1)).arg(ids.palettes.value(palette)));
            }
            writer.writeCharacters(refs.join(','));
            writer.writeEndElement();
        }
        else if (reader.isEndElement())
        {
            writer.writeEndElement();
        }
        else if (reader.isCharacters())
        {
            writer.writeCharacters(reader.text().toString());
        }
    }
    return bytes;
}
