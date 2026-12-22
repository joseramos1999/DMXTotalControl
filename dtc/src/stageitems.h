/*
  DMX Total Control
  stageitems.h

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

#ifndef STAGEITEMS_H
#define STAGEITEMS_H

#include <QVariantMap>
#include <QObject>
#include <QList>

class QXmlStreamReader;
class QXmlStreamWriter;
class PatchManager;
class Doc;

#define KXMLDTCStageItems QStringLiteral("StageItems")

/**
 * What the 2D plan shows besides the fixtures: truss, LED screens, risers and
 * texts, and a picture under it all (the plan of the production). Only drawn:
 * they never change the output. In millimetres, from the back left corner of
 * the stage, as the fixtures. Saved in the show.
 */
class StageItems : public QObject
{
    Q_OBJECT
    friend class PatchHistory;

    /** { id, kind "truss", "screen", "riser" or "text", name, x, y (its
     *  centre), width, depth, rotation (degrees) } */
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
    /** { file, x, y (its back left corner), width, height }; {}: none */
    Q_PROPERTY(QVariantMap picture READ picture NOTIFY changed)
    /** Nothing here moves with «Move» */
    Q_PROPERTY(bool locked READ locked WRITE setLocked NOTIFY changed)

public:
    StageItems(Doc *doc, PatchManager *patch, QObject *parent = nullptr);

    QVariantList items() const;
    QVariantMap picture() const { return m_picture; }
    bool locked() const { return m_locked; }
    void setLocked(bool locked);

    /** A new one in the middle of the stage. @return its id (-1: no such kind) */
    Q_INVOKABLE int add(const QString &kind, const QString &name);
    /** Its name, place, size or turn: the keys in $props only */
    Q_INVOKABLE void change(int id, const QVariantMap &props);
    Q_INVOKABLE void remove(int id);
    /** The fixtures $ids along it, in their order, evenly */
    Q_INVOKABLE void spread(int id, const QVariantList &ids);

    /** The picture in $file, as wide as the stage (or as deep, if it is
     *  taller); empty: none. @return false: it isn't a picture */
    Q_INVOKABLE bool setPicture(const QString &file);
    Q_INVOKABLE void movePicture(qreal dx, qreal dy);
    /** The picture $factor times as big, the point x, y of the plan staying */
    Q_INVOKABLE void scalePicture(qreal x, qreal y, qreal factor);
    /** The same picture, now in another file */
    void relocatePicture(const QString &file);

    void clear();
    void saveXML(QXmlStreamWriter *doc) const;
    void loadXML(QXmlStreamReader &root);

signals:
    void changed();

private:
    /** A side of the stage moved: everything with it (nothing new to save) */
    void slotStageShifted(qreal dx, qreal dy);
    static QVariantMap clean(QVariantMap item);
    void touched();

    Doc *m_doc;
    PatchManager *m_patch;
    QList<QVariantMap> m_items;
    QVariantMap m_picture;
    bool m_locked;
};

#endif
