/*
  DMX Total Control
  fixturelibrary.h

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

#ifndef FIXTURELIBRARY_H
#define FIXTURELIBRARY_H

#include <QObject>
#include <QVariant>
#include <QUrl>
#include <QDir>
#include <QPointer>
#include <QStringList>
#include <QDateTime>

#include <atomic>

// a complete type is needed by the QML property below
#include "gdtfshare.h"
#include "gdtfimporter.h"

class QNetworkAccessManager;
class QLCFixtureDefCache;
class QLCFixtureDef;
class QThread;
class QNetworkReply;
class Doc;

/**
 * Everything about fixture definitions:
 * - the libraries: QLC+ (system), DMX Total Control generics, the user's
 *   own fixtures and the Open Fixture Library download
 * - importing definition files (.qxf, or .zip of .qxf) and GDTF files
 *   (.gdtf, folders of them, or the .zip GDTF-Share downloads), converted
 *   to .qxf in a thread of their own
 * - GDTF-Share, with the user's own account (share())
 * - the fixture editor: definitions are exchanged with QML as plain maps
 */
class FixtureLibrary : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QVariantList userFixtures READ userFixtures NOTIFY libraryChanged)
    Q_PROPERTY(int definitionsCount READ definitionsCount NOTIFY libraryChanged)
    Q_PROPERTY(bool downloading READ downloading NOTIFY downloadChanged)
    Q_PROPERTY(qreal downloadProgress READ downloadProgress NOTIFY downloadChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool openFixtureLibraryInstalled READ openFixtureLibraryInstalled NOTIFY libraryChanged)
    /** A GDTF import is running, and how far it is (0..1) */
    Q_PROPERTY(bool importing READ importing NOTIFY importChanged)
    Q_PROPERTY(qreal importProgress READ importProgress NOTIFY importChanged)
    /** The GDTF files of the last import that could not be read: "file: why" */
    Q_PROPERTY(QStringList importErrors READ importErrors NOTIFY importChanged)
    /** The fixtures the last GDTF import put in the library: [{manufacturer,
     *  model, rid}], with rid the upload of GDTF-Share (0 from a file) */
    Q_PROPERTY(QVariantList lastImported READ lastImported NOTIFY importChanged)
    /** How many GDTF fixtures are in the library */
    Q_PROPERTY(int gdtfCount READ gdtfCount NOTIFY libraryChanged)
    /** The Open Fixture Library download: how many fixtures, when (UTC,
     *  invalid before the first one), and whether it has changed since */
    Q_PROPERTY(int oflCount READ oflCount NOTIFY libraryChanged)
    Q_PROPERTY(QDateTime oflDownloaded READ oflDownloaded NOTIFY libraryChanged)
    Q_PROPERTY(bool oflUpdateAvailable READ oflUpdateAvailable NOTIFY oflCheckChanged)
    Q_PROPERTY(bool oflChecking READ oflChecking NOTIFY oflCheckChanged)
    /** The fixtures the last download added to the library ("Manufacturer Model") */
    Q_PROPERTY(QStringList oflNewFixtures READ oflNewFixtures NOTIFY libraryChanged)
    /** GDTF-Share, with the user's own account */
    Q_PROPERTY(GdtfShare *share READ share CONSTANT)

public:
    FixtureLibrary(Doc *doc, QObject *parent = nullptr);
    ~FixtureLibrary();

    /** Load the definition folders DMX Total Control adds to the QLC+ ones.
     *  To be called after the QLC+ system/user definitions are loaded */
    void loadExtraDefinitions();

    static QDir genericDefinitionDirectory();
    static QDir openFixtureLibraryDirectory();
    /** Where the GDTF files go, converted to .qxf, with the pictures of their wheels */
    static QDir gdtfDirectory();

    /** [{ manufacturer, model, file }] of the definitions in the user folder */
    QVariantList userFixtures() const;
    int definitionsCount() const;

    bool downloading() const;
    qreal downloadProgress() const;
    QString status() const;
    bool openFixtureLibraryInstalled() const;
    bool importing() const;
    qreal importProgress() const;
    QStringList importErrors() const;
    QVariantList lastImported() const;
    int gdtfCount() const;
    int oflCount() const;
    QDateTime oflDownloaded() const;
    bool oflUpdateAvailable() const;
    bool oflChecking() const;
    QStringList oflNewFixtures() const;
    GdtfShare *share() const;

    /** Copy .qxf files (or the .qxf inside .zip files) to the user folder, and
     *  convert the GDTF files (.gdtf, also in folders and .zip) in the background.
     *  @return the number of definitions imported or being converted */
    Q_INVOKABLE int importFiles(const QList<QUrl> &urls);
    /** Import the user fixtures of a QLC+ installation, if there is one */
    Q_INVOKABLE int importFromQlcPlus();
    /** Convert again, with this version, the .gdtf kept of the fixtures
     *  downloaded from GDTF-Share (GdtfShare::originals()), in the
     *  background: nothing is downloaded, and the fixtures patched with
     *  them get the new version, as with an import.
     *  @return how many are being converted */
    Q_INVOKABLE int reconvertShareDownloads();
    /** Download the whole Open Fixture Library (MIT licensed). Again: an
     *  update, in the same folder (apart from the user's own fixtures). The
     *  new fixtures join the library; the changed ones take the place of the
     *  old ones (the fixtures patched with them too); the ones it doesn't
     *  have any more stay (shows may use them). A download that can't be
     *  read changes nothing */
    Q_INVOKABLE void downloadOpenFixtureLibrary();
    /** Ask GitHub when the fixtures of the Open Fixture Library last changed:
     *  later than the download is an update (oflUpdateAvailable) */
    Q_INVOKABLE void checkOpenFixtureLibrary(bool manual = true);
    /** At the start, at most once a day, if it is downloaded and the updates
     *  are looked for (UpdateChecker::autoCheck) */
    void checkOnStartup(bool autoCheck);
    /** Other addresses for the download and the check (tests) */
    void setOpenFixtureLibraryUrls(const QString &download, const QString &commits);
    Q_INVOKABLE void cancelDownload();
    Q_INVOKABLE void cancelImport();
    /** Stop what GDTF-Share and the GDTF import run (Cancel in the
     *  browser of GDTF-Share): the downloads of the batch that arrived
     *  whole are still converted */
    Q_INVOKABLE void cancelShare();
    Q_INVOKABLE void openUserFolder() const;
    /** Parte 2 · 1 (w1b), «Añadir a mi biblioteca» (ShowFixtures::
     *  addToLibrary): the definition files $paths, just written into the
     *  folders of the library, take the place of the copies of their types a
     *  show brought (the same content: the fixtures patched with them stay as
     *  they are, installDefinition()); the status says how many, then
     *  libraryChanged. @return how many */
    int installAdded(const QStringList &paths);

    /** The fixture types $gdtf (the files a rig brings) in the library, now:
     *  none takes the place of one it has (as " (GDTF)" then).
     *  @return of each one, { manufacturer, model }, empty when it can't be */
    QVariantList addGdtf(const QList<QByteArray> &gdtf);
    /** The library has one called like that, or a file that adding it would replace */
    static bool isTaken(const QLCFixtureDefCache *cache, const QString &manufacturer, const QString &model);
    /** One called like that can be added: that name is free, or its " (GDTF)" */
    static bool hasRoom(const QLCFixtureDefCache *cache, const QString &manufacturer, const QString &model);

    /*********************************************************************
     * Fixture editor
     *********************************************************************/
    /** { name, group, colour } for every channel preset */
    Q_INVOKABLE QVariantList channelPresets() const;
    Q_INVOKABLE QStringList channelGroups() const;
    Q_INVOKABLE QStringList fixtureTypes() const;

    /** A new, empty definition with one RGB mode */
    Q_INVOKABLE QVariantMap newDefinition() const;
    /** Copy of an existing definition, ready to be edited. What the editor
     *  doesn't show comes along, for saveDefinition to keep: the heads and the
     *  physical data of the modes (by the original names of the channels:
     *  "sourceName"), the physical data of the fixture, the presets and
     *  pictures/colours of the capabilities ("xml" of each one) */
    Q_INVOKABLE QVariantMap loadDefinition(const QString &manufacturer, const QString &model) const;
    /** Validate and save $definition in the user folder (in its own file when
     *  it is a user definition already), adding it to the library: the fixtures
     *  patched with it get the new version.
     *  @return an empty string on success, otherwise the error */
    Q_INVOKABLE QString saveDefinition(const QVariantMap &definition);
    /** Delete a user definition. System definitions can't be deleted */
    Q_INVOKABLE bool deleteUserDefinition(const QString &manufacturer, const QString &model);

signals:
    void libraryChanged();
    void downloadChanged();
    void statusChanged();
    void importChanged();
    void oflCheckChanged();
    /** A check at the start found new or changed fixtures */
    void oflUpdateFound();

private slots:
    void slotDownloadProgress(qint64 received, qint64 total);
    void slotDownloadFinished();
    void slotCheckFinished();

private:
    void setStatus(const QString &status);
    /** ($written: the files written, Parte 2 · 1) */
    int importQxf(const QString &path, const QDir &target, const QString &prefix = QString(),
                  QStringList *written = nullptr);
    int importZip(const QString &path, const QDir &target, QStringList *written = nullptr);
    int loadNewDefinitions(const QDir &dir);
    /** Parte 2 · 1: the imported definitions $files of types the open show
     *  uses (another version than the one patched, or than the one in the
     *  library while a stand-in of it waits) go through
     *  installDefinition(), as the editor and the downloads do; the others
     *  wait for the next start, as before. Only with a show
     *  (ShowFixtures::of). @return how many */
    int adoptImports(const QStringList &files);
    QString userFileName(const QString &manufacturer, const QString &model) const;
    /** $def (the library takes it) in the place of the definition with the
     *  same manufacturer and model, or added. The fixtures patched with that
     *  one get the new one (their mode by name), unless its mode doesn't fit
     *  where they are: those keep the old one until they are patched again.
     *  Parte 2 · 1: with a show open (ShowFixtures::of), when a mode its
     *  fixtures use has another layout in $def (or isn't in it), the show
     *  keeps its version instead (ShowFixtures::keepsShowVersion): $def is
     *  deleted, its file is the library's from the next show on, and
     *  m_keptByShow counts it.
     *  @return how many keep the old one */
    int installDefinition(QLCFixtureDef *def);
    /** The types whose version the open show kept since the count was
     *  cleared (installDefinition): said in the status */
    int m_keptByShow = 0;
    /** The definitions of $staging (a download) into the Open Fixture
     *  Library folder and the library. @return the status */
    QString mergeOpenFixtureLibrary(const QDir &staging, int count);
    /** Where a GDTF file comes from: a file of the user (recorded as such),
     *  GDTF-Share (its .gdtf is kept), or a .gdtf kept, converted again (its
     *  record stays as it is) */
    enum class GdtfSource { File, Share, Kept };
    struct GdtfJob
    {
        QString path;
        /** Inside a .zip: its name there */
        QString entry;
        GdtfSource source = GdtfSource::File;
        /** The upload of GDTF-Share it is */
        int rid = 0;
        QString uuid;
        QString revision;
        qint64 modified = 0;
    };
    /** What the conversion of some GDTF jobs gave */
    struct GdtfOutcome
    {
        /** The .qxf written, and [{manufacturer, model, rid}] of each one */
        QStringList written;
        QVariantList fixtures;
        /** Where they came from, for GdtfShare (not the .gdtf kept) */
        QList<GdtfShare::Imported> records;
        /** The downloads of GDTF-Share that weren't converted */
        QStringList discarded;
        /** The jobs downloaded from GDTF-Share */
        int downloads = 0;
        int failed = 0;
        int warnings = 0;
        QStringList errors;
    };
    void startGdtf(const QList<GdtfJob> &jobs, int copied);
    /** $result of $job into $outcome */
    static void addConverted(GdtfOutcome *outcome, const GdtfJob &job, const GdtfImporter::Result &result);
    void finishGdtf(const GdtfOutcome &outcome, int copied);
    /** The fixtures downloaded from GDTF-Share, converted (after the import
     *  running, if there is one) */
    void importShareDownloads(const QList<GdtfShare::Download> &downloads);

private:
    Doc *m_doc;
    QNetworkAccessManager *m_network;
    QNetworkReply *m_reply;
    qreal m_progress;
    QString m_status;
    QPointer<QThread> m_importThread;
    std::atomic<bool> m_cancelImport;
    qreal m_importProgress;
    QStringList m_importErrors;
    QVariantList m_lastImported;
    /** Downloads of GDTF-Share that wait for the import running */
    QList<QList<GdtfJob>> m_pendingJobs;
    /** What the import thread gave, as it ends: read only once it is
     *  waited for, when the program closes before its end is told */
    GdtfOutcome m_unfinished;
    QString m_oflDownloadUrl;
    QString m_oflCommitsUrl;
    QNetworkReply *m_checkReply = nullptr;
    bool m_checkManual = false;
    bool m_oflUpdate = false;
    QStringList m_oflNew;
    GdtfShare *m_share;
};

#endif
