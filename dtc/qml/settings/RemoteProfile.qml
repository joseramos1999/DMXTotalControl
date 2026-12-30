/*
  DMX Total Control
  RemoteProfile.qml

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

/** A profile of the remote control (RemoteServer::profiles): its PIN, its
 *  pages of the SHOW and what it may do */
Rectangle {
    id: card

    /** Its place in the list */
    required property int index

    readonly property var profile: Core.remote.profiles[index] || ({ name: "", pin: "", pages: [] })
    /** The pages of this show, and the ones it has that this show doesn't */
    readonly property var shown: Core.surface.pages.map(p => p.name)
    readonly property var names: [...new Set(shown.concat(profile.pages))]
    /** Why nobody gets in with it ("": they do) */
    readonly property string problem: {
        if (profile.pin === "")
            return qsTr("Without a PIN nobody gets in with this profile")
        if (profile.pin === Core.remote.pin || Core.remote.profiles.findIndex(p => p.pin === profile.pin) !== index)
            return qsTr("This PIN is already taken: nobody gets in with this profile")
        return ""
    }

    function change(props) {
        Core.remote.profiles = Core.remote.profiles.map((p, i) => i === index ? Object.assign({}, p, props) : p)
    }

    implicitHeight: column.implicitHeight + 20
    radius: Theme.radiusSmall
    color: Theme.surfaceRaised
    border.color: Theme.border

    ColumnLayout {
        id: column
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            TextField {
                objectName: "profileName"
                Layout.fillWidth: true
                color: Theme.text
                text: card.profile.name
                placeholderText: qsTr("Name (stage manager, effects…)")
                onEditingFinished: card.change({ name: text })
            }
            TextField {
                objectName: "profilePin"
                Layout.preferredWidth: 120
                color: Theme.text
                text: card.profile.pin
                placeholderText: qsTr("PIN")
                inputMethodHints: Qt.ImhDigitsOnly
                onEditingFinished: card.change({ pin: text })
            }
            AppButton {
                objectName: "profileDelete"
                iconGlyph: Theme.iconTrash
                flat: true
                ToolTip.text: qsTr("Delete the profile")
                ToolTip.visible: hovered
                onClicked: {
                    commitEdits()
                    const index = card.index
                    confirm.ask(card.profile.name.length > 0 ? qsTr("Delete the profile “%1”?").arg(card.profile.name) : qsTr("Delete this profile?"),
                                qsTr("Its PIN stops working."), qsTr("Delete"),
                                () => { Core.remote.profiles = Core.remote.profiles.filter((p, i) => i !== index) })
                }
                ConfirmDialog { id: confirm }
            }
        }
        Text {
            Layout.fillWidth: true
            visible: card.problem !== ""
            text: card.problem
            color: Theme.warning
            font.pixelSize: Theme.fontSmall
            wrapMode: Text.WordWrap
        }
        Flow {
            Layout.fillWidth: true
            spacing: 12
            CheckBox {
                objectName: "profileTouch"
                text: qsTr("Touch (if not, only see)")
                checked: card.profile.touch === true
                onToggled: card.change({ touch: checked })
            }
            CheckBox {
                objectName: "profileStops"
                enabled: card.profile.touch === true
                text: qsTr("Blackout, show stop and “Recover”")
                checked: card.profile.stops === true
                onToggled: card.change({ stops: checked })
            }
            CheckBox {
                objectName: "profileArm"
                enabled: card.profile.touch === true
                text: qsTr("Arm the special effects")
                checked: card.profile.arm === true
                onToggled: card.change({ arm: checked })
            }
            CheckBox {
                objectName: "profileFocus"
                enabled: card.profile.touch === true
                text: qsTr("Focus the lights")
                checked: card.profile.focus === true
                onToggled: card.change({ focus: checked })
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 6
            AppButton {
                objectName: "profileAllPages"
                implicitHeight: 30
                text: qsTr("Every page")
                highlighted: card.profile.allPages === true
                onClicked: { commitEdits(); card.change({ allPages: !highlighted }) }
            }
            Repeater {
                model: card.names
                AppButton {
                    required property string modelData
                    readonly property bool here: card.shown.indexOf(modelData) >= 0
                    objectName: "profilePage_" + modelData
                    implicitHeight: 30
                    enabled: card.profile.allPages !== true
                    opacity: here ? 1 : 0.6
                    text: modelData
                    highlighted: enabled && card.profile.pages.indexOf(modelData) >= 0
                    ToolTip.text: qsTr("This show has no page with this name")
                    ToolTip.visible: hovered && !here
                    onClicked: {
                        const name = modelData, on = highlighted
                        commitEdits()
                        card.change({ pages: on ? card.profile.pages.filter(n => n !== name) : card.profile.pages.concat([name]) })
                    }
                }
            }
            AppButton {
                objectName: "profilePlaybacks"
                implicitHeight: 30
                enabled: card.profile.allPages !== true
                text: qsTr("Playbacks")
                highlighted: enabled && card.profile.playbacks === true
                onClicked: { commitEdits(); card.change({ playbacks: !highlighted }) }
            }
        }
    }
}
