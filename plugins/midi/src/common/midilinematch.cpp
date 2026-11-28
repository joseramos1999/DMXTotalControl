/*
  DMX Total Control
  midilinematch.cpp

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

#include <QHash>

#include "midilinematch.h"

QList<int> MidiLineMatch::match(const QStringList &before, const QStringList &after)
{
    // the indexes of each name in $before, in order: the k-th port of a name
    // now is the k-th one of that name before
    QHash<QString, QList<int>> byName;
    for (int i = 0; i < before.size(); i++)
        byName[before.at(i)].append(i);

    QHash<QString, int> seen;
    QList<int> result;
    result.reserve(after.size());
    for (const QString &name : after)
    {
        const int k = seen.value(name, 0);
        seen[name] = k + 1;
        const QList<int> old = byName.value(name);
        result.append(k < old.size() ? old.at(k) : -1);
    }
    return result;
}

MidiLineMatch::OpenAction MidiLineMatch::openAction(bool open, quint32 openUniverse, quint32 universe)
{
    if (open == false)
        return Open;
    return openUniverse == universe ? AlreadyOpen : Refuse;
}

QString MidiLineMatch::interfaceKey(const QString &path)
{
    QString key = path.trimmed().toLower();
    if (key.startsWith(QLatin1String("\\\\?\\")) || key.startsWith(QLatin1String("\\\\.\\")))
        key.remove(0, 4);
    // (its class and its reference: another interface of the same device)
    const qsizetype cls = key.indexOf(QLatin1String("#{"));
    if (cls >= 0)
        key.truncate(cls);
    return key;
}
