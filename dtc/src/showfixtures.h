/*
  DMX Total Control
  showfixtures.h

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

#ifndef SHOWFIXTURES_H
#define SHOWFIXTURES_H

#include <QObject>
#include <QHash>
#include <QSet>
#include <QList>
#include <QVariant>
#include <QByteArray>
#include <QStringList>

class QXmlStreamReader;
class QXmlStreamWriter;
class QTimer;
class QLCFixtureDef;
class QLCFixtureMode;
class FixtureLibrary;
class Fixture;
class Doc;

/** The element of our section of the show (and of an effects export) with
 *  the definitions of its fixture types */
#define KXMLDTCFixtureDefinitions QStringLiteral("FixtureDefinitions")

/**
 * Parte 2 · 1: the fixtures travel with the show.
 *
 * Every write of a show (Save, the autosave, the copy for QLC+) carries, in
 * <DMXTotalControl><FixtureDefinitions Version="1">, the definition of every
 * fixture type its patched fixtures use (built-in ones too; never the
 * engine's Generic dimmer and RGB panel), as the program uses it now, with
 * the wheel pictures outside <app>/Gobos embedded once each by content
 * (2 MB per picture, 16 MB per show): no path of this computer ever leaves
 * in the show.
 *
 * Opening a show, a pre-pass (prepare()) reads its fixtures and its block
 * before the engine loads it, and decides each type the block carries
 * against the library of this computer: none there → the show's copy;
 * the same layout in every mode the show uses → the library's; another
 * layout → the show's copy over the library's for this show (an overlay,
 * undone by restoreOverlays() when the show goes). A .qxf beside the show
 * (QLC+, older shows) is used only when the library lacks the model. A copy
 * used is extracted to <AppLocalData>/show-fixtures/<Hash>.qxf (its pictures
 * in pictures/), files not used for 90 days are deleted at start.
 *
 * What is still missing becomes a stand-in (Fixture::isStandIn()): the report
 * (missing, carried, conflicts) says it, and a message once the show is open.
 */
class ShowFixtures : public QObject
{
    Q_OBJECT

    /** The fixtures of the show open without their definition (stand-ins) */
    Q_PROPERTY(int missingCount READ missingCount NOTIFY reportChanged)
    /** [{manufacturer, model, mode, channels, fixtures, ids, names, reason,
     *  libraryChannels}] one per original type of the stand-ins; reason:
     *  "model" (not in the library), "mode" (the library's has no such
     *  mode), "channels" (its mode has libraryChannels, the show channels) */
    Q_PROPERTY(QVariantList missing READ missing NOTIFY reportChanged)
    /** [{manufacturer, model, origin, hash, file, fixtures, source,
     *  declined}] the types the show brought that the library doesn't have;
     *  source: "show" (its block, another show or an effects export of this
     *  session) or "folder" (a .qxf beside it); declined: «Ahora no» was
     *  said of it on this computer (declineCarried()) */
    Q_PROPERTY(QVariantList carried READ carried NOTIFY reportChanged)
    /** [{manufacturer, model, origin, hash, fixtures, modes: [{mode,
     *  showChannels, libraryChannels (-1: no such mode), channel (the first
     *  different one, -1), showChannel, libraryChannel}]}] the types whose
     *  library version has another layout: the show uses its own (overlays) */
    Q_PROPERTY(QVariantList conflicts READ conflicts NOTIFY reportChanged)
    /** Rows of the three lists */
    Q_PROPERTY(int count READ count NOTIFY reportChanged)

public:
    explicit ShowFixtures(Doc *doc, QObject *parent = nullptr);
    ~ShowFixtures();

    /** The ShowFixtures of $doc, if it has one (the effects export and the
     *  imports use its memory of the definitions that came with shows) */
    static ShowFixtures *of(const Doc *doc);

    /*********************************************************************
     * Opening a show
     *********************************************************************/
    /** The pre-pass of $file (the file read), before the engine loads it
     *  (the show cleared): its block and the .qxf beside it in $workspace
     *  into the cache, as the table of the design says */
    void prepare(const QString &file, const QString &workspace);
    /** Once the show is loaded: the report, and the message of the missing
     *  definitions (see setOpenToastEnabled()) */
    void afterLoad();
    /** The report again (after a change of the library or of the patch) */
    Q_INVOKABLE void updateReport();
    /** The show goes (its fixtures already gone): each overlay is replaced by
     *  the library's version again, read again from its file. One the library
     *  replaced meanwhile is forgotten. The report is emptied */
    void restoreOverlays();

    /** The message «Missing definitions for N fixtures: check them in Patch»
     *  after a show opens with stand-ins (on by default). Item 6 (the check
     *  of the setup at open) turns it off while its own notice is on */
    void setOpenToastEnabled(bool enabled);
    bool openToastEnabled() const;

    int missingCount() const;
    QVariantList missing() const;
    QVariantList carried() const;
    QVariantList conflicts() const;
    int count() const;

    /*********************************************************************
     * The definitions that come, the library that changes (w1a2)
     *********************************************************************/
    /** The stand-ins whose definition the library has now (an import, a
     *  download, the editor, «Añadir a mi biblioteca», another show): each
     *  one patched with the mode of its name with its channel count, its
     *  model as the show saved it first, then with « (GDTF)» added or taken
     *  away; at its address, the options of its channels by number
     *  (Fixture::setFixtureDefinition). The others stay stand-ins, the
     *  report says why. FixtureLibrary::libraryChanged calls it, and the
     *  types another show or an effects export brings.
     *  @return how many fixtures got their definition */
    Q_INVOKABLE int resolveStandIns();
    /** The library replaces $current, a definition the show's fixtures are
     *  patched with, by $fresh (FixtureLibrary::installDefinition): false
     *  when each mode they use has the same layout in $fresh (it replaces
     *  it, their mode by name); true when one differs or isn't there: the
     *  show keeps $current (an overlay, in conflicts(); $fresh's file is the
     *  library's again when the show goes, or with useLibrary()), the caller
     *  keeps $fresh */
    bool keepsShowVersion(QLCFixtureDef *current, QLCFixtureDef *fresh);
    /** «Usar la de mi biblioteca»: the show's version of $manufacturer
     *  $model (an overlay) goes, the library's (read again from its file)
     *  takes its place, and each fixture patched with the show's one gets
     *  the mode of the same name with the same channel count (never another
     *  mode, nor another count). All of them or none (w1fix): a show carries
     *  one version of a model, so when one of its fixtures has no such mode
     *  there, nothing changes: {moved: 0, kept: the fixtures without one,
     *  refused: true, mode, showChannels, libraryChannels (-1: no such
     *  mode)} of the first one.
     *  @return {moved, kept}; empty when there is no such overlay (one the
     *  library has no version of: another show's copy) or its file can't be
     *  read */
    Q_INVOKABLE QVariantMap useLibrary(const QString &manufacturer, const QString &model);
    /** The file of the library's version under the show's of $manufacturer
     *  $model (an overlay), empty when there is none (no overlay; or under
     *  it the copy another show brought, or a file gone since: no library's) */
    QString libraryFileOf(const QString &manufacturer, const QString &model) const;
    /** (w1fix) Each definition the show keeps over a version of the
     *  library (as libraryFileOf()), with the file of that version */
    QHash<const QLCFixtureDef *, QString> libraryFiles() const;
    /** (w1fix) That version of the library read again from its file (what
     *  the fixture editor shows and saves over): a new definition the caller
     *  deletes, with the source and isUser it has there; null when there is
     *  none or it can't be read */
    QLCFixtureDef *libraryDefinitionOf(const QString &manufacturer, const QString &model) const;
    /** A definition read from its file (.qxf or .d4): a new one the caller
     *  deletes, null when it can't be read or has no mode */
    static QLCFixtureDef *readDefinition(const QString &path);

    /*********************************************************************
     * What the operator does with them, «Fixtures de este show» (w1b)
     *********************************************************************/
    /** The library of this computer (DtcCore gives it): «Añadir a mi
     *  biblioteca» writes into its folders */
    void setLibrary(FixtureLibrary *library);
    /** «Añadir a mi biblioteca»: the types the show brought with these
     *  $hashes (rows of carried()) into the library of this computer: a GDTF
     *  one into the GDTF folder (its wheel pictures in wheels/<its name>/,
     *  its record of GDTF-Share when the show had one), one of the Open
     *  Fixture Library into its folder when it is downloaded here, any other
     *  into the user folder; a file of that name with another content there:
     *  -2, -3… The library's file takes the place of the show's copy (the
     *  same content: the fixtures stay as they are), and the next save says
     *  where it comes from now. Never a model the library has meanwhile (an
     *  overlay over its version, or the file of its name holding another
     *  version of it: w1fix). @return {added, files} (the names written) */
    Q_INVOKABLE QVariantMap addToLibrary(const QStringList &hashes);
    /** «Ahora no»: the types with these $hashes stay with the show; said
     *  once on this computer (their rows of carried() are "declined": item 6
     *  doesn't offer them again). The last 200 are kept */
    Q_INVOKABLE void declineCarried(const QStringList &hashes);
    /** The hashes «Ahora no» was said of, oldest first */
    static QStringList declined();

    /*********************************************************************
     * Saving a show
     *********************************************************************/
    /** The block of the show, inside our section (nothing when no fixture
     *  uses a type to carry) */
    void writeXML(QXmlStreamWriter *writer);
    /** What writeQlcFiles() did: the .qxf written (or already there, the
     *  same), those not written because a different file has that name, and
     *  those whose name can't be a file ("Manufacturer Model" each) */
    struct QlcFiles
    {
        QStringList written;
        QStringList kept;
        QStringList impossible;
    };
    /** The copy for QLC+: a .qxf beside it in $folder for each type of the
     *  show QLC+ doesn't ship (not from the built-in library), named as the
     *  engine looks for them (<Manufacturer>-<Model>.qxf, spaces as '-'),
     *  with the full header and without wheel pictures; never over a
     *  different existing file */
    QlcFiles writeQlcFiles(const QString &folder);
    /** The definitions of the library changed: serialize them again */
    void forgetSerialized();

    /*********************************************************************
     * Other paths, tests
     *********************************************************************/
    /** Where the copies brought by shows are extracted:
     *  <AppLocalData>/show-fixtures */
    static QString folder();
    /** Delete the copies (and pictures no copy uses) not used for $days */
    static void cleanUp(int days = 90);
    /** The canonical form of $def: the FixtureDefinition element with a fixed
     *  Creator (no version, no user name; its Author only if it has one),
     *  the pictures outside <app>/Gobos as dtc-picture:<sha1>.<ext>, and the
     *  head a mode gets when patched left out. The same on any computer */
    static QByteArray canonicalXml(QLCFixtureDef *def);
    /** The sha1 (hex) of canonicalXml($def) */
    static QString definitionHash(QLCFixtureDef *def);
    /** The mode $a has the layout of $b: the same channels with the same
     *  name, group, colour, control byte, preset and capability ranges with
     *  their presets, and the same heads. $channel: the first channel that
     *  differs (the count when only the counts do), -1 when they are equal */
    static bool sameLayout(const QLCFixtureMode *a, const QLCFixtureMode *b, int *channel = nullptr);
    /** Where $def comes from: "builtin", "generic" (the program's generics),
     *  "user", "gdtf", "ofl" (the library folders), "show" (extracted from a
     *  show), "folder" (any other file: beside a show) */
    static QString originOf(const QLCFixtureDef *def);
    /** The block of the types of $fixtures of $doc (the effects export) */
    static void writeBlock(Doc *doc, const QList<Fixture *> &fixtures, QXmlStreamWriter *writer);
    /** A block ($reader at its start element, read to its end) into the cache
     *  of $doc: only the types the cache lacks. @return how many were added */
    static int importBlock(Doc *doc, QXmlStreamReader &reader);
    /** The block of the show file $path into the cache of $doc (Patch and
     *  scenes of another show), as importBlock() */
    static int importFromShow(Doc *doc, const QString &path);
    /** A .qxf file with the full header (the DOCTYPE of the engine) of the
     *  canonical $xml; pictures as files of this computer ($picturesFolder:
     *  where tokens go) or left out (an empty folder) */
    static QByteArray qxfFile(const QByteArray &xml, const QString &picturesFolder);

signals:
    void reportChanged();
    /** A message for the bottom of the window ($key: its kind) */
    void message(const QString &text, bool isError, const QString &key);

private slots:
    /** (w1b) A fixture added, removed or patched again: the report follows
     *  (once, a moment later; not while a show loads or goes) */
    void slotPatchChanged();

public:
    /** Attributes of a definition that came with a show, written back as they
     *  were read (another computer's library) */
    struct Origin
    {
        QString origin;
        QString file;
        QString gdtfUuid;
        QString gdtfRid;
        QString gdtfRevision;
    };
    /** A picture a definition names: its sha1, its extension and the file
     *  of this computer with its bytes (which may not be there) */
    struct Picture
    {
        QString sha1;
        QString ext;
        QString path;
    };
    /** A definition of a block that couldn't be read, as it was, and the
     *  Version of its block as read (empty: a block of this program) */
    struct RawDefinition
    {
        QString version;
        QByteArray xml;
    };
    /** A definition in its canonical form */
    struct Serialized
    {
        QByteArray xml;
        QString hash;
        QList<Picture> pictures;
    };
    /** What a program session knows of the definitions: their canonical form
     *  (until the library changes), where those that came with shows came
     *  from */
    struct State
    {
        QHash<const QLCFixtureDef *, Serialized> serialized;
        QHash<const QLCFixtureDef *, Origin> origins;
    };

private:
    /** A type the show brought, for the report */
    struct CarriedType
    {
        QLCFixtureDef *def = nullptr;
        QString origin;
        QString hash;
        QString file;
        QString source;
    };
    /** A copy of the show over the library's version */
    struct Overlay
    {
        QString manufacturer;
        QString model;
        QLCFixtureDef *def = nullptr;
        QString hash;
        QString origin;
        QString libraryFile;
        bool libraryUser = false;
        bool libraryHadOrigin = false;
        Origin libraryOrigin;
        QVariantList modes;
        /** (w1fix) Under it no library's version: the copy another show of
         *  this session brought (or a .qxf beside it). Said as brought by the
         *  show, never «Usar la de mi biblioteca»; that copy again when the
         *  show goes */
        bool libraryCarried = false;
    };
    /** (w1fix) $overlay has a version of the library under it, still there */
    static bool hasLibraryVersion(const Overlay &overlay);

    /** A row of carried(): the definition, where it came from (w1b) */
    struct CarriedRow
    {
        QLCFixtureDef *def = nullptr;
        Origin origin;
        QString hash;
    };

    Doc *m_doc;
    FixtureLibrary *m_library = nullptr;
    /** (w1b) The report again after the patch changed (slotPatchChanged) */
    QTimer *m_reportTimer = nullptr;
    State m_state;
    QList<CarriedType> m_carriedTypes;
    QList<CarriedRow> m_carriedRows;
    QList<Overlay> m_overlays;
    /** The definitions of the show's block that couldn't be read (damaged, a
     *  newer format), by "manufacturer\nmodel": written back as they were,
     *  in a block of their own Version (w1fix), while a stand-in uses that
     *  model; and the pictures they name, by that Version, then by sha1 */
    QHash<QString, RawDefinition> m_raw;
    QHash<QString, QHash<QString, QByteArray>> m_rawPictures;
    QVariantList m_missing;
    QVariantList m_carried;
    QVariantList m_conflicts;
    int m_missingCount = 0;
    bool m_openToast = true;
};

#endif
