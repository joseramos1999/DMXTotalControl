/*
  DMX Total Control
  planpick.js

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

// «Programar» ola 2: picking fixtures on the stage plan (StagePlan.qml, the
// pages of «Programar» and the Patch). What a pick makes of a selection, the
// way a rubber band was drawn, the fixture near a tap, the label under a
// fixture. Plain functions (the backend test runs them); the order of the
// rows and columns of the plan is worked out in C++ (PlanOrder), one copy
// for every tool

/** How far from the centre of a fixture a tap that missed every fixture
 *  still picks it (px): a target of 44 px for a finger */
var nearRadius = 22

/** $selection (ids, in their order) once $ids are picked with $mode:
 *  "replace" (only them, in their order), "add" (the ones not in it yet,
 *  after it), "remove" (out of it) or "toggle" (each one in it goes, each
 *  one that isn't is added) */
function apply(selection, ids, mode) {
    const list = Array.from(selection || [])
    const picked = Array.from(ids || [])
    if (mode === "replace") {
        let out = []
        for (const id of picked)
            if (out.indexOf(id) < 0)
                out.push(id)
        return out
    }
    if (mode === "remove")
        return list.filter(id => picked.indexOf(id) < 0)
    if (mode === "toggle") {
        let out = list.filter(id => picked.indexOf(id) < 0)
        for (const id of picked)
            if (list.indexOf(id) < 0 && out.indexOf(id) < 0)
                out.push(id)
        return out
    }
    // "add"
    let out = list
    for (const id of picked)
        if (out.indexOf(id) < 0)
            out.push(id)
    return out
}

/** The mode of a pick: the keys held ($modifiers: Qt.ControlModifier 0x04000000,
 *  Qt.ShiftModifier 0x02000000, Qt.AltModifier 0x08000000), «Sumar» or
 *  «Quitar» ($pickMode "add", "remove" or ""), and whether it is a click on
 *  one fixture ($click) or a gesture (a rubber band, a lasso, a stroke, a
 *  type of the legend). Alt or «Quitar»: out. Ctrl, Shift or «Sumar»: a
 *  click adds the fixture or takes it out, a gesture adds. Else only them */
function modeOf(modifiers, pickMode, click) {
    if ((modifiers & 0x08000000) !== 0 || pickMode === "remove")
        return "remove"
    if ((modifiers & (0x04000000 | 0x02000000)) !== 0 || pickMode === "add")
        return click ? "toggle" : "add"
    return "replace"
}

/** The way a rubber band was drawn, $dx and $dy from where it started (px):
 *  { columns, leftFirst, backFirst }. The way across gives the order in a
 *  row (to the right: left to right), the way up or down the order of the
 *  rows (down, from the back towards the audience: the back row first). By
 *  columns only when drawn clearly up or down (twice as far as across):
 *  a square band never flips by chance */
function sense(dx, dy) {
    return { columns: Math.abs(dy) > 2 * Math.abs(dx), leftFirst: dx >= 0, backFirst: dy >= 0 }
}

/** The id of the point of $points ([{ id, x, y }]) nearest to $x, $y within
 *  $radius (px; the first one of two as near); -1 when none is */
function nearest(points, x, y, radius) {
    let best = -1
    let bestDistance = radius * radius
    for (const p of points || []) {
        const d = (p.x - x) * (p.x - x) + (p.y - y) * (p.y - y)
        if (d <= bestDistance && (best < 0 || d < bestDistance)) {
            best = p.id
            bestDistance = d
        }
    }
    return best
}

/** The points every $step px along the segment from $x0, $y0 to $x1, $y1,
 *  its end included (its start not: it was the end of the one before) */
function along(x0, y0, x1, y1, step) {
    const length = Math.sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0))
    const count = Math.max(1, Math.ceil(length / Math.max(1, step)))
    let points = []
    for (let i = 1; i <= count; i++)
        points.push({ x: x0 + (x1 - x0) * i / count, y: y0 + (y1 - y0) * i / count })
    return points
}

/** What the plan says under $fixture ({ name, number, universe (from 0),
 *  address (from 1) }) with $labels: "name", "number", "address" (universe
 *  . address), "numberName", "numberAddress" or "none" (""). A fixture
 *  without a number shows the rest alone */
function label(fixture, labels) {
    if (!fixture || labels === "none")
        return ""
    const number = fixture.number > 0 ? String(fixture.number) : ""
    const address = (fixture.universe + 1) + "." + fixture.address
    switch (labels) {
    case "number": return number
    case "address": return address
    case "numberName": return number.length > 0 ? number + " · " + fixture.name : fixture.name
    case "numberAddress": return number.length > 0 ? number + " · " + address : address
    default: return fixture.name
    }
}
