/*
  DMX Total Control
  Theme.qml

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

pragma Singleton
import QtQuick
import DMXTotalControl.Backend

QtObject {
    id: theme

    /** The theme of Options: "dark", "light", "contrast" or "night" */
    readonly property string name: Core.settings.theme
    readonly property var palette: palettes[name] || palettes.dark

    // The colours of each theme. The remote control has the same ones
    // (dtc/remote/remote.css)
    readonly property var palettes: ({
        // a low glare palette for dark venues
        dark: {
            dark: true,
            background: "#0e1014", surface: "#161920", surfaceRaised: "#1d212a", surfaceHover: "#252a35",
            border: "#2b303c", borderStrong: "#3a4150",
            text: "#e7e9ef", textDim: "#a3aaba", textFaint: "#848997",
            accent: "#3d8bfd", accentText: "#ffffff", danger: "#e5484d", success: "#30a46c", warning: "#f5a524",
            learn: "#ae3ec9", learnText: "#d68ee8",
            knob: "#d9dce3", knobBorder: "#ffffff", shadow: "#60000000", scrim: "#70000000",
            plan: "#0b0d12", planGrid: "#12151b", planLine: "#262c38", dialogShade: "#28282a",
            categoryLevel: 1.0
        },
        // offices, rehearsals by day, outdoors
        light: {
            dark: false,
            background: "#eceef2", surface: "#ffffff", surfaceRaised: "#f3f4f7", surfaceHover: "#e4e7ed",
            border: "#d2d7e0", borderStrong: "#b2b9c7",
            text: "#171b23", textDim: "#4b5364", textFaint: "#5b6171",
            accent: "#1a62cc", accentText: "#ffffff", danger: "#c32929", success: "#167546", warning: "#965700",
            learn: "#9c36b5", learnText: "#7b2a91",
            knob: "#ffffff", knobBorder: "#7d8598", shadow: "#30000000", scrim: "#66000000",
            plan: "#f6f7f9", planGrid: "#fafbfc", planLine: "#cfd5df", dialogShade: "#28282a",
            categoryLevel: 1.0
        },
        // pure black and white, marked edges: low vision, a lot of light around
        contrast: {
            dark: true,
            background: "#000000", surface: "#000000", surfaceRaised: "#101010", surfaceHover: "#2a2a2a",
            border: "#ffffff", borderStrong: "#ffffff",
            text: "#ffffff", textDim: "#f0f0f0", textFaint: "#c8c8c8",
            accent: "#ffd400", accentText: "#000000", danger: "#ff5c5c", success: "#4ade80", warning: "#ff9f1a",
            learn: "#ff6bff", learnText: "#ff9cff",
            knob: "#ffffff", knobBorder: "#ffd400", shadow: "#a0000000", scrim: "#b0000000",
            plan: "#000000", planGrid: "#0c0c0c", planLine: "#808080", dialogShade: "#000000",
            categoryLevel: 1.0,
            // the text on a colour: the one of the two that reads best
            textOnLight: "#000000", textOnDark: "#ffffff"
        },
        // very dark and red: a dark booth, without dazzling or losing the night sight
        night: {
            dark: true,
            background: "#050202", surface: "#0b0505", surfaceRaised: "#120808", surfaceHover: "#1b0b0b",
            border: "#271111", borderStrong: "#3b1818",
            text: "#e78075", textDim: "#c4726a", textFaint: "#ab6b64",
            accent: "#d84a3d", accentText: "#1a0505", danger: "#ff3b2f", success: "#b4652a", warning: "#d9822b",
            learn: "#a3315f", learnText: "#c4507e",
            knob: "#8a2c22", knobBorder: "#b8392c", shadow: "#a0000000", scrim: "#a0000000",
            plan: "#030101", planGrid: "#0a0404", planLine: "#2a1010", dialogShade: "#000000",
            categoryLevel: 0.45,
            textOnLight: "#1a0505", textOnDark: "#e0a59c"
        }
    })

    /** A dark theme (dark, contrast, night): for the few things drawn on it */
    readonly property bool isDark: palette.dark

    // Surfaces
    readonly property color background: palette.background
    readonly property color surface: palette.surface
    readonly property color surfaceRaised: palette.surfaceRaised
    readonly property color surfaceHover: palette.surfaceHover
    readonly property color border: palette.border
    readonly property color borderStrong: palette.borderStrong

    readonly property color text: palette.text
    readonly property color textDim: palette.textDim
    readonly property color textFaint: palette.textFaint

    readonly property color accent: palette.accent
    readonly property color accentText: palette.accentText
    /** The accent behind text (a chip, a selected fixture, a switch on): as
     *  dark as accentText needs to read on it */
    readonly property color accentFill: fill(accent)
    readonly property color danger: palette.danger
    readonly property color success: palette.success
    readonly property color warning: palette.warning

    /** Learn mode of the mappings, and what can be mapped */
    readonly property color learn: palette.learn
    readonly property color learnText: palette.learnText
    /** The handles of the faders and sliders (knobBorder: one being dragged, its bright edge) */
    readonly property color knob: palette.knob
    readonly property color knobBorder: palette.knobBorder
    readonly property color shadow: palette.shadow
    /** What covers the page behind a dialog, or a disabled area */
    readonly property color scrim: palette.scrim
    /** The 2D plan of the patch and the programmer */
    readonly property color plan: palette.plan
    readonly property color planGrid: palette.planGrid
    readonly property color planLine: palette.planLine
    /** What dims the page behind a dialog (the controls use it at 50 %): no grey veil on black or at night */
    readonly property color dialogShade: palette.dialogShade

    /** A colour that means a kind of thing (a scene type, a group): dimmed in the night theme */
    function category(c) {
        const level = palette.categoryLevel
        if (level >= 1.0)
            return c
        const k = Qt.color(c)
        return Qt.rgba(k.r * level, k.g * level, k.b * level, k.a)
    }

    /** The colours of the controls of the SHOW screen (buttons, faders,
     *  dials), as they show: bright and far apart. The shows keep the ones
     *  of the first palette (these keys, also the defaults in C++ and on the
     *  phone): each one shows as its bright one. So do the colours of the
     *  groups, that the controls built from a group take, each its own
     *  (apart in a row of them). The same in remote.js */
    readonly property var showColours: ({
        "#e5484d": "#ff2b2b",   // red
        "#f76707": "#ff8a00",   // orange
        "#f5a524": "#ffe500",   // yellow
        "#30a46c": "#2ee05a",   // green
        "#17a2b8": "#00d9ff",   // cyan
        "#3d8bfd": "#2f6bff",   // blue
        "#ae3ec9": "#b02cff",   // violet
        "#d6336c": "#ff3d9e",   // pink
        "#e7e9ef": "#ffffff",   // white
        "#5d6475": "#6f7789",   // grey
        // (the other colours of the groups)
        "#f59f00": "#ffc400",   // amber
        "#2fb344": "#2ee05a",   // green
        "#d63939": "#ff2b2b",   // red
        "#74b816": "#b5e61d"    // lime
    })
    /** The colours to choose for a control of the SHOW screen, in the order of the spectrum (the saved ones) */
    readonly property var showSwatches: ["#e5484d", "#f76707", "#f5a524", "#30a46c", "#17a2b8",
                                         "#3d8bfd", "#ae3ec9", "#d6336c", "#e7e9ef", "#5d6475"]
    /** A colour chosen for a control of the SHOW screen as it shows: the bright one of its swatch, any other as it is */
    function showColour(c) {
        const bright = showColours[Qt.color(c).toString().toLowerCase()]
        return bright !== undefined ? bright : c
    }

    /** A colour between a and b (t from 0, a, to 1, b): the shades between two tokens */
    function mix(a, b, t) {
        const x = Qt.color(a), y = Qt.color(b)
        return Qt.rgba(x.r + (y.r - x.r) * t, x.g + (y.g - x.g) * t, x.b + (y.b - x.b) * t, x.a + (y.a - x.a) * t)
    }

    readonly property int radius: 8
    readonly property int radiusSmall: 5
    readonly property int spacing: 8
    readonly property int padding: 12

    readonly property int fontSmall: 11
    readonly property int fontNormal: 13
    readonly property int fontLarge: 16
    readonly property int fontTitle: 20

    readonly property string fontFamily: "Segoe UI"
    readonly property string monoFamily: monoLoader.name
    readonly property string iconFamily: iconLoader.name

    readonly property FontLoader iconLoader: FontLoader { source: "qrc:/FontAwesome7-Free-Solid-900.otf" }
    readonly property FontLoader monoLoader: FontLoader { source: "qrc:/RobotoMono-Regular.ttf" }

    // FontAwesome 7 solid glyphs
    readonly property string iconBolt: ""
    readonly property string iconCheck: ""
    readonly property string iconCircle: ""
    readonly property string iconEraser: ""
    readonly property string iconFile: ""
    readonly property string iconSave: ""
    readonly property string iconOpen: ""
    readonly property string iconGear: ""
    readonly property string iconGrip: ""
    readonly property string iconLayers: ""
    readonly property string iconLight: ""
    readonly property string iconList: ""
    readonly property string iconSearch: ""
    readonly property string iconPalette: ""
    readonly property string iconPen: ""
    readonly property string iconPlay: ""
    readonly property string iconPlug: ""
    readonly property string iconPlus: "+"
    readonly property string iconMinus: "\uf068"
    readonly property string iconPower: ""
    readonly property string iconRefresh: ""
    readonly property string iconSliders: ""
    readonly property string iconStop: ""
    readonly property string iconGrid: ""
    readonly property string iconTrash: ""
    readonly property string iconMove: ""
    readonly property string iconClose: ""
    readonly property string iconSelect: ""
    readonly property string iconNetwork: ""
    readonly property string iconRecord: ""
    readonly property string iconPause: ""
    readonly property string iconLock: "\uf023"
    readonly property string iconUnlock: "\uf09c"
    readonly property string iconExpand: "\uf065"
    readonly property string iconWindow: "\uf2d2"
    readonly property string iconCompress: "\uf066"
    readonly property string iconDownload: "\uf019"
    readonly property string iconImport: "\uf56f"
    readonly property string iconSaveAs: "\uf56e"
    readonly property string iconFolder: "\uf07b"
    readonly property string iconFolderOpen: "\uf07c"
    readonly property string iconFolderPlus: "\uf65e"
    readonly property string iconLink: "\uf0c1"
    readonly property string iconCopy: "\uf0c5"
    readonly property string iconQrcode: "\uf029"
    readonly property string iconStar: "\uf005"
    readonly property string iconWand: "\uf72b"
    readonly property string iconTarget: "\uf05b"
    readonly property string iconTable: "\uf00a"
    readonly property string iconMatrix: "\uf43c"
    readonly property string iconLasso: "\uf5ee"
    // (DMX Total Control, \u00abProgramar\u00bb ola 2: the rubber band, a stroke
    // across the fixtures, the labels under them)
    readonly property string iconBand: "\uf5cb"
    readonly property string iconStroke: "\uf4d7"
    readonly property string iconTag: "\uf02b"
    readonly property string iconRotate: "\uf2f9"
    readonly property string iconAlign: "\uf036"
    readonly property string iconRuler: "\uf546"
    readonly property string iconZoomIn: "\uf00e"
    readonly property string iconZoomOut: "\uf010"
    readonly property string iconEye: "\uf06e"
    /** (the 3D visualizer) */
    readonly property string iconCube: "\uf1b2"
    readonly property string iconShapes: "\uf61f"
    readonly property string iconChevronRight: "\uf054"
    readonly property string iconChevronDown: "\uf078"
    readonly property string iconChevronLeft: "\uf053"
    readonly property string iconChevronUp: "\uf077"
    readonly property string iconLocate: "\uf601"
    readonly property string iconSun: "\uf185"
    readonly property string iconCloud: "\uf0c2"
    readonly property string iconKeyboard: "\uf11c"
    readonly property string iconTerminal: "\uf120"
    readonly property string iconLightbulb: "\uf0eb"
    readonly property string iconStepForward: "\uf051"
    readonly property string iconStepBackward: "\uf048"
    // arrow-rotate-left and arrow-rotate-right
    readonly property string iconUndo: "\uf0e2"
    readonly property string iconRedo: "\uf01e"
    // paste (a clipboard) and scissors. Copy is a word: iconCopy is Duplicate
    readonly property string iconPaste: "\uf0ea"
    readonly property string iconCut: "\uf0c4"
    readonly property string iconClock: "\uf017"
    readonly property string iconWarning: "\uf071"
    // the kinds of fixture on the stage plan (with crosshairs, sun, bolt,
    // lightbulb, wand, cloud, star and circle of the others)
    readonly property string iconSatelliteDish: "\uf7c0"
    readonly property string iconGripLines: "\uf7a4"
    // (six dots: the lamps of a blinder)
    readonly property string iconGripDots: "\uf58d"
    readonly property string iconSmog: "\uf75f"
    readonly property string iconWind: "\uf72e"
    readonly property string iconFire: "\uf06d"
    readonly property string iconBurst: "\ue4dc"
    readonly property string iconSoap: "\ue06e"
    readonly property string iconSnowflake: "\uf2dc"
    readonly property string iconFan: "\uf863"
    readonly property string iconAsterisk: "\uf069"
    // (the show mode of the top bar: a shield)
    readonly property string iconShield: "\uf3ed"
    // (the show stop: a hand)
    readonly property string iconHand: "\uf256"
    // (the fade to black: a moon)
    readonly property string iconMoon: "\uf186"
    // (protected from the grand master: an anchor, the master doesn't pull it down)
    readonly property string iconAnchor: "\uf13d"
    // (the priority of a scene: bars from the highest, arrow-up-wide-short)
    readonly property string iconPriority: "\uf161"
    // (Parte 2 \u00b7 6: \u00abRevisar\u00bb, the check of the setup: clipboard-check)
    readonly property string iconClipboardCheck: "\uf46c"
    // (\u00abOcultar por ahora\u00bb: eye-slash)
    readonly property string iconEyeSlash: "\uf070"
    // (Parte 2 \u00b7 5: \u00abEstado del directo\u00bb, the health pilot: heart-pulse)
    readonly property string iconHeartPulse: "\uf21e"
    // (the page Monitor: chart-line)
    readonly property string iconChart: "\uf201"

    /** The names of a list of Core.safety (firing, waiting), one after the other */
    function effectNames(list) {
        return list.map(f => f.name).join(", ")
    }
    /** $s seconds as m:ss, "" below 0 (Core.safety.disarmIn: never) */
    function disarmClock(s) {
        return s < 0 ? "" : Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0")
    }
    /** A label before its text ("Update: Merge…"), with the colon of each
     *  language (French: a non-breaking space before it); an empty label
     *  gives the text alone (a tooltip that names its button only when the
     *  button shows no text) */
    function labelled(label, text) {
        return label.length > 0 ? qsTr("%1: %2").arg(label).arg(text) : text
    }

    /** The glyph of a kind of fixture (Core.patch.fixtureKinds): each kind its own */
    function kindIcon(kind) {
        switch (kind) {
        case "movinghead": return iconTarget
        case "scanner": return iconSatelliteDish
        case "wash": return iconSun
        case "ledbar": return iconGripLines
        case "strobe": return iconBolt
        case "blinder": return iconGripDots
        case "dimmer": return iconLight
        case "laser": return iconWand
        case "smoke": return iconCloud
        case "hazer": return iconSmog
        case "co2": return iconWind
        case "flame": return iconFire
        case "spark": return iconStar
        case "confetti": return iconBurst
        case "bubbles": return iconSoap
        case "snow": return iconSnowflake
        case "fan": return iconFan
        case "effect": return iconAsterisk
        case "other": return iconCircle
        default: return iconCircle
        }
    }
    /** The name of a kind of fixture */
    function kindName(kind) {
        switch (kind) {
        case "movinghead": return qsTr("Moving head")
        case "scanner": return qsTr("Scanner")
        case "wash": return qsTr("Wash / PAR")
        case "ledbar": return qsTr("LED bar")
        case "strobe": return qsTr("Strobe")
        case "blinder": return qsTr("Blinder")
        case "dimmer": return qsTr("Dimmer / conventional")
        case "laser": return qsTr("Laser")
        case "smoke": return qsTr("Smoke")
        case "hazer": return qsTr("Hazer")
        case "co2": return qsTr("CO2 jet")
        case "flame": return qsTr("Flame")
        case "spark": return qsTr("Cold spark")
        case "confetti": return qsTr("Confetti")
        case "bubbles": return qsTr("Bubbles")
        case "snow": return qsTr("Snow")
        case "fan": return qsTr("Fan")
        case "effect": return qsTr("Effect")
        case "other": return qsTr("Other")
        default: return qsTr("Other")
        }
    }

    /** The colours of the fixture types of the show on the stage plan (their
     *  glyph, the edge of their body, the legend), in the order of the types
     *  (Core.patch.fixtureTypes): the first ones the most apart. Each one
     *  reads on the body of a fixture (3:1) in every theme: a light theme
     *  has darker ones; at night, dimmed, they are lifted to 3:1 */
    readonly property var fixtureTypeColors: isDark
        ? ["#f5a524", "#4dabf7", "#ff6b6b", "#51cf66", "#cc5de8", "#ffd43b",
           "#22b8cf", "#ff922b", "#f06595", "#94d82d", "#9775fa", "#20c997"]
        : ["#b35c00", "#1c7ed6", "#e03131", "#2b8a3e", "#9c36b5", "#8f7400",
           "#0c8599", "#d9480f", "#c2255c", "#5c940d", "#6741d9", "#087f5b"]
    /** The colour of fixture type $index (its colorIndex) on the plan: dimmed
     *  at night, as the categories, but never below 3:1 on the body of a
     *  fixture (the same hue, lighter) */
    function fixtureTypeColor(index) {
        if (index === undefined || index < 0)
            return textDim
        let c = category(fixtureTypeColors[index % fixtureTypeColors.length])
        for (let i = 0; i < 40 && contrast(c, surfaceRaised) < 3; i++)
            c = Qt.lighter(c, 1.06)
        return c
    }
    readonly property string iconArrowsH: ""
    readonly property string iconArrowsV: ""

    /** Pick black or white text for a given background */
    function textOn(bg) {
        let c = Qt.color(bg)
        // high contrast and night: of their two text colours, the one with
        // the most contrast (WCAG): black on the yellow, no white glare at night
        if (palette.textOnLight !== undefined) {
            const l = luminance(c)
            const dark = luminance(Qt.color(palette.textOnLight))
            const light = luminance(Qt.color(palette.textOnDark))
            return (l + 0.05) / (dark + 0.05) >= (light + 0.05) / (l + 0.05) ? palette.textOnLight : palette.textOnDark
        }
        // white while it reads (4.5, WCAG), else the one that reads best
        const l = luminance(c)
        const onWhite = 1.05 / (l + 0.05), onBlack = (l + 0.05) / (luminance(Qt.color("#111111")) + 0.05)
        return onWhite >= 4.5 || onWhite >= onBlack ? "#ffffff" : "#111111"
    }

    /** A colour to fill behind text (a lit button, a scene playing): itself,
     *  or just as much darker as white text needs to read on it (4.5); light
     *  colours (yellow, white) keep their dark text and stay as they are */
    function fill(c) {
        let col = Qt.color(c)
        // the dark text (high contrast and night: theirs) where it reads, else
        // the light one, on the colour made darker until it does
        const dark = Qt.color(palette.textOnLight !== undefined ? palette.textOnLight : "#111111")
        const light = Qt.color(palette.textOnDark !== undefined ? palette.textOnDark : "#ffffff")
        if (contrast(dark, col) >= (palette.textOnLight !== undefined ? 4.5 : 7))
            return col
        for (let i = 0; i < 60 && contrast(light, col) < 4.5; i++)
            col = Qt.darker(col, 1.03)
        return col
    }

    /** The text colour over a background that varies (a level): the normal text while it reads */
    function textOver(bg) {
        return readableOn(text, bg)
    }

    /** Text of colour $c over $bg: itself while it reads (4.5, WCAG), else the text colour that does */
    function readableOn(c, bg) {
        return contrast(c, bg) >= 4.5 ? c : textOn(bg)
    }

    /** A colour for text or thin lines on a background: itself, or towards the text colour where it doesn't read (yellow on a light theme) */
    function readable(c, bg) {
        return contrast(c, bg === undefined ? surface : bg) >= 3.2 ? c : mix(c, text, 0.55)
    }

    /** Text over a dark spot (a shadow, a scrim, a dark tint): white, without glare at night */
    readonly property color textOnShade: textOn("#000000")

    /** How bright the colours of the lights show (swatches, wheels, colour
     *  bars): dimmed in the night theme, as the categories */
    readonly property real lightLevel: palette.categoryLevel

    /** A number typed in a field, with a point or a comma whatever the
     *  language, without its unit ("2,5 s", "1.5 m"); $fallback if none */
    function parseNumber(text, fallback) {
        // (of several separators, "1,200.5", the last one is the decimal one)
        const n = parseFloat(String(text).replace(/[^0-9.,-]/g, "").replace(/[.,](?=.*[.,])/g, "").replace(",", "."))
        return isNaN(n) ? fallback : n
    }

    /** The contrast ratio of two colours (WCAG): 1 the same, 21 black on white */
    function contrast(a, b) {
        const x = luminance(Qt.color(a)), y = luminance(Qt.color(b))
        return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05)
    }

    /** An edge for a colour that doesn't stand out from the background (a white swatch on a light theme) */
    function edgeFor(c, bg) {
        return contrast(c, bg === undefined ? surface : bg) < 1.6 ? borderStrong : "transparent"
    }

    /** The edge of a handle, where it doesn't stand out (light theme) */
    readonly property color knobEdge: contrast(knob, surface) < 1.6 ? knobBorder : "transparent"

    /** The relative luminance of a colour (WCAG) */
    function luminance(c) {
        const lin = (v) => v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4)
        return 0.2126 * lin(c.r) + 0.7152 * lin(c.g) + 0.0722 * lin(c.b)
    }

    /** The figures of the pan/tilt FX, in the order of the engine */
    readonly property var fxFigureNames: [qsTr("Circle"), qsTr("Eight"), qsTr("Square"), qsTr("Triangle"),
                                          qsTr("Diamond"), qsTr("Pan line"), qsTr("Tilt line"), qsTr("Diagonal"),
                                          qsTr("Leaf"), qsTr("Lissajous"), qsTr("Ballyhoo"), qsTr("Cross")]

    /** The effects a copy of the programming leaves as they are (Core.clone) */
    function notCopied(count) {
        return qsTr("%n Move FX, Curve FX or Colour FX with them stay as they are: add the fixtures there by hand", "", count)
    }
    /** What the programming loses on other fixtures ($lost of Core.clone); empty: nothing */
    function lostText(lost) {
        if (lost.length === 0)
            return ""
        const names = lost.map(t => t.startsWith("FX: ") ? "FX · " + fxParamLabel(t.slice(4), "") : t)
        return qsTr("They have nothing like it: %1").arg(names.slice(0, 8).join(", ")
                    + (names.length > 8 ? " +" + (names.length - 8) : ""))
    }
    /** How many scenes and cuelists $plan (of Core.clone) changes */
    function willChange(plan) {
        return qsTr("%n scene(s) or cuelist(s) will change.", "", plan.scenes + plan.cuelists)
    }
    /** The name of an FX parameter: its own for the common ones, else the channel name */
    function fxParamLabel(key, name) {
        switch (key) {
        case "pantilt": return qsTr("Pan / tilt")
        case "pan": return qsTr("Pan")
        case "tilt": return qsTr("Tilt")
        case "dimmer": return qsTr("Dimmer")
        case "red": return qsTr("Red")
        case "green": return qsTr("Green")
        case "blue": return qsTr("Blue")
        case "white": return qsTr("White")
        case "amber": return qsTr("Amber")
        case "uv": return qsTr("UV")
        case "cyan": return qsTr("Cyan")
        case "magenta": return qsTr("Magenta")
        case "yellow": return qsTr("Yellow")
        case "lime": return qsTr("Lime")
        case "indigo": return qsTr("Indigo")
        default:
            if (name && name.length > 0)
                return name
            // a dimmer of its own (FXScene::fixtureParamOf): "dimmer:beam flash intensity"
            let label = key.indexOf("dimmer:") === 0 ? key.slice(7) : key
            return label.length > 0 ? label.charAt(0).toUpperCase() + label.slice(1) : label
        }
    }

    /** Colour for a function type badge */
    /** User facing name of a function type (its scene type) */
    function typeLabel(type) {
        switch (type) {
        case "Scene": return qsTr("Static")
        case "Sequence": return qsTr("Steps")
        case "EFX": return qsTr("Move FX")
        case "RGBMatrix": return qsTr("Colour FX")
        case "CurveFX": return qsTr("Curve FX")
        case "FXScene": return qsTr("FX")
        case "Collection": return qsTr("Effect rack")
        case "Chaser": return qsTr("Chaser")
        case "Show": return qsTr("Super scene")
        case "Cuelist": return qsTr("Cuelist")
        case "Audio": return qsTr("Audio")
        default: return type
        }
    }
    /** The glyph of a function type (its scene type), the same in every list
     *  and menu: the one its buttons have elsewhere (Convert to steps, Convert
     *  to a cuelist, FX, the LED matrix, the static values of a super scene) */
    function typeIcon(type) {
        switch (type) {
        case "Scene": return iconSliders
        case "Sequence": case "Chaser": return iconLayers
        case "Cuelist": return iconList
        case "FXScene": case "EFX": case "CurveFX": return iconWand
        case "RGBMatrix": return iconMatrix
        case "Collection": return iconShapes
        case "Show": return iconClock
        default: return iconCircle
        }
    }

    /** A form that opens: the keyboard in $field (a TextField or a SpinBox),
     *  what it says selected */
    function edit(field) {
        const text = field.contentItem && field.contentItem.selectAll ? field.contentItem : field
        text.forceActiveFocus()
        text.selectAll()
    }
    /** Enter in a form: its $button; when the form stays open (something in it
     *  can't be), the keyboard stays in the field too. A button that is not
     *  there (all done) isn't pressed */
    function accept(button) {
        if (!button.visible)
            return
        const field = button.Window.activeFocusItem
        button.click()
        if (field && button.visible && field.visible) {
            field.forceActiveFocus()
            if (field.selectAll)
                field.selectAll()
        }
    }

    /** A time on the clock of a Timecode cuelist: "00:01:23.40" with
     *  $decimals of a second (2: the ms too when it has them); "" for none */
    function clockText(ms, decimals) {
        if (ms === undefined || ms < 0)
            return ""
        const d = decimals === 2 && ms % 10 !== 0 ? 3 : decimals
        const unit = Math.pow(10, 3 - d)
        let rest = Math.floor(ms / unit) * unit
        const h = Math.floor(rest / 3600000); rest -= h * 3600000
        const m = Math.floor(rest / 60000); rest -= m * 60000
        const two = (n) => (n < 10 ? "0" : "") + n
        const s = Math.floor(rest / 1000)
        const fraction = d > 0 ? "." + String(Math.floor((rest % 1000) / unit)).padStart(d, "0") : ""
        return two(h) + ":" + two(m) + ":" + two(s) + fraction
    }

    /** The tag of a type of cuelist (its mode); "" for a normal one */
    function cuelistTag(mode) {
        switch (mode) {
        case "chase": return qsTr("CHASE")
        case "timecode": return qsTr("TC")
        case "submaster": return qsTr("SUB")
        case "override": return qsTr("OVR")
        default: return ""
        }
    }

    function functionColor(type) {
        return category(functionBaseColor(type))
    }

    function functionBaseColor(type) {
        switch (type) {
        case "Scene": return "#3d8bfd"
        case "Chaser": return "#f59f00"
        case "Sequence": return "#f76707"
        case "EFX": return "#ae3ec9"
        case "RGBMatrix": return "#2fb344"
        case "CurveFX": return "#e8590c"
        case "FXScene": return "#be4bdb"
        case "Collection": return "#17a2b8"
        case "Show": return "#d6336c"
        case "Cuelist": return "#f03e3e"
        case "Audio": case "Video": return "#74b816"
        default: return "#868e96"
        }
    }
}
