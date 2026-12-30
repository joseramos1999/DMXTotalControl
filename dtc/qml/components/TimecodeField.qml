/*
  DMX Total Control
  TimecodeField.qml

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
import QtQuick.Controls
import DMXTotalControl
import DMXTotalControl.Backend

/**
 * A time of a timecode to type, hh:mm:ss:ff in frames of $fps (of the timecode
 * that comes in). Esc leaves it as it was.
 */
TextField {
    id: field

    property int ms: 0
    property int fps: 25
    /** What the time is of: what was typed for another one is dropped */
    property int owner: -1
    onOwnerChanged: reset()
    onVisibleChanged: if (!visible) reset()
    /** Another time was typed */
    signal typed(int ms)

    readonly property string shown: { fps; return Core.timecode.offsetText(ms) }
    /** Something was typed: only then leaving the field sets it */
    property bool dirty: false
    function commit() {
        if (dirty) {
            const time = Core.timecode.parseOffset(text)
            if (time >= 0)
                typed(time)
        }
        dirty = false
        text = Qt.binding(() => field.shown)
    }
    function reset() {
        dirty = false
        text = Qt.binding(() => field.shown)
        focus = false
    }

    implicitWidth: 120
    text: shown
    font.family: Theme.monoFamily
    color: Theme.text
    selectByMouse: true
    validator: RegularExpressionValidator { regularExpression: /[0-9]{0,2}([:;.][0-9]{0,2}){0,3}/ }
    onTextEdited: dirty = true
    onEditingFinished: commit()
    onActiveFocusChanged: if (activeFocus) selectAll()
    Keys.onShortcutOverride: (event) => event.accepted = event.key === Qt.Key_Escape && !Core.stopFading
    Keys.onEscapePressed: reset()
}
