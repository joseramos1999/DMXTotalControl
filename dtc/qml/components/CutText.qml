/*
  DMX Total Control
  CutText.qml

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

/** A line of text, cut when it doesn't fit: whole in a tip, with the mouse over it */
Text {
    id: cut

    /** (a MouseArea on top of it that takes the hover has to say it) */
    property bool over: hover.hovered

    elide: Text.ElideRight
    HoverHandler { id: hover }
    ToolTip.text: text
    ToolTip.visible: over && truncated
    ToolTip.delay: 500
}
