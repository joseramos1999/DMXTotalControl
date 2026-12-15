/*
  DMX Total Control
  dtcpaths.cpp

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

#include "dtcpaths.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

#if defined(Q_OS_WIN)
#include <qt_windows.h>
#include <shellapi.h>
#include <stdlib.h>
#endif

namespace
{

/** The profile of this process (useProfile) */
QString &profileRoot()
{
    static QString root;
    return root;
}

/** The pipeline cache of Qt Quick in a profile */
QString pipelineCacheFile(const QString &root)
{
    return root + QStringLiteral("/data/cache/qtpipelinecache");
}

/** A variable of the environment of this process, and of the ones it starts */
void setVariable(const QString &name, const QString &value)
{
#if defined(Q_OS_WIN)
    // (in UTF-16: a folder with any letters; the C runtime's copy, which
    // qEnvironmentVariable reads, and Windows' own, which GetTempPath and
    // the processes started from here read)
    _wputenv(reinterpret_cast<const wchar_t *>((name + QLatin1Char('=') + value).utf16()));
    SetEnvironmentVariableW(reinterpret_cast<const wchar_t *>(name.utf16()), reinterpret_cast<const wchar_t *>(value.utf16()));
#else
    qputenv(name.toLatin1().constData(), value.toLocal8Bit());
#endif
}

/** No such variable any more, in this process and the ones it starts */
void unsetVariable(const QString &name)
{
#if defined(Q_OS_WIN)
    _wputenv(reinterpret_cast<const wchar_t *>((name + QLatin1Char('=')).utf16()));
    SetEnvironmentVariableW(reinterpret_cast<const wchar_t *>(name.utf16()), nullptr);
#else
    qunsetenv(name.toLatin1().constData());
#endif
}

/** Where a profile keeps the TMP or TEMP it found (DTC_NORMAL_TMP...) */
QString normalVariable(const QString &name)
{
    return QStringLiteral("DTC_NORMAL_") + name;
}

/** A normal run that inherited the environment of a test copy (the program
 *  an installer or the copy started) gives it back: it never uses the copy's
 *  folders. Only a profile sets DTC_USER_FOLDER: without it, nothing is
 *  touched (a variable of Qt set by hand stays) */
void forgetInheritedProfile()
{
    if (qEnvironmentVariableIsSet("DTC_USER_FOLDER") == false)
        return;
    for (const char *name : { "DTC_USER_FOLDER", "QML_DISK_CACHE_PATH", "QSG_RHI_PIPELINE_CACHE_SAVE",
                              "QSG_RHI_PIPELINE_CACHE_LOAD", "QT_DISABLE_SHADER_DISK_CACHE" })
        unsetVariable(QLatin1String(name));
    for (const QString &name : { QStringLiteral("TMP"), QStringLiteral("TEMP") })
    {
        const QByteArray normal = normalVariable(name).toLatin1();
        if (qEnvironmentVariableIsSet(normal.constData()))
            setVariable(name, qEnvironmentVariable(normal.constData()));
        unsetVariable(normalVariable(name));
    }
}

} // namespace

QString DtcPaths::profileFromArguments(const QStringList &arguments)
{
    static const QString option = QStringLiteral("--profile");
    QString given;
    // (the first one is the program)
    for (int i = 1; i < arguments.count(); i++)
    {
        const QString &argument = arguments.at(i);
        if (argument == QLatin1String("--"))
            break;
        if (argument == option)
        {
            given = arguments.value(i + 1);
            i++;
        }
        else if (argument.startsWith(option + QLatin1Char('=')))
        {
            given = argument.mid(option.length() + 1);
        }
    }
    if (given.trimmed().isEmpty())
        return QString();
    return QDir::cleanPath(QFileInfo(given).absoluteFilePath());
}

QString DtcPaths::profileFromArguments(int argc, char *argv[])
{
    QStringList arguments;
#if defined(Q_OS_WIN)
    // (before the application: the arguments as Windows has them, in UTF-16;
    // argv is in the code page of the system, a folder with other letters
    // would not read right)
    int count = 0;
    wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &count);
    if (wide != nullptr)
    {
        for (int i = 0; i < count; i++)
            arguments.append(QString::fromWCharArray(wide[i]));
        LocalFree(wide);
        return profileFromArguments(arguments);
    }
#endif
    for (int i = 0; i < argc; i++)
        arguments.append(QString::fromLocal8Bit(argv[i]));
    return profileFromArguments(arguments);
}

void DtcPaths::useProfile(const QString &root)
{
    profileRoot() = root;
    if (root.isEmpty())
    {
        forgetInheritedProfile();
        return;
    }

    // the TMP and TEMP of the user, for a normal run started from here
    // (forgetInheritedProfile); the first ones: a copy started again by its
    // guardian inherits them already
    for (const QString &name : { QStringLiteral("TMP"), QStringLiteral("TEMP") })
    {
        const QByteArray normal = normalVariable(name).toLatin1();
        if (qEnvironmentVariableIsSet(normal.constData()) == false && qEnvironmentVariableIsSet(name.toLatin1().constData()))
            setVariable(normalVariable(name), qEnvironmentVariable(name.toLatin1().constData()));
    }

    for (const QString &folder : { settingsFolderFor(root), dataFolderFor(root, QString()), userFolderFor(root),
                                   documentsFolderFor(root, QString()), tempFolderFor(root) })
        QDir().mkpath(folder);
    QDir().mkpath(QFileInfo(pipelineCacheFile(root)).absolutePath());

    // the settings: INI files under the profile, for every QSettings made
    // after this (the program's, the engine's, the plugins'). Also the
    // system scope, which QSettings reads as a fallback
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsFolderFor(root));
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, settingsFolderFor(root) + QStringLiteral("/system"));

    for (const auto &variable : environmentFor(root))
        setVariable(variable.first, QDir::toNativeSeparators(variable.second));
}

QString DtcPaths::profile()
{
    return profileRoot();
}

QString DtcPaths::settingsFolderFor(const QString &root)
{
    return root.isEmpty() ? QString() : root + QStringLiteral("/settings");
}

QString DtcPaths::dataFolderFor(const QString &root, const QString &normal)
{
    return root.isEmpty() ? normal : root + QStringLiteral("/data");
}

QString DtcPaths::documentsFolderFor(const QString &root, const QString &normal)
{
    return root.isEmpty() ? normal : root + QStringLiteral("/documents");
}

QString DtcPaths::userFolderFor(const QString &root)
{
    return root.isEmpty() ? QString() : root + QStringLiteral("/user");
}

QString DtcPaths::tempFolderFor(const QString &root)
{
    return root.isEmpty() ? QString() : root + QStringLiteral("/temp");
}

QList<QPair<QString, QString>> DtcPaths::environmentFor(const QString &root)
{
    QList<QPair<QString, QString>> variables;
    if (root.isEmpty())
        return variables;
    const QString data = dataFolderFor(root, QString());
    variables.append({ QStringLiteral("DTC_USER_FOLDER"), userFolderFor(root) });
    variables.append({ QStringLiteral("QML_DISK_CACHE_PATH"), data + QStringLiteral("/cache/qmlcache") });
    variables.append({ QStringLiteral("QSG_RHI_PIPELINE_CACHE_SAVE"), pipelineCacheFile(root) });
    // (only once saved: a file to load that isn't there is a warning of Qt)
    if (QFileInfo::exists(pipelineCacheFile(root)))
        variables.append({ QStringLiteral("QSG_RHI_PIPELINE_CACHE_LOAD"), pipelineCacheFile(root) });
    variables.append({ QStringLiteral("QT_DISABLE_SHADER_DISK_CACHE"), QStringLiteral("1") });
    variables.append({ QStringLiteral("TMP"), tempFolderFor(root) });
    variables.append({ QStringLiteral("TEMP"), tempFolderFor(root) });
    return variables;
}

QString DtcPaths::lockFileFor(const QString &root, const QString &normalData)
{
    // The lock stays the normal one, the one of the program in the data
    // folder of the user, profile or not: a test copy and the program can
    // never run at the same time (both would open the DMX interfaces), and a
    // show opened from the Explorer goes to the one that runs
    Q_UNUSED(root)
    return QDir(normalData).filePath(QStringLiteral("instance.lock"));
}

QStringList DtcPaths::guardianArgumentsFor(quint64 pid, const QString &root)
{
    QStringList arguments({ QStringLiteral("--guard"), QString::number(pid) });
    if (root.isEmpty() == false)
        arguments << QStringLiteral("--profile") << QDir::toNativeSeparators(root);
    return arguments;
}

QStringList DtcPaths::restartArgumentsFor(const QString &root)
{
    QStringList arguments({ QStringLiteral("--after-fault") });
    if (root.isEmpty() == false)
        arguments << QStringLiteral("--profile") << QDir::toNativeSeparators(root);
    return arguments;
}

QString DtcPaths::dataFolder()
{
    const QString root = profile();
    return root.isEmpty() ? normalDataFolder() : dataFolderFor(root, QString());
}

QString DtcPaths::logsFolder()
{
    return QDir(dataFolder()).filePath(QStringLiteral("logs"));
}

QString DtcPaths::documentsFolder()
{
    const QString root = profile();
    return root.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
                          : documentsFolderFor(root, QString());
}

QString DtcPaths::lockFile()
{
    return lockFileFor(profile(), normalDataFolder());
}

QStringList DtcPaths::guardianArguments(quint64 pid)
{
    return guardianArgumentsFor(pid, profile());
}

QStringList DtcPaths::restartArguments()
{
    return restartArgumentsFor(profile());
}

QString DtcPaths::normalDataFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
}

QString DtcPaths::fileKey(const QString &path)
{
    if (path.isEmpty())
        return QString();
    const QString key = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
#ifdef Q_OS_WIN
    return key.toCaseFolded();
#else
    return key;
#endif
}
