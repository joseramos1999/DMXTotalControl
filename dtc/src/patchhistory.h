/*
  DMX Total Control
  patchhistory.h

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

#ifndef PATCHHISTORY_H
#define PATCHHISTORY_H

#include <QObject>
#include <QVariant>
#include <QPointF>
#include <QHash>
#include <QList>
#include <QSet>
#include <QSize>
#include <QElapsedTimer>
#include <memory>

#include "monitorproperties.h"
#include "fixtureclone.h"
#include "patchmanager.h"
#include "fixturegroup.h"
#include "stageitems.h"

class DtcCore;

/**
 * Undo and redo of the patch: the fixtures with what the scenes, cues and
 * palettes had of them, their numbers, places, options and protection, the
 * groups, the selections, the stage and what is drawn on it. Never saved.
 */
class PatchHistory : public QObject
{
    Q_OBJECT

    /** { canUndo, canRedo, undo, redo (the text of each one) } */
    Q_PROPERTY(QVariantMap history READ history NOTIFY changed)

public:
    explicit PatchHistory(DtcCore *core);

    QVariantMap history() const;
    Q_INVOKABLE bool undo() { return travel(true); }
    Q_INVOKABLE bool redo() { return travel(false); }

    /** PatchManager::record() */
    std::shared_ptr<void> record(const QString &text, const QVariantList &ids, const QString &key, bool programs);

public slots:
    /** Another show, or a patch that changed another way: nothing to undo */
    void forget();

signals:
    void changed();
    void message(const QString &text);

private:
    struct Group
    {
        QString name;
        QSize size;
        QMap<QLCPoint, GroupHead> heads;
        bool operator==(const Group &other) const
        {
            return name == other.name && size == other.size && heads == other.heads;
        }
    };
    /** The patch at one side of a change */
    struct State
    {
        /** every fixture there was, and the ones the change is about */
        QSet<quint32> all;
        QHash<quint32, PatchManager::Kept> fixtures;
        QHash<quint32, int> numbers;
        QHash<quint32, QString> shapes, icons, importIcons, importTypes, importIds, effectKinds;
        QHash<quint32, PatchManager::AimSetup> aims;
        QHash<quint32, PatchManager::EffectSetup> effects;
        QHash<quint32, FixturePreviewItem> places;
        QHash<quint32, Group> groups;
        QList<quint32> order;
        QList<PatchManager::Selection> selections;
        QVector3D grid;
        QList<QVariantMap> items;
        QVariantMap picture;
        bool locked = false;
        QList<SafetyManager::ParkEntry> parks;
        /** the groups the show stop lights */
        QVariantList stop;
        /** the fixtures the DMX that comes in rules on */
        QHash<int, QList<quint32>> inputs;
        /** of the changes that touch the programming: what isn't the same in
         *  the other side */
        QHash<quint32, FixtureClone::Was> functions;
        QList<PaletteManager::Palette> palettes;
    };
    struct Change
    {
        QString text;
        /** The changes of one thing within a second are one (a slider) */
        QString key;
        qint64 at;
        State before;
        State after;
        /** how far everything on the plan moved with a side of the stage */
        QPointF shift;
    };

    /** $with(each map of the patch, its copy in a State) */
    template <typename With> void eachMap(const With &with) const;
    State state(const QSet<quint32> &ids, bool programs) const;
    bool differs(const State &a, const State &b) const;
    QHash<quint32, FixtureClone::Was> functions() const;
    QList<SafetyManager::ParkEntry> parks(const QSet<quint32> &ids) const;
    static Group groupOf(const FixtureGroup *group);
    /** The fixtures that are in both, as another type */
    static QSet<quint32> retyped(const State &a, const State &b);
    static bool uses(const FixtureClone::Was &was, const QSet<quint32> &ids);
    /** Leaves in both the programming that isn't the same, and what uses the
     *  fixtures that change their type (whether it changed since is known then) */
    static void dropSame(State &a, State &b);
    static qsizetype weight(const Change &change);
    void close(const QString &text, const QString &key, const State &before, QSet<quint32> ids, bool programs);
    /** The patch is still as $from left it, and there is room for $to */
    bool possible(const State &from, const State &to) const;
    bool travel(bool back);

    DtcCore *m_core;
    /** The changes, the first m_done of them made and the rest undone */
    QList<Change> m_changes;
    int m_done = 0;
    QElapsedTimer m_clock;
    /** A change under way: the ones inside it are part of it */
    bool m_busy = false;
    QPointF m_shift;
};

#endif
