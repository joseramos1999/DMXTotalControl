/*
  DMX Total Control
  PlanLabelsMenu.qml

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
import DMXTotalControl

/**
 * «Etiquetas»: what a stage plan says under each fixture (its labels,
 * planpick.js label), on the plans of «Programar» and of the Patch: each
 * one remembers its own (Core.settings). The one on now ticked
 */
ActionMenu {
    id: menu

    /** "name", "number", "address", "numberName", "numberAddress" or "none" */
    property string current: "name"
    signal chosen(string labels)

    ActionMenuItem { text: qsTr("Name"); selected: menu.current === "name"; onTriggered: menu.chosen("name") }
    ActionMenuItem { text: qsTr("Number"); selected: menu.current === "number"; onTriggered: menu.chosen("number") }
    ActionMenuItem { text: qsTr("Address"); selected: menu.current === "address"; onTriggered: menu.chosen("address") }
    ActionMenuItem { text: qsTr("Number and name"); selected: menu.current === "numberName"; onTriggered: menu.chosen("numberName") }
    ActionMenuItem { text: qsTr("Number and address"); selected: menu.current === "numberAddress"; onTriggered: menu.chosen("numberAddress") }
    MenuSection {}
    ActionMenuItem { text: qsTr("No labels"); selected: menu.current === "none"; onTriggered: menu.chosen("none") }
}
