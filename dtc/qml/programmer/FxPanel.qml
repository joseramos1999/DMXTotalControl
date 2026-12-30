/*
  DMX Total Control
  FxPanel.qml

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
import DMXTotalControl.Backend

/**
 * FX: pick a parameter of the selected fixtures (the
 * last one touched by default), and give it a wave around its value. The FX
 * play at once and are recorded with the scene.
 */
RowLayout {
    id: panel

    /** The parameter whose FX is shown */
    property string param: ""
    property var fx: ({})
    readonly property var params: Core.programmer.fxParams
    readonly property bool hasSelection: Core.programmer.selection.length > 0
    /** (FX ola B) The parameters: 190, down to 132 once the macros are at
     *  their narrowest (120), so the FX fields keep their 400 or what they had */
    readonly property int paramWidth: Math.round(Math.max(132, Math.min(190, width - 120 - 400 - 4 * spacing - 2)))
    /** How many link groups the running FX make: with more than one, each FX says its own */
    readonly property int linkGroups: {
        let groups = []
        for (let l of Core.programmer.fxLayers)
            if (l.link > 0 && groups.indexOf(l.link) < 0)
                groups.push(l.link)
        return groups.length
    }

    function refresh() {
        fx = param.length > 0 && hasSelection ? Core.programmer.fxOf(param) : ({})
    }
    function hasParam(key) { return params.some(p => p.key === key) }
    function pickParam() {
        let last = Core.programmer.lastParam
        if (last.length > 0 && hasParam(last))
            param = last
        else if (!hasParam(param))
            param = params.length > 0 ? params[0].key : ""
        refresh()
    }
    function edit(props) {
        Core.programmer.setFx(param, props)
    }
    /** (FX ola B) Import the library of FX macros $url (it asks about the
     *  macros that differ from the user's) */
    function startImport(url) {
        browser.startImport(url)
    }

    /** What the macros have to say (an export, an import: a toast) */
    signal message(string text, bool isError)
    /** The keys go back to the command line (FxMacroBrowser.keyboardBack) */
    signal keyboardBack()

    onParamChanged: refresh()
    onParamsChanged: pickParam()
    Component.onCompleted: pickParam()
    Connections {
        target: Core.programmer
        function onFxChanged() { panel.refresh() }
        function onLastParamChanged() { if (panel.hasParam(Core.programmer.lastParam)) panel.param = Core.programmer.lastParam }
    }

    spacing: 10

    // ------------------------------------------------------------ parameters and running FX
    ColumnLayout {
        Layout.preferredWidth: panel.paramWidth
        Layout.minimumWidth: panel.paramWidth
        Layout.maximumWidth: panel.paramWidth
        Layout.fillHeight: true
        spacing: 6

        Text { text: qsTr("Parameter"); color: Theme.textDim; font.pixelSize: Theme.fontSmall; font.weight: Font.DemiBold }
        ListView {
            id: paramList
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 2
            clip: true
            spacing: 2
            model: panel.params
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: AppScrollBar {}
            delegate: Rectangle {
                id: paramRow
                required property var modelData
                readonly property bool current: modelData.key === panel.param
                width: paramList.width
                height: 28
                radius: Theme.radiusSmall
                color: current ? Qt.alpha(Theme.accent, 0.25) : (paramMouse.containsMouse ? Theme.surfaceHover : "transparent")
                border.color: current ? Theme.accent : "transparent"
                RowLayout {
                    anchors { fill: parent; leftMargin: 8; rightMargin: 8 }
                    spacing: 6
                    Rectangle {
                        width: 10; height: 10; radius: 5
                        color: paramRow.modelData.colour || (paramRow.modelData.key === "pantilt" ? Theme.functionColor("EFX") : Theme.textFaint)
                        // (a white light on a light theme)
                        border.color: Theme.edgeFor(color, Theme.surface)
                    }
                    Text {
                        Layout.fillWidth: true
                        text: Theme.fxParamLabel(paramRow.modelData.key, paramRow.modelData.name)
                        color: Theme.text
                        font.pixelSize: Theme.fontSmall
                        font.weight: paramRow.modelData.key === "pantilt" ? Font.DemiBold : Font.Normal
                        elide: Text.ElideRight
                    }
                    // the dimmer of fixtures without one: the FX dims their colour
                    Text {
                        visible: !!paramRow.modelData.virtual
                        text: qsTr("virtual")
                        color: Theme.textDim
                        font.pixelSize: 9
                        font.italic: true
                    }
                    // it has an FX on the selection
                    Text {
                        visible: !!paramRow.modelData.active
                        text: "FX"
                        color: Theme.accent
                        font.pixelSize: 9
                        font.weight: Font.Bold
                    }
                }
                MouseArea {
                    id: paramMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: { panel.param = paramRow.modelData.key; Core.programmer.lastParam = paramRow.modelData.key }
                }
            }
            Text {
                anchors.centerIn: parent
                width: parent.width - 20
                visible: paramList.count === 0
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: qsTr("Select fixtures")
                color: Theme.textFaint
                font.pixelSize: Theme.fontSmall
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }
        Text {
            text: qsTr("Running FX (%1)").arg(Core.programmer.fxLayers.length)
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
            font.weight: Font.DemiBold
        }
        ListView {
            id: runningList
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: 1
            clip: true
            spacing: 2
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: AppScrollBar {}
            KeepPlace { keeps: runningList; rows: Core.programmer.fxLayers }
            delegate: Rectangle {
                id: runRow
                required property var modelData
                width: runningList.width
                height: (modelData.ownCount || 0) > 0 ? 38 : 30
                radius: Theme.radiusSmall
                color: runMouse.containsMouse ? Theme.surfaceHover : Theme.surfaceRaised
                RowLayout {
                    anchors { fill: parent; leftMargin: 4; rightMargin: 2 }
                    spacing: 4
                    FxShape {
                        Layout.preferredWidth: 30
                        Layout.preferredHeight: 22
                        figure: !!runRow.modelData.panTilt
                        value: runRow.modelData.panTilt ? runRow.modelData.figure : runRow.modelData.mode
                        rotate: runRow.modelData.panTilt ? (runRow.modelData.rotate || 0) : 0
                        lineWidth: 1.2
                    }
                    Column {
                        Layout.fillWidth: true
                        Text {
                            width: parent.width
                            text: Theme.fxParamLabel(runRow.modelData.param, "") + " · " + runRow.modelData.count
                            color: Theme.text
                            font.pixelSize: Theme.fontSmall
                            elide: Text.ElideRight
                        }
                        // fixtures that do it their own way
                        Text {
                            width: parent.width
                            visible: (runRow.modelData.ownCount || 0) > 0
                            text: qsTr("%n own", "", runRow.modelData.ownCount || 0)
                            color: Theme.accent
                            font.pixelSize: 9
                            font.weight: Font.Bold
                            elide: Text.ElideRight
                        }
                    }
                    IconLabel { visible: !!runRow.modelData.linked; icon: Theme.iconLink; size: 10; color: Theme.warning }
                    // its link group, when there are several
                    Text {
                        visible: !!runRow.modelData.linked && panel.linkGroups > 1
                        text: runRow.modelData.link
                        color: Theme.warning
                        font.pixelSize: 9
                        font.weight: Font.Bold
                    }
                    AppButton {
                        iconGlyph: Theme.iconClose
                        implicitHeight: 24
                        flat: true
                        ToolTip.text: runRow.modelData.linked ? qsTr("Stop this FX and the ones linked to it") : qsTr("Stop this FX")
                        ToolTip.visible: hovered
                        // the whole FX and its link group; the selection stays
                        onClicked: Core.programmer.stopFxAt(runRow.modelData.index)
                    }
                }
                MouseArea {
                    id: runMouse
                    anchors.fill: parent
                    z: -1
                    hoverEnabled: true
                    // its fixtures and its parameter
                    onClicked: Core.programmer.selectFx(runRow.modelData.index)
                }
            }
        }
        AppButton {
            Layout.fillWidth: true
            text: qsTr("Stop all the FX")
            iconGlyph: Theme.iconStop
            implicitHeight: 28
            enabled: Core.programmer.fxLayers.length > 0
            onClicked: Core.programmer.stopAllFx()
        }
    }

    Rectangle { Layout.fillHeight: true; width: 1; color: Theme.border }

    // ------------------------------------------------------------ the FX of the parameter
    ColumnLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: 8

        RowLayout {
            id: fxHeader
            Layout.fillWidth: true
            spacing: 8
            Text {
                id: fxTitle
                Layout.fillWidth: true
                text: panel.param.length > 0 ? qsTr("FX on %1").arg(Theme.fxParamLabel(panel.param, (panel.params.find(p => p.key === panel.param) || {}).name || ""))
                                             : qsTr("FX")
                color: Theme.text
                font.pixelSize: Theme.fontLarge
                font.weight: Font.Bold
                elide: Text.ElideRight
                // (no room left: nothing, never over the count)
                clip: true
            }
            Text {
                // (FX ola B: as wide for any count, or none selected, so the
                // macros beside never move with it)
                Layout.minimumWidth: countMetrics.advanceWidth
                text: panel.hasSelection ? qsTr("%n fixture(s)", "", panel.fx.count || 0) : ""
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall
                TextMetrics {
                    id: countMetrics
                    font.pixelSize: Theme.fontSmall
                    text: qsTr("%n fixture(s)", "", 999)
                }
            }
            AppButton {
                text: qsTr("Link")
                iconGlyph: Theme.iconLink
                implicitHeight: 28
                checkable: true
                enabled: !!panel.fx.active
                checked: !!panel.fx.linked
                ToolTip.text: qsTr("Linked FX share the speed, the timing and the clock, and stop together"); ToolTip.visible: hovered
                onClicked: panel.edit({ linked: checked })
            }
            // (FX ola B: start and stop as wide, so the macros beside never
            // move when an FX starts or stops)
            AppButton {
                id: startFx
                visible: !panel.fx.active
                Layout.preferredWidth: Math.max(startFx.implicitWidth, stopFx.implicitWidth)
                enabled: panel.hasSelection && panel.param.length > 0
                text: qsTr("Start FX")
                iconGlyph: Theme.iconPlay
                primary: true
                implicitHeight: 28
                onClicked: panel.edit({})
            }
            AppButton {
                id: stopFx
                visible: !!panel.fx.active
                Layout.preferredWidth: Math.max(startFx.implicitWidth, stopFx.implicitWidth)
                text: qsTr("Stop")
                iconGlyph: Theme.iconStop
                accentColor: Theme.danger
                implicitHeight: 28
                onClicked: Core.programmer.stopFx(panel.param)
            }
        }

        Text {
            Layout.fillWidth: true
            visible: !panel.hasSelection || !!panel.fx.partial
            wrapMode: Text.WordWrap
            text: !panel.hasSelection ? qsTr("Select fixtures, then choose a parameter or a macro. The FX moves the parameter around its value in the programmer, or around what the scenes below send if it has none.")
                                      : qsTr("This FX is also on other fixtures. The shape, size, direction and phase change only on the selected ones; the speed and the timing on the whole FX, so they all stay in sync.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }
        // the selection is on several FX of the parameter: each one stays as it is
        RowLayout {
            Layout.fillWidth: true
            visible: panel.hasSelection && (panel.fx.spans || 0) > 1
            spacing: 8
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("The selection spans %n FX: a change goes to each one of them.", "", panel.fx.spans || 0)
                color: Theme.accent
                font.pixelSize: Theme.fontSmall
            }
            AppButton {
                text: qsTr("Merge into one FX")
                // (not the glyph of «Link»: merging makes one FX, for good)
                iconGlyph: Theme.iconCompress
                implicitHeight: 28
                ToolTip.text: qsTr("One FX of them, on the clock of the first one: each fixture keeps its shape, not its place in the wave of its FX")
                ToolTip.visible: hovered
                onClicked: Core.programmer.mergeFx(panel.param)
            }
        }
        // a dimmer FX on fixtures without a dimmer
        Text {
            Layout.fillWidth: true
            visible: panel.hasSelection && panel.param === "dimmer" && (panel.fx.virtualCount || 0) > 0
            wrapMode: Text.WordWrap
            text: qsTr("%n fixture(s) without a dimmer: the FX dims their colour (a virtual dimmer).", "", panel.fx.virtualCount || 0)
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }
        RowLayout {
            Layout.fillWidth: true
            visible: panel.hasSelection && (panel.fx.ownSelected || 0) > 0
            spacing: 8
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("%n of the selected fixture(s) do this FX their own way.", "", panel.fx.ownSelected || 0)
                color: Theme.accent
                font.pixelSize: Theme.fontSmall
            }
            AppButton {
                text: qsTr("Like the rest")
                iconGlyph: Theme.iconRefresh
                implicitHeight: 28
                ToolTip.text: qsTr("The selected fixtures follow the FX again"); ToolTip.visible: hovered
                onClicked: Core.programmer.resetFxOwn(panel.param)
            }
        }
        // the ones on one side go the other way round: they follow their twins in the wave
        Text {
            Layout.fillWidth: true
            visible: panel.hasSelection && !!panel.fx.mirror
            wrapMode: Text.WordWrap
            text: qsTr("Mirror: the inverted or backwards fixtures of one side follow the wave of their twin on the other side.")
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: panel.hasSelection && panel.param.length > 0
            clip: true
            contentHeight: fxColumn.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: AppScrollBar {}
            ColumnLayout {
                id: fxColumn
                width: parent.width - 12
                spacing: 8
                FxControls {
                    id: fxControls
                    Layout.fillWidth: true
                    selectionBased: true
                    fx: panel.fx
                    sets: panel.fx.sets || 1
                    partial: !!panel.fx.partial
                    onEdit: (props) => panel.edit(props)
                }
                // each fixture's shift and delay, typed by hand
                FxFixtureOffsets {
                    Layout.fillWidth: true
                    visible: !!panel.fx.active
                    rows: panel.fx.rows || []
                    selectionBased: true
                    onSetOffset: (fixtureId, key, value) => Core.programmer.setFxOffset(panel.param, fixtureId, key, value)
                    onFan: (key, last) => Core.programmer.fanFxOffset(panel.param, key, last)
                    onClearAll: Core.programmer.clearFxOffsets(panel.param)
                    onSortByNumber: Core.programmer.sortFxByNumber(panel.param)
                }
            }
        }

        FxPreview {
            Layout.fillWidth: true
            Layout.preferredHeight: panel.fx.panTilt || panel.fx.plan ? 110 : 70
            visible: !!panel.fx.active
            fx: panel.fx
            sample: (pos) => Core.programmer.fxLivePreview(panel.param, pos)
            onCentreMoved: (x, y) => panel.edit({ planX: x, planY: y })
        }
    }

    Rectangle { Layout.fillHeight: true; width: 1; color: Theme.border }

    // ------------------------------------------------------------ macros
    // (FX ola B) The macro browser: search, category chips, tiles that play
    // their FX while hovered, a menu on each one. What the parameters (190)
    // and the FX fields (400) leave, 120 to 330: at 1100 px as narrow as the
    // old column was squeezed, the FX fields as wide as they were. Down to 96
    // when the buttons over the FX fields need more (German)
    FxMacroBrowser {
        id: browser
        readonly property int wanted: Math.round(Math.max(120, Math.min(330, panel.width - 190 - 400 - 4 * panel.spacing - 2)))
        readonly property int room: Math.round(Math.max(96, Math.min(wanted, panel.width - panel.paramWidth - (fxHeader.implicitWidth - fxTitle.implicitWidth) - 4 * panel.spacing - 2)))
        Layout.preferredWidth: room
        Layout.minimumWidth: room
        Layout.maximumWidth: room
        Layout.fillHeight: true
        param: panel.param
        paramLabel: Theme.fxParamLabel(panel.param, (panel.params.find(p => p.key === panel.param) || {}).name || "")
        hasSelection: panel.hasSelection
        onMessage: (text, isError) => panel.message(text, isError)
        onKeyboardBack: panel.keyboardBack()
    }
}
