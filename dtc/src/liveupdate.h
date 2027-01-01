/*
  DMX Total Control
  liveupdate.h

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

#ifndef LIVEUPDATE_H
#define LIVEUPDATE_H

#include <QObject>
#include <QVariant>
#include <QHash>
#include <QList>
#include <QSet>

#include "cuelist.h"

class DtcCore;

/**
 * «Actualizar lo que suena»: what plays and has something the programmer
 * changes (scenes, the cues on stage, the palettes their values come from),
 * and the update of the ones chosen. Each one gets only the channels and the
 * FX it already has.
 */
class LiveUpdate : public QObject
{
    Q_OBJECT

public:
    explicit LiveUpdate(DtcCore *core);

    /**
     * { rows: [{ key, kind: "scene", "cue" or "palette", name, type, group,
     *   cue, cueName (a cue), code, uses (a palette), channels, fx: how many of
     *   what the programmer changes it has, held: how many of its heads the
     *   programmer holds still and it doesn't (only a scene), top: how many of its channels and
     *   FX the stage shows, under the programmer }], left: the channels and FX
     *   of the programmer that nothing in rows takes: nothing that plays has
     *   them, or they are of a protected special effect (an update never
     *   fires one) }
     */
    Q_INVOKABLE QVariantMap offer();
    /**
     * Update the rows $keys of the last offer() with what the programmer has
     * now: the palettes first (what uses them follows). $cueOnly: the cues
     * after the ones chosen keep their look.
     * @return { done: [the keys of the rows updated], all: something that
     * plays has all that the programmer has }
     */
    Q_INVOKABLE QVariantMap apply(const QStringList &keys, bool cueOnly);

private slots:
    /** Another show: the last offer says nothing of it */
    void forget();

private:
    struct Target
    {
        QString key;
        /** the scene or the cuelist (invalid: a palette) */
        quint32 function = Function::invalidId();
        quint32 cue = 0;
        int palette = -1;
        QSet<Cuelist::Key> channels;
        QSet<Cuelist::FxKey> fx;
        /** «Fijar»: the pan and tilt of the heads it doesn't hold still yet */
        QSet<Cuelist::Key> held;
    };
    /** What a scene, or the cue $cue of a cuelist, has. False: it isn't there */
    bool read(quint32 function, quint32 cue, QMap<Cuelist::Key, uchar> &values, QHash<Cuelist::Key, int> &refs,
              QList<FXScene::Layer> &fx) const;
    void updateScene(quint32 id, const QHash<Cuelist::Key, uchar> &values, const QHash<Cuelist::Key, int> &refs,
                     const QList<FXScene::Layer> &ownFx, const QList<FXScene::Layer> &fx, const QSet<quint32> &held);

    DtcCore *m_core;
    QList<Target> m_targets;
    /** What the programmer has and something that plays has the same */
    QSet<Cuelist::Key> m_same;
    QSet<Cuelist::FxKey> m_sameFx;
    QSet<quint32> m_sameHeld;
};

#endif
