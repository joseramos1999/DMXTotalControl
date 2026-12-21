# Fixtures

![The Fixtures page](../img/fixtures.png)

To patch a fixture, the program needs its **definition**: which channels it has, what each one does and which modes it works in. This page explains where definitions come from and how to create your own on the **Fixtures** page (F6).

## The fixture library

When you add fixtures in the [Patch](patch.md#adding-fixtures) you choose from all these definitions:

- **The built-in library**: thousands of fixtures from many manufacturers, in `.qxf` format.
- **The generic fixtures**: 36 fixtures under the manufacturer **Generic**: the basic ones (RGB, RGBA, RGBW, RGBWA, RGBWA+UV and white LED PARs, an 8-segment LED bar, spot, beam and wash heads, scanner, strobe, blinder, laser, smoke machine and hazer), plus the **Generic Dimmer**, and the special-effect machines of the 3D visualizer, with the same channels: CO2 jet (also with colour LEDs), flame machine, cold spark machine, confetti cannon and blower, RGB scan laser and pyrotechnics (gerb, waterfall, comet, mine, airburst, flash pot, smoke pot, cake, fan and line of gerbs, and a 24-channel fireworks battery). The pyrotechnics have “Pyro” in their name and are protected effects, like flames.
- **The Open Fixture Library**, if you download it.
- **The GDTF fixtures** you download from GDTF-Share or import.
- **Your fixtures**: the ones you create on this page or import.

In [Options › Fixture library](opciones.md#fixture-library) you see how many definitions are available and you find everything you need to extend the library.

> **Tip:** for Program, FX and palettes to recognise the function of each channel (dimmer, red, pan, gobo…), the definition has to include the group or the preset of the channel. The ones in the library include it; in yours, choose the preset of each channel carefully.

## Fixtures travel with the show

When you save, the show carries inside it the definition of every fixture type its fixtures use: yours, the GDTF ones (with the pictures of their wheels), those of the Open Fixture Library and also those of the built-in library. Only the Generic Dimmer and the generic RGB panels, which the program makes by itself, are left out. So the show opened on another computer, on a backup laptop or with another version of the program has its fixtures as you programmed them, even if that library doesn't have them. Copying the show file (`.qxw`) is enough: no other file is needed, and it carries no path of your computer.

When a show opens, each definition it carries is compared with the one in your library:

- If your library doesn't have it, the show's is used.
- If your library has one with the same channels in the modes the show uses, yours is used. The number, the name, the function and the ranges of each channel count: a channel with another name is another channel.
- If yours has other channels, the show uses its own while it is open, because its scenes have values for those channels. Your library doesn't change.
- If the show doesn't carry it (one saved with an earlier version or with QLC+), the `.qxf` with its name beside the show is used, as QLC+ does, but only if your library doesn't have that model; if that isn't there either, the fixture stays [without its definition](fixtures.md#fixtures-without-their-definition).

None of this opens a window by itself. If definitions of fixtures of several channels are missing, the message of the [rig check](patch.md#checking-the-rig) says so when the show opens, before anything else; those of fixtures of one channel (and all of them, with the check switched off in Options or with the SHOW locked) are told by a message of their own. In the [Patch](patch.md#the-list), the **“Missing definitions”** (orange) or **“Fixtures of the show”** (grey; orange when your library has another version with other channels) label opens **“Fixtures of this show”**, which also opens from [Options › Fixture library](opciones.md#fixture-library). It has three parts, each only when there is something to say:

- **“Missing their definition”**: the fixtures without their definition, by model and mode, and why: it isn't in your library, your version has no such mode, or your version of the mode has another number of channels. **“Search GDTF-Share…”** opens [GDTF-Share](fixtures.md#gdtf-share) with its model already typed in (it needs internet and your account), and **“Import fixture files…”** imports a `.qxf`, a `.gdtf` or a `.zip`. As soon as the definition arrives, the fixture gets it and its row goes; save the show to keep it that way.
- **“Brought by the show”**: the types the show carries that your library doesn't have, with where they come from. **“Add to my library”** adds the ticked ones: the GDTF ones to your GDTF fixtures (with the pictures of their wheels and their GDTF-Share record, so their [newer revisions](fixtures.md#newer-revisions) show), those of the Open Fixture Library to its folder if you downloaded it, and the others to “My fixtures”. If another file already has that name, the new one is called `-2`, `-3`… The fixtures of the show stay as they are. **“Not now”** leaves them in the show only, and this computer remembers it for each type.
- **“Different from your library”**: the types the show uses in its own version because yours has other channels, with the difference (for example, “Mode Basic: channel 5 is ‘Gobo’ in the show and ‘Color’ in your library”). **“Use my library's”**, after asking, moves all their fixtures to your version, to a mode with the same name and the same number of channels. If a mode they use has another number of channels in your version (for example, “Mode Basic: 26 channels in the show, 24 in your library”), none of them moves, because the show can carry only one version of each model: patch those fixtures again first (Patch › Edit). Their scenes, cues and palettes stay on the same channel numbers: check that they do the same.

The copy for QLC+ (see [Cuelists and QLC+](escenas.md#cuelists-and-qlc)) also saves, beside it, a `.qxf` of each type QLC+ doesn't ship.

## Fixtures without their definition

If a fixture's definition is missing when a show opens (its model or its mode isn't there, or that mode has other channels than the show saved), the fixture stays at its address with its channels, waiting for its definition. Its scenes and cues still send their values, and on save the show keeps its manufacturer, model and mode.

Meanwhile, if it has **several channels**, it is only ever taken down, because the program doesn't know what each channel does (a pan, a strobe, a gobo…): Blackout, the grand master, the masters, the SHOW faders, the dimmer and Blackout of the mixer, the fade to black and Stop all take all its channels down, and the [show stop](directo.md#show-stop) holds them at 0. Nothing else lights it: not the programmer (`@`, the **Dimmer** fader of the Quick panel, “Beam on”, “Locate”, palettes), nor Identify, Highlight, the [mixer](directo.md#mixer) (Full, Flash, colour, strobe), the FX and their macros, Move FX, Colour FX or Curve FX; new effects leave it out and Program doesn't show its channels. With **a single channel**, it is a plain dimmer.

When its definition arrives (you import it, download it from GDTF-Share or the Open Fixture Library, create it on this page, or another show you import brings it), the fixture gets it at once, at its address, if it has a mode with the same name and the same channels (with or without “(GDTF)” in the model): its limits and the other options of its channels stay on the same channels. Otherwise it keeps waiting.

If a definition the open show uses changes (you edit it on this page, import it again, update it), with the same channels in the modes the show uses, the show uses the new one; with other channels, the show keeps its own until you close it, and saves it with itself, because its scenes have values for those channels. The message says so.

## Creating a fixture

The **Fixtures** page is the fixture creator. On the left, **“My fixtures”** lists the ones you have created; on the right, the editor.

1. Press **“New fixture”**, or **“Start from the library…”** to start from a copy of one that already exists (it gets the same name with “(copy)”).
2. In **Fixture**, type the **Manufacturer** (for example `Generic` or the brand), the **Model** (`PAR 18x10W RGBWA`) and choose the **Type**.
3. Add the **channels** (see below).
4. Set up the **modes**.
5. Press **“Save fixture”**.

The fixture is available at once in the Patch, under its manufacturer. At the top you see its state: “Unsaved changes”, “Saved in your fixtures” or “Not saved yet”. If you open another fixture with unsaved changes, it asks whether to discard them (“Keep editing” / “Discard changes”).

### Channels

In **Channels**, the **“Add”** button offers the most common channels (dimmer, red, green, blue, white, amber, UV, pan and pan fine, tilt and tilt fine, strobe, colour wheel, gobo wheel, pan/tilt speed) and **“Custom channel”**.

On each channel:

- Its **name** and its **preset** (the drop-down): the preset says what the channel does. Changing the preset also changes the name, unless you have given it a name of your own.
- The bin deletes it.

A **“Custom”** channel also has:

- **Group**: its general function (intensity, colour, gobo, beam…).
- **Colour**: on an intensity channel, which colour it is (red, green…) or “None” for a dimmer.
- **Fine**: it is the fine channel (16 bits) of another one.
- **“Ranges (N)”**: what each range of DMX values does, for example 0-7 Closed, 8-255 Strobe. Press **“Add range”** and type its **Description**. Ranges cannot overlap. They are the presets you will later see as buttons in Program.

New channels are added at the end of the mode you have open.

### Modes

In **Modes**, **“Add”** creates a mode with all the channels. Each tab is a mode:

- The **Name** of the mode and the bin to delete it (there is always one left).
- The list is the **DMX order** of the mode: tick the channels it uses and move them with **▲ ▼** to their position. The number on the left is its DMX channel within the mode.
- If the mode has several dimmers (intensity channels with **Colour** “None”), put the main one first and call it “Dimmer” or “Master dimmer”: it is the fixture's **Dimmer** in Program and in its FX. Each of the others gets an FX of its own, with its name. If one is not light that should follow the dimmer but the flash of a strobe, an effect, fog or a lamp control, put that word in its name (“Flash”, “Strobe”, “Effect”, “Fog”, “Lamp”), so the **Dimmer** fader of the Quick panel, `@` and **“Beam on”** leave it alone.

### Deleting one of your fixtures

Open the fixture in “My fixtures” and press **“Delete”**. It disappears from the library the next time the program starts. The shows you saved with it still carry it.

Your fixtures are saved as `.qxf` files in the user fixtures folder (in Options › “User fixtures folder” › “Open folder”).

## Open Fixture Library

The Open Fixture Library is an open library with thousands of additional fixtures (MIT licence).

1. Open **Options** (F9).
2. In **Fixture library › Open Fixture Library**, press **“Download”**. You need internet access.
3. Wait for the progress bar to finish (“Cancel” stops it).

When it finishes, it tells you how many fixtures were downloaded and how many are new. Afterwards, the same place shows how many it has and when it was downloaded.

To bring it up to date, press **“Update”** (the same button). If “Check for updates at startup” is on in Options, once a day the program checks on GitHub whether the library has new or improved fixtures since your download, tells you and highlights the button; “Check for updates” checks it right away. The update:

- adds the new fixtures (they are listed below);
- changes the ones that have improved, also the ones you have patched (if their new mode does not fit where they are, they keep the previous version until you patch them again);
- keeps the ones the library no longer has, in case a show uses them;
- does not touch your fixtures or those of the built-in library: if they have the same manufacturer and model, yours (or the built-in one) stays.

A download that cannot be read, or that is cut off, changes nothing.

## GDTF-Share

GDTF-Share is the website where manufacturers publish their fixtures in GDTF. The program uses it with your own free account.

Open it with **“GDTF-Share…”** in **Options › Fixture library › GDTF fixtures**, or with **“Search GDTF-Share…”** in **Patch › Add fixtures**. At the bottom, **“gdtf-share.com”** opens its website.

### The account

Press **“Sign in”** and type your gdtf-share.com user name and password. They are only sent to gdtf-share.com. If you have no account, **“Create a free account”** opens its website.

- Without **“Remember on this computer”**, the password stays in memory only, until you close the program: it is asked for once per session.
- With it, it is saved encrypted for your Windows user: anyone using that Windows account can sign in with it.
- The user name is always remembered.

Once signed in, the button shows your user name. Its menu has **“Sign out”** (the saved password stays for the next time) and, if you saved it, **“Forget the saved password”**, which deletes it from the computer. After you sign out with a saved password, the **“Sign in”** button opens that menu: **“Sign in”** and **“Forget the saved password”**.

### Searching

The GDTF-Share list is saved on the computer and works without internet. Its date is at the top (“List of…”). It is downloaded again when it is more than 20 hours old (not when opened from the [rig check](patch.md#checking-the-rig): it uses the saved one), or with **“Refresh”** (the arrows). If GDTF-Share sends an empty list, the previous one stays.

- Type part of the manufacturer or the name, in any order.
- The filters: **“All”**, **“From manufacturers”** (uploaded by the manufacturer itself), **“In my library”** and **“Updates”** (those of your library with a newer revision).
- On the left, the manufacturers of what you find, and how many fixtures each one has.
- Each fixture shows who uploaded it (**Manufacturer** or **User**), its rating, and whether it is **In library**, has a **Newer revision** or you imported it **From a file**.
- At most 400 are shown: type more to narrow the list.

### Downloading and importing

Choose a fixture: its details are on the right (who uploaded it, the revision, the GDTF version, the size and the channels of each mode).

1. To get an older revision, choose it in **Revisions**.
2. Press **“Download and import”**. It is downloaded and converted as with “Import GDTF”, with a progress bar. **“Cancel”** stops it. If you download several at once, the ones that already arrived are still imported. The original `.gdtf` is kept (see “Convert again”, below).
3. From Add fixtures, **“Patch it”** chooses the fixture to patch (also one that was already in your library).

If the fixture is already in your library, the button is **“Update to this revision”** or **“Download again”**. If you have another upload of the same fixture, you are warned: the new one replaces it.

### Newer revisions

A fixture of your library has a newer revision when GDTF-Share has a later revision of the same fixture. This counts the ones you downloaded from GDTF-Share, and those imported from a file whose last revision has the same text as exactly one revision on GDTF-Share.

- In GDTF-Share, **“Updates”** lists them and **“Update all”** downloads the newest revision of each one. The fixtures patched with them get it.
- In **Options › Fixture library**, the row **“Newer revisions on GDTF-Share”** tells you how many there are, and **“Update”** opens GDTF-Share on “Updates”.
- The [rig check](patch.md#checking-the-rig) says which fixture types of the show have a newer revision, by the saved list and without the internet; **“Ask GDTF-Share now”**, in its row, asks GDTF-Share for a new list.
- With the saved password and **“Check for updates at startup”** on ([Options](opciones.md#updates)), the program signs in by itself once a day at startup, downloads the list and tells you if the fixtures you downloaded from GDTF-Share have newer revisions. Each revision is told once. If it can't, it says nothing.

### Convert again

The program keeps the `.gdtf` of each fixture you download from GDTF-Share. **“Convert again”**, in **Options › Fixture library › Fixtures downloaded from GDTF-Share**, converts them again with the version of the program you have, without downloading them: this way they get the improvements of a new version. The fixtures patched with them get the change. The row appears when there are fixtures downloaded from GDTF-Share.

## Importing GDTF

GDTF is the open format that manufacturers publish on GDTF-Share (with a free account).

1. Download the `.gdtf` files of your fixtures from gdtf-share.com (or the `.zip` of its multiple download). To search and download them from the program, see GDTF-Share, above.
2. In **Options › Fixture library › GDTF fixtures**, press **“Import GDTF…”** and choose the files, folders or the `.zip`.
3. They are converted in the background, with a progress bar. **“Stop”** stops the import.

When it finishes, it tells you how many were converted and, if any could not be read, why. If the same fixture is already in another library, the GDTF one is added as “(GDTF)” and you can use both. Importing it again updates it.

A mode with several *DMX breaks* (two DMX inputs, or a part on another universe) becomes several modes. The first break keeps the name of the mode. Each of the others is another mode, for example “Standard (DMX break 2)”, with only its channels, from address 1. Patch it as another fixture, at its own address: **“Add fixtures”** reminds you when you choose the mode.

Virtual channels (without DMX) are left out. They are not needed: an RGB fixture without a dimmer lights up through its colours, and the grand master lowers them.

Some channels change their function with the value of another channel (for example, the prism rotation only turns with the prism on “rotation”). In them the functions that do nothing are left out and, where there are several, each range carries their names together (for example, “0 deg / Stop”).

To see these changes on a fixture imported before, import its `.gdtf` again. For the ones downloaded from GDTF-Share, press “Convert again”.

## Importing fixture files

**Options › Import fixture files › “Import…”** accepts `.qxf` definitions (the QLC+ format), `.gdtf` files or a `.zip` that contains them. They are added to the library and it tells you how many are new.

### Importing my QLC+ fixtures

If you created fixtures in QLC+ on this computer, **Options › “Import my QLC+ fixtures” › “Import”** copies them to your fixtures.

## Formats that cannot be imported

Libraries of other programs in closed or encrypted formats cannot be imported. Most fixtures are in the Open Fixture Library or on GDTF-Share, which you can search from the program; for the ones that are missing, create them on this page.
