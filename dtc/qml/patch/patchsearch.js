/*
  DMX Total Control
  patchsearch.js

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

// What is typed in «Search» of the patch list.

/** $text as the search compares it: no case, no accents (as
 *  FxTools::searchFold) */
function fold(text) {
    return text.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "")
}

/** The words of $text, folded ([]: nothing typed) */
function words(text) {
    return fold(text).split(/\s+/).filter(w => w.length > 0)
}

/** Whether fixture $f (Core.patch.fixtures), whose kind is called $kind, has
 *  every word of $list (words()): in its name, manufacturer, model, mode or
 *  kind; its number (12, #12) or its address (101, in any universe); 2.101 is
 *  the fixture that has that channel, 2. every one of that universe. A number
 *  alone doesn't look in the mode («wash 2» isn't every wash of 22ch) */
function matches(f, list, kind) {
    const text = fold([f.name, f.manufacturer, f.model, kind].join(" "))
    const mode = fold(f.mode)
    return list.every(word => {
        const at = /^(\d+)\.(\d*)$/.exec(word)
        if (at)
            return f.universe + 1 === Number(at[1])
                   && (at[2] === "" || (Number(at[2]) >= f.address && Number(at[2]) < f.address + f.channels))
        if (/^#\d+$/.test(word))
            return f.number === Number(word.slice(1))
        if (text.indexOf(word) >= 0)
            return true
        return /^\d+$/.test(word) ? f.number === Number(word) || f.address === Number(word)
                                  : mode.indexOf(word) >= 0
    })
}
