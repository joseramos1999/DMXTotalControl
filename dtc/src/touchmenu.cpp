/*
  DMX Total Control
  touchmenu.cpp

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
#include <QGuiApplication>
#include <QMouseEvent>
#include <QPointingDevice>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTouchEvent>
#include <algorithm>

#include "touchmenu.h"

/** The topmost item of $item that takes a button of the mouse at $scene */
static QQuickItem *takerAt(QQuickItem *item, const QPointF &scene)
{
    if (item->isVisible() == false || item->isEnabled() == false)
        return nullptr;
    const bool inside = item->contains(item->mapFromScene(scene));
    if (item->clip() && inside == false)
        return nullptr;
    QList<QQuickItem *> children = item->childItems();
    std::stable_sort(children.begin(), children.end(), [](QQuickItem *a, QQuickItem *b) { return a->z() < b->z(); });
    for (auto it = children.crbegin(); it != children.crend(); ++it)
        if (QQuickItem *taker = takerAt(*it, scene))
            return taker;
    // (the layer of the pop-ups covers the window, also for a mere tip; a text
    // takes the button only for its links; one that only watches the presses,
    // or lets them through, says so: holdPasses)
    return inside && item->acceptedMouseButtons() != Qt::NoButton && item->inherits("QQuickOverlay") == false &&
                   item->inherits("QQuickText") == false && item->property("holdPasses").toBool() == false
               ? item
               : nullptr;
}

static bool menuAt(QQuickWindow *window, const QPointF &point)
{
    const QQuickItem *taker = takerAt(window->contentItem(), point);
    return taker != nullptr && taker->inherits("QQuickMouseArea") && taker->acceptedMouseButtons().testFlag(Qt::RightButton) &&
           taker->property("holdStays").toBool() == false;
}

TouchMenu::TouchMenu(QObject *parent)
    : QObject(parent)
{
    m_hold.setSingleShot(true);
    m_hold.setInterval(QGuiApplication::styleHints()->mousePressAndHoldInterval());
    connect(&m_hold, &QTimer::timeout, this, &TouchMenu::open);
    qApp->installEventFilter(this);
}

bool TouchMenu::eventFilter(QObject *watched, QEvent *event)
{
    const QEvent::Type type = event->type();
    if (type != QEvent::TouchBegin && type != QEvent::TouchUpdate && type != QEvent::TouchEnd && type != QEvent::TouchCancel)
        return false;
    QQuickWindow *window = qobject_cast<QQuickWindow *>(watched);
    if (window == nullptr)
        return false;

    QTouchEvent *touch = static_cast<QTouchEvent *>(event);
    const bool ends = type == QEvent::TouchEnd || type == QEvent::TouchCancel;
    if (m_opened && type != QEvent::TouchBegin)
    {
        m_opened = ends == false;
        return type != QEvent::TouchCancel;
    }
    m_opened = false;
    if (type == QEvent::TouchBegin && touch->pointCount() == 1 && menuAt(window, touch->point(0).position()))
    {
        m_window = window;
        m_finger = touch->pointingDevice();
        m_point = touch->point(0).position();
        m_hold.start();
    }
    else if (ends || touch->pointCount() != 1 ||
             (touch->point(0).position() - m_point).manhattanLength() > QGuiApplication::styleHints()->startDragDistance())
    {
        m_hold.stop();
    }
    return false;
}

void TouchMenu::open()
{
    if (m_window == nullptr || m_finger == nullptr || menuAt(m_window, m_point) == false)
        return;

    // what the finger pressed is let go, without its click
    QTouchEvent cancel(QEvent::TouchCancel, m_finger);
    QCoreApplication::sendEvent(m_window, &cancel);
    m_opened = true;
    const QPointF global = m_window->mapToGlobal(m_point);
    QMouseEvent press(QEvent::MouseButtonPress, m_point, global, Qt::RightButton, Qt::RightButton, Qt::NoModifier);
    QCoreApplication::sendEvent(m_window, &press);
    QMouseEvent release(QEvent::MouseButtonRelease, m_point, global, Qt::RightButton, Qt::NoButton, Qt::NoModifier);
    if (m_window != nullptr)
        QCoreApplication::sendEvent(m_window, &release);
}
