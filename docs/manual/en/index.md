# DMX Total Control manual

DMX Total Control is a free program to control DMX lighting from a Windows computer. It is made for live work: you play scenes by groups, program fast with the programmer, run cuelists with GO on the playbacks and, if you like, build your own touch screen (the SHOW) and use it from your phone too.

With DMX Total Control you can:

- Patch the fixtures of your rig with a library of thousands of definitions, plus the Open Fixture Library, GDTF-Share, GDTF import and your own fixtures.
- Give dimmer, colour, position, gobos and any other channel to the selected fixtures, with palettes, FX and a command line.
- Record static scenes, steps, FX, super scenes with a timeline and audio, and cuelists with tracking.
- Play them in Live by groups, on the Playbacks with GO or from your SHOW.
- Send DMX out through DMX USB interfaces, Art-Net or sACN, and control everything from MIDI, OSC, DMX input or the keyboard.
- Check the rig before the show: outputs, network, controllers, fixtures without their definition, the plan and more, with a click to where it is fixed.

Shows are saved as `.qxw` files, the same format QLC+ uses, so you can open shows made with QLC+. QLC+ does not read cuelists: to take them to QLC+, save a copy for QLC+ (see [Scenes](escenas.md#cuelists-and-qlc)). If the program is already open and you open a show from the Explorer (double-click on the file), it opens in that same window, which comes to the front (it asks about the unsaved changes first). If it is still starting, it waits up to about 30 s; if it doesn't answer by then, it tells you in a message and doesn't open a second program: there are never two at once sending to the same interface. If it can't write in its data folder, the message says that.

## How to open this manual

Press **F12** or the **“?”** button in the top bar. The manual opens on the right side of the window, on the page that explains the page you are on: if you are in Program, it opens on [Program](programar.md). Links take you to other pages of the manual; from the panel you can go back to the previous page or to this “Contents” page. You can also open it from Options › Help › **“Open the manual”**.

## The guide and the example shows

- **The first steps guide**: a card at the bottom right that takes you through the pages in five steps (the fixtures, a look, a scene, Live and the playbacks). It appears the first time you open the program; after that, in Options › Help › **“Start the guide”**. You can use the pages while it is open. See [First steps](primeros-pasos.md).
- **The example shows**: ready-made shows to open and try. They are in the **▾** arrow next to “Open”, in **“Examples”**:
  - **Primeros pasos** (first steps): the guide's practice show, with 4 PARs, 2 moving heads and the empty group “Mis escenas”.
  - **Bolo pequeño** (a small gig): PARs at the front and at the back, strobes and a smoke machine. Colours, effects and general looks in three groups, and a SHOW page made with them.
  - **Concierto con cabezas móviles** (a concert with moving heads): colour and position palettes, a mirrored circle and a song as a cuelist on the playbacks.
  - **Sala con playbacks** (a venue with playbacks): one cuelist per song on the first playback page and a SHOW with those playbacks.

The examples open like any show: if you save changes, use “Save as…” to keep the example as it was.

## The program window

The window has three parts: the top bar, the sidebar with the pages, and the page you are using.

### The pages

| Page | Key | What it is for |
|---|---|---|
| Live | F1 | Play the scenes by groups and use the mixer |
| Show | F2 | Your show screen: buttons, faders, dials, groups, clock… |
| Playbacks | F10 | Faders with GO, pause and flash for cuelists and scenes |
| Program | F3 | Select fixtures, give them values, FX and palettes, and record |
| Scenes | F4 | Create and edit scenes, effects, super scenes and cuelists |
| Patch | F5 | The fixtures of the rig, their addresses, groups and 2D plan |
| Fixtures | F6 | Create your own fixture definitions |
| Outputs | F7 | Universes and DMX interfaces |
| Mappings | F8 | MIDI controllers, OSC, DMX input and keyboard |
| Monitor | — | What goes out by DMX, what comes in and what is playing |
| Plan | — | The plan of Program on a whole page, with the groups |
| Options | F9 | Program settings, fixture library and updates |

**F11** puts the window in full screen or returns it to its size. If a page is locked, it shows a padlock in the sidebar and asks for the password when you open it, if there is one (see [Options](opciones.md#show-and-lock)).

At the bottom of the sidebar are the program version and the **CPU** it uses (“CPU 12 %”, all the computer's cores together). From 70 % it turns orange, and from 90 %, red: the output can lose its timing. Close other programs or stop some effects. With the mouse over it, it also says how much the whole computer uses. The [health pilot](directo.md#health-pilot) warns when the CPU stays high or frames come late, also with the SHOW locked, when the sidebar isn't shown.

### The tab bar

The tabs of the sidebar can be ordered and hidden on each computer. Right-click the bar, or press and hold a tab, to open its menu: **Hide**, **Move up**, **Move down**, the **Hidden tabs** (to open one without putting it on the bar), **Add a tab**, **Customize the bar…** and **Reset the bar** (the tabs as when the program was installed). **Customize the bar** (also in [Options](opciones.md#general)) shows every page in order, each with its arrows and the **On the bar** switch. Changes show at once and are saved on this computer, not in the show. Tabs only change their order with the arrows or with Move up and Move down, never by dragging them.

- **Options** is never hidden: it is the way back to this list.
- Hiding is not locking: a hidden page still opens with its F key, a “Check” link or a [“Go to a tab”](mapeos.md#go-to-a-tab) mapping, and what is mapped still works. While it is on screen, its tab is dimmed at the end of the bar, and its menu has **Put it back on the bar**. To protect it, lock its screen.
- **SHOW pages on the bar**: a page of the [SHOW](show.md#pages) can have its own tab. Fix it with a right click on its name › **“Fix it on the tab bar”**, or from **Add a tab › Pages of the SHOW**. Their tabs go together at the end, after the tabs of the program, and are saved with the show, not on this computer: this way the usual tabs don't change place from one show to another. **Move up** and **Move down** order them among themselves; **Take it off the bar** removes its tab, and the page stays in the SHOW. In **Customize the bar** they are listed apart, under “Pages of the SHOW”.
- The **Show** tab (and **F2**) opens the SHOW on a page that is not fixed: the one shown, or the last of them you saw (if all of them are fixed, the SHOW as it is). While a fixed page is shown, its tab is lit, not the Show one.
- **Add a tab › New page of the SHOW** makes a page, fixes it on the bar and opens it: **“Blank page”** (to build it in edit mode), **“Stage manager”** (the clock, a countdown, notes and what is playing), **“Special effects”** (arming them, the show stop and the fade to black, and a flash button for each scene that fires a protected effect), **“Mixer”** (the live mixer, the grand master and the masters of the groups) or **“Palettes”** (the palettes in big buttons with the fixture groups above, to put them on and take them off live; see [Palettes](show.md#palettes)).
- With Setup locked, changing the bar (hide, add, move, customize or reset) asks for the password. Fixing, removing or moving a SHOW page, or making one, changes the show: it also asks for the password with SHOW editing locked.
- **Ctrl+1** to **Ctrl+9** open the first to the ninth tab of the bar, in its order, the SHOW pages too. The F keys always open their page, wherever its tab is.
- If the tabs don't fit, the bar scrolls with the wheel or with a finger. When it moves by itself (you opened a page with a key, a link or a mapping, or its tabs changed), it ignores taps for half a second.
- New pages that an update brings arrive hidden, marked “New” in the menu and in Customize the bar, such as [Monitor](monitor.md) and [Plan](programar.md).

### The top bar

![The top bar with the health pilot: all well, and an error](../img/piloto.png)

From left to right:

- **The health pilot**: the program's icon has a green dot while all is well. If something fails, the program's name is replaced by what is wrong, in orange (a warning) or on a red background (an error), also with the SHOW locked. Click it to see the list and open the page where it is fixed (see [Health pilot](directo.md#health-pilot)).
- **The show**: its name. A dot **●** in front warns you that there are unsaved changes; if autosave is on, you also see the time of the last recovery copy (“recovery copy …”). With the [second copy](opciones.md#second-copy), **“· no second copy”** in orange says the last Save isn't in its folder yet (the stick isn't plugged in); the pilot says it too.
- **File**: “New show (Ctrl+N)”, “Open (Ctrl+O)”, the **▾** arrow with the recent shows, the previous versions of the show, the recovery copies and the “Examples”, “Save (Ctrl+S)” and “Save as…” (Ctrl+Shift+S).
- **The cube**: the [3D visualizer](opciones.md#3d-visualizer), only when it is on this computer (not with the SHOW locked). It opens it with this show and sends it the DMX output; connected, it is highlighted.
- **Rhythm**: **“GO”** and **“Stop”** change what the scene buttons do (in Live, the SHOW, the mappings and the phone). With **GO** on, pressing a scene plays it and the next presses mark its rhythm, without ever stopping it; with **Stop** on, pressing a scene stops it. One of the two is always on, and the program starts in **GO** ([Live](directo.md#rhythm-of-a-scene-with-steps)). Each button of a playing scene with steps, cuelist or FX at “BPM of the show” (in Live, the SHOW, the playbacks and the phone) holds a **bar split in two** that lights one side and then the other on each step (on an FX, on each beat): this way you see the rhythm of each one. Next come **“BeatGO”** (next division of the scenes driven by BeatGO, also with the G key) and **“Pulse”**, which listens to the audio input of the computer (chosen in [Options](opciones.md#audio)): each peak that crosses the line of the meter moves the scenes driven by Pulse. Drag the line of the meter to change the threshold. The show tempo, used by the FX and by the scenes in BPM mode, is changed with a BPM fader or dial in the [SHOW](show.md) or with the [mappings](mapeos.md).
- **The padlock**: locks screens so that nothing changes by mistake (see [Options](opciones.md#show-and-lock)).
- **The shield**: [Show mode](directo.md#show-mode). When it is on (orange), closing the program or opening another show asks you to hold a button.
- **The target**: Learn mode, to assign MIDI or OSC controls or keys (see [Mappings](mapeos.md#learn-mode)). Its green light blinks with each message that comes in.
- **“N running”**: how many scenes and effects are playing.
- **GM**: the grand master. Below 100 % it turns orange. With fixtures protected from it, an **anchor** next to it (see [Masters](directo.md#masters)).
- **“Arm effects”**: only when the show has protected special effects (CO2, flames, sparks, confetti). It arms or disarms them; its **▾** arrow shows the last fires (see [Live](directo.md#protected-special-effects)).
- **“Blackout”** (Ctrl+B): sends everything to black while it is on. It also disarms the special effects.
- **“Stop all”** (Esc): stops everything that is playing. The programmer is not cleared. The scenes a raised SHOW fader holds go on: only lowering that fader stops them. It also disarms the special effects, and for 10 s you can [bring back what was playing](directo.md#bring-back-what-was-playing).
- **“?”**: opens this manual (F12).

In a narrow window or on a small screen, the bar becomes compact: the show name is cut short (and what the health pilot says, which with the SHOW locked also takes the room of the file buttons: with the mouse over it you read it whole), “Save as…” becomes an icon, “N running” keeps only the number and, in the narrowest ones, “Blackout” and “Stop all” keep only their icon (with special effects in the show, “Arm effects” too, below 1450 px wide). Hover over an icon to see what it is. If everything looks too small or too big, change the **Size of the interface** in [Options](opciones.md#general).

When you close the program, or open or create another show, if there are unsaved changes it asks “Save changes?” with “Cancel”, “Don't save” and “Save”; with [Show mode](directo.md#show-mode) on, you first have to hold a button. When it closes, the program disarms the special effects, lets go of the parked channels, stops every scene, the playbacks and the programmer, and lets the outputs send the stage at rest: many fixtures keep the last thing they received.

If the show you open uses files that are missing (its sounds, videos or images; for example, a show brought from another computer), you are warned with the list. The show plays without them. With **“Look in a folder…”** you choose the folder where they are: they are looked for by name, also in its subfolders, and the show starts using them (save it to keep it that way).

Fixture definitions travel inside the show: a show brought from another computer has its fixtures even if your library doesn't have them. If one is missing (a show saved with an earlier version or with QLC+), a message says so when the show opens (the one of the [rig check](patch.md#checking-the-rig), for fixtures of several channels), and in the Patch the **“Missing definitions”** label shows them (see [Fixtures](fixtures.md#fixtures-travel-with-the-show)).

> **Tip:** if the program closed unexpectedly, when you open it again it says how it closed and offers **“Back to what was playing”** and the unsaved changes; the stage stays at rest until you choose (see [After an unexpected close](directo.md#after-an-unexpected-close)).

## How this manual is organised

Start with **First steps** if this is your first time. The other pages explain each page of the program and can be read in any order.

1. [First steps](primeros-pasos.md): a complete first session, from the patch to saving the show.
2. [Live](directo.md): groups, exclusive or mix, crossfade, masters, releases, flash, mixer and safety during the show (Show mode, protected special effects, show stop, bring back what was playing and fade to black).
3. [Show](show.md): the touch screen, its sections, buttons, faders, dials, colour wheel, XY grid, editing and locking.
4. [Playbacks](playbacks.md): playback pages, GO, Pause/Back, Flash, levels, recording on a playback and APC controllers.
5. [Program](programar.md): selection, groups, 2D plan, dimmer, colour, position, features, faders, palettes, FX, fan, blind, highlight and locate, command line, recording and updating.
6. [Scenes](escenas.md): all the scene types, super scenes, cuelists with tracking, folders, import and export.
7. [Patch](patch.md): adding fixtures, addresses, universes, numbers, fixture groups, 2D plan, limits, LED matrices, importing from another show, protected special effects, parking channels and checking the rig.
8. [Fixtures](fixtures.md): the library, the fixtures that travel with the show, the fixture creator, the Open Fixture Library, GDTF-Share, GDTF and your fixtures.
9. [Outputs](salidas.md): universes, DMX USB interfaces, Art-Net and sACN, and the DMX levels monitor.
10. [Mappings](mapeos.md): MIDI, OSC, DMX input and keyboard, Learn mode and the templates for Akai APC and SMC-PAD.
11. [Monitor](monitor.md): the output DMX levels with the fixture names and the parked channels, what is playing and what comes in from the controllers.
12. [Options](opciones.md): language, theme, size, startup, lock, safety during the show, autosave and unexpected closes, versions and second copy, priorities, remote control, library, updates.
13. [Remote control](remoto.md): the SHOW on your phone or tablet.
14. [Keyboard shortcuts](atajos.md): all the keys and combinations.

## Words you will see often

- **Fixture**: each patched light (a PAR, a moving head, an LED strip…).
- **Universe**: 512 DMX channels. Each universe goes out through an interface.
- **Programmer**: where you give values to the selected fixtures. What is in the programmer overrides everything until you clear it.
- **Scene**: what you record to play it back later. There are several types: static, steps, FX, super scene, cuelist… (see [Scenes](escenas.md)).
- **Group**: a column of scenes in Live. In an exclusive group only one scene plays at a time.
- **Fixture group**: a set of fixtures to select them in one go (they are created in [Patch](patch.md#fixture-groups)).
- **Cuelist**: a list of cues that advance with GO. Each cue stores only what changes.
- **Playback**: a fader with its buttons (GO, Pause/Back, Flash) that plays a cuelist or a scene.
- **Palette**: a stored value (a colour, a position…) that scenes follow by reference: if you change the palette, the scenes that use it change too.
- **Priority**: from 0 to 10. If two scenes control the same channel, the one with the higher priority wins.
- **SHOW**: the operating screen you build yourself.
- **Protected special effect**: a CO2, flame, spark or confetti machine that only fires with the effects armed (see [Live](directo.md#protected-special-effects)).
- **Park**: to keep channels at a fixed value at the output, above everything else (see [Patch](patch.md#parking-channels)).
