/*
  DMX Total Control
  fxshapes.js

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

// (FX ola A) The shape of an FX by three named axes instead of its mode
// number, and the timing chips (components/FxShapePicker.qml,
// FxControls.qml). Plain functions, nothing of Qt: the backend test runs
// them. The mode (1..22, FXScene::modeValue) is still what is saved, so
// shows, macros and .dtcfx files never change.
//
// Each mode is a shape, a side of the base and a direction: the even mode
// of each pair (2, 4... 14, and 20) is its odd twin from the last fixture
// to the first (FXScene::modeReversed); a sine, a square or a triangle also
// starts there on the other side of the base, a bump or a pulse keeps its
// values. The saws have no such twin; their «around» side is the ramp
// through the base.

/** The shapes in the order of the picker (two rows of four: the smooth
 *  ones over their snap twins), and their modes by side: [first to last,
 *  last to first], 0 for none */
var shapes = [
    { key: "sine", modes: { around: [1, 2] } },
    { key: "bump", modes: { above: [3, 4], below: [5, 6] } },
    { key: "triangle", modes: { around: [19, 20] } },
    { key: "sawUp", modes: { above: [16, 0], below: [17, 0], around: [22, 0] } },
    { key: "square", modes: { around: [7, 8] } },
    { key: "pulse", modes: { above: [9, 10], below: [11, 12] } },
    { key: "invertedSquare", modes: { around: [13, 14] } },
    { key: "sawDown", modes: { above: [15, 0], below: [18, 0], around: [21, 0] } }
]

/** The sides of the base, in the order of the picker */
var sides = ["around", "above", "below"]

/** The highest mode */
var modeCount = 22

function shapeEntry(shape) {
    for (let i = 0; i < shapes.length; i++)
        if (shapes[i].key === shape)
            return shapes[i]
    return null
}

/** The keys of the shapes, in their order */
function shapeKeys() {
    return shapes.map(s => s.key)
}

/** The sides $shape has, in the order of the picker */
function sidesOf(shape) {
    const entry = shapeEntry(shape)
    return entry === null ? [] : sides.filter(side => entry.modes[side] !== undefined)
}

/** The mode of $shape on $side, from the last fixture to the first when
 *  $reversed; 0 when there is none */
function modeOf(shape, side, reversed) {
    const entry = shapeEntry(shape)
    if (entry === null || entry.modes[side] === undefined)
        return 0
    return entry.modes[side][reversed ? 1 : 0]
}

/** Whether $shape on $side also goes from the last fixture to the first */
function canReverse(shape, side) {
    return modeOf(shape, side, true) > 0
}

/** The axes of $mode: { shape, side, reversed }, or null for a number
 *  that is no mode */
function axesOf(mode) {
    for (let i = 0; i < shapes.length; i++)
        for (let k = 0; k < sides.length; k++) {
            const pair = shapes[i].modes[sides[k]]
            if (pair === undefined)
                continue
            for (let r = 0; r < 2; r++)
                if (pair[r] > 0 && pair[r] === mode)
                    return { shape: shapes[i].key, side: sides[k], reversed: r === 1 }
        }
    return null
}

/** The mode of $shape nearest to $side and $reversed: its own side when it
 *  has it (else its first one), the direction when it has it (else first
 *  to last). 0 for an unknown shape */
function pick(shape, side, reversed) {
    const own = sidesOf(shape)
    if (own.length === 0)
        return 0
    const s = own.indexOf(side) >= 0 ? side : own[0]
    return modeOf(shape, s, reversed && canReverse(shape, s))
}

/** Whether $mode goes from the last fixture to the first */
function isReversed(mode) {
    const axes = axesOf(mode)
    return axes !== null && axes.reversed
}

/** The same shape and side the other way, 0 when there is none */
function travelTwin(mode) {
    const axes = axesOf(mode)
    return axes === null ? 0 : modeOf(axes.shape, axes.side, !axes.reversed)
}

/** The snap shape of a smooth one and back, on the same side and in the
 *  same direction (sine and square, bump and pulse); 0 when there is none */
function snapSoftTwin(mode) {
    const axes = axesOf(mode)
    if (axes === null)
        return 0
    const twins = { sine: "square", square: "sine", bump: "pulse", pulse: "bump" }
    const other = twins[axes.shape]
    return other === undefined ? 0 : modeOf(other, axes.side, axes.reversed)
}

/*********************************************************************
 * Timing chips: one click fills the timing fields of the FX (wave, step,
 * grouping, groupSize, order; no pattern over the plan) and, for some, its
 * mode. Nothing else: the speed, the size, the phase, the wait, the
 * fixtures' own values and their shifts and delays stay. $fx is the layer as the controls show it
 * (FxTools::layerToMap, Programmer::fxOf: mode, panTilt, wave, step,
 * grouping, groupSize, order, plan, linkedOthers, mixed, partial)
 *********************************************************************/

/** The chips, in their order */
var chips = ["together", "wave", "oddEven", "threes", "chase", "random", "outsideIn", "insideOut", "backwards", "snapSoft"]

// (FXScene::Grouping and FXScene::Order)
var groupingOff = 0
var groupingEvery = 1
var groupingMirror = 4
var orderSelection = 0
var orderReversed = 1
var orderRandom = 2
var orderApart = 4

function field(fx, key, otherwise) {
    const value = fx ? fx[key] : undefined
    return value === undefined || value === null ? otherwise : value
}

/** Whether the fixtures shown don't share $key */
function mixed(fx, key) {
    return !!(fx && fx.mixed && fx.mixed[key])
}

/** A chip may change the mode only when the fixtures shown share it and
 *  are all the fixtures of the FX: it never makes a fixture's own mode.
 *  Nor on an FX linked to others: its timing goes to its link group, the
 *  mode to it alone, and the FX of the group would go apart (alone in its
 *  group, it has none to go apart from) */
function modeFree(fx) {
    return !field(fx, "panTilt", false) && !field(fx, "linkedOthers", false) && !mixed(fx, "mode") &&
           !field(fx, "partial", false)
}

/** Whether $fx, or some of the FX shown, goes by a pattern over the plan */
function planOn(fx) {
    return field(fx, "plan", 0) > 0 || mixed(fx, "plan")
}

/** Whether chip $key is offered: the ones of the mode and «Backwards»
 *  (a pan/tilt FX has its own) are not for pan/tilt */
function chipShown(key, fx) {
    if (chips.indexOf(key) < 0)
        return false
    return !(field(fx, "panTilt", false) && (key === "insideOut" || key === "backwards" || key === "snapSoft"))
}

/** What a click on chip $key sends (Programmer::setFx,
 *  EffectEditor::setFxLayer): the fields it sets, the mode only for the
 *  chips that change it (always to another one); null when it can't */
function chipChanges(key, fx) {
    if (!chipShown(key, fx))
        return null
    const mode = field(fx, "mode", 1)
    const order = field(fx, "order", orderSelection)
    const step = field(fx, "step", 0)
    // (a pattern over the plan goes: it is instead of the timing)
    const planOff = planOn(fx) ? { plan: 0 } : {}
    // (a random order goes back to the selection, but in «Random»)
    const ordered = Object.assign(order === orderRandom || order === orderApart ? { order: orderSelection } : {}, planOff)
    // from the outside in or back: a step stays a step (all of them), else a wave
    const mirrored = Object.assign({ grouping: groupingMirror, groupSize: 2 },
                                   step !== 0 ? { step: -1, wave: 0 } : { wave: -1, step: 0 }, ordered)
    switch (key) {
    case "together":
        return Object.assign({ wave: 0, step: 0, grouping: groupingOff }, planOff)
    case "wave":
        return Object.assign({ wave: -1, step: 0, grouping: groupingOff }, ordered)
    case "oddEven":
        return Object.assign({ wave: 2, step: 0, grouping: groupingOff }, ordered)
    case "threes":
        return Object.assign({ wave: -1, step: 0, grouping: groupingEvery, groupSize: 3 }, ordered)
    case "chase":
        return Object.assign({ step: -1, wave: 0, grouping: groupingOff }, ordered)
    case "random":
        return Object.assign({ step: -1, wave: 0, grouping: groupingOff, order: orderRandom }, planOff)
    case "outsideIn":
        // the shape from the first to the last: the ends lead
        if (field(fx, "panTilt", false) || !isReversed(mode))
            return mirrored
        return modeFree(fx) ? Object.assign(mirrored, { mode: travelTwin(mode) }) : null
    case "insideOut":
        // the shape from the last to the first: the centre leads
        if (isReversed(mode))
            return mirrored
        return modeFree(fx) && travelTwin(mode) > 0 ? Object.assign(mirrored, { mode: travelTwin(mode) }) : null
    case "backwards":
        // (over FX that don't share what turns them round, each one would
        // not turn: some by the order, some by the mode)
        if (mixed(fx, "grouping"))
            return null
        // from the outside in, the order changes nothing: in and out swap
        if (field(fx, "grouping", groupingOff) === groupingMirror)
            return modeFree(fx) && travelTwin(mode) > 0 ? { mode: travelTwin(mode) } : null
        if (mixed(fx, "order"))
            return null
        if (order === orderSelection || order === orderReversed)
            return { order: order === orderSelection ? orderReversed : orderSelection }
        return null
    case "snapSoft":
        return modeFree(fx) && snapSoftTwin(mode) > 0 ? { mode: snapSoftTwin(mode) } : null
    }
    return null
}

/** Why chip $key is off on $fx (chipChanges null), "" when it is on or
 *  not offered: "partial" (not all the fixtures of the FX selected),
 *  "mixed" (they don't share the shape), "linked" (an FX linked to
 *  others), "noTwin"
 *  (the shape has no such other version), "order" (a random order or by
 *  number has no other way round), "mixedTiming" (FX that don't share
 *  their grouping or their order) */
function chipBlocked(key, fx) {
    if (!chipShown(key, fx) || chipChanges(key, fx) !== null)
        return ""
    const mode = field(fx, "mode", 1)
    // (the shape would change: whom it would change for)
    const shapeBlocked = field(fx, "linkedOthers", false) ? "linked" : mixed(fx, "mode") ? "mixed" : "partial"
    switch (key) {
    case "outsideIn":
        return shapeBlocked
    case "insideOut":
        return travelTwin(mode) > 0 ? shapeBlocked : "noTwin"
    case "snapSoft":
        return snapSoftTwin(mode) > 0 ? shapeBlocked : "noTwin"
    case "backwards":
        if (mixed(fx, "grouping"))
            return "mixedTiming"
        if (field(fx, "grouping", groupingOff) === groupingMirror)
            return travelTwin(mode) > 0 ? shapeBlocked : "noTwin"
        return mixed(fx, "order") ? "mixedTiming" : "order"
    }
    return ""
}

/** Whether $fx already is what chip $key makes (a click would change
 *  nothing). «Backwards» and «Snap / soft» always swap something: never.
 *  From the outside in or back: not when the fixtures shown go different
 *  ways */
function chipOn(key, fx) {
    if ((key === "outsideIn" || key === "insideOut") && !field(fx, "panTilt", false) && mixed(fx, "mode"))
        return false
    const target = chipChanges(key, fx)
    if (target === null)
        return false
    const defaults = { mode: 1, wave: 0, step: 0, grouping: groupingOff, groupSize: 2, order: orderSelection }
    for (const k in target)
        if (mixed(fx, k) || field(fx, k, defaults[k]) !== target[k])
            return false
    return true
}
