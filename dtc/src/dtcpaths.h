/*
  DMX Total Control
  dtcpaths.h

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

#ifndef DTCPATHS_H
#define DTCPATHS_H

#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>

/**
 * Parte 2 · prueba (w7): where the program writes on its own.
 *
 * A normal run: the settings in the registry (organization «DMXTotalControl»),
 * the data (session logs, recovery copies, live snapshots, the effects log,
 * the fixtures of the shows, the records and the spool of the second copy,
 * Qt's caches) in its AppLocalData folder, the user fixture folder and the
 * other QLC+ user folders in the home, the shows folder in Documents.
 *
 * A test copy (the developer option --profile <folder>): all of it under that
 * folder, which useProfile() sets up first thing in main() (and in the
 * guardian, which is given the option too):
 *
 * - settings/  the settings, as INI files (also the crash markers);
 * - data/      what the AppLocalData folder holds, and Qt's caches;
 * - user/      the home of the QLC+ user folders (user/DMXTotalControl/
 *              Fixtures, InputProfiles, ... and FX Macros.json);
 * - documents/ where Documents/DMXTotalControl is (the shows folder);
 * - temp/      the temporary files.
 *
 * Only the files the user picks in a dialog (the show, exports, the second
 * copy's folder) go where the user chooses. The lock of the single instance
 * stays the normal one (lockFile()): a test copy and the program never run
 * at the same time (they would both open the DMX interfaces).
 *
 * Every writable app or user location of dtc/src goes through here: a test
 * scans the sources (pathsSourcesUseTheHelper).
 */
class DtcPaths
{
public:
    /** The folder of --profile in these arguments («--profile X» or
     *  «--profile=X», before a «--»), absolute and clean; empty without it */
    static QString profileFromArguments(const QStringList &arguments);
    static QString profileFromArguments(int argc, char *argv[]);

    /** This process uses $root as its profile. Called first thing in main()
     *  and in the guardian, before the application and any QSettings exist:
     *  its folders are made, the settings become INI files under it, and the
     *  environment of environmentFor() is set (QLC+'s user folders, Qt's
     *  caches, the temporary files; the processes started from here inherit
     *  it, and DTC_NORMAL_TMP and DTC_NORMAL_TEMP keep the user's). Empty: a
     *  normal run; only an environment inherited from a test copy (the
     *  program an installer or a copy started) is given back, so it never
     *  uses the copy's folders */
    static void useProfile(const QString &root);
    /** The profile in use; empty in a normal run */
    static QString profile();

    /* The folders of a profile $root (empty: a normal run, $normal) */
    static QString settingsFolderFor(const QString &root);
    static QString dataFolderFor(const QString &root, const QString &normal);
    static QString documentsFolderFor(const QString &root, const QString &normal);
    /** The home of the QLC+ user folders; empty in a normal run (QLCFile
     *  reads the home of the user then) */
    static QString userFolderFor(const QString &root);
    static QString tempFolderFor(const QString &root);
    /** The environment a profile sets (name, value); none in a normal run.
     *  DTC_USER_FOLDER: the home of QLCFile::userDirectory (the user fixture
     *  folder...; a variable, as the MIDI plugin builds its own copy of
     *  QLCFile). QML_DISK_CACHE_PATH: the QML disk cache. QSG_RHI_PIPELINE_
     *  CACHE_SAVE (and _LOAD once it exists): Qt Quick's pipeline cache, else
     *  in the AppLocalData of the user; QT_DISABLE_SHADER_DISK_CACHE: the
     *  OpenGL shader cache, which can't be moved. TMP and TEMP */
    static QList<QPair<QString, QString>> environmentFor(const QString &root);
    /** The lock of the single instance: always the normal one, whatever the
     *  profile ($normalData/instance.lock) */
    static QString lockFileFor(const QString &root, const QString &normalData);
    /** The arguments the guardian is started with, and those it starts the
     *  program again with after a fault: the profile goes with them */
    static QStringList guardianArgumentsFor(quint64 pid, const QString &root);
    static QStringList restartArgumentsFor(const QString &root);

    /* What the program uses: the profile in use */
    /** The data folder (AppLocalData; <profile>/data) */
    static QString dataFolder();
    /** The session logs (<data>/logs) */
    static QString logsFolder();
    /** Documents (<profile>/documents) */
    static QString documentsFolder();
    /** The lock of the single instance (normalDataFolder()/instance.lock) */
    static QString lockFile();
    static QStringList guardianArguments(quint64 pid);
    static QStringList restartArguments();
    /** AppLocalData of the organization of the application, profile or not */
    static QString normalDataFolder();

    /** A file or folder as one key, however its path is written (relative,
     *  '\' or '/', upper or lower case on Windows); empty for none */
    static QString fileKey(const QString &path);
};

#endif
