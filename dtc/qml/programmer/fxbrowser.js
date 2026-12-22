/*
  DMX Total Control
  fxbrowser.js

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

// (FX ola B) What the macro browser of Programar › FX shows
// (programmer/FxMacroBrowser.qml): the macros of a category chip that match
// the search, by group, and how many columns of tiles fit. Plain functions,
// nothing of Qt and no texts (the backend test runs them; the names are the
// QML's). The macros are the entries of Core.fxMacros (macros, showMacros),
// the search is folded by Core.fxMacros.searchKey (no case, no accents).

/** The category chips, in their order */
var chips = ["all", "favourites", "position", "intensity", "colour", "beam", "any", "plan", "user", "show"]

/** The groups «all» shows, in their order */
var kinds = ["position", "intensity", "colour", "beam", "any", "plan", "user", "show"]

/** Whether macro $m matches $query (folded): its name holds it */
function matches(m, query) {
    return query.length === 0 || String(m.search || "").indexOf(query) >= 0
}

/** What chip $chip shows of $macros (the factory and the user's), $shown
 *  (the FX scenes of the show) and $favourites (ids, in their order) that
 *  match $query: [{ key, items }]. «all»: a group by kind, the empty ones
 *  left out; another chip: its group, even empty. The favourites in their
 *  order, an id that is no macro left out */
function groups(chip, macros, shown, favourites, query) {
    if (chip === "favourites") {
        let byId = {}
        for (let i = 0; i < macros.length; i++)
            byId[macros[i].id] = macros[i]
        let items = []
        for (let i = 0; i < favourites.length; i++) {
            const m = byId[favourites[i]]
            if (m !== undefined && matches(m, query))
                items.push(m)
        }
        return [{ key: chip, items: items }]
    }
    if (chip !== "all" && kinds.indexOf(chip) < 0)
        return []
    const keys = chip === "all" ? kinds : [chip]
    let list = []
    for (let k = 0; k < keys.length; k++) {
        const from = keys[k] === "show" ? Array.from(shown) : Array.from(macros).filter(m => m.category === keys[k])
        const items = from.filter(m => matches(m, query))
        if (chip !== "all" || items.length > 0)
            list.push({ key: keys[k], items: items })
    }
    return list
}

/** How many macros $list (groups()) holds */
function count(list) {
    let n = 0
    for (let i = 0; i < list.length; i++)
        n += list[i].items.length
    return n
}

/** Why groups() shows nothing: "" (it shows some), "search" (nothing
 *  matches), "favourites", "user" (none yet), "show" (no FX scenes) */
function emptyReason(chip, list, query) {
    if (count(list) > 0)
        return ""
    if (query.length > 0)
        return "search"
    return chip === "favourites" || chip === "user" || chip === "show" ? chip : "none"
}

/** How many tiles at least $least wide fit in $width, $spacing apart (one
 *  at least) */
function columns(width, least, spacing) {
    return Math.max(1, Math.floor((width + spacing) / (least + spacing)))
}

/** $name as a file name: no character Windows refuses, 100 at most;
 *  $fallback when nothing is left */
function fileName(name, fallback) {
    const clean = String(name).replace(/[\x00-\x1f\x7f]/g, " ").replace(/[\\/:*?"<>|]/g, "-").replace(/\s+/g, " ")
                              .trim().slice(0, 100).replace(/[\uD800-\uDBFF]$/, "").trim().replace(/[. ]+$/, "")
    return clean.length > 0 ? clean : fallback
}
