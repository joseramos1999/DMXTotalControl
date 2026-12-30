/*
  DMX Total Control
  RailDialog.qml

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
import QtQuick.Layouts
import DMXTotalControl

/**
 * (Barra de pestañas · ola 1) «Personalizar la barra»: every page in the
 * order of the rail, each with ↑ ↓ and «En la barra». The rail behind it
 * changes at once (no Apply). The only place, with «Subir» and «Bajar» of
 * the menu of the rail, where the tabs change their order: never a drag on
 * the rail. It never takes the keyboard (Esc stays Stop all).
 * Nothing of Core here: the rows come in, what is wanted goes out
 * (Main.qml asks the password of the setup first when it is locked)
 */
Popup {
    id: dialog

    /** The pages in the order of the rail: { id, text, icon, hint (its
     *  keys), on (on the rail), always (never off it), fresh (an update
     *  brought it: «New»), canUp, canDown } */
    property var rows: []
    /** (Ola 3) The pages of the SHOW, as rows too: the ones fixed on the
     *  rail first, in the order of their tabs (on, their arrows), then the
     *  others. Saved with the show, not on this computer */
    property var showRows: []
    /** The order of the rows of the SHOW on screen (their IDs): taken when
     *  the dialog opens and after an arrow. A switch changes its row in
     *  place: the row under the hand keeps its page */
    property var showOrder: []
    /** The pages of the SHOW fixed on the rail, as last seen */
    property var showPinned: []
    /** $showRows in the order of $showOrder (one not in it: at the end) */
    readonly property var shownShowRows: {
        const left = {}
        for (const r of showRows)
            left[r.id] = r
        const out = []
        for (const id of showOrder) {
            if (left[id] !== undefined) {
                out.push(left[id])
                delete left[id]
            }
        }
        return out.concat(showRows.filter(r => left[r.id] !== undefined))
    }
    onAboutToShow: showOrder = showRows.map(r => r.id)
    onShowRowsChanged: {
        const pinned = showRows.filter(r => r.on === true).map(r => r.id)
        // (an arrow: the same pages fixed, in another order: the rows follow
        // it; a switch: every row stays where it is)
        const moved = pinned.length === showPinned.length && pinned.join("\n") !== showPinned.join("\n")
                      && pinned.every(id => showPinned.indexOf(id) >= 0)
        if (!visible || moved)
            showOrder = showRows.map(r => r.id)
        showPinned = pinned
    }
    /** The rail is not the one of a new install */
    property bool changed: false

    signal hideWanted(string id, bool off)
    signal moveWanted(string id, int delta)
    signal resetWanted()

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(460, parent ? parent.width - 40 : 460)
    height: Math.min(implicitHeight, parent ? parent.height - 40 : implicitHeight)
    modal: true
    focus: false
    closePolicy: Popup.NoAutoClose
    padding: 18
    background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.borderStrong }

    /** A page in the list: its glyph, its name and its keys, «Nueva», its
     *  arrows and its switch «En la barra» */
    component RailRow: Rectangle {
        id: row
        property var modelData: ({})
        /** Its arrows ($delta -1, 1) and its switch ($off) */
        signal moveWanted(int delta)
        signal hideWanted(bool off)
        objectName: "row-" + (modelData.id || "")
        width: parent ? parent.width : 0
        height: 44
        radius: Theme.radiusSmall
        color: modelData.on ? Theme.surfaceRaised : "transparent"

        RowLayout {
            anchors { fill: parent; leftMargin: 10; rightMargin: 6 }
            spacing: 8
            IconLabel {
                Layout.preferredWidth: 22
                icon: row.modelData.icon || ""
                size: 16
                color: row.modelData.on ? Theme.textDim : Theme.textFaint
            }
            Column {
                Layout.fillWidth: true
                Text {
                    width: parent.width
                    text: row.modelData.text || ""
                    color: row.modelData.on ? Theme.text : Theme.textDim
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    visible: text.length > 0
                    text: row.modelData.always ? qsTr("Always on the bar: the way back to this list")
                                                                     : row.modelData.hint || ""
                    color: Theme.textFaint
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
            }
            // (an update brought it)
            Rectangle {
                objectName: "fresh"
                visible: row.modelData.fresh === true
                radius: height / 2
                implicitWidth: freshText.implicitWidth + 12
                implicitHeight: freshText.implicitHeight + 4
                color: Theme.fill(Theme.accent)
                Text {
                    id: freshText
                    anchors.centerIn: parent
                    text: qsTr("New")
                    color: Theme.textOn(Theme.fill(Theme.accent))
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.DemiBold
                }
            }
            AppButton {
                objectName: "up"
                iconGlyph: Theme.iconChevronUp
                enabled: row.modelData.canUp === true
                ToolTip.text: qsTr("Move up")
                ToolTip.visible: hovered
                ToolTip.delay: 600
                onClicked: row.moveWanted(-1)
            }
            AppButton {
                objectName: "down"
                iconGlyph: Theme.iconChevronDown
                enabled: row.modelData.canDown === true
                ToolTip.text: qsTr("Move down")
                ToolTip.visible: hovered
                ToolTip.delay: 600
                onClicked: row.moveWanted(1)
            }
            AppSwitch {
                objectName: "on"
                checked: row.modelData.on === true
                enabled: row.modelData.always !== true
                ToolTip.text: qsTr("On the bar")
                ToolTip.visible: hovered
                ToolTip.delay: 600
                onToggled: {
                    row.hideWanted(!checked)
                    // (the password refused: as the rail is)
                    checked = Qt.binding(() => row.modelData.on === true)
                }
            }
        }
    }

    contentItem: ColumnLayout {
        spacing: 10

        RowLayout {
            spacing: 10
            IconLabel { icon: Theme.iconSliders; size: 18; color: Theme.accent }
            Text {
                Layout.fillWidth: true
                text: qsTr("Customize the bar")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
                elide: Text.ElideRight
            }
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("The tabs on the left, on this computer. A hidden page still opens with its key, a link or a mapping, and what is mapped still works; to protect it, lock its screen.")
            color: Theme.textDim
        }

        AppScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: rowsColumn.implicitHeight
            contentWidth: availableWidth
            clip: true

            Column {
                id: rowsColumn
                width: parent.width
                spacing: 2

                Repeater {
                    // (by their count: a change of the rail changes the rows
                    // in place, the one under the hand stays)
                    model: dialog.rows.length
                    delegate: RailRow {
                        required property int index
                        modelData: dialog.rows[index] || ({})
                        onMoveWanted: (delta) => dialog.moveWanted(modelData.id, delta)
                        onHideWanted: (off) => dialog.hideWanted(modelData.id, off)
                    }
                }
                // (ola 3) the pages of the SHOW: fixed on the rail, at its end
                Text {
                    objectName: "showTitle"
                    visible: dialog.showRows.length > 0
                    width: parent.width
                    topPadding: 10
                    bottomPadding: 2
                    wrapMode: Text.WordWrap
                    text: qsTr("Pages of the SHOW: after the other tabs, saved with the show")
                    color: Theme.textDim
                    font.pixelSize: Theme.fontSmall
                    font.weight: Font.DemiBold
                }
                Repeater {
                    // (in the order they had when the dialog opened: a
                    // switch never moves its row, an arrow does)
                    model: dialog.shownShowRows.length
                    delegate: RailRow {
                        required property int index
                        modelData: dialog.shownShowRows[index] || ({})
                        onMoveWanted: (delta) => dialog.moveWanted(modelData.id, delta)
                        onHideWanted: (off) => dialog.hideWanted(modelData.id, off)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            AppButton {
                objectName: "dialogReset"
                text: qsTr("Reset the bar")
                iconGlyph: Theme.iconUndo
                enabled: dialog.changed
                onClicked: dialog.resetWanted()
            }
            Item { Layout.fillWidth: true }
            AppButton { objectName: "dialogClose"; text: qsTr("Close"); primary: true; onClicked: dialog.close() }
        }
    }
}
