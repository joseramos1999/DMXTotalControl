/*
  DMX Total Control
  showfixtures.cpp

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
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>
#include <QFileInfo>
#include <QDateTime>
#include <QTimer>
#include <QFile>
#include <QMap>
#include <QDir>
#include <QDebug>

#include <algorithm>
#include <functional>
#include <memory>
#include <vector>

#include "showfixtures.h"
#include "fixturelibrary.h"
#include "gdtfimporter.h"
#include "patchmanager.h"
#include "qlcexchange.h"
#include "gdtfshare.h"
#include "sessionlog.h"
#include "sessionguard.h"
#include "dtcpaths.h"

#include "qlcfixturedefcache.h"
#include "avolitesd4parser.h"
#include "qlcfixturemode.h"
#include "qlcfixturehead.h"
#include "qlcfixturedef.h"
#include "qlccapability.h"
#include "qlcphysical.h"
#include "qlcchannel.h"
#include "qlcfile.h"
#include "fixture.h"
#include "doc.h"

namespace
{

const QString kDefinition = QStringLiteral("Definition");
const QString kPicture = QStringLiteral("Picture");
const QString kSection = QStringLiteral("DMXTotalControl");
const QString kWorkspace = QStringLiteral("Workspace");
const QString kPictureScheme = QStringLiteral("dtc-picture:");
/* The Creator of every definition carried: no version, no user name */
const QString kCreatorName = QStringLiteral("DMX Total Control");
constexpr int kBlockVersion = 1;
/* A picture is carried up to 2 MB, and a show carries up to 16 MB of them */
constexpr qint64 kPictureMax = 2 * 1024 * 1024;
constexpr qint64 kShowPicturesMax = 16 * 1024 * 1024;
/* (a picture file bigger than this one isn't even read for its hash) */
constexpr qint64 kPictureReadMax = 64 * 1024 * 1024;
/* A definition is a few elements deep: one nested deeper isn't read (a
 * show made to run the reader out of stack) */
constexpr int kNodeDepthMax = 64;

/* An element and what is in it, as read (whitespace between elements left
 * out): the definitions are small, and are changed here before they are
 * written (their Creator, their pictures, the heads of their modes) */
struct XmlNode
{
    /** Empty for a text */
    QString name;
    QXmlStreamAttributes attributes;
    QString text;
    std::vector<XmlNode> children;
};

/* The element $reader is at, to its end (false: not read) */
bool readNode(QXmlStreamReader &reader, XmlNode *node, int depth = 0)
{
    if (depth > kNodeDepthMax)
        return false;
    node->name = reader.name().toString();
    node->attributes = reader.attributes();
    while (reader.atEnd() == false)
    {
        switch (reader.readNext())
        {
        case QXmlStreamReader::StartElement:
        {
            XmlNode child;
            if (readNode(reader, &child, depth + 1) == false)
                return false;
            node->children.push_back(std::move(child));
            break;
        }
        case QXmlStreamReader::Characters:
            if (reader.isWhitespace() == false)
            {
                if (node->children.empty() == false && node->children.back().name.isEmpty())
                {
                    node->children.back().text += reader.text().toString();
                }
                else
                {
                    XmlNode text;
                    text.text = reader.text().toString();
                    node->children.push_back(std::move(text));
                }
            }
            break;
        case QXmlStreamReader::EndElement:
            return true;
        default:
            break;
        }
    }
    return false;
}

/* $node as an element. The text of an element that has elements too (the
 * name of a capability with aliases) without the spaces around it: the
 * indentation of the writer, which reading would keep */
void writeNode(QXmlStreamWriter &writer, const XmlNode &node)
{
    writer.writeStartElement(node.name);
    for (const QXmlStreamAttribute &attribute : node.attributes)
        writer.writeAttribute(attribute.qualifiedName().toString(), attribute.value().toString());
    bool mixed = false;
    for (const XmlNode &child : node.children)
        mixed = mixed || child.name.isEmpty() == false;
    for (const XmlNode &child : node.children)
    {
        if (child.name.isEmpty())
        {
            const QString text = mixed ? child.text.trimmed() : child.text;
            if (text.isEmpty() == false)
                writer.writeCharacters(text);
        }
        else
        {
            writeNode(writer, child);
        }
    }
    writer.writeEndElement();
}

/* The element of $xml (its first one) */
bool parseNode(const QByteArray &xml, XmlNode *node)
{
    QXmlStreamReader reader(xml);
    reader.setNamespaceProcessing(false);
    return reader.readNextStartElement() && readNode(reader, node);
}

QByteArray nodeXml(const XmlNode &node)
{
    QByteArray xml;
    QXmlStreamWriter writer(&xml);
    writer.setAutoFormatting(true);
    writer.setAutoFormattingIndent(1);
    writeNode(writer, node);
    return xml;
}

/* The tokens of $xml (an element written alone) into $writer */
void copyXml(const QByteArray &xml, QXmlStreamWriter *writer)
{
    QXmlStreamReader reader(xml);
    reader.setNamespaceProcessing(false);
    while (reader.atEnd() == false && reader.hasError() == false)
    {
        reader.readNext();
        if (reader.isStartDocument() || reader.isEndDocument() || reader.isDTD())
            continue;
        QlcExchange::copyToken(reader, *writer);
    }
}

QString attribute(const XmlNode &node, const QString &name)
{
    return node.attributes.value(name).toString();
}

void setAttribute(XmlNode *node, const QString &name, const QString &value)
{
    QXmlStreamAttributes attributes;
    bool set = false;
    for (const QXmlStreamAttribute &a : std::as_const(node->attributes))
    {
        if (a.qualifiedName() == name)
        {
            if (value.isNull() == false && set == false)
                attributes.append(name, value);
            set = true;
        }
        else
        {
            attributes.append(a);
        }
    }
    if (set == false && value.isNull() == false)
        attributes.append(name, value);
    node->attributes = attributes;
}

bool isUnder(const QString &path, const QDir &dir)
{
    const QString folder = DtcPaths::fileKey(dir.absolutePath());
    const QString key = DtcPaths::fileKey(path);
    return key == folder || key.startsWith(folder + QLatin1Char('/'));
}

QString picturesFolder()
{
    return ShowFixtures::folder() + QStringLiteral("/pictures");
}

/* The names of the presets of a picture (a gobo, a picture of an effect) */
const QSet<QString> &picturePresets()
{
    static const QSet<QString> names = []() {
        QSet<QString> set;
        QLCCapability capability;
        for (int p = 0; p < int(QLCCapability::LastPreset); p++)
        {
            capability.setPreset(QLCCapability::Preset(p));
            if (capability.presetType() == QLCCapability::Picture)
                set.insert(QLCCapability::presetToString(QLCCapability::Preset(p)));
        }
        return set;
    }();
    return names;
}

/* A picture file read once (while it doesn't change): its sha1, and its
 * bytes when it can be carried */
struct PictureFile
{
    qint64 size = -1;
    QDateTime modified;
    QString sha1;
    QByteArray bytes;
};

QHash<QString, PictureFile> &pictureFiles()
{
    static QHash<QString, PictureFile> files;
    return files;
}

bool readPicture(const QString &path, PictureFile *picture)
{
    const QFileInfo info(path);
    if (info.isFile() == false || info.size() > kPictureReadMax)
        return false;
    QHash<QString, PictureFile> &files = pictureFiles();
    const auto it = files.constFind(path);
    if (it != files.constEnd() && it->size == info.size() && it->modified == info.lastModified())
    {
        *picture = *it;
        return true;
    }
    QFile file(path);
    if (file.open(QIODevice::ReadOnly) == false)
        return false;
    const QByteArray bytes = file.readAll();
    PictureFile read;
    read.size = info.size();
    read.modified = info.lastModified();
    read.sha1 = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha1).toHex());
    if (bytes.size() <= kPictureMax)
        read.bytes = bytes;
    files.insert(path, read);
    *picture = read;
    return true;
}

QString pictureExtension(const QString &suffix)
{
    static const QRegularExpression valid(QStringLiteral("^[a-z0-9]{1,8}$"));
    const QString ext = suffix.toLower();
    return valid.match(ext).hasMatch() ? ext : QStringLiteral("img");
}

/* "<sha1>.<ext>": a picture by its content */
const QRegularExpression &pictureName()
{
    static const QRegularExpression name(QStringLiteral("^([0-9a-f]{40})\\.([a-z0-9]{1,8})$"));
    return name;
}

/* The picture of $res1 (the Res1 of a capability of a picture): a token
 * (dtc-picture:), a file extracted from a show (its name says its content),
 * or any other file (read for its hash). False: not one to carry (a
 * picture of <app>/Gobos, relative) or not there */
bool pictureOf(const QString &res1, ShowFixtures::Picture *picture, bool *keep)
{
    *keep = false;
    if (res1.startsWith(kPictureScheme))
    {
        const QRegularExpressionMatch match = pictureName().match(res1.mid(kPictureScheme.size()));
        if (match.hasMatch() == false)
            return false;
        picture->sha1 = match.captured(1);
        picture->ext = match.captured(2);
        picture->path = picturesFolder() + QLatin1Char('/') + match.captured(0);
        return true;
    }
    if (res1.isEmpty() || QFileInfo(res1).isRelative())
    {
        // (every installation has the pictures of <app>/Gobos)
        *keep = true;
        return false;
    }
    const QFileInfo info(res1);
    const QRegularExpressionMatch match = pictureName().match(info.fileName());
    if (match.hasMatch() && DtcPaths::fileKey(info.absolutePath()) == DtcPaths::fileKey(picturesFolder()))
    {
        picture->sha1 = match.captured(1);
        picture->ext = match.captured(2);
        picture->path = res1;
        return true;
    }
    PictureFile file;
    if (readPicture(res1, &file) == false)
        return false;
    picture->sha1 = file.sha1;
    picture->ext = pictureExtension(info.suffix());
    picture->path = res1;
    return true;
}

/* Visit the capabilities of pictures of $node: $change gets their Res1 and
 * returns the new one (null: none) */
void eachPicture(XmlNode *node, const std::function<QString(const QString &)> &change)
{
    if (node->name == KXMLQLCCapability &&
        picturePresets().contains(attribute(*node, KXMLQLCCapabilityPreset)) &&
        node->attributes.hasAttribute(KXMLQLCCapabilityRes1))
    {
        setAttribute(node, KXMLQLCCapabilityRes1, change(attribute(*node, KXMLQLCCapabilityRes1)));
    }
    for (XmlNode &child : node->children)
        eachPicture(&child, change);
}

/* The canonical form of a FixtureDefinition element $root (see
 * ShowFixtures::canonicalXml()); $pictures gets the ones it names */
QByteArray canonicalOf(XmlNode root, QList<ShowFixtures::Picture> *pictures)
{
    // its own namespace, whatever it was read with
    QXmlStreamAttributes attributes;
    attributes.append(QStringLiteral("xmlns"), KXMLQLCplusNamespace + KXMLQLCFixtureDefDocument);
    for (const QXmlStreamAttribute &a : std::as_const(root.attributes))
        if (a.qualifiedName().startsWith(QLatin1String("xmlns")) == false)
            attributes.append(a);
    root.attributes = attributes;
    root.name = KXMLQLCFixtureDef;

    // the Creator: the program without its version, the author only if it has one
    QString author;
    std::vector<XmlNode> children;
    for (XmlNode &child : root.children)
    {
        if (child.name == KXMLQLCCreator)
        {
            for (const XmlNode &part : child.children)
                if (part.name == KXMLQLCCreatorAuthor && part.children.empty() == false)
                    author = part.children.front().text;
            continue;
        }
        if (child.name.isEmpty())
            continue;
        children.push_back(std::move(child));
    }
    XmlNode creator;
    creator.name = KXMLQLCCreator;
    XmlNode name;
    name.name = KXMLQLCCreatorName;
    XmlNode nameText;
    nameText.text = kCreatorName;
    name.children.push_back(nameText);
    creator.children.push_back(name);
    if (author.trimmed().isEmpty() == false)
    {
        XmlNode authorNode;
        authorNode.name = KXMLQLCCreatorAuthor;
        XmlNode authorText;
        authorText.text = author;
        authorNode.children.push_back(authorText);
        creator.children.push_back(authorNode);
    }
    children.insert(children.begin(), creator);
    root.children = std::move(children);

    for (XmlNode &mode : root.children)
    {
        if (mode.name != KXMLQLCFixtureMode)
            continue;
        // the head the engine gives a mode without heads when it is patched
        // (one with every channel, in order) is not part of the definition
        int channels = 0;
        int heads = 0;
        int head = -1;
        for (int i = 0; i < int(mode.children.size()); i++)
        {
            if (mode.children.at(i).name == KXMLQLCFixtureModeChannel)
                channels++;
            else if (mode.children.at(i).name == KXMLQLCFixtureHead)
            {
                heads++;
                head = i;
            }
        }
        if (heads != 1)
            continue;
        const XmlNode &only = mode.children.at(head);
        int expected = 0;
        bool all = true;
        for (const XmlNode &part : only.children)
        {
            if (part.name.isEmpty())
                continue;
            const QString text = part.children.empty() ? QString() : part.children.front().text;
            all = all && part.name == KXMLQLCFixtureModeChannel && text.trimmed() == QString::number(expected);
            expected++;
        }
        if (all && expected == channels)
            mode.children.erase(mode.children.begin() + head);
    }

    // the pictures outside <app>/Gobos by their content
    QSet<QString> named;
    eachPicture(&root, [&](const QString &res1) -> QString {
        ShowFixtures::Picture picture;
        bool keep = false;
        if (pictureOf(res1, &picture, &keep) == false)
            return keep ? res1 : QString();
        if (pictures != nullptr && named.contains(picture.sha1) == false)
        {
            named.insert(picture.sha1);
            pictures->append(picture);
        }
        return kPictureScheme + picture.sha1 + QLatin1Char('.') + picture.ext;
    });
    return nodeXml(root);
}

/* $def as a FixtureDefinition element, as QLCFixtureDef::saveXML() writes
 * it (in memory: without its file header) */
QByteArray definitionXml(QLCFixtureDef *def)
{
    QByteArray xml;
    QXmlStreamWriter writer(&xml);
    writer.writeStartElement(KXMLQLCFixtureDef);
    writer.writeStartElement(KXMLQLCCreator);
    writer.writeTextElement(KXMLQLCCreatorName, kCreatorName);
    if (def->author().isEmpty() == false)
        writer.writeTextElement(KXMLQLCCreatorAuthor, def->author());
    writer.writeEndElement();
    writer.writeTextElement(KXMLQLCFixtureDefManufacturer, def->manufacturer());
    writer.writeTextElement(KXMLQLCFixtureDefModel, def->model());
    writer.writeTextElement(KXMLQLCFixtureDefType, QLCFixtureDef::typeToString(def->type()));
    for (const QLCChannel *channel : def->channels())
        channel->saveXML(&writer);
    for (const QLCFixtureMode *mode : def->modes())
        mode->saveXML(&writer);
    def->physical().saveXML(&writer);
    writer.writeEndElement();
    return xml;
}

QString sha1Hex(const QByteArray &bytes)
{
    return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha1).toHex());
}

const ShowFixtures::Serialized &serialized(ShowFixtures::State &state, QLCFixtureDef *def)
{
    auto it = state.serialized.find(def);
    if (it != state.serialized.end())
        return it.value();
    ShowFixtures::Serialized s;
    XmlNode root;
    parseNode(definitionXml(def), &root);
    s.xml = canonicalOf(root, &s.pictures);
    s.hash = sha1Hex(s.xml);
    return state.serialized.insert(def, s).value();
}

/* The engine's own generics: made on the fly, never carried */
bool engineGeneric(const QLCFixtureDef *def)
{
    return def->manufacturer() == KXMLFixtureGeneric &&
           (def->model() == KXMLFixtureGeneric || def->model() == KXMLFixtureRGBPanel);
}

QString typeKey(const QString &manufacturer, const QString &model)
{
    return manufacturer + QLatin1Char('\n') + model;
}

/* The types $fixtures use to carry, by manufacturer and model; $standIns:
 * the original models of the stand-ins */
QList<QLCFixtureDef *> typesOf(const QList<Fixture *> &fixtures, QLCFixtureDefCache *cache, QSet<QString> *standIns)
{
    QHash<QString, QLCFixtureDef *> byModel;
    for (const Fixture *fxi : fixtures)
    {
        if (fxi->isStandIn())
        {
            if (standIns != nullptr)
                standIns->insert(typeKey(fxi->standInManufacturer(), fxi->standInModel()));
            continue;
        }
        QLCFixtureDef *def = fxi->fixtureDef();
        if (def == nullptr || engineGeneric(def))
            continue;
        const QString key = typeKey(def->manufacturer(), def->model());
        QLCFixtureDef *had = byModel.value(key);
        // (two versions of one model, a fixture kept on the old one: the
        // library's, which the others have)
        if (had == nullptr || (had != def && cache != nullptr && cache->fixtureDef(def->manufacturer(), def->model()) == def))
            byModel.insert(key, def);
    }
    QList<QLCFixtureDef *> defs = byModel.values();
    std::sort(defs.begin(), defs.end(), [](const QLCFixtureDef *a, const QLCFixtureDef *b) {
        const int manufacturer = a->manufacturer().compare(b->manufacturer(), Qt::CaseInsensitive);
        if (manufacturer != 0)
            return manufacturer < 0;
        const int model = a->model().compare(b->model(), Qt::CaseInsensitive);
        if (model != 0)
            return model < 0;
        return a->model() < b->model();
    });
    return defs;
}

/* The GDTF-Share record of the GDTF folder: uuid, rid and revision of each .qxf */
QJsonObject gdtfRecord()
{
    QFile file(GdtfShare::indexFile());
    if (file.open(QIODevice::ReadOnly) == false)
        return QJsonObject();
    return QJsonDocument::fromJson(file.readAll()).object().value(QStringLiteral("fixtures")).toObject();
}

ShowFixtures::Origin originOfAttributes(const QXmlStreamAttributes &attributes)
{
    ShowFixtures::Origin origin;
    origin.origin = attributes.value(QStringLiteral("Origin")).toString();
    if (origin.origin.isEmpty())
        origin.origin = QStringLiteral("show");
    origin.file = attributes.value(QStringLiteral("File")).toString();
    origin.gdtfUuid = attributes.value(QStringLiteral("GdtfUuid")).toString();
    origin.gdtfRid = attributes.value(QStringLiteral("GdtfRid")).toString();
    origin.gdtfRevision = attributes.value(QStringLiteral("GdtfRevision")).toString();
    return origin;
}

/* Where $def comes from, to write with it (see Origin) */
ShowFixtures::Origin originFor(const ShowFixtures::State &state, const QLCFixtureDef *def, bool *recordRead,
                               QJsonObject *record)
{
    const auto it = state.origins.constFind(def);
    if (it != state.origins.constEnd())
        return it.value();
    ShowFixtures::Origin origin;
    origin.origin = ShowFixtures::originOf(def);
    const QString source = def->definitionSourceFile();
    if (origin.origin != QLatin1String("show") && source.isEmpty() == false)
        origin.file = QFileInfo(source).fileName();
    if (origin.origin == QLatin1String("gdtf"))
    {
        if (*recordRead == false)
        {
            *record = gdtfRecord();
            *recordRead = true;
        }
        const QJsonObject fixture = record->value(origin.file).toObject();
        origin.gdtfUuid = fixture.value(QStringLiteral("uuid")).toString();
        const int rid = fixture.value(QStringLiteral("rid")).toInt();
        if (rid > 0)
            origin.gdtfRid = QString::number(rid);
        origin.gdtfRevision = fixture.value(QStringLiteral("revision")).toString();
    }
    return origin;
}

/* The block: the definitions $defs, the definitions of $raw as they were
 * read, and the pictures they name */
void writeDefinitions(QXmlStreamWriter *writer, ShowFixtures::State &state, const QList<QLCFixtureDef *> &defs,
                      const QList<QByteArray> &raw, const QHash<QString, QByteArray> &rawPictures)
{
    if (defs.isEmpty() && raw.isEmpty())
        return;
    writer->writeStartElement(KXMLDTCFixtureDefinitions);
    writer->writeAttribute(QStringLiteral("Version"), QString::number(kBlockVersion));

    bool recordRead = false;
    QJsonObject record;
    QList<ShowFixtures::Picture> pictures;
    QSet<QString> named;
    for (QLCFixtureDef *def : defs)
    {
        const ShowFixtures::Serialized &s = serialized(state, def);
        const ShowFixtures::Origin origin = originFor(state, def, &recordRead, &record);
        writer->writeStartElement(kDefinition);
        writer->writeAttribute(QStringLiteral("Manufacturer"), def->manufacturer());
        writer->writeAttribute(QStringLiteral("Model"), def->model());
        writer->writeAttribute(QStringLiteral("Origin"), origin.origin);
        writer->writeAttribute(QStringLiteral("Hash"), s.hash);
        if (origin.file.isEmpty() == false)
            writer->writeAttribute(QStringLiteral("File"), origin.file);
        if (origin.gdtfUuid.isEmpty() == false)
            writer->writeAttribute(QStringLiteral("GdtfUuid"), origin.gdtfUuid);
        if (origin.gdtfRid.isEmpty() == false)
            writer->writeAttribute(QStringLiteral("GdtfRid"), origin.gdtfRid);
        if (origin.gdtfRevision.isEmpty() == false)
            writer->writeAttribute(QStringLiteral("GdtfRevision"), origin.gdtfRevision);
        copyXml(s.xml, writer);
        writer->writeEndElement();
        for (const ShowFixtures::Picture &picture : s.pictures)
        {
            if (named.contains(picture.sha1) == false)
            {
                named.insert(picture.sha1);
                pictures.append(picture);
            }
        }
    }
    // (what couldn't be read, as it was, for the stand-ins that wait for it)
    QSet<QString> rawNamed;
    static const QRegularExpression tokens(QStringLiteral("dtc-picture:([0-9a-f]{40})\\."));
    for (const QByteArray &definition : raw)
    {
        copyXml(definition, writer);
        QRegularExpressionMatchIterator it = tokens.globalMatch(QString::fromUtf8(definition));
        while (it.hasNext())
            rawNamed.insert(it.next().captured(1));
    }

    qint64 total = 0;
    for (const ShowFixtures::Picture &picture : std::as_const(pictures))
    {
        PictureFile file;
        const QString name = picture.sha1 + QLatin1Char('.') + picture.ext;
        if (readPicture(picture.path, &file) == false || file.sha1 != picture.sha1)
        {
            // (one that came with a show without its picture: the gobo keeps its name)
            if (rawPictures.contains(picture.sha1) == false)
                qCInfo(lcDtc).noquote() << "show fixtures: picture" << name << "not there, not carried";
            continue;
        }
        if (file.size > kPictureMax || file.bytes.isEmpty())
        {
            qCWarning(lcDtc).noquote() << "show fixtures: picture" << name << "left out (over 2 MB)";
            continue;
        }
        if (total + file.size > kShowPicturesMax)
        {
            qCWarning(lcDtc).noquote() << "show fixtures: picture" << name << "left out (the show carries 16 MB of pictures)";
            continue;
        }
        total += file.size;
        rawNamed.remove(picture.sha1);
        writer->writeStartElement(kPicture);
        writer->writeAttribute(QStringLiteral("Id"), picture.sha1);
        writer->writeAttribute(QStringLiteral("Type"), picture.ext);
        writer->writeCharacters(QString::fromLatin1(file.bytes.toBase64()));
        writer->writeEndElement();
    }
    QStringList left(rawNamed.cbegin(), rawNamed.cend());
    std::sort(left.begin(), left.end());
    for (const QString &id : std::as_const(left))
        if (rawPictures.contains(id))
            copyXml(rawPictures.value(id), writer);

    writer->writeEndElement();
}

/* (w1fix) The definitions of a block of a Version this program doesn't know
 * (a newer one), as they were read, in a block of that Version with the
 * pictures they name, as read: never in this program's block, where its
 * rules would read them ($raw: by Version) */
void writeRawBlocks(QXmlStreamWriter *writer, const QMap<QString, QList<QByteArray>> &raw,
                    const QHash<QString, QHash<QString, QByteArray>> &rawPictures)
{
    static const QRegularExpression tokens(QStringLiteral("dtc-picture:([0-9a-f]{40})\\."));
    for (auto it = raw.cbegin(); it != raw.cend(); ++it)
    {
        if (it.key().isEmpty() || it.value().isEmpty())
            continue;
        writer->writeStartElement(KXMLDTCFixtureDefinitions);
        writer->writeAttribute(QStringLiteral("Version"), it.key());
        QSet<QString> named;
        for (const QByteArray &definition : it.value())
        {
            copyXml(definition, writer);
            QRegularExpressionMatchIterator match = tokens.globalMatch(QString::fromUtf8(definition));
            while (match.hasNext())
                named.insert(match.next().captured(1));
        }
        const QHash<QString, QByteArray> pictures = rawPictures.value(it.key());
        QStringList ids(named.cbegin(), named.cend());
        std::sort(ids.begin(), ids.end());
        for (const QString &id : std::as_const(ids))
            if (pictures.contains(id))
                copyXml(pictures.value(id), writer);
        writer->writeEndElement();
    }
}

/* A definition of a block, as read */
struct BlockDefinition
{
    QXmlStreamAttributes attributes;
    /** The Definition element as it was read */
    QByteArray raw;
    /** Its FixtureDefinition element, when it can be read */
    XmlNode definition;
    bool readable = false;
    /** (w1fix) The Version of its block as read, when this program doesn't
     *  know it (a newer one): written back in a block of that Version.
     *  Empty: a block of this program */
    QString version;
};

/* A block of definitions, as read */
struct Block
{
    QList<BlockDefinition> definitions;
    /** The pictures, by sha1: their extension and their bytes (checked) */
    QHash<QString, QPair<QString, QByteArray>> pictures;
    /** And each Picture element as it was read, by the Version of its block
     *  (as BlockDefinition::version), then by sha1 */
    QHash<QString, QHash<QString, QByteArray>> rawPictures;
};

/* The block $reader is at, to its end */
void readBlock(QXmlStreamReader &reader, Block *block)
{
    bool versionOk = false;
    const QString versionText = reader.attributes().value(QStringLiteral("Version")).toString();
    const int version = versionText.isEmpty() ? kBlockVersion : versionText.toInt(&versionOk);
    // (a newer format: kept as it is, nothing of it used, written back in a
    // block of its own Version: never read by this one's rules)
    const bool known = (versionText.isEmpty() || versionOk) && version >= 1 && version <= kBlockVersion;
    const QString rawVersion = known ? QString() : versionText;
    while (reader.readNextStartElement())
    {
        if (reader.name() == kDefinition)
        {
            BlockDefinition definition;
            definition.attributes = reader.attributes();
            definition.version = rawVersion;
            definition.raw = QlcExchange::copyElement(reader);
            if (known)
            {
                QXmlStreamReader inner(definition.raw);
                inner.setNamespaceProcessing(false);
                if (inner.readNextStartElement())
                {
                    while (inner.readNextStartElement())
                    {
                        if (inner.name() == KXMLQLCFixtureDef && definition.readable == false)
                            definition.readable = readNode(inner, &definition.definition);
                        else
                            inner.skipCurrentElement();
                    }
                }
                definition.readable = definition.readable && inner.hasError() == false;
            }
            block->definitions.append(definition);
        }
        else if (reader.name() == kPicture)
        {
            const QString id = reader.attributes().value(QStringLiteral("Id")).toString().toLower();
            const QString ext = pictureExtension(reader.attributes().value(QStringLiteral("Type")).toString());
            const QByteArray raw = QlcExchange::copyElement(reader);
            if (id.isEmpty() == false)
                block->rawPictures[rawVersion].insert(id, raw);
            QXmlStreamReader inner(raw);
            if (known && inner.readNextStartElement())
            {
                const QByteArray bytes = QByteArray::fromBase64(inner.readElementText().toLatin1());
                if (bytes.isEmpty() == false && sha1Hex(bytes) == id)
                    block->pictures.insert(id, qMakePair(ext, bytes));
            }
        }
        else
        {
            reader.skipCurrentElement();
        }
    }
}

/* A fixture of a show, as the pre-pass reads it */
struct UsedType
{
    QString manufacturer;
    QString model;
    /** The modes the show uses, with the channels it saved */
    QList<QPair<QString, int>> modes;
};

/* The show file $path: the types of its fixtures and its block */
bool readShow(const QString &path, QList<UsedType> *types, Block *block)
{
    QFile file(path);
    if (file.open(QIODevice::ReadOnly) == false)
        return false;
    QXmlStreamReader reader(&file);
    reader.setNamespaceProcessing(false);
    if (reader.readNextStartElement() == false || reader.name() != kWorkspace)
        return false;
    QHash<QString, int> index;
    while (reader.readNextStartElement())
    {
        if (reader.name() == KXMLQLCEngine && types != nullptr)
        {
            while (reader.readNextStartElement())
            {
                if (reader.name() != KXMLFixture)
                {
                    reader.skipCurrentElement();
                    continue;
                }
                QString manufacturer, model, mode;
                int channels = 0;
                while (reader.readNextStartElement())
                {
                    if (reader.name() == KXMLQLCFixtureDefManufacturer)
                        manufacturer = reader.readElementText();
                    else if (reader.name() == KXMLQLCFixtureDefModel)
                        model = reader.readElementText();
                    else if (reader.name() == KXMLQLCFixtureMode)
                        mode = reader.readElementText();
                    else if (reader.name() == KXMLFixtureChannels)
                        channels = reader.readElementText().toInt();
                    else
                        reader.skipCurrentElement();
                }
                if (model.isEmpty() || model == KXMLFixtureGeneric || model == KXMLFixtureRGBPanel)
                    continue;
                const QString key = typeKey(manufacturer, model);
                int i = index.value(key, -1);
                if (i < 0)
                {
                    i = int(types->count());
                    index.insert(key, i);
                    types->append(UsedType { manufacturer, model, {} });
                }
                if ((*types)[i].modes.contains(qMakePair(mode, channels)) == false)
                    (*types)[i].modes.append(qMakePair(mode, channels));
            }
        }
        else if (reader.name() == kSection)
        {
            while (reader.readNextStartElement())
            {
                if (reader.name() == KXMLDTCFixtureDefinitions && block != nullptr)
                    readBlock(reader, block);
                else
                    reader.skipCurrentElement();
            }
        }
        else
        {
            reader.skipCurrentElement();
        }
    }
    return true;
}

/* A copy of a block, ready to be used */
struct Candidate
{
    QLCFixtureDef *def = nullptr;
    QByteArray xml;
    QString hash;
    QList<ShowFixtures::Picture> pictures;
    ShowFixtures::Origin origin;
};

/* The definition of $definition, as it would be extracted (its pictures in
 * the folder of the copies), read in memory before deciding whether it is
 * written anywhere; null when it can't be used */
QLCFixtureDef *loadCopy(const XmlNode &definition, Candidate *candidate)
{
    // a picture of a definition the show carries is a token or relative (one
    // of <app>/Gobos): any other path (this disk's, a network share's) is
    // dropped, never read, whatever the Preset says; the old Res too
    XmlNode copy = definition;
    std::function<void(XmlNode *)> clean = [&clean](XmlNode *node) {
        if (node->name == KXMLQLCCapability)
        {
            for (const QString &name : { KXMLQLCCapabilityRes1, KXMLQLCCapabilityResource })
            {
                const QString path = attribute(*node, name);
                const bool token = name == KXMLQLCCapabilityRes1 && path.startsWith(kPictureScheme);
                if (path.isEmpty() == false && token == false && QFileInfo(path).isRelative() == false)
                    setAttribute(node, name, QString());
            }
        }
        for (XmlNode &child : node->children)
            clean(&child);
    };
    clean(&copy);
    candidate->xml = canonicalOf(std::move(copy), &candidate->pictures);
    candidate->hash = sha1Hex(candidate->xml);
    std::unique_ptr<QLCFixtureDef> def(new QLCFixtureDef());
    QXmlStreamReader reader(ShowFixtures::qxfFile(candidate->xml, picturesFolder()));
    if (def->loadXML(reader) == false || reader.hasError() || def->modes().isEmpty() || def->model().isEmpty())
        return nullptr;
    return def.release();
}

void touch(const QString &path)
{
    QFile file(path);
    if (file.open(QIODevice::ReadWrite))
        file.setFileTime(QDateTime::currentDateTime(), QFileDevice::FileModificationTime);
}

/* $bytes in $path, unless it has them already (then only its date changes) */
bool writeFile(const QString &path, const QByteArray &bytes)
{
    QFile existing(path);
    if (existing.open(QIODevice::ReadOnly))
    {
        const bool same = existing.size() == bytes.size() && existing.readAll() == bytes;
        existing.close();
        if (same)
        {
            touch(path);
            return true;
        }
    }
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}

/* $candidate into the folder of the copies, with its pictures: its
 * definition takes that file as its source */
void extract(Candidate *candidate, const Block &block)
{
    QDir dir(ShowFixtures::folder());
    dir.mkpath(QStringLiteral("pictures"));
    for (const ShowFixtures::Picture &picture : std::as_const(candidate->pictures))
    {
        if (QFileInfo::exists(picture.path))
        {
            touch(picture.path);
            continue;
        }
        const auto data = block.pictures.constFind(picture.sha1);
        if (data != block.pictures.constEnd() && writeFile(picture.path, data->second) == false)
            qCWarning(lcDtc).noquote() << "show fixtures: could not write the picture" << QFileInfo(picture.path).fileName();
    }
    const QString path = dir.filePath(candidate->hash + KExtFixture);
    if (writeFile(path, ShowFixtures::qxfFile(candidate->xml, picturesFolder())) == false)
        qCWarning(lcDtc).noquote() << "show fixtures: could not write" << QFileInfo(path).fileName();
    candidate->def->setDefinitionSourceFile(path);
    candidate->def->setIsUser(true);
    candidate->def->setLoaded(true);
}

/* The candidates of $block, by manufacturer and model (the first of each);
 * $raw gets the definitions that can't be used */
QHash<QString, Candidate> candidatesOf(const Block &block, QList<const BlockDefinition *> *raw)
{
    QHash<QString, Candidate> candidates;
    for (const BlockDefinition &definition : block.definitions)
    {
        Candidate candidate;
        candidate.def = definition.readable ? loadCopy(definition.definition, &candidate) : nullptr;
        if (candidate.def == nullptr)
        {
            if (raw != nullptr)
                raw->append(&definition);
            continue;
        }
        const QString key = typeKey(candidate.def->manufacturer(), candidate.def->model());
        if (candidates.contains(key))
        {
            delete candidate.def;
            continue;
        }
        candidate.origin = originOfAttributes(definition.attributes);
        candidates.insert(key, candidate);
    }
    return candidates;
}

/* The types of $block the cache of $doc lacks, into it. @return them */
QList<QPair<QLCFixtureDef *, ShowFixtures::Origin>> addMissing(Doc *doc, const Block &block)
{
    QList<QPair<QLCFixtureDef *, ShowFixtures::Origin>> added;
    QLCFixtureDefCache *cache = doc->fixtureDefCache();
    QHash<QString, Candidate> candidates = candidatesOf(block, nullptr);
    QStringList keys = candidates.keys();
    std::sort(keys.begin(), keys.end());
    for (const QString &key : std::as_const(keys))
    {
        Candidate &candidate = candidates[key];
        if (cache->fixtureDef(candidate.def->manufacturer(), candidate.def->model()) != nullptr)
        {
            delete candidate.def;
            continue;
        }
        extract(&candidate, block);
        if (cache->addFixtureDef(candidate.def) == false)
        {
            delete candidate.def;
            continue;
        }
        added.append(qMakePair(candidate.def, candidate.origin));
    }
    return added;
}

/* A definition read again from its file (.qxf or .d4) */
QLCFixtureDef *readDefinitionFile(const QString &path)
{
    std::unique_ptr<QLCFixtureDef> def(new QLCFixtureDef());
    if (path.endsWith(KExtAvolitesFixture, Qt::CaseInsensitive))
    {
        AvolitesD4Parser parser;
        if (parser.loadXML(path, def.get()) == false)
            return nullptr;
    }
    else if (def->loadXML(path) != QFile::NoError)
    {
        return nullptr;
    }
    if (def->modes().isEmpty())
        return nullptr;
    return def.release();
}

/* $name can be the name of a file on Windows */
bool validFileName(const QString &name)
{
    static const QRegularExpression invalid(QStringLiteral("[<>:\"/\\\\|?*\\x00-\\x1f]"));
    static const QRegularExpression reserved(QStringLiteral("^(con|prn|aux|nul|com[0-9]|lpt[0-9])(\\..*)?$"),
                                             QRegularExpression::CaseInsensitiveOption);
    if (name.isEmpty() || name.size() > 255 || name.contains(invalid) || reserved.match(name).hasMatch())
        return false;
    const QString base = QFileInfo(name).completeBaseName();
    return base.isEmpty() == false && base.endsWith(QLatin1Char('.')) == false && base.endsWith(QLatin1Char(' ')) == false;
}

QHash<const Doc *, ShowFixtures *> &owners()
{
    static QHash<const Doc *, ShowFixtures *> map;
    return map;
}

} // namespace

/*********************************************************************
 * Initialization
 *********************************************************************/

ShowFixtures::ShowFixtures(Doc *doc, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
{
    owners().insert(doc, this);
    // the copies no show opened for 90 days go (Parte 2 · 2, w2b: not in a
    // safe start after three crashes in a row while starting: that folder
    // isn't looked at)
    if (SessionGuard::safeStart() < 2)
        cleanUp();
    // (w1b) a stand-in deleted or patched as something else, fixtures of a
    // type the show brought added: what the Patch says follows, once
    m_reportTimer = new QTimer(this);
    m_reportTimer->setSingleShot(true);
    m_reportTimer->setInterval(150);
    connect(m_reportTimer, &QTimer::timeout, this, [this]() {
        if (m_doc->isClearingOrLoading() == false)
            updateReport();
    });
    connect(doc, SIGNAL(fixtureAdded(quint32)), this, SLOT(slotPatchChanged()));
    connect(doc, SIGNAL(fixtureRemoved(quint32)), this, SLOT(slotPatchChanged()));
    connect(doc, SIGNAL(fixtureChanged(quint32)), this, SLOT(slotPatchChanged()));
}

void ShowFixtures::slotPatchChanged()
{
    // (a show that loads or goes: afterLoad() and restoreOverlays() say it)
    if (m_doc->isClearingOrLoading() == false)
        m_reportTimer->start();
}

ShowFixtures::~ShowFixtures()
{
    if (owners().value(m_doc) == this)
        owners().remove(m_doc);
}

ShowFixtures *ShowFixtures::of(const Doc *doc)
{
    return owners().value(doc);
}

QString ShowFixtures::folder()
{
    // (w7: in the data folder, or a test copy's own)
    return DtcPaths::dataFolder() + QStringLiteral("/show-fixtures");
}

void ShowFixtures::cleanUp(int days)
{
    const QDir dir(folder());
    if (dir.exists() == false)
        return;
    const QDateTime limit = QDateTime::currentDateTime().addDays(-days);
    int removed = 0;
    QSet<QString> named;
    static const QRegularExpression pictures(QStringLiteral("pictures/([0-9a-f]{40}\\.[a-z0-9]{1,8})"));
    for (const QFileInfo &info : dir.entryInfoList({ QStringLiteral("*") + KExtFixture }, QDir::Files))
    {
        if (info.lastModified() < limit)
        {
            removed += QFile::remove(info.absoluteFilePath()) ? 1 : 0;
            continue;
        }
        QFile file(info.absoluteFilePath());
        if (file.open(QIODevice::ReadOnly) == false)
            continue;
        QRegularExpressionMatchIterator it = pictures.globalMatch(QString::fromUtf8(file.readAll()));
        while (it.hasNext())
            named.insert(it.next().captured(1));
    }
    const QDir pictureDir(dir.filePath(QStringLiteral("pictures")));
    for (const QFileInfo &info : pictureDir.entryInfoList(QDir::Files))
        if (info.lastModified() < limit && named.contains(info.fileName()) == false)
            removed += QFile::remove(info.absoluteFilePath()) ? 1 : 0;
    if (removed > 0)
        qCInfo(lcDtc) << "show fixtures:" << removed << "copies unused for" << days << "days removed";
}

/*********************************************************************
 * Definitions
 *********************************************************************/

QByteArray ShowFixtures::canonicalXml(QLCFixtureDef *def)
{
    if (def == nullptr)
        return QByteArray();
    XmlNode root;
    parseNode(definitionXml(def), &root);
    return canonicalOf(root, nullptr);
}

QString ShowFixtures::definitionHash(QLCFixtureDef *def)
{
    return def == nullptr ? QString() : sha1Hex(canonicalXml(def));
}

QByteArray ShowFixtures::qxfFile(const QByteArray &xml, const QString &pictures)
{
    XmlNode root;
    if (parseNode(xml, &root) == false)
        return QByteArray();
    eachPicture(&root, [&pictures](const QString &res1) -> QString {
        if (res1.startsWith(kPictureScheme) == false)
            return res1;
        if (pictures.isEmpty())
            return QString();
        return pictures + QLatin1Char('/') + res1.mid(kPictureScheme.size());
    });
    QByteArray file;
    QXmlStreamWriter writer(&file);
    writer.setAutoFormatting(true);
    writer.setAutoFormattingIndent(1);
    writer.writeStartDocument();
    writer.writeDTD(QStringLiteral("<!DOCTYPE %1>").arg(KXMLQLCFixtureDefDocument));
    writeNode(writer, root);
    writer.writeEndDocument();
    return file;
}

/* The heads of $mode, as lists of channels: a mode without heads has one
 * with all of them (the one the engine gives it when it is patched) */
static QList<QList<quint32>> headsOf(const QLCFixtureMode *mode)
{
    QList<QList<quint32>> heads;
    for (const QLCFixtureHead &head : mode->heads())
        heads.append(head.channels());
    if (heads.isEmpty())
    {
        QList<quint32> all;
        for (int i = 0; i < mode->channels().size(); i++)
            all.append(quint32(i));
        heads.append(all);
    }
    return heads;
}

static bool sameChannel(const QLCChannel *a, const QLCChannel *b)
{
    if (a == nullptr || b == nullptr)
        return a == b;
    if (a->name() != b->name() || a->group() != b->group() || a->colour() != b->colour() ||
        a->controlByte() != b->controlByte() || a->preset() != b->preset())
        return false;
    const QList<QLCCapability *> ca = a->capabilities();
    const QList<QLCCapability *> cb = b->capabilities();
    if (ca.count() != cb.count())
        return false;
    for (int i = 0; i < ca.count(); i++)
    {
        if (ca.at(i)->min() != cb.at(i)->min() || ca.at(i)->max() != cb.at(i)->max() ||
            ca.at(i)->preset() != cb.at(i)->preset())
            return false;
    }
    return true;
}

bool ShowFixtures::sameLayout(const QLCFixtureMode *a, const QLCFixtureMode *b, int *channel)
{
    if (channel != nullptr)
        *channel = -1;
    if (a == nullptr || b == nullptr)
    {
        if (channel != nullptr)
            *channel = 0;
        return false;
    }
    const QVector<QLCChannel *> ca = a->channels();
    const QVector<QLCChannel *> cb = b->channels();
    const int common = int(qMin(ca.size(), cb.size()));
    for (int i = 0; i < common; i++)
    {
        if (sameChannel(ca.at(i), cb.at(i)) == false)
        {
            if (channel != nullptr)
                *channel = i;
            return false;
        }
    }
    if (ca.size() != cb.size())
    {
        if (channel != nullptr)
            *channel = common;
        return false;
    }
    return headsOf(a) == headsOf(b);
}

QString ShowFixtures::originOf(const QLCFixtureDef *def)
{
    if (def == nullptr)
        return QString();
    // (the definitions of the fixtures map: the library of the program)
    if (def->isUser() == false)
        return QStringLiteral("builtin");
    const QString source = def->definitionSourceFile();
    if (source.isEmpty())
        return QStringLiteral("user");
    const QString path = QFileInfo(source).absolutePath();
    if (isUnder(path, QDir(folder())))
        return QStringLiteral("show");
    if (isUnder(path, FixtureLibrary::gdtfDirectory()))
        return QStringLiteral("gdtf");
    if (isUnder(path, FixtureLibrary::openFixtureLibraryDirectory()))
        return QStringLiteral("ofl");
    if (isUnder(path, FixtureLibrary::genericDefinitionDirectory()))
        return QStringLiteral("generic");
    if (DtcPaths::fileKey(path) == DtcPaths::fileKey(QLCFixtureDefCache::userDefinitionDirectory().absolutePath()))
        return QStringLiteral("user");
    return QStringLiteral("folder");
}

/*********************************************************************
 * Opening a show
 *********************************************************************/

void ShowFixtures::prepare(const QString &file, const QString &workspace)
{
    m_raw.clear();
    m_rawPictures.clear();
    m_carriedTypes.clear();
    m_state.serialized.clear();

    QList<UsedType> types;
    Block block;
    readShow(file, &types, &block);
    QLCFixtureDefCache *cache = m_doc->fixtureDefCache();

    QList<const BlockDefinition *> unreadable;
    QHash<QString, Candidate> candidates = candidatesOf(block, &unreadable);
    // (what can't be read stays as it was, for the next save)
    static const QRegularExpression tokens(QStringLiteral("dtc-picture:([0-9a-f]{40})\\."));
    for (const BlockDefinition *definition : std::as_const(unreadable))
    {
        const QString key = typeKey(definition->attributes.value(QStringLiteral("Manufacturer")).toString(),
                                    definition->attributes.value(QStringLiteral("Model")).toString());
        if (m_raw.contains(key) == false)
            m_raw.insert(key, RawDefinition { definition->version, definition->raw });
        // (its pictures as its own block had them)
        const QHash<QString, QByteArray> pictures = block.rawPictures.value(definition->version);
        QRegularExpressionMatchIterator it = tokens.globalMatch(QString::fromUtf8(definition->raw));
        while (it.hasNext())
        {
            const QString id = it.next().captured(1);
            if (pictures.contains(id))
                m_rawPictures[definition->version].insert(id, pictures.value(id));
        }
    }
    if (unreadable.isEmpty() == false)
        qCWarning(lcDtc) << "show fixtures:" << unreadable.count() << "definitions of the show can't be read: kept as they are";

    int extracted = 0;
    for (const UsedType &type : std::as_const(types))
    {
        const QString key = typeKey(type.manufacturer, type.model);
        QLCFixtureDef *library = cache->fixtureDef(type.manufacturer, type.model);
        auto found = candidates.find(key);
        if (found == candidates.end())
        {
            // a .qxf beside the show (QLC+, older shows): only when the
            // library lacks the model, as the engine looks for it
            if (library != nullptr || workspace.isEmpty())
                continue;
            const QString beside = QDir(workspace).filePath(QString(type.manufacturer).replace(' ', '-') + QLatin1Char('-') +
                                                            QString(type.model).replace(' ', '-') + KExtFixture);
            if (QFileInfo(beside).isFile() == false || cache->loadQXF(beside, true) == false)
                continue;
            QLCFixtureDef *def = cache->fixtureDef(type.manufacturer, type.model);
            if (def != nullptr)
                m_carriedTypes.append(CarriedType { def, QStringLiteral("folder"), definitionHash(def),
                                                    QFileInfo(beside).fileName(), QStringLiteral("folder") });
            continue;
        }
        Candidate &candidate = found.value();
        if (candidate.def == nullptr)
            continue;
        if (library == nullptr)
        {
            extract(&candidate, block);
            if (cache->addFixtureDef(candidate.def) == false)
            {
                delete candidate.def;
                candidate.def = nullptr;
                continue;
            }
            m_state.origins.insert(candidate.def, candidate.origin);
            m_carriedTypes.append(CarriedType { candidate.def, candidate.origin.origin, candidate.hash,
                                                candidate.origin.file, QStringLiteral("show") });
            candidate.def = nullptr;
            extracted++;
            continue;
        }

        // the library's version, unless a mode the show uses has another
        // layout there (or isn't there): then the show's
        QVariantList modes;
        for (const QPair<QString, int> &used : type.modes)
        {
            const QLCFixtureMode *shown = candidate.def->mode(used.first);
            if (shown == nullptr)
                continue;
            const QLCFixtureMode *own = library->mode(used.first);
            int channel = -1;
            if (own != nullptr && sameLayout(shown, own, &channel))
                continue;
            QVariantMap mode;
            mode.insert("mode", used.first);
            mode.insert("showChannels", int(shown->channels().size()));
            mode.insert("libraryChannels", own != nullptr ? int(own->channels().size()) : -1);
            mode.insert("channel", own != nullptr ? channel : -1);
            const QLCChannel *a = own != nullptr && channel >= 0 && channel < shown->channels().size()
                                      ? shown->channels().at(channel) : nullptr;
            const QLCChannel *b = own != nullptr && channel >= 0 && channel < own->channels().size()
                                      ? own->channels().at(channel) : nullptr;
            mode.insert("showChannel", a != nullptr ? a->name() : QString());
            mode.insert("libraryChannel", b != nullptr ? b->name() : QString());
            modes.append(mode);
        }
        if (modes.isEmpty())
            continue;

        Overlay overlay;
        overlay.manufacturer = library->manufacturer();
        overlay.model = library->model();
        overlay.libraryFile = library->definitionSourceFile();
        overlay.libraryUser = library->isUser();
        overlay.libraryHadOrigin = m_state.origins.contains(library);
        overlay.libraryOrigin = m_state.origins.value(library);
        // (w1fix) under it the copy another show of this session brought (or
        // a .qxf beside one): no library of this computer has the type. The
        // show's copy is used the same, said as brought by it (never «Usar la
        // de mi biblioteca»: it would move this show to the other's version)
        const QString under = originOf(library);
        overlay.libraryCarried = under == QLatin1String("show") || under == QLatin1String("folder");
        overlay.hash = candidate.hash;
        overlay.origin = candidate.origin.origin;
        overlay.modes = modes;
        extract(&candidate, block);
        overlay.def = candidate.def;
        cache->replaceFixtureDef(candidate.def);
        m_state.origins.insert(candidate.def, candidate.origin);
        candidate.def = nullptr;
        m_overlays.append(overlay);
        extracted++;
    }
    for (Candidate &candidate : candidates)
        delete candidate.def;

    if (block.definitions.isEmpty() == false)
        qCInfo(lcDtc) << "show fixtures:" << block.definitions.count() << "definitions in the show," << extracted
                      << "used from it," << m_overlays.count() << "over the library's";
}

void ShowFixtures::afterLoad()
{
    updateReport();
    // (the copies used now stay another 90 days)
    QSet<QString> used;
    for (const Fixture *fxi : m_doc->fixtures())
    {
        const QLCFixtureDef *def = fxi->fixtureDef();
        if (def != nullptr && def->isUser() && used.contains(def->definitionSourceFile()) == false &&
            isUnder(def->definitionSourceFile(), QDir(folder())))
        {
            used.insert(def->definitionSourceFile());
            touch(def->definitionSourceFile());
        }
    }
    if (m_missingCount > 0)
        qCWarning(lcDtc) << "show fixtures:" << m_missingCount << "fixtures without their definition (" << m_missing.count()
                         << "types)";
    if (m_openToast && m_missingCount > 0)
    {
        // (after "Opened ...", in the queue of the messages). An error only
        // when one of them has several channels and can only go dark; those
        // of one channel are dimmers as before: a notice (w1fix; item 6
        // calls them grave and warnings the same way)
        bool darkOnly = false;
        for (const Fixture *fxi : m_doc->fixtures())
            darkOnly = darkOnly || fxi->isDarkOnly();
        const QString text = tr("Missing definitions for %n fixture(s): check them in Patch", "", m_missingCount);
        QMetaObject::invokeMethod(this, [this, text, darkOnly]() {
            emit message(text, darkOnly, QStringLiteral("fixtures.standIn"));
        }, Qt::QueuedConnection);
    }
}

void ShowFixtures::updateReport()
{
    QLCFixtureDefCache *cache = m_doc->fixtureDefCache();
    QHash<const QLCFixtureDef *, int> uses;
    struct Missing
    {
        QString manufacturer, model, mode;
        int channels = 0;
        QVariantList ids;
        QStringList names;
    };
    QList<Missing> missing;
    QHash<QString, int> missingIndex;
    QList<Fixture *> fixtures = m_doc->fixtures();
    std::sort(fixtures.begin(), fixtures.end(), [](const Fixture *a, const Fixture *b) { return a->id() < b->id(); });
    m_missingCount = 0;
    for (const Fixture *fxi : std::as_const(fixtures))
    {
        if (fxi->isStandIn() == false)
        {
            uses[fxi->fixtureDef()]++;
            continue;
        }
        m_missingCount++;
        const QString key = fxi->typeKey() + QLatin1Char('\n') + QString::number(fxi->channels());
        int i = missingIndex.value(key, -1);
        if (i < 0)
        {
            i = int(missing.count());
            missingIndex.insert(key, i);
            missing.append(Missing { fxi->standInManufacturer(), fxi->standInModel(), fxi->standInMode(),
                                     int(fxi->channels()), {}, {} });
        }
        missing[i].ids.append(fxi->id());
        missing[i].names.append(fxi->name());
    }

    m_missing.clear();
    for (const Missing &row : std::as_const(missing))
    {
        QVariantMap map;
        map.insert("manufacturer", row.manufacturer);
        map.insert("model", row.model);
        map.insert("mode", row.mode);
        map.insert("channels", row.channels);
        map.insert("fixtures", int(row.ids.count()));
        map.insert("ids", row.ids);
        map.insert("names", row.names);
        QLCFixtureDef *library = cache->fixtureDef(row.manufacturer, row.model);
        QLCFixtureMode *mode = library != nullptr ? library->mode(row.mode) : nullptr;
        map.insert("reason", library == nullptr ? QStringLiteral("model")
                             : mode == nullptr  ? QStringLiteral("mode")
                                                : QStringLiteral("channels"));
        map.insert("libraryChannels", mode != nullptr ? int(mode->channels().size()) : -1);
        m_missing.append(map);
    }

    m_carried.clear();
    m_carriedRows.clear();
    // (w1b) «Ahora no», said on this computer
    const QSet<QString> declinedHashes = [] {
        const QStringList list = declined();
        return QSet<QString>(list.cbegin(), list.cend());
    }();
    QSet<const QLCFixtureDef *> listed;
    auto carry = [&](QLCFixtureDef *def, const Origin &origin, const QString &hash, const QString &source) {
        listed.insert(def);
        QVariantMap map;
        map.insert("manufacturer", def->manufacturer());
        map.insert("model", def->model());
        map.insert("origin", origin.origin);
        map.insert("hash", hash);
        map.insert("file", origin.file);
        map.insert("fixtures", uses.value(def));
        map.insert("source", source);
        map.insert("declined", declinedHashes.contains(hash));
        m_carried.append(map);
        m_carriedRows.append(CarriedRow { def, origin, hash });
    };
    // (w1fix) the copies of the show over a version of the library: those
    // are «Distintos de tu biblioteca», never offered to it
    auto overlaid = [this](const QLCFixtureDef *def) {
        for (const Overlay &overlay : std::as_const(m_overlays))
            if (overlay.def == def && hasLibraryVersion(overlay))
                return true;
        return false;
    };
    for (const CarriedType &type : std::as_const(m_carriedTypes))
    {
        if (cache->fixtureDef(type.def->manufacturer(), type.def->model()) != type.def || uses.value(type.def) == 0 ||
            listed.contains(type.def) || overlaid(type.def))
            continue;
        Origin origin = m_state.origins.value(type.def);
        origin.origin = type.origin;
        origin.file = type.file;
        carry(type.def, origin, type.hash, type.source);
    }
    // (w1b) and those another show or an effects export brought in this
    // session (or an earlier show), which this show uses now: it carries
    // them too, and no library of this computer has them
    QList<QLCFixtureDef *> others;
    for (auto it = uses.constBegin(); it != uses.constEnd(); ++it)
    {
        QLCFixtureDef *def = const_cast<QLCFixtureDef *>(it.key());
        if (def == nullptr || listed.contains(def) || engineGeneric(def) ||
            cache->fixtureDef(def->manufacturer(), def->model()) != def)
            continue;
        const QString origin = originOf(def);
        if (origin != QLatin1String("show") && origin != QLatin1String("folder"))
            continue;
        // (one over another show's copy, or over a library file gone since:
        // brought by the show all the same)
        if (overlaid(def) == false)
            others.append(def);
    }
    std::sort(others.begin(), others.end(), [](const QLCFixtureDef *a, const QLCFixtureDef *b) {
        return typeKey(a->manufacturer(), a->model()).compare(typeKey(b->manufacturer(), b->model()), Qt::CaseInsensitive) < 0;
    });
    for (QLCFixtureDef *def : std::as_const(others))
    {
        Origin origin = m_state.origins.value(def);
        if (origin.origin.isEmpty())
        {
            origin.origin = originOf(def);
            if (origin.origin == QLatin1String("folder"))
                origin.file = QFileInfo(def->definitionSourceFile()).fileName();
        }
        carry(def, origin, serialized(m_state, def).hash,
              origin.origin == QLatin1String("folder") ? QStringLiteral("folder") : QStringLiteral("show"));
    }

    m_conflicts.clear();
    for (const Overlay &overlay : std::as_const(m_overlays))
    {
        if (cache->fixtureDef(overlay.manufacturer, overlay.model) != overlay.def || hasLibraryVersion(overlay) == false)
            continue;
        QVariantMap map;
        map.insert("manufacturer", overlay.manufacturer);
        map.insert("model", overlay.model);
        map.insert("origin", overlay.origin);
        map.insert("hash", overlay.hash);
        map.insert("fixtures", uses.value(overlay.def));
        map.insert("modes", overlay.modes);
        m_conflicts.append(map);
    }
    emit reportChanged();
}

void ShowFixtures::restoreOverlays()
{
    QLCFixtureDefCache *cache = m_doc->fixtureDefCache();
    for (const Overlay &overlay : std::as_const(m_overlays))
    {
        // (replaced meanwhile by the library: an import, the editor)
        if (cache->fixtureDef(overlay.manufacturer, overlay.model) != overlay.def)
            continue;
        // the library's version as the next start would read it
        QLCFixtureDef *fresh = readDefinitionFile(overlay.libraryFile);
        if (fresh == nullptr || fresh->manufacturer() != overlay.manufacturer || fresh->model() != overlay.model)
        {
            qCWarning(lcDtc).noquote() << "show fixtures: the library's version of" << overlay.manufacturer << overlay.model
                                       << "can't be read again: the show's stays";
            delete fresh;
            continue;
        }
        fresh->setIsUser(overlay.libraryUser);
        fresh->setDefinitionSourceFile(overlay.libraryFile);
        fresh->setLoaded(true);
        cache->replaceFixtureDef(fresh);
        if (overlay.libraryHadOrigin)
            m_state.origins.insert(fresh, overlay.libraryOrigin);
    }
    const bool told = m_overlays.isEmpty() == false || m_carriedTypes.isEmpty() == false || m_missingCount > 0 ||
                      m_missing.isEmpty() == false || m_carried.isEmpty() == false;
    m_overlays.clear();
    m_carriedTypes.clear();
    m_raw.clear();
    m_rawPictures.clear();
    m_missing.clear();
    m_carried.clear();
    m_carriedRows.clear();
    m_conflicts.clear();
    m_missingCount = 0;
    if (told)
        emit reportChanged();
}

void ShowFixtures::setOpenToastEnabled(bool enabled)
{
    m_openToast = enabled;
}

bool ShowFixtures::openToastEnabled() const
{
    return m_openToast;
}

int ShowFixtures::missingCount() const
{
    return m_missingCount;
}

QVariantList ShowFixtures::missing() const
{
    return m_missing;
}

QVariantList ShowFixtures::carried() const
{
    return m_carried;
}

QVariantList ShowFixtures::conflicts() const
{
    return m_conflicts;
}

int ShowFixtures::count() const
{
    return int(m_missing.count() + m_carried.count() + m_conflicts.count());
}

/*********************************************************************
 * The definitions that come, the library that changes (w1a2)
 *********************************************************************/

/* The names a stand-in's model may have in a library: as the show saved it
 * first, then with « (GDTF)» added or taken away (a GDTF import adds it when
 * that library had the model already) */
static QStringList modelNames(const QString &model)
{
    static const QString gdtf = QStringLiteral(" (GDTF)");
    if (model.endsWith(gdtf))
        return { model, model.chopped(gdtf.size()) };
    return { model, model + gdtf };
}

int ShowFixtures::resolveStandIns()
{
    // (a show loading or going: its stand-ins are decided by prepare())
    if (m_doc->isClearingOrLoading())
        return 0;
    QLCFixtureDefCache *cache = m_doc->fixtureDefCache();
    int resolved = 0;
    QSet<QString> types;
    for (Fixture *fxi : m_doc->fixtures())
    {
        if (fxi->isStandIn() == false)
            continue;
        // the mode of its name with its channels: never another one (the
        // values of its scenes are on these channels)
        QLCFixtureDef *def = nullptr;
        QLCFixtureMode *mode = nullptr;
        for (const QString &model : modelNames(fxi->standInModel()))
        {
            QLCFixtureDef *candidate = cache->fixtureDef(fxi->standInManufacturer(), model);
            QLCFixtureMode *found = candidate != nullptr ? candidate->mode(fxi->standInMode()) : nullptr;
            if (found != nullptr && quint32(found->channels().size()) == fxi->channels())
            {
                def = candidate;
                mode = found;
                break;
            }
        }
        if (def == nullptr)
            continue;
        types.insert(def->manufacturer() + QLatin1Char(' ') + def->model());
        // (at its address: the same channels, nothing can be in the way. Its
        // channel options stay by number: Fixture::setFixtureDefinition)
        PatchManager::applyPatch(m_doc, fxi, def, mode, fxi->universe(), fxi->address());
        resolved++;
    }
    if (resolved > 0)
    {
        // the universes learn what each channel is now (HTP, limits, dimmer)
        m_doc->refreshChannelCapabilities();
        m_doc->setModified();
        qCInfo(lcDtc) << "show fixtures:" << resolved << "fixtures got their definition back (" << types.count()
                      << "types)";
    }
    updateReport();
    return resolved;
}

bool ShowFixtures::keepsShowVersion(QLCFixtureDef *current, QLCFixtureDef *fresh)
{
    if (current == nullptr || fresh == nullptr || current == fresh)
        return false;
    // the modes of it the show's fixtures use
    QList<const QLCFixtureMode *> used;
    for (const Fixture *fxi : m_doc->fixtures())
        if (fxi->fixtureDef() == current && fxi->fixtureMode() != nullptr && used.contains(fxi->fixtureMode()) == false)
            used.append(fxi->fixtureMode());
    QVariantList modes;
    for (const QLCFixtureMode *shown : std::as_const(used))
    {
        const QLCFixtureMode *own = fresh->mode(shown->name());
        int channel = -1;
        if (own != nullptr && sameLayout(shown, own, &channel))
            continue;
        // (a row as prepare() makes it)
        QVariantMap mode;
        mode.insert("mode", shown->name());
        mode.insert("showChannels", int(shown->channels().size()));
        mode.insert("libraryChannels", own != nullptr ? int(own->channels().size()) : -1);
        mode.insert("channel", own != nullptr ? channel : -1);
        const QLCChannel *a = own != nullptr && channel >= 0 && channel < shown->channels().size()
                                  ? shown->channels().at(channel) : nullptr;
        const QLCChannel *b = own != nullptr && channel >= 0 && channel < own->channels().size()
                                  ? own->channels().at(channel) : nullptr;
        mode.insert("showChannel", a != nullptr ? a->name() : QString());
        mode.insert("libraryChannel", b != nullptr ? b->name() : QString());
        modes.append(mode);
    }
    if (modes.isEmpty())
        return false;

    // the show keeps its version: an overlay (one already: the library's
    // side is this new version now)
    Overlay *overlay = nullptr;
    for (Overlay &o : m_overlays)
        if (o.def == current)
            overlay = &o;
    if (overlay == nullptr)
    {
        Overlay o;
        o.manufacturer = current->manufacturer();
        o.model = current->model();
        o.def = current;
        o.hash = definitionHash(current);
        o.origin = m_state.origins.contains(current) ? m_state.origins.value(current).origin : originOf(current);
        m_overlays.append(o);
        overlay = &m_overlays.last();
    }
    overlay->libraryFile = fresh->definitionSourceFile();
    overlay->libraryUser = fresh->isUser();
    overlay->libraryHadOrigin = false;
    overlay->libraryOrigin = Origin();
    overlay->modes = modes;
    // (w1fix: a library's version now, no longer another show's copy)
    overlay->libraryCarried = false;
    qCInfo(lcDtc).noquote() << "show fixtures: a new version of" << current->manufacturer() << current->model()
                            << "has other channels in" << modes.count() << "modes the show uses: the show keeps its own";
    updateReport();
    return true;
}

QVariantMap ShowFixtures::useLibrary(const QString &manufacturer, const QString &model)
{
    QLCFixtureDefCache *cache = m_doc->fixtureDefCache();
    int index = -1;
    for (int i = 0; i < m_overlays.count() && index < 0; i++)
    {
        const Overlay &o = m_overlays.at(i);
        if (o.manufacturer == manufacturer && o.model == model && cache->fixtureDef(manufacturer, model) == o.def)
            index = i;
    }
    // (w1fix: over another show's copy there is no library's version to use)
    if (index < 0 || hasLibraryVersion(m_overlays.at(index)) == false)
        return QVariantMap();
    const Overlay overlay = m_overlays.at(index);
    // the library's version as the next start would read it
    QLCFixtureDef *fresh = readDefinitionFile(overlay.libraryFile);
    if (fresh == nullptr || fresh->manufacturer() != overlay.manufacturer || fresh->model() != overlay.model)
    {
        qCWarning(lcDtc).noquote() << "show fixtures: the library's version of" << overlay.manufacturer << overlay.model
                                   << "can't be read: the show's stays";
        delete fresh;
        return QVariantMap();
    }

    // by the name of its mode and its channel count only: the values of the
    // scenes stay on their channel numbers. All of them or none (w1fix): the
    // show carries one version of a model, so fixtures left on the show's
    // would lose it at the next save (stand-ins at the next open)
    QList<QPair<Fixture *, QLCFixtureMode *>> moves;
    int kept = 0;
    QVariantMap refused;
    for (Fixture *fxi : m_doc->fixtures())
    {
        if (fxi->fixtureDef() != overlay.def || fxi->fixtureMode() == nullptr)
            continue;
        QLCFixtureMode *mode = fresh->mode(fxi->fixtureMode()->name());
        if (mode == nullptr || quint32(mode->channels().size()) != fxi->channels())
        {
            if (kept++ == 0)
            {
                refused.insert("refused", true);
                refused.insert("mode", fxi->fixtureMode()->name());
                refused.insert("showChannels", int(fxi->channels()));
                refused.insert("libraryChannels", mode != nullptr ? int(mode->channels().size()) : -1);
            }
            continue;
        }
        moves.append(qMakePair(fxi, mode));
    }
    if (kept > 0)
    {
        delete fresh;
        qCInfo(lcDtc).noquote() << "show fixtures: the library's version of" << overlay.manufacturer << overlay.model
                                << "not used:" << kept << "fixtures have no mode of their name and channels there ("
                                << refused.value("mode").toString() << ")";
        refused.insert("moved", 0);
        refused.insert("kept", kept);
        return refused;
    }

    fresh->setIsUser(overlay.libraryUser);
    fresh->setDefinitionSourceFile(overlay.libraryFile);
    fresh->setLoaded(true);
    // (the show's one stays alive for what reads it: the cache keeps it)
    cache->replaceFixtureDef(fresh);
    if (overlay.libraryHadOrigin)
        m_state.origins.insert(fresh, overlay.libraryOrigin);
    m_overlays.removeAt(index);
    for (const auto &move : std::as_const(moves))
        PatchManager::applyPatch(m_doc, move.first, fresh, move.second, move.first->universe(), move.first->address());
    const int moved = int(moves.count());
    m_doc->refreshChannelCapabilities();
    if (moved > 0)
        m_doc->setModified();
    qCInfo(lcDtc).noquote() << "show fixtures: the library's version of" << overlay.manufacturer << overlay.model
                            << "used:" << moved << "fixtures moved";
    updateReport();
    return QVariantMap({ { "moved", moved }, { "kept", 0 } });
}

bool ShowFixtures::hasLibraryVersion(const Overlay &overlay)
{
    return overlay.libraryCarried == false && overlay.libraryFile.isEmpty() == false &&
           QFileInfo(overlay.libraryFile).isFile();
}

QString ShowFixtures::libraryFileOf(const QString &manufacturer, const QString &model) const
{
    const QLCFixtureDef *def = m_doc->fixtureDefCache()->fixtureDef(manufacturer, model);
    for (const Overlay &o : m_overlays)
        if (o.def == def && o.manufacturer == manufacturer && o.model == model && hasLibraryVersion(o))
            return o.libraryFile;
    return QString();
}

QHash<const QLCFixtureDef *, QString> ShowFixtures::libraryFiles() const
{
    QHash<const QLCFixtureDef *, QString> files;
    for (const Overlay &o : m_overlays)
        if (hasLibraryVersion(o) && m_doc->fixtureDefCache()->fixtureDef(o.manufacturer, o.model) == o.def)
            files.insert(o.def, o.libraryFile);
    return files;
}

QLCFixtureDef *ShowFixtures::libraryDefinitionOf(const QString &manufacturer, const QString &model) const
{
    const QLCFixtureDef *def = m_doc->fixtureDefCache()->fixtureDef(manufacturer, model);
    for (const Overlay &o : m_overlays)
    {
        if (o.def != def || o.manufacturer != manufacturer || o.model != model || hasLibraryVersion(o) == false)
            continue;
        QLCFixtureDef *fresh = readDefinitionFile(o.libraryFile);
        if (fresh == nullptr || fresh->manufacturer() != manufacturer || fresh->model() != model)
        {
            delete fresh;
            return nullptr;
        }
        fresh->setIsUser(o.libraryUser);
        fresh->setDefinitionSourceFile(o.libraryFile);
        fresh->setLoaded(true);
        return fresh;
    }
    return nullptr;
}

QLCFixtureDef *ShowFixtures::readDefinition(const QString &path)
{
    return readDefinitionFile(path);
}

/*********************************************************************
 * What the operator does with them, «Fixtures de este show» (w1b)
 *********************************************************************/

namespace
{

const QString kDeclinedKey = QStringLiteral("library/declinedShowDefinitions");
constexpr int kDeclinedMax = 200;

/* The name of a file of the library for $manufacturer $model (as
 * FixtureLibrary::userFileName and GdtfImporter::qxfName make it) */
QString libraryFileName(const QString &manufacturer, const QString &model)
{
    return GdtfImporter::qxfName(manufacturer, model);
}

QByteArray fileBytes(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

/* $name in $dir, or $name-2, -3… when a file with another content has it
 * ($bytesFor: the file a path would get). Empty: none free */
QString freeName(const QDir &dir, const QString &name, const std::function<QByteArray(const QString &)> &bytesFor,
                 QByteArray *bytes)
{
    const QString base = QFileInfo(name).completeBaseName();
    for (int n = 1; n < 1000; n++)
    {
        const QString path = dir.filePath(n == 1 ? name : QStringLiteral("%1-%2%3").arg(base).arg(n).arg(KExtFixture));
        *bytes = bytesFor(path);
        QFile file(path);
        if (file.exists() == false)
            return path;
        if (file.open(QIODevice::ReadOnly) && file.size() == bytes->size() && file.readAll() == *bytes)
            return path;
    }
    return QString();
}

} // namespace

void ShowFixtures::setLibrary(FixtureLibrary *library)
{
    m_library = library;
}

QStringList ShowFixtures::declined()
{
    return QSettings().value(kDeclinedKey).toStringList();
}

void ShowFixtures::declineCarried(const QStringList &hashes)
{
    QStringList list = declined();
    for (const QString &hash : hashes)
    {
        if (hash.isEmpty())
            continue;
        list.removeAll(hash);
        list.append(hash);
    }
    while (list.count() > kDeclinedMax)
        list.removeFirst();
    QSettings().setValue(kDeclinedKey, list);
    qCInfo(lcDtc) << "show fixtures:" << hashes.count() << "types the show brought left out of the library (not now)";
    updateReport();
}

QVariantMap ShowFixtures::addToLibrary(const QStringList &hashes)
{
    QLCFixtureDefCache *cache = m_doc->fixtureDefCache();
    if (m_library == nullptr)
        return QVariantMap({ { "added", 0 }, { "files", QStringList() } });
    QStringList paths;
    QStringList names;
    QList<GdtfShare::Imported> records;
    for (const CarriedRow &row : std::as_const(m_carriedRows))
    {
        QLCFixtureDef *def = row.def;
        if (hashes.contains(row.hash) == false || cache->fixtureDef(def->manufacturer(), def->model()) != def)
            continue;
        const QString manufacturer = def->manufacturer();
        const QString model = def->model();
        // (w1fix) a model the library has (another version came meanwhile:
        // the show keeps its own over it) is never offered: its old copy
        // there would hide the new one at every start
        if (libraryFileOf(manufacturer, model).isEmpty() == false)
            continue;
        const Serialized &s = serialized(m_state, def);

        // where it goes: the folder of its library, else the user folder
        QDir dir = QLCFixtureDefCache::userDefinitionDirectory();
        QString name = libraryFileName(manufacturer, model);
        const bool gdtf = row.origin.origin == QLatin1String("gdtf");
        if (gdtf)
        {
            dir = FixtureLibrary::gdtfDirectory();
        }
        else if (row.origin.origin == QLatin1String("ofl") && m_library->openFixtureLibraryInstalled())
        {
            dir = FixtureLibrary::openFixtureLibraryDirectory();
            if (validFileName(row.origin.file) && row.origin.file.endsWith(KExtFixture, Qt::CaseInsensitive))
                name = row.origin.file;
        }
        dir.mkpath(QStringLiteral("."));
        // (its pictures: those of a GDTF import in wheels/<its name>/, as an
        // import puts them; the others in pictures/ of the user folder)
        auto picturesOf = [&](const QString &path) {
            return gdtf ? dir.filePath(QStringLiteral("wheels/") + QFileInfo(path).completeBaseName())
                        : QLCFixtureDefCache::userDefinitionDirectory().filePath(QStringLiteral("pictures"));
        };
        // (w1fix) the file of its name there is this model already, another
        // version (an import, a download of it): the library has it, a -2
        // beside it would hide it at every start. Another model there: -2
        {
            const QString first = dir.filePath(name);
            std::unique_ptr<QLCFixtureDef> there(QFileInfo(first).isFile() ? readDefinitionFile(first) : nullptr);
            if (there != nullptr && there->manufacturer() == manufacturer && there->model() == model &&
                fileBytes(first) != qxfFile(s.xml, picturesOf(first)))
            {
                qCInfo(lcDtc).noquote() << "show fixtures: the library has another version of" << manufacturer << model
                                        << "already: not added";
                continue;
            }
        }
        // (a name another file has: -2, -3…, its pictures with it)
        QByteArray bytes;
        const QString path = freeName(dir, name, [&](const QString &file) { return qxfFile(s.xml, picturesOf(file)); },
                                      &bytes);
        if (path.isEmpty())
            continue;
        const QString pictures = picturesOf(path);

        if (s.pictures.isEmpty() == false)
            QDir().mkpath(pictures);
        for (const Picture &picture : s.pictures)
        {
            const QString target = pictures + QLatin1Char('/') + picture.sha1 + QLatin1Char('.') + picture.ext;
            if (QFileInfo::exists(target))
                continue;
            QFile source(picture.path);
            if (source.open(QIODevice::ReadOnly) == false || writeFile(target, source.readAll()) == false)
                qCWarning(lcDtc).noquote() << "show fixtures: the picture" << QFileInfo(target).fileName()
                                           << "of a type added to the library isn't there";
        }
        if (writeFile(path, bytes) == false)
        {
            qCWarning(lcDtc).noquote() << "show fixtures: could not write" << QFileInfo(path).fileName()
                                       << "into the library";
            continue;
        }
        paths.append(path);
        names.append(QFileInfo(path).fileName());
        // (where GDTF-Share has it, when the show said so: its revisions are
        // followed here too)
        if (gdtf && row.origin.gdtfUuid.isEmpty() == false && m_library != nullptr)
        {
            GdtfShare::Imported imported;
            imported.file = path;
            imported.manufacturer = manufacturer;
            imported.model = model;
            imported.uuid = row.origin.gdtfUuid;
            imported.rid = row.origin.gdtfRid.toInt();
            imported.revision = row.origin.gdtfRevision;
            records.append(imported);
        }
    }
    if (records.isEmpty() == false)
        m_library->share()->recordImports(records);

    // the library's files in the place of the show's copies: the same
    // content, the fixtures don't move (FixtureLibrary::installDefinition)
    const int added = m_library->installAdded(paths);
    qCInfo(lcDtc) << "show fixtures:" << added << "types the show brought added to the library";
    return QVariantMap({ { "added", added }, { "files", names } });
}

/*********************************************************************
 * Saving a show
 *********************************************************************/

void ShowFixtures::writeXML(QXmlStreamWriter *writer)
{
    QSet<QString> standIns;
    const QList<QLCFixtureDef *> defs = typesOf(m_doc->fixtures(), m_doc->fixtureDefCache(), &standIns);
    QSet<QString> written;
    for (const QLCFixtureDef *def : defs)
        written.insert(typeKey(def->manufacturer(), def->model()));
    QStringList keys(standIns.cbegin(), standIns.cend());
    std::sort(keys.begin(), keys.end());
    // (w1fix) by the Version of the block each one came in: this program's
    // block has its own (damaged ones), a newer one its block again
    QMap<QString, QList<QByteArray>> raw;
    for (const QString &key : std::as_const(keys))
        if (m_raw.contains(key) && written.contains(key) == false)
            raw[m_raw.value(key).version].append(m_raw.value(key).xml);
    writeDefinitions(writer, m_state, defs, raw.value(QString()), m_rawPictures.value(QString()));
    writeRawBlocks(writer, raw, m_rawPictures);
}

void ShowFixtures::writeBlock(Doc *doc, const QList<Fixture *> &fixtures, QXmlStreamWriter *writer)
{
    ShowFixtures *owner = of(doc);
    State local;
    const QList<QLCFixtureDef *> defs = typesOf(fixtures, doc->fixtureDefCache(), nullptr);
    writeDefinitions(writer, owner != nullptr ? owner->m_state : local, defs, {}, {});
}

ShowFixtures::QlcFiles ShowFixtures::writeQlcFiles(const QString &folder)
{
    QlcFiles files;
    for (QLCFixtureDef *def : typesOf(m_doc->fixtures(), m_doc->fixtureDefCache(), nullptr))
    {
        // (the library of the program is the one QLC+ has)
        if (def->isUser() == false)
            continue;
        const QString label = def->manufacturer() + QLatin1Char(' ') + def->model();
        const QString name = QString(def->manufacturer()).replace(' ', '-') + QLatin1Char('-') +
                             QString(def->model()).replace(' ', '-') + KExtFixture;
        if (validFileName(name) == false)
        {
            files.impossible.append(label);
            continue;
        }
        const QByteArray bytes = qxfFile(serialized(m_state, def).xml, QString());
        const QString path = QDir(folder).filePath(name);
        QFile existing(path);
        if (existing.exists())
        {
            if (existing.open(QIODevice::ReadOnly) && existing.readAll() == bytes)
                files.written.append(label);
            else
                files.kept.append(label);
            continue;
        }
        QSaveFile file(path);
        if (file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit())
        {
            files.written.append(label);
        }
        else
        {
            qCWarning(lcDtc).noquote() << "copy for QLC+: could not write" << name;
            files.kept.append(label);
        }
    }
    return files;
}

void ShowFixtures::forgetSerialized()
{
    m_state.serialized.clear();
}

/*********************************************************************
 * Other paths
 *********************************************************************/

int ShowFixtures::importBlock(Doc *doc, QXmlStreamReader &reader)
{
    Block block;
    readBlock(reader, &block);
    ShowFixtures *owner = of(doc);
    const auto added = addMissing(doc, block);
    if (owner != nullptr)
        for (const auto &def : added)
            owner->m_state.origins.insert(def.first, def.second);
    // (w1a2) the stand-ins of those types get them, once the import is over
    if (owner != nullptr && added.isEmpty() == false)
        QMetaObject::invokeMethod(owner, [owner]() { owner->resolveStandIns(); }, Qt::QueuedConnection);
    return int(added.count());
}

int ShowFixtures::importFromShow(Doc *doc, const QString &path)
{
    Block block;
    if (readShow(path, nullptr, &block) == false || block.definitions.isEmpty())
        return 0;
    ShowFixtures *owner = of(doc);
    const auto added = addMissing(doc, block);
    if (owner != nullptr)
        for (const auto &def : added)
            owner->m_state.origins.insert(def.first, def.second);
    if (added.isEmpty() == false)
        qCInfo(lcDtc) << "show fixtures:" << added.count() << "types of another show added";
    // (w1a2) the stand-ins of those types get them, once the import is over
    if (owner != nullptr && added.isEmpty() == false)
        QMetaObject::invokeMethod(owner, [owner]() { owner->resolveStandIns(); }, Qt::QueuedConnection);
    return int(added.count());
}
