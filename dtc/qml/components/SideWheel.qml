/*
  DMX Total Control
  SideWheel.qml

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

import QtQuick

/**
 * The wheel of the mouse over a list that only goes sideways moves it. In the
 * Flickable (a list in it that scrolls takes the wheel first).
 */
WheelHandler {
    required property Flickable scrolls

    enabled: scrolls.contentWidth > scrolls.width + 1 && scrolls.contentHeight <= scrolls.height + 1
    onWheel: (ev) => {
        const x = Math.min(scrolls.originX + scrolls.contentWidth - scrolls.width, scrolls.contentX - ev.angleDelta.y)
        scrolls.contentX = Math.max(scrolls.originX, x)
    }
}
