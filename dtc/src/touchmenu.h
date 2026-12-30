/*
  DMX Total Control
  touchmenu.h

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
#ifndef TOUCHMENU_H
#define TOUCHMENU_H

#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QTimer>

class QPointingDevice;
class QQuickWindow;

/**
 * A finger held still is a click of the right button: every menu that opens
 * with it opens on a touch screen too.
 *
 * Only over a MouseArea that takes the right button and is the first thing
 * under the finger (a button above it keeps being held). One with the
 * property holdStays goes on with its press: a fader held, a scene that plays
 * while it is held.
 */
class TouchMenu : public QObject
{
    Q_OBJECT

public:
    explicit TouchMenu(QObject *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void open();

    QTimer m_hold;
    QPointer<QQuickWindow> m_window;
    QPointer<const QPointingDevice> m_finger;
    QPointF m_point;
    /** The menu is open and the finger still down: nothing more of it arrives */
    bool m_opened = false;
};

#endif
