/*
  DMX Total Control
  AppScrollView.qml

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

/**
 * A page or a text that scrolls down, with the bar of the program beside it.
 */
ScrollView {
    id: view

    rightPadding: bar.width
    ScrollBar.vertical: AppScrollBar {
        id: bar
        parent: view
        x: view.width - width
        y: view.topPadding
        height: view.availableHeight
    }
}
