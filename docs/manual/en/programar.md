# Program

![The Program page](../img/programar.png)

**Program** (F3) is the programmer: you select fixtures, give them dimmer, colour, position, gobos or any other channel, add FX and palettes, and record it all as a scene, a cuelist or a cue.

What you set in the programmer **goes out at once and overrides everything** (scenes, groups and playbacks) until you clear it. The page subtitle reminds you: “N channel(s) in the programmer — they override the playbacks until you clear them”.

From top to bottom, the page has: the header with its buttons, the [command line](programar.md#command-line), the **fixtures** panel on the left and, on the right, the **Quick** panel and the **Features / Faders / Palettes / FX** panel.

## The header

- **“Beam on”**: dimmer at full and shutter open on the selection.
- **“Beam off”**: dimmer to zero on the selection.
- **“Centre”**: pan and tilt to the centre.
- **“Blind”**: see [Blind](programar.md#blind).
- **“Time”**: how long the palettes, the colour swatches, the percentage buttons, **“Beam on”**, **“Centre”**, **“Follow”** and the reset buttons take to get there, instead of jumping. It works for the dimmer, the colour, pan and tilt, the zoom, the iris and the focus; gobos, wheels and the shutter change at the start (at the end, on a reset), and what you move by hand always goes at once. It stays until you change it (at 0, at once) and starts at 0 when a show opens.
- **“Reset all”**: releases all the live edits (values and FX). The scenes show again.
- **“Reset selected”**: releases only those of the selected fixtures.
- **“Park”**: parks the programmer's values of the selected fixtures at the output (see [Parking](programar.md#parking)).
- **“Snapshot”**, **“Update…”** and **“Record…”**: see [Recording](programar.md#recording).

In a narrow window some buttons show only their icon; hover over them to see their name.

## Selecting fixtures

The **“Fixtures (N selected)”** panel shows a tile for each fixture with its name, its number (for the command line), its address (universe.address) and the icon of what it is, in the colour of its type, as on the plan (hover over it to read its type). A selected tile shows its order number at the top left.

- **Click** a tile: selects only that one.
- **Ctrl+click**: adds it to the selection or removes it; **Alt+click**: removes it. **Shift+click**: selects all the tiles from the last one you clicked to that one (in that direction, which is the order of the selection); **Ctrl+Shift+click** adds them.
- **“+ Add”** and **“− Remove”**, at the start of the row of buttons (for touch screens; with the tiles in view, just **+** and **−**): with “Add” on, a click adds the fixture or removes it, as Ctrl+click does, and what you draw on the plan is added; with “Remove”, what you click or draw leaves the selection, as with Alt. On a group or a selection of a group, “Add” does what Ctrl+click does and “Remove” takes its fixtures out of the selection (the isolation stays). The plan reminds you with a notice (“Adding” or “Removing”) beside its zoom buttons. Another click on the button, or on the notice, turns it off; it isn't saved with the show.
- **“All”** and **“None”**, in the panel header.
- **“Invert”**: selects the ones that were not selected.
- **½**, **⅓**, **¼**: keeps one of every two, three or four.
- **◀ ▶**: shifts the selection to the left or to the right.
- **“Selection ▾”**: **“Order”** changes the order of the selected fixtures, not which ones they are: “Reverse”, “Left to right”, “Right to left”, “Back to front”, “Front to back”, “From the ends to the middle”, “From the middle to the ends” and “By number”. **“Patterns”** keeps a part: one of every two, three or four, “Odd (1st, 3rd…)”, “Even (2nd, 4th…)”, “First half” or “Second half”. With nothing selected, the patterns take all the fixtures in the order the plan reads (with a group isolated, the ones of that group). **“Previous selection”** and **“Next selection”** go through the last 20 of the session. **“By type”** picks all the fixtures of a kind or of a model (with “Add” or “Remove” on, it adds them or takes them out). **“Save as a group…”** makes a new group of the Patch with them, in their order. While you step with PREV / NEXT, a ring marks on the plan the ones you are going through.

**Order matters**: the order in which you select the fixtures is the order that fans, FX and Colour FX follow. On the 2D plan and on the tiles each selected fixture shows its order number.

**The plan on a whole page**: the **Plan** page is Program with only its fixtures on the 2D plan, as wide as the window: the same selection, the same groups, the same command line and the same password. To set values, go back to Program (F3): what is selected stays selected. An update brought it, so it is hidden in the menu of the [tab bar](index.md#the-tab-bar); from there you can open it or add it to the bar. A right click on its tab opens it in another window too, where it is only to look at.

> **Tip:** you can also select by typing: `1 THRU 8` and Enter. See [the command line](programar.md#command-line).

### Fixture groups and selections

Above the tiles, the [fixture groups](patch.md#fixture-groups) of the Patch appear as round labels:

- **Click** a group: selects its fixtures (with the plan in sight, it also isolates it: see [Isolating a group on the plan](programar.md#isolating-a-group-on-the-plan)). **Ctrl+click** or **Shift+click**: adds them.
- The label lights up when all its fixtures are selected. Hover over it to see its number for the command line (“GROUP 2 in the command line”).
- The **selections** of a group (ordered parts, with their icon) select their fixtures in their order.
- With many groups you see three rows of labels, which scroll with the wheel: **“All the groups (N)”** opens them (up to half the panel) and **“Fewer”** closes them. This keeps the fixture tiles in sight.

### 2D plan

The grid button in the panel header (“2D plan”) swaps the tiles for the stage plan:

- **Click** a fixture to select it; **Ctrl+click** or **Shift+click** adds it or removes it; **Alt+click** removes it. A click that hits no fixture takes the nearest one if it is less than a finger (22 pixels) from its centre; further away, on an empty spot, it clears the selection (with Ctrl, Shift, Alt, “Add” or “Remove”, nothing changes).
- **Drag** on the empty stage to select with the tool chosen above the plan. **“Box”** numbers the fixtures the way you draw it: to the right, left to right, and to the left, from the right; down, the back row first, and up, the front row first; dragged clearly up or down, by columns. **“Lasso”** goes around the fixtures and numbers them as the plan reads (the back row first, each one left to right). **“Stroke”** goes across them (it can start on a fixture) and numbers them in the order you touch them. While you draw, the ones that will be in are marked; the selection changes only once, when you let go. With **Ctrl** or **Shift** they are added to the selection and with **Alt** they are removed.
- A **right click** on a fixture (or holding a finger on it or very close to it) opens its menu: its number, its name, its address and its model, and **“Only this one”**, **“Take out of the selection”**, **“Those of its type”** (all the ones of its model, numbered as the plan reads), **“Its group”** and **“Isolate its group”** (with each group that holds it; “Its group” selects all of it, in its order, and with groups isolated only its fixtures inside).
- **“Labels”**, above the plan, chooses what it says under each fixture: “Name”, “Number”, “Address”, “Number and name”, “Number and address” or “No labels”. It is remembered; the plan of the Patch has its own. The labels of fixtures very close together are hidden: zoom in to read them.
- The **wheel** zooms; dragging with the **right button** or the middle one moves the view, and a double click with those buttons centres it again. **“Frame”**, beside the zoom buttons in the corner, brings the view close to the selection (with no selection, to the isolated group or, if there is none, to the whole stage); pressed again, it goes back to the whole stage. On a touch screen, **two fingers** zoom and move the view. Drag the **edge between the plan and the controls** to make it wider or narrower (double click: the usual width). The width, and whether you see the tiles or the plan, are remembered on this computer.

In Program the plan is always **live**: each fixture shows its colour, its dimmer, its strobe (it blinks) and its gobo, and every pixel of bars and matrices. Fixtures are placed on the [2D plan of the Patch](patch.md#2d-plan). Protected special effects carry their shield and parked fixtures their padlock, as in the Patch. **“From the front”**, at the bottom left, shows it as the audience sees it, with the heights: use it to select the rows of a truss that is over another one.

### Isolating a group on the plan

With the plan in sight, a click on a group **isolates** it and **selects all of it, in its order**: the other fixtures are faded and locked on the plan (not a click, the box, the lasso or the stroke, nor the legend selects them, and a drawing can start on top of one), and beside the legend a label tells which group you see and how many fixtures it has. The label of the isolated group has a thick border and a ring. Selecting doesn't change the output (only with “Highlight” on, as always).

- **Ctrl+click** or **Shift+click** on another group isolates it too and adds its fixtures to the selection: you see both (“Only “Spots” and “Washes” · 8 fixtures”). On an isolated group, it selects all of the group.
- Inside the isolation, **“All”**, **“Invert”**, **½ ⅓ ¼**, **◀ ▶** and PREV / NEXT with nothing selected only touch its fixtures. With no group isolated, everything works as always. With groups isolated, a **selection** of a group with fixtures outside isolates its own group and selects only those fixtures; **Ctrl+click** on it adds only the ones inside (if there are none, a message says so). A selection with fixtures of other groups ends the isolation.
- If you select a fixture from outside (with the command line, `ALL` too, a palette, a cue or an FX), the isolation ends by itself: it never hides a selected fixture.
- To end it: another click on an isolated group, the **×** of the label or **Esc**: with groups isolated, the first Esc removes them and the second one is “Stop all” (the “Stop all” button at the top always works and, while “Stop all with a fade” is fading, Esc stops everything at once). It also ends when you go back to the tiles, open another show or take a selected fixture out of the group; a deleted or emptied group leaves the isolation. The selection stays as it was. It isn't saved with the show.
- In the tiles, a group selects its fixtures as always, without isolating.

## The Quick panel

### Dimmer

The **Dimmer** fader and the **100%**, **75%**, **50%**, **25%** and **0%** buttons give intensity to the selection. On a fixture with several dimmers they set its main dimmer and the ones that are light (each head, lamp, pixel or background), not the flash of a strobe, an effect, the fog of a fogger with LEDs or a lamp control.

### Colour

Click one of the 16 swatches, or move **Hue** and **Sat**. The colour is mixed on the RGB channels (the white part goes to the white channel if the fixture has one) or on the CMY channels of each fixture. For colour wheels, use their presets in [Features](programar.md#features) › Colour.

> **Tip:** for a dimmer fan, use the command line: `@ 0 THRU 100` goes from 0 % on the first fixture to 100 % on the last one. The position fan is in [Features › Position](programar.md#position-xy-grid-and-fan).

## Features

**Features** shows the channels of the selection in tabs: **Dimmer**, **Colour**, **Position**, **Gobo**, **Beam**, **Focus** and **Others**. The tabs with no channels in the selection are disabled.

Each channel is a card with its name, its value in %, a slider and its **presets** as buttons (with their colour or the image of their gobo if the profile includes them). Click a preset to set it. The card is marked in orange when the channel is in the programmer; its **×** releases it. With two fixtures or more, the **“Fan”** button of the card (the arrows) shares the channel out over the selection, in its order: choose **“Open”**, **“V”** or **“From the first”**, as in the [position](programar.md#position-xy-grid-and-fan), and move its slider. Each fixture starts from the value it had; at 100 %, the whole travel is between one end and the other. The slider of the channel moves the centre and the fan stays; pressing the button again removes it. Wheels, gobos and shutters don’t have it; on an iris with pulses, it only goes through the part that opens and closes.

Channels are grouped **by function**, not by name: “Red”, “R” or “Rojo” on different fixtures are the same control, and the same goes for dimmer, pan/tilt, CMY, colour wheel, gobo, shutter, iris, zoom, focus, prism… Each head of a bar keeps its own channels. On a fixture with several dimmers, the one that goes with the other fixtures' dimmer is its main dimmer.

### Colour: picker and favourites

In the **Colour** tab, the square on the left gives the hue (from side to side) and the saturation (from top to bottom). Drag the cross to place it, or drag somewhere else in the square for a fine adjustment. Below it you choose how it is shared out: **“One colour”** for the whole selection; **“Blend”**, from one colour on the first to another on the last (press “First” or “Last” to choose which one the cross moves), or **“Rainbow”**, every hue once, from the one of the cross. It follows the order of the selection and only counts the fixtures that mix RGB or CMY, not those with a colour wheel.

Below it, **“Favourites”**: the **+** saves the current colour; a click on a favourite sets it; a right click removes it. Favourites work for all your shows.

### Position: XY grid and fan

The **Position** tab only moves **pan** and **tilt** (with their fine channels, in 16 bits). Continuous pan or tilt rotation and its speed are in **Others**.

- Drag the **cross** to place it, or drag somewhere else on the grid for a slow, fine movement.
- The bar on the left is the **tilt** and the one at the bottom is the **pan**.
- With several fixtures, each one is a dot on the grid.
- **“Centre”** takes pan and tilt to the centre.

On the right is the **Fan**: it spreads the position of the selection, in its order, each fixture from where it was.

- **“Open”**: from one end to the other (the first to one side, the last to the other, the middle one still).
- **“V”**: the ends spread out and the centre stays still.
- **“From the first”**: the first one still and each one a bit more.
- **Pan** and **Tilt**: how much each one spreads (from −100 to 100 %; double click, to 0). At 100 %, the ends move half the grid.
- **“No fan”**: the fixtures go back to where they were.
- The **“Fan”** button under the grid makes dragging on the grid spread the fan instead of moving: sideways, the pan; up and down, the tilt.

If you then move the cross, the centre moves and the fan is kept. If the position changes some other way (a palette, another selection, “Reset all”), the fan goes back to 0 and starts again from wherever they are.

### Hold: some heads still while the others move

The **“Hold”** button under the grid keeps the selected heads still while a movement (a pan and tilt [FX](programar.md#fx), a Move FX…) moves the others. It is recorded with the scene:

1. Select the heads that must not move. They need a pan or a tilt in the programmer: the position they stay in. If only one of the two has a value, the other goes on moving.
2. Press **“Hold”**. On the 2D plan they show a padlock. Press it again to let them go.
3. Record the scene or update it.

While that scene plays, no movement with its same priority or a lower one moves those heads; the others follow whatever movement you play. Also while you program: you can play a movement to try it. One with a higher priority does move them. Only pan and tilt are held: the dimmer, colour and other FX go on on them.

They are let go when you release the scene, with its fade, and when you play another one that gives them a position. A movement recorded with its own position counts as another position: played later, it rules. The padlock is saved in static scenes and FX scenes, not in cues, steps, super scenes or palettes. **“Update…”** and **“Save the edits into a scene”** add padlocks but never remove them: to remove one, open the scene with **“Edit in the programmer”**, let the head go and press **“Save the programmer in this scene”**.

### Follow: aiming at a point

The **“Follow”** button under the grid swaps the fan for a stage plan. Click or drag on it: **all the selected moving heads aim at that point**, each one with its own pan and tilt, and a line goes from each one to the point.

- **“Height of the point”**: 0 m is the floor; raise it to aim, for example, at the singer's face (1.6 m).
- Each head works out its pan and tilt from its place on the plan, its height, whether it is hung or standing and which way it faces. All of that is set in [Patch › 2D plan › “Height and facing”](patch.md#height-and-facing-follow).
- When you drag, each head takes the short way from where it was aiming, without going the long way round.
- The values stay in the programmer like any other pan and tilt: record them in a scene, a cue or a palette.
- Below it, you see how many heads are aiming, which ones cannot reach (they stay as close as they can), which ones do not have their pan and tilt travel in their definition (540° and 270° are used) and the scanners, which do not move (their mirror does not follow this geometry).
- The inversions, the limits and the pan and tilt swap of the [Patch](patch.md#limits) are already taken into account.

If you move the cross, the fan or “Centre”, or change the selection, the point disappears.

> **Not tested with real fixtures:** each manufacturer orients its heads in its own way. If one aims wrong, adjust its facing or set its pan or its tilt to turn the other way in “Height and facing”.

## Faders

**Faders** shows each channel of the selection as a vertical fader, with its name, its group and its value (0–255). The list button opens its **presets** (each with its range on the right; the one the programmer gives it now, ticked) and the **×** releases it.

> **Tip:** after you click a fader or a slider, the ↑ ↓ arrows move it one by one and PgUp / PgDn ten by ten. A double click returns it to its rest value (usually zero; a master, full).

## Blind

With **“Blind”** on, the programmer edits **without sending anything to the lights**: the stage keeps showing what is playing and you prepare the next look. The subtitle warns you: “Blind: the lights don't show what you program”. You can record as usual. When you turn it off, what is in the programmer goes out.

With the **“2D plan”** view, the plan then shows what you program, with its FX moving, and not what goes out: the fixtures you haven't touched look dark. The plan gets a border in the colour of the warnings and the subtitle says “Blind: the plan shows what you program, the lights don't”.

To see what you program in a visualizer, turn on **“With Blind, send what you program”** in the [settings of a network output](salidas.md#several-outputs-and-network-settings).

## Protected special effects

The programmer never sends a [protected special effect](directo.md#protected-special-effects) (a CO2, a flame…) out, not even with the effects armed:

- On a selection that mixes protected effects with other fixtures, the programmer gives them nothing: no `@ FULL`, no levels, colours, faders, “Locate”, “Beam on” or “Beam off”, “All” palettes, FX or macros. Their faders don't show, so a scene recorded from that selection never has them.
- On a selection **of protected effects only**, the values are kept so that you can program a CO2 scene, but they never go out, armed or not. The subtitle says “N special effect channels: recorded, not sent”, and their faders and cards have a red shield “not sent”. The scene you record fires them from the SHOW, a pad or the phone with the effects armed.
- When you load a scene, a step or a cue with a CO2, its values stay, and saving it again doesn't lose them. Its FX on protected effects are kept in the scene, but don't play in the programmer.
- “Snapshot” leaves them out, even while they fire; “Highlight” never lights them. FX and FX macros never play on them, and a message says so (“1 protected special effect left out of the FX”). Follow doesn't aim a protected flame head selected together with other fixtures.

## Highlight and locate

In the command line bar:

- **“Highlight”**: the selection at full in open white, over everything, to see which fixtures they are. It is not recorded. Press it again to remove it. It never lights protected special effects.
- **“Locate”**: sets the selection at full, in open white, centred and with the beam open, **in the programmer** (these values are recorded).
- **◀ ▶** (PREV / NEXT): goes through the selection **one by one**: only one fixture stays selected and you see which one you are on (“2/8”). **“All”** goes back to the whole selection (ALL). With nothing selected it goes through every fixture (with groups isolated on the plan, only theirs).

## Palettes

A **palette** stores an intensity, position, colour or beam value for each fixture, or **all** of them at once. Scenes, cues and steps recorded with a palette use it **by reference**: if you update the palette, they change by themselves (live edits too).

In **Palettes** there are five columns: **Intensity**, **Position**, **Colour**, **Beam** and **All**.

### Recording a palette

1. Select fixtures and give them the value (for example, a colour).
2. In the **Colour** column, press **“+ Record”**.

The palette is created with a name and a number (“Colour 1”, COL 1). From then on, whatever you record with it follows it.

### “All” palettes

The **All** column records at once every value the selection has in the programmer (dimmer, colour, position, gobos, zoom…), except the maintenance channels (lamp, reset). It is created as “All 1”, PAL 1. Values that came from another palette (for example from POS 1) now come from this one: a palette doesn’t keep other palettes.

Applying it puts all of that. On another type of fixture, it mixes its colour and the rest goes by attribute, like the other palettes. In the command line it is `PAL 1` (or PALETTE 1), because `ALL` and `TODO` already select every fixture.

### Palettes that aim at a point

A **Position** palette (or an **All** one) you record while [Follow](programar.md#follow-aiming-at-a-point) aims the heads keeps **the point** too. A target on the palette shows it.

- If you change a head’s place on the plan, its height, the way it faces, its travel or whether it is inverted, or import the table again with another rig, the palette works out its pan and tilt again: the scenes, cues and steps that use it go on aiming right.
- On a head it wasn’t recorded on, it aims at the same point from where that head is.
- A notice says how many of the heads recorded in it can’t reach the point (they stay as near as they can), and the target changes colour.
- If you correct a head by hand and update the palette, that head stays as you leave it and no longer follows the point. To move it, aim again with Follow and choose **“Update with the programmer”**.
- Scanners and protected special effects don’t move by themselves.

### Using a palette

Select fixtures and click the palette: it is applied to the selection. A palette is marked when it is set on the selection (brighter if it is set on all of it). On a fixture that was not recorded in the palette, it uses the values of another fixture of the same type (spread out if it is a fan, see below) or its attributes: a colour is mixed in RGB or CMY, or goes to the closest slot of the colour wheel.

You can also type `COL 2`, `POS 1`, `BEAM 3`, `INT 4` or `PAL 5` (the “All” one) in the command line.

### A fan in a palette

If you record a palette with different values on each fixture (a position fan, a dimmer ramp, a rainbow), the palette keeps the order you selected them in. When you apply it to fixtures that were not recorded, the fan **is spread over them in the order of the selection**: the first one takes the values of the first recorded fixture, the last one those of the last, and the ones in between, what lies between them. Pan, tilt, dimmer, colours and zoom change smoothly; wheels and gobos take the value of the nearest recorded fixture. On another type of fixture, the colour is the blend at its place and the rest comes from the nearest recorded fixture.

Each fixture remembers its place in the fan, even if you later apply the palette with another selection. The scenes, cues and steps recorded with it follow the palette, and applying it again gives the same values. To spread it another way, select the fixtures in the new order and choose **“Spread again over the selection”**. On a group of the SHOW or of a mapping, it is spread in the order of the group.

A palette recorded on one fixture of each type, or with the same values on all of them, works as before.

### The palette menu

Right click a palette:

- **“Apply to the selection”**.
- **“Load its fixtures in the programmer”**.
- **“Spread again over the selection”**: gives the selected fixtures a new place in the fan of the palette, in the order of the selection. What uses them changes too.
- **“Update with the programmer”**: adds or changes the values of the programmer in the palette. The scenes that use it change too.
- **“Record over it”**: records it again with only what is there now.
- **“Rename…”**, **“Change its number…”** and **“Delete”** (the scenes keep the values).

A link icon on the palette shows that there are scenes that use it; the hover text says how many, and over how many more fixtures it is spread.

> **Tip:** palettes can be put in the [SHOW](show.md) (the “A palette” action, or a whole page with the [Palettes](show.md#palettes) section), on the [remote control](remoto.md) and in a [mapping](mapeos.md), on their fixtures or on a group, as a live edit. Alt+click on a palette takes it to the SHOW.

## FX

An **FX** moves a parameter of the selection (the dimmer, the red, the zoom, pan and tilt together…) around its value in the programmer or, if it has no value, around what the scenes below send. It plays at once and is recorded with the scene. An FX without a base value stays above the static scenes of its own priority, even when you start them later, except on the heads you [hold](programar.md#hold-some-heads-still-while-the-others-move). On a fixture with several heads (a pixel bar, a two-lamp blinder), when the parameter has no channel of the whole fixture, every head does it at once, as a single place of the wave.

In **FX** there are three areas: the parameters and the running FX on the left, the FX controls in the centre and the macros on the right.

### Starting an FX

1. Select fixtures.
2. In **Parameter**, choose what to move. By default, the last parameter you touched is chosen. The ones that already have an FX on the selection carry the “FX” mark. **Pan / tilt** and **Pan** or **Tilt** move the same channels: starting one takes those fixtures out of the other.
3. Press **“Start FX”**, or click a **macro**.
4. Adjust the controls: the FX changes live.

Fixtures without a dimmer (RGB only, RGBW…) also have **Dimmer**, marked “virtual”: the FX dims their colour as a dimmer would, all their heads together. The intensity macros (chase, pulse, strobe…) work on them too. CMY, colour wheels and the channels whose **Dimmer** option is off in the Patch don't change. It is for FX only: the **Dimmer** fader of the Quick panel and `@` still find no dimmer on these fixtures.

If a fixture has several dimmers of its own (a strobe with its flash and a colour aura, a wash with a background dimmer, a fogger with LEDs), **Dimmer** is its main dimmer, not the flash, background or fog dimmer: it is recognised by its name (“Master dimmer”, “Dimmer”, “Aura dimmer”…), even when it is not the first channel. The others usually appear in **Parameter** with the name of their channel, each with an FX of its own. Intensity palettes and Colour FX that work on “Dimmer (value)” use the main one too.

### The FX controls

- **The figure or the shape** (the drawing on the left, with its name): click it to choose another one. For pan/tilt there are **12 figures** (circle, eight, square, triangle, diamond, pan line, tilt line, diagonal, leaf, lissajous, ballyhoo and cross). For the rest, the shape is chosen in three parts: **“Shape”** (sine, bump, triangle, saw up, square, pulse, inverted square or saw down), **“Side”** of the dotted line, which is the base value (“Above”, “Below” or “Around”), and **“Direction”** (“First to last” fixture or “Last to first”). The combinations that do not exist are disabled, and a click plays it at once, without closing. If the selected fixtures don’t all have the same shape, its name says “mixed” and none is marked: a click on any of them, the one shown too, gives it to all of them. Inside they are still the **22 modes** of before (the number shows below), so shows and macros play the same. The pulse suits chases, with a step; the saw “Around” crosses the base.
- **Swing** (from 0 to 250 %). On pan/tilt, **“Swing pan”** and **“Swing tilt”** separately.
- **Speed**, in BPM (double click on the number: type the value). **½** and **×2** halve or double it. **“BPM of the show”** makes it follow the tempo and the beat of the show (a BPM fader or dial in the SHOW, or a BPM or Tap mapping): the FX at “BPM of the show”, started at any time, go on the same beat as the chases and the scenes in BPM mode, and each Tap press puts them back on it. Recorded in an FX scene, it follows instead the rhythm you tap by pressing the button of the scene, if it has one ([Live](directo.md#rhythm-of-a-scene-with-steps)), and the panel says so. **“Multiplier”**: from ×⅛ to ×8, with ×⅙, ×⅓ and ×⅔; a value that is not in the list (from a converted Move FX) shows as it is.
- Pan/tilt only: **“Invert pan”**, **“Invert tilt”**, **“Backwards”** and **“Rotate”** (0–359°).
- Only on a dimmer FX with fixtures without a dimmer: **“Virtual dimmer”**, the level their colour is dimmed from (0–100 %). With **“Auto”** it is the level of the dimmers of the same FX or, if there are none, full. Moving the level fixes it; the button next to it goes back to “Auto”. The colour underneath (the programmer's, the scene's or what the scenes below send) is its base, and a colour FX on the same fixture adds to it.

### FX timing

How the FX is spread over the fixtures:

- **Timing buttons** (above the fields): a click fills in the fields below. **“Together”**, **“Wave”**, **“Odd / even”**, **“In threes”**, **“Chase”**, **“Random”**, **“Outside in”** (if the shape went from the last fixture to the first, it makes it go from the first to the last), **“Inside out”** (it also takes the shape from the last fixture to the first), **“Backwards”** (it reverses the order; with “Outside in”, it swaps in and out) and **“Snap / soft”** (it swaps the square for the sine and the pulse for the bump, and back). The one the FX already is lights up. They don’t touch the speed, the swing, the phase, the wait or what each fixture has of its own (its shape, its shift and its delay), and they change nothing until you click. The ones that change the shape are disabled when not all the fixtures of the FX are selected, when they don’t all have the same shape or when the FX is linked to others, and also when the shape has no such other version: a saw has none from the last fixture to the first, and “Snap / soft” only swaps the sine, the square, the bump and the pulse. “Backwards” is also disabled with a random order or “By number”, and when the selected fixtures are in FX with another grouping or order. Hovering a disabled button says why. Pan/tilt has neither them nor “Backwards” (the figure has its own). They are also in the editor of an FX scene, in Scenes.
- **“On the plan”**: the shape travels over the 2D plan by where each fixture hangs, not by the order you selected them in: **“Side to side”**, **“From the centre”**, **“Around”** (like a lighthouse) or **“Spiral”**. While there is a pattern, “Wave per X”, “Step per X”, “Grouping” and “Wait” are off, and “Order” only has “Selection” and “Reversed”, which turns it round. “Off”, or any timing button but “Backwards” and “Snap / soft”, takes the pattern away.
  - **“Repeats”** (**“Arms”** in “Around” and “Spiral”) is how many shapes go over the plan at once, from 1 to 8. **“Width”** is how much of the plan the shape takes; the rest waits at the base. With **“There and back”** (in “Side to side” and “From the centre”) it returns the way it came. **“Direction”** (in “Side to side”): 0° goes from left to right and 90° from the back towards the audience. With **“From the front”** the pattern goes by how high each fixture hangs and not by how far back it is: 90° goes from the top down.
  - The preview below draws the fixtures in their place on the plan. The cross is the centre of the pattern: drag it to move it; a double click puts it back in the middle. “Side to side” has no centre.
  - The speed is that of one whole pass or turn, whatever the number of repeats; with “There and back”, of going and returning. If you move a fixture on the plan, the FX that is playing follows it. If the fixtures are in a single row, “Around” and “Spiral” go along it from side to side. A bar with several heads counts as a single point.
- **“Wave per X”**: the shape is spread over X fixtures (or sets), each one a bit later.
- **“Step per X”**: one fixture (or set) after another, X at a time.
- **“Grouping”**: “Off”, “Every X”, “Blocks of X”, “Divide by X” (X parts, at most one fixture apart in size), “Outside in” or “By group” (of fixtures).
  - **“Outside in”** puts the first and the last fixture together, then the second and the one before the last, and so on to the centre: the wave or the step runs from the outside in. X is how many fixtures each set has, half from each end (with 2, the first with the last). It inverts nothing; for a mirror, see [“The mirror”](programar.md#the-mirror). It is saved as the old “Mirror”, so earlier shows play the same.
  - **“By group”** uses the groups of the Patch that split the fixtures of the FX without overlapping. A group that has them all does not count (for example, one with all the beams next to the groups of each row). If they can be split in several ways, the split with the most groups wins, then the one that leaves fewer fixtures alone, then the one with the smaller groups and, last, the order of the groups in the Patch. A fixture that is in none of those groups is a set of its own. “Per fixture” shows the group of each one.
- **“Order”**: “Selection”, “Reversed”, “Random” (with a button for another random order), “By number” (by the fixture numbers of the Patch) or “Random, apart”: at random, but with “Step per X” it doesn't light at once two fixtures that are close on the 2D plan, or one right after the other, while there is room. With “Wave per X” they overlap, and neighbours may be lit at once; with “By group” only the order of the groups is random. “Grouping” says how many light at once (“Blocks of X”: X; “Divide by X”: one in every X). With none of them on the plan, it goes as if they were in a row, in the order of the selection.
- **“Wait”**: time at the base after each run. At “BPM of the show”, the run with its wait lasts the nearest whole number of beats (at least the run without the wait), so each run starts on a beat. Off the beat of the show (a speed of its own or a tapped rhythm), a change of speed, BPM or multiplier goes on from where it is in the run; on the beat of the show, a new multiplier puts it back on the beat.
- **“Phase”**.

For a shift or a delay of each fixture, see [“Per fixture”](programar.md#per-fixture-shift-and-delay).

Below, an animated preview draws how each fixture moves: while the FX plays, where it really is, with the movement speed of the SHOW and its delays.

### Running FX, linking and stopping

- **“Running FX (N)”** lists the FX of the programmer. A click selects their fixtures and their parameter; the **×** stops the whole FX, with the FX linked to it, and leaves the selection as it is.
- **“Link”**: linked FX share the speed and the timing, go on the same clock and stop together. An FX you link later goes where the ones already linked are. “Link” joins it to the link group of another FX of the selection or, if there is none, to the last one you linked; a macro with several linked FX makes a group of its own, apart from yours. With several groups, “Running FX” shows the number of each one. The movement speed of the SHOW goes to the whole group of a pan/tilt FX.
- **“Stop”** takes the selected fixtures off the FX (with all of them, the whole FX) and off the FX linked to it too; a linked FX on other fixtures goes on (the **×** in “Running FX” stops it all); **“Stop all the FX”** stops them all.
- A new FX starts on the clock of what is already playing. On fixtures taken from a running FX of the same parameter (a macro on part of it), it goes on from where that FX was. On other fixtures, if another FX of the parameter runs at the same speed and with the same multiplier, it goes where that one is: so “Invert pan” on a second group gives a mirror in phase. An FX with delays starts from 0.

“Reset all” also removes the FX from the programmer. “Stop all” in the top bar does not remove them: they are live edits.

### Per-fixture FX

An FX is still **a single one** even if you change some of its fixtures. If you select only some of the fixtures of an FX and change the **shape, the size, the direction (“Backwards”), the inversions, the rotation or the phase**, the change **belongs to those fixtures**, on the same clock: they stay in sync with the others. The **speed and the timing** always belong to the whole FX.

- The panel warns you: “This FX is also on other fixtures…”.
- With all its fixtures selected, the change applies to the whole FX.
- If the selected fixtures don’t all do the same, **“Invert pan”**, **“Invert tilt”** and **“Backwards”** show half lit (with half a coloured bar at the bottom) and a click turns them on for all of them; the figure or the shape, the swing, the rotation and the phase say “mixed”.
- If you select fixtures that were in no FX of the parameter, they join the FX (the first one, if there are several), each one in its place by its fixture number. If the selection spans several FX of the same parameter (for example, one per row), the panel says so (“The selection spans N FX”) and a change goes to each one: each FX keeps its wave and its mirror. **“Merge into one FX”** joins them into one, on the clock of the first: each fixture keeps its shape, but not its place in the wave of its FX.
- In “Running FX” you see how many have something of their own (“N own”).
- **“Like the rest”** removes what is their own from the selected fixtures: they go back to doing the same as the FX.

### Per-fixture shift and delay

Under the controls of a running FX, **“Per fixture”** (unfold it with its arrow) lists its fixtures in the order of the FX: number, name, its place in the wave or the step (with “Grouping: By group”, also the group of its set), and two fields you change by hand. The selected fixtures are highlighted. A change plays at once, on the same clock.

- **“Shift”** (0–1440°): how far behind the others it goes in the wave. 360° is a whole cycle and, in an FX with a step, one place. It adds to the wave and to the phase.
- **“Delay”** (up to 60 s): how much later it does the FX. When the FX starts (its scene or its cue starts, or a new FX in the programmer), it waits that long at its base, so the fixtures start one after another. After that it stays that far behind. It is in seconds even when the FX follows the BPM of the show; to follow the tempo, use the shift.
- **“Fan the shift…”** and **“Fan the delay…”** ask for the value of the last one and spread from 0 over the selected fixtures, in the order of the FX.
- **“No shift or delay”** removes them from the selected fixtures.
- **“Reorder by number”** puts the fixtures of the FX in the order of their numbers in the Patch, for example when one ended up at the end of a row. Their places in the wave and their mirror twins follow it.

Changing the phase or the timing keeps them, and “Like the rest” does not touch them. It is not the same as the own phase of some fixtures: that phase replaces the phase of the FX; the shift adds to it. If you set a delay longer than the time the FX has been running, that fixture waits at its base until it gets there. The shift and the delay are recorded with the scene or the cue.

### The mirror

If the fixtures with their own inverted pan (or that go backwards, or with their own inverted tilt) are **all in one half** of the FX, each one follows the wave of its twin on the other side, so the wave also comes out mirrored. The panel shows it with “Mirror: …”.

An example with 6 beams in a circle with a wave:

1. Select all 6, choose **Pan / tilt**, press **“Start FX”**, figure **Circle** and **“Wave per X”** at “All”.
2. Select only the last 3 and turn on **“Invert pan”**.

The last 3 move as a mirror of the first 3 and follow the wave of the 3rd, the 2nd and the 1st: a synchronised mirror, with any figure. **“Backwards”** only gives a mirror on the figures that are symmetric in pan (circle, square, triangle, diamond, leaf and pan line); on an eight, a diagonal, a lissajous, a tilt line, a ballyhoo or a cross, each fixture that goes backwards goes up when its twin goes down, and the panel does not say “Mirror”. If you invert alternate ones (2, 4 and 6) it is not a mirror: each one keeps its place in the wave.

Inverting pan or tilt in the Patch (in [“Limits”](patch.md#limits)) is a physical correction, for heads hung upside down or rotated: it makes them move like the others, so it does not count for the mirror of the FX. The mirror is made in the FX.

An FX has a single mirror, between its two halves. For a mirror within each row, with a wave in each row, make one FX per row and link them (**“Link”**): each one with its wave and its inverted half, all on the same clock.

### FX macros

On the right, the built-in **FX macros** by category: **Position** (circle, circle wave, eight, ballyhoo, pan sweep, can-can, pan in mirror, square, triangle, leaf, diamond, vertical eight, tilt wave, tilt saw, circle in mirror, criss-cross, breathing fan, zig-zag, tilt and light), **Intensity** (dimmer wave, chase, random, pulse, breathe, strobe, outside in, odd / even, snap wave, saw wave, inside out, centre-out chase, chase in threes, random strobe, random apart, dip chase, dip wave), **Colour** (rainbow, red / blue, fire, cyan / magenta, colour snap wave, white flash chase) and **Beam** (zoom, iris, focus, zoom wave, iris chase). A click applies the macro to the selection. “Pan in mirror” inverts the pan of the second half of the selection: a mirror with any number of heads; “Circle in mirror” turns the second half the other way round, “Criss-cross” inverts the pan of every other head and “Breathing fan” opens and closes the heads from the centre. “Tilt and light” raises the light of each head with its tilt: on at one end, off at the other (only on the fixtures that move). The intensity ones from “Odd / even” on, “Colour snap wave”, “White flash chase” and “Iris chase” come with “BPM of the show” on: they go at the tempo of the show, and the multiplier says how many cycles they make on each beat; the movement ones keep their own speed. “Dip chase” and “Dip wave” lower the light each fixture already has: raise its dimmer first, or they won't show (a dimmer at 0 in the programmer, such as the one another macro leaves, goes to full). “White flash chase” turns one fixture after another white over the colour it has. With RGB PARs and CMY heads together, “Rainbow”, “Colour snap wave” and “White flash chase” make one wave or chase over the whole selection. The colour ones, except “White flash chase”, put out what they don't move: the white, the amber and the UV (and the yellow in cyan / magenta), so a white below doesn't turn them pastel; “Rainbow”, “Colour snap wave” and “White flash chase” also move the cyan, the magenta and the yellow of the CMY heads, never the cyan of a fixture with red, green and blue. A macro removes the FX of what it sets to a value without moving it (the blue of “Colour snap wave” when “Fire” goes on), and a position one replaces the whole movement.

At the top, **“Search…”** filters by name, ignoring capitals and accents (“circ” finds “Circle”, “Circle wave” and “Circle in mirror”); **Esc** clears the search and gives the keyboard back to the command line. Below it, the buttons choose which macros are shown: **“All”**, **“Favourites”**, **“Position”**, **“Intensity”**, **“Colour”**, **“Beam”**, **“Any parameter”**, **“On the plan”**, **“Mine”** and **“This show”**. In a narrow window they are a single button with the category, which opens the list. When nothing matches, the panel says so, and **“Search in all”** looks for the same in “All”.

- **Click** a macro: it goes on the selection, as explained above. **Shift+click**: it is added **on top**: no FX of the selection goes (neither for a value nor for the movement); only an FX of the same parameter on the same fixtures is replaced, and a “Pan / tilt” one by a pan or tilt one, or the other way round (they use the same channels).
- With the mouse over a macro, its drawing turns into 8 dots that do what it would do: they light up like an intensity one, take the colours of a colour one or move like a position one. Only while the mouse is over it, and nothing is sent to the fixtures. A macro with an “On the plan” pattern draws the selected fixtures in their place instead of the 8 dots.
- **“Any parameter”**: sine, bump, saw up, saw down, triangle and pulse, on the parameter chosen on the left (the dimmer, the red, the zoom…). On the pan or the tilt alone they come with a smaller size. With **Pan / tilt** they are greyed out: choose another parameter; with the mouse over them, they say why.
- **“On the plan”**: eleven macros that travel over the 2D plan by where each fixture hangs: spiral, burst, implosion, rings, there and back, sweep, back to front, diagonal, lighthouse, propeller and rainbow spiral. Here the tiles are bigger and move by themselves, without the mouse: each one draws the selected fixtures in their place (seen from above, the audience below) and shows what it would do, sending them nothing. With no selection, it draws an example stage; with more than 100 fixtures, only some of them. They go on the parameter chosen on the left, at the tempo of the show. The dimmer goes from dark to full; another parameter starts from the value it has in the programmer (with none, the drawing uses the default value of the channel) and, if it is above half on most of the fixtures, the effect goes down instead of up. On the pan or the tilt alone they come with a smaller size, and with **Pan / tilt** they are greyed out. “Rainbow spiral” always goes on the colour. You can change the pattern, the width or the centre afterwards in “On the plan” of the FX.
- **“This show”**: the FX scenes of the open show, as macros: a click puts them on the selection. They are not changed from here; **“Duplicate in Mine”** makes a copy of your own.
- **“Favourites”**: the ones marked with **★** in their menu, in the order you marked them. They belong to this computer and work for all your shows.

Right click a macro, its **⋯**, or hold it down (a finger or the mouse) to open its menu: **“Favourite”** (not on the ones of “This show”); **“Change the shape”**, which puts the shape of the macro (the figure with its rotation and its pan and tilt inverts, or the mode) on the FX of its parameter on the selection and keeps the rest (the speed, the size, the timing, the phase and, of each fixture, its size, its invert, its shift and its delay; a dimmer at 0 goes to full when the FX now only lowers the light, and one at full goes back to the value of the macro when it now only raises it; without an FX on that parameter it is greyed out and says why); and **“Duplicate in Mine”**, a copy of your own (“… (copy)”). On yours, also: **“Update with the programmer…”** (it asks first: the macro takes the FX of the programmer and keeps its name and its place among the favourites), **“Rename”**, **“Export…”** (that one only) and **“Delete”**.

The **⋯** at the top: **“Export my macros…”** saves all of yours in a `.dtcfxlib` file, for another computer or to share them, and **“Import macros…”** adds them to “Mine”. A file that is not a library of FX macros changes nothing, and a notice says so. “Mine” holds up to 1000 macros: an import that would go past them changes nothing either, and with 1000 no other one is saved or duplicated. When a macro of the file is another version of one of yours, it asks: **“Replace”**, **“Keep both”** (the one of the file comes in with “(2)”), **“Skip”** or **“Cancel”** (nothing comes in); **“The same for the others”** answers for all of them. At the end it says how many it added, replaced and skipped.

**“Save as a macro…”** saves the FX of the programmer as a macro of your own, in **“Mine”**, for all your shows. Two FX of the same parameter (a circle on some fixtures and an eight on others) go in as one, each fixture with its own; if they didn't go at the same speed or with the same timing, the macro keeps the first one's and says so.

A macro of your own keeps what each fixture of the FX did, by its place in it (the order you selected them in):

- its base values: a fan of positions, different colours;
- what it did its own way: the shape, the size, the direction, the inversions (a mirror);
- its shift and its delay.

When you apply it, the first selected fixture gets what the first one had, the second what the second one had, and so on. With more or fewer fixtures, the first and the last get what the first and the last had, and the ones in between are spread out: fans, delays and halves stretch, and a mirror stays a mirror. What repeats every 2 or 3 fixtures (every other one backwards, two alternating colours) repeats the same way on any number of fixtures. Colour and gobo wheels, the prism and the shutter are not spread: each fixture takes the value of its nearest place. If they all had the same values and nothing of their own, the macro works on any selection, like the built-in ones. Macros saved fixture by fixture carry the mark **1·2·3**; hover over one to see how many fixtures it had.

**“FX macro on a group…”**, in the properties of a [SHOW](show.md#buttons) button and in a [mapping](mapeos.md) that plays a scene, puts a macro on a fixture group without going through the programmer: choose the group and click the macro. It makes a normal FX scene in the folder “FX macros”, named after the macro and the group, and the button or the mapping already plays it. What you have in the programmer doesn’t change. The fixtures are the ones the group has at that moment: if you change the group or the macro later, the scene stays as it is. Its size, its phase and its speed change live with a fader or a dial.

## Command line

The command line works like the one on a console. When you open Program it takes the keyboard: type and press **Enter**. Next to it you see what it has done, or why it does not understand.

| Command | What it does |
|---|---|
| `1 THRU 8` | Selects fixtures 1 to 8 (also `1 > 8` or `1 / 8`). `8 THRU 1`, in reverse order. |
| `1 + 3 - 2` | Adds and removes. `1,3,5` is the same as `1 + 3 + 5`. Starting with `+ 5` or `- 5` changes the selection you already have. |
| `GROUP 2` | Fixture group 2 (in the Patch order). `GROUP 1 THRU 3`: groups 1 to 3. |
| `ALL` | All the fixtures, in number order (after NEXT / PREV, it goes back to the whole selection). |
| `@ 50` | Dimmer at 50 %. `@ 5` is 50 % (a single digit means tens). |
| `@ FULL` / `@ OUT` | Dimmer at full or at zero. `@ @` is also full. |
| `@ 0 THRU 100` | Dimmer fan, from 0 % on the first to 100 % on the last. |
| `@ + 10` / `@ - 10` | Raises or lowers the dimmer by 10 %. |
| `POS 1`, `COL 2`, `BEAM 3`, `INT 4`, `PAL 5` | Applies the position, colour, beam, intensity or “All” palette with that number. |
| `LOCATE` | Locate. |
| `HIGHLIGHT` | Highlight (toggles). |
| `NEXT` / `PREV` | One at a time through the selection. |
| `REL` | Releases the edits of the selection. |
| `CLEAR` | Clears the programmer. |
| `@ 50 TIME 3` | Gets there in 3 seconds. `TIME 3` sets the **“Time”** of the header; `TIME 0` takes it away. |
| `5 THRU 8 COPY 1 THRU 4` | Fixtures 5 to 8 take the values and the FX that 1 to 4 have in the programmer. |
| `UNDO` / `REDO` | Undoes or redoes the last change of the programmer. |

You can chain them: `1 THRU 4 @ FULL COL 2` selects, sets the dimmer at full and applies colour palette 2.

The words also work in Spanish: HASTA, GRUPO, TODO, LLENO, TOPE, CERO, INTENSIDAD, POSICION, COLOR, HAZ, PALETA, LIMPIAR, RESALTAR, LOCALIZAR, SIGUIENTE, ANTERIOR, LIBERAR, TIEMPO, DESHACER, REHACER, IR, ATRÁS, GRABAR, ACTUALIZAR, ELIMINAR… and abbreviated: THR, FL, GRP (or G), CLR, LOC, HI, SIG, ANT, REL.

### Cuelist commands

They act on the **selected cuelist**: the one of the selected playback, the one you opened in Scenes or the last one you created.

| Command | What it does |
|---|---|
| `GO` | The next cue. |
| `BACK` | The previous cue. |
| `GO CUE 3` | Jumps to cue 3. |
| `CUE 3` | Loads cue 3 into the programmer (what the stage shows on it) to change it. |
| `REC` | Records the next cue. `REC CUE 2.5` records cue 2.5 (between 2 and 3). |
| `UPD` | Updates the cue loaded in the programmer or, if there is none, the one that is playing. `UPD CUE 4`, cue 4. |
| `DELETE CUE 4` | Deletes cue 4 and keeps the look of the next ones. |
| `PB 3` | Selects playback 3 of the current page (and its cuelist). |

If a command stops halfway (for example, the palette does not exist), what it already did stays done and only the part that still needs fixing is left on the line.

### History and on-screen keypad

- **↑ ↓** go through the last commands.
- **Esc** clears the line (with the line empty, Esc is “Stop all”; with groups isolated on the plan, the first one ends the isolation; during the fade of “Stop all with a fade”, Esc stops everything at once, even with text typed).
- The **keypad** button opens an on-screen keypad for touch screens, with numbers, THRU, @, FULL, OUT, GROUP, INT, POS, COL, BEAM, PAL, HIGHLIGHT, REL, CLEAR, NEXT, PREV, ALL, LOCATE, CLR and the cuelist keys (CUE, the decimal point, REC, UPD, GO, BACK, DELETE, PB). CLR empties the line; CLEAR, the programmer. It stays open while you choose fixtures.

## Recording

### The “Record” window

Press **“Record…”**:

1. In **Record into**, choose:
   - **“New scene”**: a static scene or, if the programmer has FX, an FX scene with its base values and its FX.
   - **“New cuelist”**: the programmer will be cue 1 of a new cuelist. With **“Put it on the first free playback”** ticked, it also appears in Playbacks.
   - **A cuelist that already exists**: it is recorded as one of its cues. The selected cuelist is chosen by default.
2. Type the **Name** (and, for a cue, the number in **Cue**: empty, the next one; `2.5` goes between 2 and 3).
3. For a new scene or cuelist: **“Add to group”** (or “No group”) and **“Priority (0-10)”**.
4. For a cue: **“Only this cue (what it changes doesn't go on to the next cues)”** and **“All the values (block cue)”** (also the values that are equal to what it tracks, so that it looks the same whatever the previous cues do). If the programmer holds more than one kind of attribute, **“What to record”** lets you choose only some of them: **Intensity**, **Colour**, **Position**, **Beam** and **FX** (the FX without the values of their channel, which go with their attribute). When the window opens, everything is on. If you record or update only some attributes, the programmer isn't cleared and keeps the rest.
5. Press **“Record”** (or “Record cue N”).

A cue stores only what the programmer changes compared with what the previous cues leave on stage. If the cue number already exists, it asks what to do: **“Merge”** (the programmer goes into the cue), **“Replace”** (the cue stores only what is in the programmer; it keeps its name and its times) or **“Insert after”** (a new cue between this one and the next one).

**“Clear the programmer after recording”** clears the programmer after each recording and update. The option is remembered.

### Snapshot

The **“Snapshot”** menu has:

- **“Save the edits into a scene”**: puts the values of the programmer into a static scene that already exists. The FX don't go in (a static scene has none) and a notice says so; to keep them, use **“Record…”**.
- **“Everything on stage into a new scene…”**: everything the lights show now (scenes, live edits and the mixer, without the grand master) becomes a new static scene, on every fixture that has light. If “Highlight” is on, you have to turn it off first (“Highlight off”). It leaves protected special effects out, even while they fire.
- **“Only the edits into a new scene…”**: with FX too (the new scene is an FX scene).

### Editing scenes and cues

- **A static or FX scene**: from Live or Scenes, **“Edit in the programmer”** loads it into the programmer. Change what you want and, in [Scenes](escenas.md), press **“Save the programmer in this scene”**.
- **A cue**: when you load it (double click the cue in Scenes, “Load”, or `CUE 3`), a bar appears: “Editing cue 3 of “Song 1””. Change the values and press **“Update ▾”**: **“Update cue 3 (the next cues follow)”** or **“Only this cue (the next cues keep their look)”**. The **×** stops editing the cue (the programmer keeps its values). **“Only some attributes…”** puts only the ones you choose into the cue (the colour, for example), and the rest of the cue doesn't change.

### Updating what is playing

With a show running, change what you want in Program and press **“Update…”**, in the header. A window lists what is playing and has some of the channels or FX you changed:

- Static and FX **scenes**, with the group that plays them.
- **The current cue** of each cuelist. If you tick a cue, **“Only these cues (the next ones keep their look)”** appears; without it, the change goes on in the next cues.
- **The palettes** those values come from. When you update one, every scene and cuelist that uses it changes; the window says how many there are.

What the lights show now comes ticked. What is under another scene says “another one shows over it” and comes unticked, and so do the palettes. Each item gets only the channels and the FX it already had: “Update” never adds new fixtures or channels to it. If you changed something that nothing playing has, the window counts it and it stays in the programmer; to keep it, use **“Record…”**. Changes to protected special effects stay there too (an update never fires one), and so does an FX on pan alone or tilt alone where a pan/tilt one plays.

Steps scenes, super scenes and Colour FX (mappings too) aren't in the list: change them in [Scenes](escenas.md). With **“Clear the programmer after recording”**, the programmer is cleared only if all it had is saved in what you updated.

## Clearing the programmer

- **“Reset all”** (or `CLEAR`): releases the whole programmer, values and FX.
- **“Reset selected”** (or `REL`): only the selected fixtures.
- The **×** of a card or of a fader: only that channel.
- The **Undo** and **Redo** arrows, next to the command line (also **Ctrl+Z** and **Ctrl+Y**, or `UNDO` and `REDO`), undo and redo the changes of values and FX, one by one, up to 100; moving a fader is a single change. Hover over them to see what they undo: “Undo: Colour · 6 fixtures”. The selection stays as it is. They start afresh when you load a scene or a cue, when the Patch changes and when a palette is updated or deleted. If you had loaded a cue and undo a **“Reset all”**, its values come back, but to update it you have to load it again.

What happens to the live edits when you play a scene, and their priority over the scenes, is decided in [Options](opciones.md#playback).

## Parking

**“Park”**, in the header (after “Reset selected”), parks the values the programmer holds on the selected fixtures: they go to the output with their [limits](patch.md#limits) (without the grand master), above everything, and the programmer lets them go. The values of the other fixtures stay in the programmer, and the programmer's FX are not parked. It is disabled when the selection has no values. If you change the limits later, what is parked doesn't change. A protected special effect is parked off. To unpark, use the fixture menu in the Patch (right click): see [Parking channels](patch.md#parking-channels).
