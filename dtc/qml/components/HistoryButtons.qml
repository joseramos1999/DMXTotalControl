/*
  DMX Total Control
  HistoryButtons.qml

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

/** The undo and redo arrows of an editor, with Ctrl+Z and Ctrl+Y while they
 *  are on screen (a field with something typed keeps them for its own text) */
Row {
    id: buttons

    /** { canUndo, canRedo, undo, redo (the text of each one) } */
    property var history: ({})
    signal undo()
    signal redo()

    spacing: 2

    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: buttons.visible && !!buttons.history.canUndo
        onActivated: buttons.undo()
    }
    Shortcut {
        sequences: ["Ctrl+Y", "Ctrl+Shift+Z"]
        enabled: buttons.visible && !!buttons.history.canRedo
        onActivated: buttons.redo()
    }
    CuelistView.HistoryButton {
        objectName: "undoButton"
        glyph: Theme.iconUndo
        available: !!buttons.history.canUndo
        tip: available ? qsTr("Undo: %1 (Ctrl+Z)").arg(buttons.history.undo) : qsTr("Nothing to undo")
        onClicked: buttons.undo()
    }
    CuelistView.HistoryButton {
        objectName: "redoButton"
        glyph: Theme.iconRedo
        available: !!buttons.history.canRedo
        tip: available ? qsTr("Redo: %1 (Ctrl+Y)").arg(buttons.history.redo) : qsTr("Nothing to redo")
        onClicked: buttons.redo()
    }
}
