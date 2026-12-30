# Mappings

![The Mappings page](../img/mapeos.png)

**Mappings** (F8) lets you control the show from outside: **MIDI** controllers, **OSC** from another application, a desk through **DMX input** or the **keyboard**. A mapping links a control of your device (a pad, a fader, a key…) with something in the program (a scene, a master, a GO…). Mappings are saved with the show.

The page has three tabs, **“Mappings”**, **“Devices”** and **“Monitor”**, and the **“Check”** (the [rig check](patch.md#checking-the-rig)) and **“Learn”** buttons.

## Devices

In **“Devices”** you see the input devices the program finds, with their type (MIDI, OSC or DMX), their name and the universe they use. The controllers (MIDI and OSC) and the devices you already use come first, under **“Controllers and devices in use”**; then, under **“DMX inputs: interfaces and network”**, the other DMX inputs, with a line for each network card.

1. Connect the controller: it appears by itself (if it doesn't, press **“Search again”**).
2. Turn on its **“Input”**.
3. If the device has an output, turn on **“Feedback (LEDs)”** so that the program lights its LEDs or moves its motor faders.

On an Akai APC (APC mini, APC mini mk2 or APC40 mkII) or an SMC-PAD by USB, with its input and feedback on, **“Get ready”** appears. It puts the controller in the mode its mappings use and sends all its LEDs again. When it is plugged in again this is done by itself; use it if its LEDs are not right or after changing its mode.

An **OSC** device that is on shows **“Listens on port”** and **“Feedback to”** below, with its IP and its port. You can change them: they are saved in the show. If you leave them alone, the ports depend on the universe of the device. `127.0.0.1` only reaches this computer: to send the feedback to a tablet or to another computer, turn on the device with the address of your network card and type the IP of the other one in “Feedback to”.

A mapping of a device that is not connected is kept and works again when you connect the device (see [If a controller is disconnected](mapeos.md#if-a-controller-is-disconnected)). A controller with mappings that isn't connected, isn't enabled or doesn't open shows as serious in [“Check”](patch.md#checking-the-rig); if only its LEDs go out through another device's output, as a warning. Disabling the device that took its number doesn't remove it from the show: saving keeps the controller of the show.

The input of a MIDI device also brings its MIDI timecode (MTC) to the [“Timecode” cuelists](escenas.md#cuelist-options) that follow it. Turning on its **“Input”** is enough; no mapping is needed. The Art-Net one brings the timecode of the network in the same way.

### The music

Below the devices, **“The music (audio input)”** works as one more controller: its **bass**, **mids**, **treble** and **volume** move what you choose. For example, the bass moves the master of a group, a kick flashes the blinders and the treble raises the speed of an FX.

1. Press **“Learn”** and click what you want to move.
2. In the bar at the top, next to **“Or with the music:”**, press **Bass**, **Mids**, **Treble** or **Volume**.

- A **fader** follows the level. With its **minimum** and its **maximum** you choose between which values it moves.
- A **button** is held while the level is over its **threshold** (the line of the meter). It starts in **Flash** mode.
- **Gain**: how much the level rises. The program already adjusts by itself to how loud the music comes in.
- **Fall**: how long it takes to go down after a hit.
- **“Input”** turns the music off for all its mappings: as if it went silent. In the SHOW it is also in the [Rhythm](show.md#section-types) section, as **“The music drives the lights”**.

**Stop all** doesn't turn the music off: the next hit starts its own again. The arming of the special effects, the show stop, Blackout, Stop all and the fade to black can't be mapped to the music. While the **special effects are armed**, the music presses no button and moves no master, no dimmer of a scene and no fader of the playbacks or the SHOW (they stay where they were): only a hand fires them. The input is chosen in [Options › Audio](opciones.md#audio); these settings belong to the computer, not to the show.

### If a controller is disconnected

If you unplug an enabled MIDI controller while the program runs (or its cable comes loose, or a USB hub loses power), its row in “Devices” stays, with its universe and its mappings, and says in orange **“Waiting for it to be connected”**. What you were holding on it is let go of, as if you lifted your finger: a flash goes out, a fire of a special effect stops and a show stop you were holding doesn't get set (one already set stays set). The faders stay where they were and the armed special effects stay armed. A red message says it (“APC mini mk2 was disconnected. What it held was let go of; its mappings come back by themselves when it is plugged in again.”) and, if it has mappings, the [health pilot](directo.md#health-pilot) stays red until it comes back. Meanwhile nothing is sent to it, nor to another device in its place.

When you plug it in again, the program opens it by itself in a second or two and sends all its LEDs again; an Akai APC also goes back to its mode: “APC mini mk2 connected again: its mode and its LEDs, ready”. A fader with “Pick up the fader” that you moved while it was unplugged makes nothing jump: it has to pass through its value first. If only its input comes back, it works and says **“LEDs: waiting for them to be connected”** until its output comes back. The other MIDI devices are not touched: neither when this one is unplugged or plugged in, nor when a DMX USB interface is.

A show opened without its controller waits for it: it never uses another MIDI device in its place, it says so (“APC mini mk2 is not connected: its mappings will work once it is plugged in”; if it has mappings and “Check the rig when a show opens” is on, the notice of the check says it) and, when you save it, keeps its name. It works as soon as you plug it in.

If, when it comes back, Windows gives it the name of a second identical device (“2- APC mini mk2”), the program uses it as its own and says so (“APC mini mk2 connected as «2- APC mini mk2»”); the show keeps saving its name. If it comes back with any other name, its row waits: press **“Use another…”** and choose the device; its universe and all its mappings go to it (the show changes). The button is also on the MIDI controllers the program doesn't know, to move their mappings to another device that has none yet. Two controllers with exactly the same name can't be told apart: if you unplug one, the other may take its place until it comes back.

A connected controller that can't be opened (another program uses it) shows in red, **“Can't be opened: another program may be using it”**, with a message: close that program and the controller opens by itself within a few seconds. **“Search again”** looks for the missing ones and also closes and opens the connected controllers for a moment and sends them their mode and their LEDs again, in case one stopped answering; when the computer comes back from sleep, the program does this by itself. A new controller the show doesn't use appears in the list by itself; if it is an Akai APC or an SMC-PAD by USB, or has mappings in this show, a bar says it on the setup pages, **“New MIDI controller: …”**, with **“Enable”**. On the SHOW, in Live and with the SHOW locked there is no bar, which would move the buttons under your hand: a message at the bottom says it, “New MIDI controller: … · enable it in Mappings › Devices”, and the bar waits on the setup pages. It is never enabled by itself.

> **Not tested with real equipment:** only that Windows sees an APC mini mk2 unplugged and plugged in again into the same USB port. Still to be tested: the program with it, another USB port, unplugging and plugging it in very fast, coming back from sleep, another program using it, two identical controllers, the APC40 mkII and Bluetooth MIDI pads.

## Learn mode

The fastest way to create mappings is **Learn mode**:

1. Turn on the input of your device in “Devices”.
2. Press the **target** in the top bar (or **“Learn”** on this page). The controls that can be mapped are marked in **purple**; a number in the corner tells you how many mappings they already have.
3. Click a control of the program: a Live scene, a master, a mixer button, a playback…
4. The purple bar says “Move a control of your device or press a key for: …”. Move the fader, press the pad or press a key.
5. The program tells you “Mapped: …”. Go on with the next control.
6. Press **“Done”** (or Esc) to leave.

In Learn mode, **Shift+click** still uses the control instead of mapping it. **Esc** cancels the pending control; a second Esc leaves the mode. The “Mappings” button in the purple bar brings you to this page.

A control of the program can have several mappings (for example, a pad of a controller and a key).

> **Tip:** when you learn a button of an Akai APC or a pad of an SMC-PAD by USB, the mapping already comes with the LEDs in green while it plays. If you learn it from a SHOW button or a playback, it takes that colour instead of green (see [The colours of the SHOW on the pads](mapeos.md#the-colours-of-the-show-on-the-pads)).

### What can be mapped

- **Top bar**: the [health pilot](directo.md#health-pilot), GO, Stop, BeatGO, grand master, Blackout, Stop all and “Arm effects”.
- **Live**: each scene, ◀ ▶, Pause and Release groups in the header, and on each group its release, previous, next and master.
- **Mixer**: on each strip, the dimmer, the hue, the saturation, the strobe and its speed, and the Full, Blackout, Flash, Flash excl. and Full excl. buttons.
- **Program**: the palettes.
- **Playbacks**: the page names, page ◀ ▶, “Release all”, “Back”, the big GO, and on each playback its ×, its name (select), its three buttons and its fader.
- **SHOW**: the buttons and the faders (the whole fader, with all its elements), ◀ ▶ of the playbacks sections and the palettes of the [Palettes](show.md#palettes) sections (on the group chosen at that moment).
- **The tab bar** can't be: in Learn mode it keeps changing pages. To open a tab from a pad or a key, make a [“Go to a tab”](mapeos.md#go-to-a-tab) mapping on this page, and for a SHOW page, a [“SHOW page”](mapeos.md#show-page) one.

## The mapping list

In **“Mappings”**, each row shows the control of the device, what it controls and its behaviour. A purple dot marks a button and a blue one a fader. Click a mapping to edit it on the right, or press **“Add”** to create an empty one.

The keys and controller buttons of QLC+ cue lists can come in as mappings, and those of your cuelists go to the copy for QLC+ (see [Scenes](escenas.md#cuelists-and-qlc)).

## Editing a mapping

### Control

- **The type**: **MIDI**, **OSC**, **“DMX input”**, **“Keyboard”** or **“The music”** (its bass, mids, treble or volume).
- **Device**: a specific one or **“Any device”**.
- **MIDI**: **CC** or **Note**, its number (0–127) and the MIDI **Channel** (1–16).
- **OSC**: the path, for example `/scene/1`.
- **DMX input**: the **Channel** (1–512).
- **Keyboard**: the key, for example `Q` or `F9`.
- **“Learn the control”**: press it and move the control of the device to fill in all of the above.

### Drives

What the mapping does. The **buttons**:

| Target | What it does |
|---|---|
| Play a scene | The chosen scene (or “The selected scene”), in its group. **“FX macro on a group…”** makes a new one with an [FX macro](programar.md#fx-macros). |
| Scene N of a group | The scene that is in that position in the group (**Scene number**). |
| Release a group / Next scene of a group / Previous scene of a group | In one group or in “All groups”. |
| Blackout, Stop all, Pause all, Tap tempo, On the 1, BeatGO, GO, Stop | Like their buttons (GO and Stop choose the mode, as in the top bar: one of them is always on). The LED of Tap tempo flashes at the tempo of the show. |
| DMX input | Puts the [DMX that comes in](salidas.md#mixing-the-dmx-that-comes-in) in the lights and takes it out. Off if the show has no inputs. |
| Palette | The palette on its own fixtures or on a fixture group, with its fade in and fade out times. |
| Mixer: full, blackout, flash, exclusive flash, exclusive full, strobe | On the chosen mixer strip. |
| Playback: GO, back, pause / back, flash, release, select | On a playback. |
| Playback: go to a cue | Jumps to the given **Cue** (1 is the first one in the list). |
| GO of the selected playback / Back of the selected playback | Like the big GO and “Back” of Playbacks. |
| Playback page N / next / previous | Changes the playback page. |
| Release all playbacks | Like “Release all”. |
| Arm the special effects | Arms or disarms the [protected special effects](directo.md#protected-special-effects). |
| Show stop (hold 1 s) | Held for a second, puts the [show stop](directo.md#show-stop) on or takes it away. |
| Bring back what was playing | For 10 s after Stop all or Release groups (in “All groups”, not in a single one), starts again what they stopped; after an unexpected close, it also brings back what was playing before the close (its LED is lit while it is offered). |
| Fade to black | Takes the light down over its **Time** (3 s by default; the list shows “Fade to black — 3 s”) and then puts Blackout on. |
| Live health | Says you have seen the problems of the [health pilot](directo.md#health-pilot): its pad stops blinking. It changes nothing else, and the actions of the cues never press it. |
| Go to a tab | Opens the page you choose below, also when it is hidden on the bar. See [Go to a tab](mapeos.md#go-to-a-tab). |
| SHOW page / Next SHOW page / Previous SHOW page | The SHOW on screen on that page, also locked. See [SHOW page](mapeos.md#show-page). |
| Shift: held, the controls do something else | While you hold it, the controls do their **“With Shift held”** mappings. See [Shift and banks](mapeos.md#shift-and-banks). |
| Bank: next 8 groups / Bank: next 8 scenes | The mappings that follow the banks go to the next 8; after the last ones, to the first ones. |
| Send OSC / Send MIDI | Sends a message to another program, such as the video. See [Send OSC and MIDI](mapeos.md#send-osc-and-midi). |

The **faders**:

| Target | What it moves |
|---|---|
| Grand master | The GM. |
| Master of a group | The master of that group. |
| Live speed of a group | The live speed of the scenes playing in that group (×1 in the middle). |
| Live dimmer of a scene / Live speed of a scene / Live size of a scene / Live phase of a scene | The live sliders of the chosen scene (or “The selected scene”). The size (0–200 %, 100 % in the middle) and the phase (0–359°) are those of its FX. |
| BPM | The tempo. |
| Mixer: dimmer, hue, saturation, strobe speed | On the chosen strip. |
| Fader of the SHOW | A whole SHOW fader. |
| Playback: fader | The fader of a playback. |
| Cue speed (all cuelists) | The [speed of every cuelist](playbacks.md#cue-speed): ×0.1 at the bottom, ×1 in the middle, ×10 at the top. |
| Live time of a playback / Live time of the selected playback | The [time of the cue](playbacks.md#live-time) that is fading. As a fader: the time it started with in the middle, ×0.1 at the bottom and ×10 at the top. As an encoder or with presses: 10 % more or less a step. |

For playbacks you choose the **page** (“Current page (follows)”, which follows the page on screen, or a fixed one) and the **Playback** number. With **“Or a cuelist or a scene, wherever it is”** the mapping acts on that cuelist or scene on whichever playback it is. In “go to a cue” you see which cue it takes you to now (“Now: cue 3 of Song 1”).

### The selected scene

In “Play a scene”, “Live dimmer of a scene”, “Live speed of a scene”, “Live size of a scene” and “Live phase of a scene”, the list of scenes starts with **“The selected scene”**. That mapping acts on the last scene you pressed.

- **These select a scene**: pressing it in Live, on a SHOW button, on a controller or on the phone, and starting it with “Next scene of a group” or “Previous scene of a group”.
- **These don’t change it**: the SHOW faders, the playbacks, the actions of the cues and “Try” in Scenes.
- It stays selected when it stops. It is not saved: when you open a show or start a new one there is none.
- Under the list you see which one it is now (“Now: Verse”). With none, the mapping does nothing and its LED stays off.
- A button plays, stops or flashes the scene selected at the moment you press it, in its group and following GO / Stop. Its LED shows the state of that scene.
- On an absolute fader, **“Pick up the fader (no motor)”** is switched on: when the scene changes, the level doesn’t jump. The fader takes over when it reaches the level of the new scene. You can switch it off.
- In Live, the selected scene has a thin bar along its bottom edge, while a mapping uses “The selected scene” or in Learn mode.

Example: the pads of the APC play scenes, and so they select them. A knob goes to “Live speed of a scene” › “The selected scene”. The knob changes the speed of the last scene you pressed.

### Go to a tab

**“Go to a tab”** opens a page of the program from a pad, a key, OSC or a DMX input, also when it is hidden on the [tab bar](index.md#the-tab-bar). Choose the tab below **Drives**. This way any tab can have a key, also those without an F key, such as [Monitor](monitor.md). And a row of pads of an APC can work as a tab bar.

- It acts on the press and has no **Behaviour**.
- It never asks for the password: if the screen of that page is locked, the page doesn't change and a notice says so.
- It does nothing with the SHOW locked or with a dialog or a menu open: no page changes behind them.
- In Learn mode, with a control pending, pressing the pad learns it and doesn't change the page.
- Its LED shows **“On screen”** while that page is shown and **“Another page”** otherwise.
- It can't be taken to the SHOW or pressed from the phone or from a cue: the phone never changes the page of this computer.
- A mapping to a tab this version doesn't have (from a show made with a newer version) is kept as it is and does nothing: the list shows “(not in this version)” and “Check” counts it among the mappings that drive nothing any more.

Not tried on the controllers.

### SHOW page

**“SHOW page”** puts the SHOW on screen on the page you choose below **Drives**. **“Next SHOW page”** and **“Previous SHOW page”** go to the page next to the one the SHOW has now. This way a row of pads changes the pages of the SHOW without touching the screen, also in the kiosk.

- It acts on the press and has no **Behaviour**.
- It also works with the SHOW locked (the kiosk), without unlocking it, and never asks for the password.
- It does nothing with a dialog or a menu open. After the last page, “next” does nothing, and before the first, “previous” neither: it doesn't wrap around.
- It follows its page even if you move or rename it. If you delete it, the list shows “deleted page”, it does nothing and “Check” counts it among the mappings that drive nothing any more.
- In Learn mode, with a control pending, pressing the pad learns it and doesn't change the page.
- Its LED: in “SHOW page”, **“On screen”** while the SHOW is shown on that page and **“Another page”** otherwise; in “next” and “previous”, on while there is a page to go to.
- It can't be taken to the SHOW or pressed from the phone or from a cue.

Not tried on the controllers.

### Send OSC and MIDI

**“Send OSC”** and **“Send MIDI”** send a message to another program, such as the video or the sound, along with the lights. A mapped control, a SHOW button, a cue in its actions when it starts, and a scene when it starts or stops (in Live, in its properties, **“Messages…”**) can send them.

- **OSC**: the **address** (for example, `/layer1/clip2`), the **value**, and the **IP** and the **port** of the other program. In the value, `1` is a whole number, `0.5` a decimal and anything else a text; empty, the message goes without a value. The IP `127.0.0.1` is this same computer.
- **MIDI**: the **device**, the **message** (note, control or program change), the **channel**, the **number** and the **value**. The device needs its input and its feedback on in **Devices**. A note is released by itself at once.
- **“Send it now”** sends it, to try it.

A control or a button sends when you press it; nothing goes when you release it. The messages of a scene are saved in the show, but they aren't copied when you duplicate it. Bringing back what was playing sends its start messages again; updating a scene while it plays doesn't.

### Send the tempo of the show

A MIDI device can get the BPM of the show as a **MIDI clock**: the video program or a drum machine then go with the lights. In **Devices**, turn on its input, its feedback and **“Send the tempo”**. It is saved in the show. The controllers the program knows don't have this option.

- For another program on this computer you need a virtual MIDI port. In that program, choose the port as its clock input.
- When you turn it on, it gets a “Start” on the first beat of the next bar. **“On the 1”** sends another one at that moment.
- If you use the **Tap**, the clock gets to the new beat within a couple of beats, with no jumps.

Not tried with a video program.

### Shift and banks

With **Shift**, a pad or a fader can do two things. Map a button of the controller to “Shift: held, the controls do something else”. While you hold it:

- The controls that have a **“With Shift held”** mapping do only that one. The others stay the same.
- Their LEDs show what they do now, and the faders with “Pick up the fader” must reach their level again.
- Letting go of a pad releases what it pressed, even if you let go of Shift first.

To learn a mapping with Shift, hold Shift and move the control: the list shows it as “Shift + …”. There is one Shift for all the controllers.

The **banks** reach past the first 8 groups and scenes. Each press of “Bank: next 8 groups” or “Bank: next 8 scenes” goes to the next bank, and a message says which one is shown. The mappings with **“Follows the banks”** change: in the second bank, the one for group 1 is for group 9 and the one for scene 3, for scene 11. Where there is no group or scene, the pad goes dark.

Not tried on the controllers.

### Behaviour

On **buttons**:

- **“Toggle: each press on / off”**: each press turns it on or off. On a scene it is called **“Press: follows GO / Stop”**: it plays it or stops it as GO and Stop of the top bar say.
- **“Flash: while pressed”**.
- **“Only on”** / **“Only off”**.

Playback buttons act when pressed, except flash, and do not have this option.

On **“Arm the special effects”**, “Toggle: each press on / off” arms or disarms, “Only on” arms, “Only off” disarms and “Flash: while pressed” keeps them armed while you hold it. **“Show stop”**, **“Bring back what was playing”** and **“Fade to black”** don't have this option: the show stop counts how long you hold and when you let go (if the release message is lost, it still changes after the second, and the next time works as always); the other two act when pressed. Cue actions never arm the effects, put the show stop, bring back or fade to black.

The flash of a playback uses the attack and decay of that playback (see [Playback properties](playbacks.md#playback-properties)). With “Or a cuelist or a scene, wherever it is”, it uses those of the first playback that holds it; if it is on no playback, it is instant. With “Toggle”, a press during the decay brings it up again.

On **faders**:

- **“Absolute: follows the fader”**.
- **“Incremental: each press one step”** (for buttons that go up or down).
- **“Relative: endless encoder”** and **“Relative: encoder, 1 up and 127 down”** (endless encoders).
- **“From”** … **“to”**: the range, from 0 to 100 %. **“Invert”** turns it round.
- **“Step %”** and **“Loop”** (incremental and relative).
- **“Pick up the fader (no motor)”** (absolute): the controller fader only moves the level after it reaches it, with no jumps. A motor fader doesn’t need it. On the A/B fader of a playback, the first value it sends only tells where it is; after that, the controller fader must reach the one on the screen.

### Feedback

With MIDI or OSC, **“Feedback”** makes the program **light the button of the device** or **move its motor fader**. Only what changes is sent.

A motor fader (absolute) doesn’t move while you move it. The program waits until you leave it still for 0.4 s, and only corrects it if its target ended at another value, for example because something else changed it. While you don’t touch it, the screen, another playback page or another control move it at once. Encoders and buttons don’t wait.

For the LEDs of MIDI buttons:

1. In **“LEDs of”**, choose **“Any controller (numbers)”** or your controller: **Akai APC mini**, **Akai APC mini mk2**, **Akai APC40 mkII** or **SMC-PAD**.
2. For **“On”**, **“Off”**, **“Paused”** and, on scenes, **“Fading”**, choose the colour from the swatches (on an APC) or type the value (0–127) for any other controller.
3. On the RGB pads, also choose how they light up: **“Dim”**, **“Full”**, **“Pulsing”** or **“Blinking”** on the APC mini mk2 and the SMC-PAD, and **“Solid”**, **“Pulsing”** or **“Blinking”** on the APC40 mkII. When pulsing or blinking, the pad alternates between the colour and dark. If you choose nothing, “On” lights **“Full”** (**“Solid”** on the APC40 mkII), “Off” **“Dim”** (**“Solid”** on the APC40 mkII) and “Fading” **“Pulsing”**.

**“Fading”** (on “Play a scene” and “Scene N of a group”): switch on **“Own colour while fading”** and the button shows that colour while the scene fades in and while it fades out. On a cuelist, it shows while its cue fades. Without it, the fade in shows as “On” and the fade out as “Off”. A scene that is paused or waiting shows as “Paused”.

When you learn a pad of an Akai APC: **“Arm the special effects”** lights red while they are armed and dark otherwise (red at 100 % on the APC mini mk2); **“Show stop”**, red while it is on and red blinking while you hold it; **“Bring back what was playing”**, yellow while it can (pulsing on the APC mini mk2 and the APC40 mkII); **“Fade to black”** lights while it fades. Buttons with a single LED light as usual (the show stop blinks while you hold it). Not tried on the controllers.

**“Live health”** has four states: **“New error”**, **“All well”**, **“Warning”** and **“Error seen”** (this one always with its colour: it has no switch). When you learn it on a pad of an APC mini mk2 or an APC40 mkII: magenta blinking with a new error, magenta with an error seen, orange with only warnings and dark when all is well (a lit green pad means “playing” in the templates). On a pad of either one made by hand (chosen in **“Drives”**, also on a pad that drove something else), if you choose nothing, “New error” lights **“Blinking”** and “Error seen” **“Full”** (**“Solid”** on the APC40 mkII) with the colour of “New error” (or that of “Fading”, if it brought one from a scene) unless you choose another; what you choose in its rows wins. A pad that drove something else keeps its colours and the way “Warning” lights, unless that would look the same as “New error” or “Error seen”: then “Warning” turns **“Pulsing”**; if it was green, choose other colours, because a lit green means “playing”. The first-generation APC mini has no other colours: red blinking with a new error, red with one seen and yellow blinking with warnings; keep it away from the pad of “Arm the special effects”. On a pad of the first-generation APC mini made by hand, blinking is just another swatch (the ones marked “~”, such as “Red, blinking”), and on another controller just another number: each state lights with the swatch or the number it has, and “Error seen”, without one of its own, like “New error”. Pressing it means “got it”: the problems now, warnings too, are seen and the pad stops blinking; a new one makes it blink again. The pad of a controller that is unplugged can't show anything. Not tried on the controllers.

The controller LEDs turn off when you close the program, delete a mapping or move it to another control, open another show or turn off the device or its feedback.

### The colours of the SHOW on the pads

An RGB pad of an Akai APC (APC mini mk2 or APC40 mkII) that you learn from a **SHOW button** lights with the colour of that button: full while it plays, dim while it is off (on the APC40 mkII, a darker shade of the same colour) and pulsing when paused. If you change the colour of the button, the pad changes with it, and if you move the button within its section, the pad follows it. A button in **“Flash: while pressed”** gives a pad in flash. The first-generation APC mini only has green, red and yellow: the pad takes the closest one and goes dark when nothing plays; with a blue, cyan, violet, white or grey button it keeps its own colours. A button without a colour of its own gives the pad the blue it has in the “Dark” theme and on the phone, even if you use another theme.

The pads you learn from the buttons of a **playback** (GO, Pause/Back, Flash) take the colour of the playback: its own or, if it has none, that of its scene type. They follow the playback in that slot: if you change the playback page, they take the colour of the one on the new page; with the slot empty, they stay as they were.

In the mapping editor, **“LED colour”** says where it comes from (“Of the SHOW button: Red · Main”):

- **“Find on the SHOW”**: the SHOW buttons that do the same as the mapping, with their colour. Choose one and the pad takes its colour.
- **“Own colours”**: removes the link. The pad keeps the colours it has and you can choose them in the swatches.
- **“Off”**: **“Its colour, dim”** or **“Dark”**.

If its button is no longer there (for example, you deleted its section), the pad takes the colour of the button that does the same elsewhere on the SHOW; if there are several of different colours, it keeps the ones it had until you choose one. Stop all, tap and BeatGO have no state: their pad lights dim and goes full while you hold it. The pads of **“Arm the special effects”**, **“Show stop”**, **“Bring back what was playing”**, **“Fade to black”** and **“Live health”** always keep their own colours; buttons with a single LED and keys have no colour.

For the pads of a controller that already has mappings (for example, from “Map it all”), open **“Map it all”** on its row in “Devices” and choose **“Take the colours of the SHOW”**. Each pad that does the same as a SHOW button takes its colour, and the buttons of a playback with no button on the SHOW take that of the playback. A message says how many pads took a colour and how many do the same as buttons of several colours: for those, choose one with “Find on the SHOW”. Pads that already take a colour don't change.

In the mapping list, a square shows the colour each pad lights with, with a link if it is that of a SHOW button or of a playback. The link is saved with the show.

> **Not tested with real equipment:** how close the colours of the pads are to those on the screen, whether dim is easy to tell from off, the dark shades of the APC40 mkII and the timing of the MIDI messages. The colours come from the colour table of each controller.

### Duplicating and deleting

**“Duplicate”** creates a copy of the mapping (useful for another device or channel) and **“Delete”** removes it. It asks first. In the list, **↑** and **↓** go from one mapping to another, **Del** deletes the selected one and **“Search…”** filters it.

## Keyboard

Keyboard mappings work on any page and take priority over the program shortcuts that use the same key. They do not fire while you are typing in a text field (in Program, while the command line has the keyboard) or with Ctrl or Alt held down. SHOW buttons also have their own key, which works only on the Show page (see [Show](show.md#button-options)). The **Pause** key is the one of the [show stop](directo.md#show-stop) (pressed twice) and can't be learnt. If a show already had a mapping on Pause, Pause goes on doing what that mapping does and not the show stop, which goes on with a SHOW button, a pad or the phone: when it opens a message says so once (“This show maps the Pause key: …”), its row shows in orange (“Key PAUSE (instead of the show stop)”) and the editor warns under the key. Delete it or give it another key to have the show stop on Pause. A keyboard mapping to “Show stop” on another key is held for 1 s, like a pad (on a laptop without Pause); if the program loses the keyboard while you hold it (another window, a Windows message), it is let go and nothing changes.

## Templates for Akai APC

**“Map it all”** assigns a whole controller in one go. It is on each MIDI device in the “Devices” tab:

1. Press **“Map it all”** on your controller.
2. Choose the template:
   - **“Akai APC mini → Groups”** / **“Akai APC mini mk2 → Groups”**
   - **“Akai APC mini → Playbacks”** / **“Akai APC mini mk2 → Playbacks”**
   - **“Akai APC40 mkII → Playbacks”**
   - **“SMC-PAD → Groups”** (see [The SMC-PAD by USB](mapeos.md#the-smc-pad-by-usb))
3. Read what each control does and press **“Map”**. The mappings that device had are replaced; if its input was off, it is turned on.

**→ Groups** (APC mini and mk2): each column of pads plays the scenes of a group (green: playing; yellow: ready; off: no scene). The faders are the group masters and the last one is the grand master. The buttons under the pads release the groups; the ones on the right are group bank, scene bank, pause, tap, BeatGO, previous, next and flash. With Shift held, each pad flashes its scene, each fader is the speed of its group, and the first button on the right is blackout and the last one, stop all. The faders pick up the level.

**→ Playbacks** (APC mini and mk2): each column is a playback 1-8 of the current playback page: its fader (it picks up the level) and, from the bottom, GO, Pause/Back, Flash and its first 5 cues (cue 1 at the top). The button under the pads releases it. The last fader is the grand master; the buttons on the right are previous and next page, GO and Back of the selected playback, blackout (with Shift), tap, BeatGO and stop all (with Shift). If the fader of a playback is A/B (see [The fader](playbacks.md#the-fader)), each travel of the APC fader is a GO whose fade you make by hand.

**→ Playbacks** (APC40 mkII): each track is a playback 1-8 of the current page: its fader, GO on the track button, Pause/Back on S, Flash on the record arm, select and release, and its first 5 cues on the clips (green: playing; pulsing green: the next one; dim blue: the others). The scene buttons go to pages 1-5, the bank buttons change the page and the group, and Play and Record are GO and Back of the selected playback. The device knobs are the faders of playbacks 9-16 and the track knobs are the masters of the first groups.

The APC mini mk2 goes into Session mode on its own, and the APC40 mkII into Ableton mode: when the program starts, when you open a show, when you turn on its feedback, when you plug it in again and with “Map it all”. In Note or Drum mode, the pads of the mk2 do not reach the mappings.

> **Tip:** after “Map it all”, each control appears as a normal mapping in the list: you can change any of them, or delete it, without touching the others.

**Your templates:** in the same menu, **“Save its mappings as a template…”** saves the mappings of the controller, with the colours of its LEDs, in a `.dtcmap` file. **“With a template of mine…”** applies it to any controller, in this show or in another one, and replaces the mappings of that device. Each control goes to what has the same name in that show (its scene, its group, its palette or its SHOW page); playbacks go by their page and their number. What is not there is left with nothing to do, and a message says how many things are missing. The mappings of SHOW faders only pass between shows with the same pages, such as two versions of the same show. Use it on a controller of the same model: each model has its own notes and colours.

## The SMC-PAD by USB

The **SMC-PAD** (16 colour pads, 8 knobs and 5 buttons) takes its colours from the program when it is **connected by USB**: enable it in “Devices” under its name, **SMC-PAD** (its other ports, “MIDIIN2 (SMC-PAD)” and “MIDIIN3 (SMC-PAD)”, are not needed). Its pads have the same colours as those of the APC mini mk2 and light in the same ways, also with the [colours of the SHOW](mapeos.md#the-colours-of-the-show-on-the-pads). Its knobs and buttons can be mapped, but have no light.

- **By Bluetooth** it is mapped just the same, but its pads take no colours. If you had already mapped it by Bluetooth, connect it by USB and, in the row of its Bluetooth port, press **“Use another…”** and choose **SMC-PAD**: all its mappings go to the USB port, now with colours.
- **“Map it all” › “SMC-PAD → Groups”**: each column of pads plays the first 4 scenes of a group, from the top (green: playing; yellow: ready; off: no scene): the groups 1-4 with PAD BANK lit and 5-8 with it off. The knobs are the group masters and pick up the level. ◀ changes the bank of groups, ▶ the bank of scenes, play is BeatGO, stop is stop all and record is Shift. With Shift held, the pads play the scenes 5-8, the knobs are the speeds of the groups, play is tap and stop is blackout.
- **With PAD BANK off**, the notes of its pads change with the octave of the device. The template uses the one it has when it is plugged in.
- **While you press a pad**, the device changes its light on its own; when you let go, the colour of the program comes back.
- **Its own colours are not lost**: the program saves nothing in its memory. They come back when you disable it, turn its feedback off, close the program or unplug it.

> **Not tested with real equipment:** on a real SMC-PAD its colours, its brightness and the pulse have been seen, with a separate test. Still to be tried: using it with the program in a show, for hours, and another version of the device.

## Monitor

**“Monitor”** shows the **messages in and out**: the time, **IN** or **OUT**, the device (or “Keyboard”), the message and its value. Move a control of an enabled device to see what it sends. **“Clear”** empties the list. The same monitor, with the same list, is on the [Monitor](monitor.md#inputs) page, next to the DMX output and what is playing.

The Monitor shows the mode changes the program sends as **OUT**: “SysEx · Session mode” on the APC mini mk2 and “SysEx · Ableton mode” on the APC40 mkII.

The green light of the target, in the top bar, blinks with each message that comes in.

## Alt+click

Outside Learn mode, **Alt+click** on a control that can be mapped takes it to the SHOW: see [Show](show.md#bringing-any-control-to-the-show).
