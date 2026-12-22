/*
  DMX Total Control
  stageitems.cpp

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

#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QImageReader>
#include <QPointF>
#include <QUrl>
#include <qmath.h>
#include <cmath>

#include "patchmanager.h"
#include "stageitems.h"
#include "doc.h"

/** The kinds, and the size of a new one (mm) */
static const struct { const char *kind; int width, depth; } KKinds[] = {
    { "truss", 6000, 300 }, { "screen", 4000, 200 }, { "riser", 2000, 1000 }, { "text", 2000, 400 }
};

// a number of a file or of the page: never out of what the plan can draw
static qreal within(const QVariant &value, qreal least, qreal most, qreal otherwise)
{
    bool ok = false;
    const qreal v = value.toDouble(&ok);
    return ok && qIsFinite(v) ? qBound(least, v, most) : otherwise;
}

StageItems::StageItems(Doc *doc, PatchManager *patch, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
    , m_patch(patch)
    , m_locked(false)
{
    connect(patch, &PatchManager::stageShifted, this, &StageItems::slotStageShifted);
}

QVariantList StageItems::items() const
{
    return QVariantList(m_items.cbegin(), m_items.cend());
}

void StageItems::setLocked(bool locked)
{
    if (locked == m_locked)
        return;
    const auto step = m_patch->record(tr("What the plan shows of the stage"));
    m_locked = locked;
    touched();
}

int StageItems::add(const QString &kind, const QString &name)
{
    for (const auto &known : KKinds)
    {
        if (kind != QLatin1String(known.kind))
            continue;
        int id = 0;
        for (const QVariantMap &item : std::as_const(m_items))
            id = qMax(id, item.value("id").toInt() + 1);
        const QSizeF stage = m_patch->stageSize();
        const auto step = m_patch->record(tr("What the plan shows of the stage"));
        m_items.append(clean({ { "id", id }, { "kind", kind }, { "name", name }, { "x", stage.width() / 2 },
                               { "y", stage.height() / 2 }, { "width", qMin(qreal(known.width), stage.width()) }, { "depth", known.depth } }));
        touched();
        return id;
    }
    return -1;
}

void StageItems::change(int id, const QVariantMap &props)
{
    // (before the loop: it writes in the list that this keeps a copy of)
    const auto step = m_patch->record(tr("What the plan shows of the stage"), {}, QStringLiteral("item %1").arg(id));
    for (QVariantMap &item : m_items)
    {
        if (item.value("id").toInt() != id)
            continue;
        QVariantMap now = item;
        for (const char *key : { "name", "x", "y", "width", "depth", "rotation" })
            if (props.contains(key))
                now.insert(key, props.value(key));
        // (by hand, always on the stage: it can be taken again)
        const QSizeF stage = m_patch->stageSize();
        if (props.contains("x"))
            now.insert("x", within(now.value("x"), 0, stage.width(), 0));
        if (props.contains("y"))
            now.insert("y", within(now.value("y"), 0, stage.height(), 0));
        now = clean(now);
        if (now == item)
            return;
        item = now;
        touched();
        return;
    }
}

void StageItems::remove(int id)
{
    const auto step = m_patch->record(tr("What the plan shows of the stage"));
    if (m_items.removeIf([id](const QVariantMap &item) { return item.value("id").toInt() == id; }) > 0)
        touched();
}

void StageItems::spread(int id, const QVariantList &ids)
{
    for (const QVariantMap &item : std::as_const(m_items))
    {
        if (item.value("id").toInt() != id)
            continue;
        const QPointF centre(item.value("x").toDouble(), item.value("y").toDouble());
        const qreal turn = qDegreesToRadians(item.value("rotation").toDouble());
        const QPointF half = QPointF(qCos(turn), qSin(turn)) * (item.value("width").toDouble() / 2);
        m_patch->placeAlong(ids, centre - half, centre + half);
        return;
    }
}

bool StageItems::setPicture(const QString &file)
{
    const auto step = m_patch->record(tr("Picture of the plan"));
    if (file.isEmpty())
    {
        if (m_picture.isEmpty() == false)
        {
            m_picture.clear();
            touched();
        }
        return true;
    }
    // (as the pictures of the SHOW: the address the dialog gives, or a path)
    const QUrl url(file);
    const QImageReader reader(url.isLocalFile() ? url.toLocalFile() : file);
    QSizeF size = reader.size();
    if (size.width() < 1 || size.height() < 1)
        return false;
    // (a photo of a phone held upright: shown upright)
    if (reader.transformation().testFlag(QImageIOHandler::TransformationRotate90))
        size.transpose();
    const QSizeF shown = size.scaled(m_patch->stageSize(), Qt::KeepAspectRatio);
    m_picture = { { "file", file }, { "x", 0.0 }, { "y", 0.0 }, { "width", shown.width() }, { "height", shown.height() } };
    touched();
    return true;
}

void StageItems::movePicture(qreal dx, qreal dy)
{
    if (m_picture.isEmpty() || qIsFinite(dx) == false || qIsFinite(dy) == false)
        return;
    const auto step = m_patch->record(tr("Picture of the plan"), {}, "picture");
    // (some of it always on the stage: it can be taken again)
    const QSizeF stage = m_patch->stageSize();
    m_picture.insert("x", qBound(-m_picture.value("width").toDouble() * 0.9, m_picture.value("x").toDouble() + dx, stage.width() * 0.9));
    m_picture.insert("y", qBound(-m_picture.value("height").toDouble() * 0.9, m_picture.value("y").toDouble() + dy, stage.height() * 0.9));
    touched();
}

void StageItems::scalePicture(qreal x, qreal y, qreal factor)
{
    const qreal width = m_picture.value("width").toDouble() * factor, height = m_picture.value("height").toDouble() * factor;
    // (a picture from a tenth of a metre to ten times the largest stage)
    if (m_picture.isEmpty() || qIsFinite(width) == false || qMin(width, height) < 100 ||
        qMax(width, height) > PatchManager::stageMaximum() * 10)
        return;
    const auto step = m_patch->record(tr("Picture of the plan"), {}, "picture");
    m_picture.insert("width", width);
    m_picture.insert("height", height);
    m_picture.insert("x", x + (m_picture.value("x").toDouble() - x) * factor);
    m_picture.insert("y", y + (m_picture.value("y").toDouble() - y) * factor);
    touched();
}

void StageItems::relocatePicture(const QString &file)
{
    if (m_picture.isEmpty())
        return;
    m_picture.insert("file", file);
    emit changed();
}

void StageItems::slotStageShifted(qreal dx, qreal dy)
{
    for (QVariantMap &item : m_items)
    {
        item.insert("x", item.value("x").toDouble() + dx);
        item.insert("y", item.value("y").toDouble() + dy);
        item = clean(item);
    }
    if (m_picture.isEmpty() == false)
    {
        m_picture.insert("x", m_picture.value("x").toDouble() + dx);
        m_picture.insert("y", m_picture.value("y").toDouble() + dy);
    }
    emit changed();
}

QVariantMap StageItems::clean(QVariantMap item)
{
    const qreal most = PatchManager::stageMaximum();
    item.insert("name", item.value("name").toString().trimmed().left(64));
    // (off a side taken away with «−»: there again with «+»)
    item.insert("x", within(item.value("x"), -most, most, 0));
    item.insert("y", within(item.value("y"), -most, most, 0));
    item.insert("width", within(item.value("width"), 100, most, 1000));
    item.insert("depth", within(item.value("depth"), 50, most, 300));
    item.insert("rotation", std::fmod(within(item.value("rotation"), -360, 360, 0) + 360, 360));
    return item;
}

void StageItems::touched()
{
    m_doc->setModified();
    emit changed();
}

void StageItems::clear()
{
    m_items.clear();
    m_picture.clear();
    m_locked = false;
    emit changed();
}

void StageItems::saveXML(QXmlStreamWriter *doc) const
{
    if (m_items.isEmpty() && m_picture.isEmpty() && m_locked == false)
        return;
    const auto number = [](const QVariant &v) { return QString::number(v.toDouble(), 'f', 1); };
    doc->writeStartElement(KXMLDTCStageItems);
    if (m_locked)
        doc->writeAttribute("Locked", "1");
    if (m_picture.isEmpty() == false)
    {
        doc->writeStartElement("Picture");
        doc->writeAttribute("File", m_picture.value("file").toString());
        for (const char *key : { "x", "y", "width", "height" })
            doc->writeAttribute(key, number(m_picture.value(key)));
        doc->writeEndElement();
    }
    for (const QVariantMap &item : m_items)
    {
        doc->writeStartElement("Item");
        doc->writeAttribute("Kind", item.value("kind").toString());
        doc->writeAttribute("Name", item.value("name").toString());
        for (const char *key : { "x", "y", "width", "depth", "rotation" })
            doc->writeAttribute(key, number(item.value(key)));
        doc->writeEndElement();
    }
    doc->writeEndElement();
}

void StageItems::loadXML(QXmlStreamReader &root)
{
    m_items.clear();
    m_picture.clear();
    m_locked = root.attributes().value("Locked").toInt() != 0;
    while (root.readNextStartElement())
    {
        const QXmlStreamAttributes attrs = root.attributes();
        const auto text = [&attrs](const char *key) { return attrs.value(QLatin1String(key)).toString(); };
        const qreal most = PatchManager::stageMaximum() * 10;
        if (root.name() == QLatin1String("Picture") && text("File").isEmpty() == false)
        {
            m_picture = { { "file", text("File") }, { "x", within(text("x"), -most, most, 0) }, { "y", within(text("y"), -most, most, 0) },
                          { "width", within(text("width"), 100, most, 10000) }, { "height", within(text("height"), 100, most, 10000) } };
        }
        else if (root.name() == QLatin1String("Item"))
        {
            for (const auto &known : KKinds)
                if (text("Kind") == QLatin1String(known.kind))
                    m_items.append(clean({ { "id", int(m_items.count()) }, { "kind", text("Kind") }, { "name", text("Name") }, { "x", text("x") },
                                           { "y", text("y") }, { "width", text("width") }, { "depth", text("depth") },
                                           { "rotation", text("rotation") } }));
        }
        root.skipCurrentElement();
    }
    emit changed();
}
