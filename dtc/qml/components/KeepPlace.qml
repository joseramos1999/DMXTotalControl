/*
  DMX Total Control
  KeepPlace.qml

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
 * The rows of a ListView or a GridView, in place of its `model`: other rows
 * leave it where it was (a new model takes it to its top). By their count
 * (the rows read what they show by their index) a change that adds or takes
 * none leaves the rows themselves too: a field being typed in goes on.
 */
QtObject {
    /** The view */
    required property Item keeps
    required property var rows

    function show() {
        if (!keeps)
            return
        const y = keeps.contentY - keeps.originY
        keeps.model = rows
        keeps.forceLayout()
        // (what is above it is laid out on the way: only then it knows how
        // long it is)
        keeps.contentY = keeps.originY + y
        keeps.forceLayout()
        keeps.returnToBounds()
    }

    onRowsChanged: show()
    Component.onCompleted: show()
}
