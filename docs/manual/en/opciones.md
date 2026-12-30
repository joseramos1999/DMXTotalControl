# Options

![The Options page](../img/opciones.png)

**Options** (F9) brings together the program settings. On the left are the general settings, startup, lock, safety during the show, autosave and unexpected closes, versions and second copy, playback and audio; on the right, the remote control, the fixture library, updates, help and “About”. The buttons at the top take you to each section.

The settings on this page belong to the computer, not to the show: they apply to every show you open. Only the show stop (in [Safety during the show](opciones.md#show-stop)) is saved with the show.

## General

- **Language**: “System language”, Español, English, Português, Français, Italiano or Deutsch. It is applied the next time the program starts.
- **Theme**: **Dark**, **Light**, **High contrast** or **Night (dimmed)**. It changes at once. Light, for rooms with light; High contrast, for reading from a distance; Night, very dark and in red, for a dark booth without dazzling you. The [remote control](remoto.md) follows the same theme.
- **Size of the interface**: from 80 % to 150 %, smaller for small laptops and bigger for touch screens. It is applied the next time the program starts.
- **Open the last show at startup**.
- **Page at startup**: the page that opens at startup, one of the tabs or **The last one I used**. After an unexpected close Live always opens, and also if the screen of that page is locked (no password is ever asked at startup). It doesn't count if the SHOW opens full screen at startup.
- **Tab bar**: **Customize…** chooses which tabs are on the sidebar and in which order, on this computer. See [The tab bar](index.md#the-tab-bar).
- **Check the rig when a show opens** (on): a few seconds after a show opens, if the [rig check](patch.md#checking-the-rig) finds something serious, a bar says so on the setup pages (on the SHOW, in Live and with the SHOW locked, a message). Off, it doesn't warn and the fixtures without their definition are told apart (those of one channel, always apart); “Check” keeps counting.

> **Tip:** the Light theme works better for daytime rehearsals or outdoors; High contrast, when there is a lot of light around the screen.

## SHOW and lock

- **Open the SHOW full screen at startup**: for installations and kiosks. The program starts on the Show page in full screen.
- **…and locked**: it also starts locked: only the SHOW, with no navigation. To leave, hold down the padlock button (with the password, if there is one). See [Show](show.md#full-screen-and-lock).
- **Lock screens**: **“Lock…”** / **“Unlock…”**. It is the same as the padlock in the top bar.

### Locking screens

Locking stops anything from changing by mistake during the show. Live and the SHOW keep working, and the playbacks keep playing.

1. Press the **padlock** in the top bar (or “Lock…” here).
2. Choose what to lock:
   - **Setup**: Patch, Fixtures, Outputs, Mappings and Options. You cannot open or create another show either.
   - **Programming**: Program and Scenes. In Playbacks you cannot record, update or assign.
   - **SHOW editing**: the SHOW pages are used, not changed.
3. If you like, type a **password** (it is optional).
4. Press **“Lock”**.

Locked pages have a padlock in the sidebar. When you open one, it asks for the password (if there is one) and everything is unlocked. To unlock, press the padlock in the top bar. **“Remove the password”** is in the same window, when you lock.

## Safety during the show

What protects the show while it is live (see [Safety during the show](directo.md#safety-during-the-show)):

- **Keep the computer awake** (on by default): while the program is open, Windows doesn't put the computer to sleep nor turn the screen off. When you close the program, or turn this off, Windows does it again as always. Nothing in the Windows settings changes.
- **Show mode** (off by default): closing the program or opening another show asks you to hold a button. Locking the SHOW turns it on; unlocking doesn't turn it off. The shield in the top bar turns it on and off as well (see [Show mode](directo.md#show-mode)).
- **Stop all with a fade**: from 0 to 5 s (0 by default: at once, as always). The functions fade out over that time; Esc twice, at once. For 10 seconds, Ctrl+Z brings back what it stopped (see [Stop all with a fade](directo.md#stop-all-with-a-fade)).
- **Disarm the special effects unused after**: from 0 to 120 minutes without a fire (10 by default; 0, “Never”). Never while one fires (see [Protected special effects](directo.md#protected-special-effects)).
- **Running on battery** and **USB selective suspend is on** only show when it happens. The first says how much battery is left; the second has **“How to turn it off”**, which opens the section [USB selective suspend](opciones.md#usb-selective-suspend) below.

### Show stop

What the [show stop](directo.md#show-stop) lights, and at what level. This one is saved with the show, in its DMX Total Control section (QLC+ doesn't read it).

- **Fixtures**: **“Every light”** (the default) or **“These groups…”**, which opens the list of the show's fixture groups to tick them (“Groups the show stop lights”). With none ticked, every light. A deleted group is dropped by itself. Of the chosen groups only the lights light up: their smoke, hazers, strobes and lasers never.
- **Level**: from 0 to 100 % (100 by default).

Moving heads, scanners, PARs and washes, LED bars, blinders and dimmers light up. A generic dimmer (Generic › Generic Dimmer) only when its name says it is a light (PAR, FRESNEL, DIMMER, BLINDER, LIGHT, LAMP, SPOT, FRONT, PROFILE, PC, HOUSE…) or its icon on the plan is that of a light. Those named VIDEO, TRIGGER, RELAY, MOTOR, SCREEN, PROJECTOR, KABUKI, CURTAIN… stay as they are, also inside a chosen group; a PYRO… is a protected special effect and goes dark. To light one of them, give it a light icon in Patch › “Look” › “Icon”. The dimmers of the library light up as always.

<a id="usb-selective-suspend"></a>

### USB selective suspend

Windows may suspend a USB port that seems idle to save power, and the DMX interface with it: the output stops in the middle of the show. It is a setting of the Windows power plan. The program only reads it at startup (and says so with a blue bar and on this page): it never changes it. To turn it off:

1. Open **Control Panel** › **Hardware and Sound** › **Power Options**.
2. Next to the plan you use, click **“Change plan settings”** and then **“Change advanced power settings”**.
3. Open **“USB settings”** › **“USB selective suspend setting”** and choose **“Disabled”** for **“On battery”** and for **“Plugged in”** (without a battery there is only one value).
4. Click **“OK”**.

If the interface still stops, open **Device Manager** and, in the properties of each **“USB Root Hub”**, on the **“Power Management”** tab, untick **“Allow the computer to turn off this device to save power”**. The names may change a little with the version of Windows.

> **Not tested with real equipment:** battery and power changes, the battery percentage, the real effect of keeping the computer awake and the reading of USB selective suspend.

## Autosave and unexpected closes

- **Save a recovery copy**, **Every (minutes)**: from 1 to 60.
- **Open the program again after a fault** (on): after a fault, the program opens again by itself in a few seconds, at rest, and asks; not after a session of less than 60 s nor twice in 10 minutes (see [After an unexpected close](directo.md#after-an-unexpected-close)).

The autosave doesn't touch the show file: every few minutes, if there are unsaved changes, it saves a recovery copy apart, and the dot **●** stays. Only **Save** writes the file; the version there was before the first save of each session is kept as `.bak`. Besides, each Save keeps the file it replaces in the “Versions” folder (see [Previous versions](opciones.md#previous-versions)). The copy is deleted when you save, when you close (saving or not) and when you open another show. If the program closes unexpectedly, when you open it again it offers what was playing and the copy in a single dialog (“The program closed unexpectedly”, with “Also recover the unsaved changes”), or only the copy if nothing was playing (“Recover the unsaved show?”): recovering it opens that show with its changes, still unsaved; save it to keep them. A copy you don't use isn't deleted: it is kept aside, in “Recovery copies” (the **▾** arrow next to “Open”), until you save its show again or for 30 days. “Discard”, in “Recover the unsaved show?”, deletes it. The top bar shows the time of the last copy (“recovery copy …”); if it fails (a full disk), a warning appears in red, and the [health pilot](directo.md#health-pilot) keeps it in orange until the next good copy or until you save. “Open Options”, in its list, brings you to this section, which says it too.

## Versions and second copy

Besides the autosave, two more protections for the show file: the previous versions, next to the show, and a second copy in another folder (a USB stick or the backup laptop).

### Previous versions

Each **Save** keeps the show file it replaces, as it was, in a **“Versions”** folder next to the show, named with the date and time that file was saved: `Versions\EDC 2026-11-21 23.15.07.qxw`. So do saving over another file with “Save as…” (the file that was there is kept, in its own folder), the copy for QLC+ over a file and “Back to this version”. If nothing changed, there is no version; the autosave, imports and recovery copies make no versions. The folder takes its name in the language of the program when it is made (Versiones, Versions, Versões, Versioni, Versionen) and all of them are read. The `.bak` stays as always.

- **Keep previous versions** (on by default). Off, no new versions are made, but the ones there are can still be seen and opened.
- **Keep the newest**: 5 to 100 (20 by default), and **…and the newest of each day, for (days)**: 0 to 365 (30 by default; 0, only the newest). 50 at most per show, or the number above when it is higher. The ones left over are removed when you save and go to the Recycle Bin (deleted if the drive has none). If you lower the numbers, a warning says how many the next Save will remove (“At the next Save, 6 versions of “EDC” will be removed”).

The versions are in the **▾** arrow next to “Open”, in **“Previous versions”**, the newest at the top: “Today 18:40”, “Yesterday 23:15”, “Thu 19 Nov · 21:02”, with “· 1.1.0” if another version of the program saved it, and a tick on the one open; at the very top, before the list, **“Open the versions folder”**. Without versions (an untitled show, or one not saved twice yet), the entry is greyed out (and, with versions off, it says so). Opening one replaces the open show like “Open” (it asks to save the changes first and, in Show mode, asks you to hold a button): it opens untitled, as “EDC (version 2026-11-21 23.15)”, with the sounds, videos and pictures of the show's folder, and the show file isn't touched. A blue bar says so on the setup pages (all but Live and the SHOW), with **“Back to this version”** (it asks first; the show that was there becomes a version, also with versions off; if it is no longer in its folder, the version is saved there with its name), **“Save as…”** (in the show's folder, with that name) and **“Open the current show”**. In Live, in the SHOW and with the SHOW locked there is no bar, which would move the buttons under your hand: a message says it once when it opens, with where its buttons are, and the bar shows when you go to a setup page. A file of a versions folder always opens this way, also from the Explorer, and is never saved over. To get back just one deleted scene, import it from the version (see [Patch](patch.md#importing-from-another-show)).

### Second copy

With **“Also copy to another folder”**, each **Save** also copies the show to another folder: a USB stick, or a shared folder of the backup laptop. It is a one-way copy: what changes there never comes back to this computer, and the previous versions stay here. The show goes into a folder named as the show's folder (`E:\DTC\DMXTotalControl\EDC.qxw`; “Shows” for a show at the root of a drive), so the sounds and videos stay in their place on the other computer. The fixtures travel inside the show file. The copies never go into the recent shows.

- **Also copy to another folder** (off by default) and **Folder of the copy**, with **“Choose…”**: one folder for every show. It shows with the name of its drive: “E:\DTC («KINGSTON»)”. You can't choose the folder of the open show (nor one inside it) nor a versions folder.
- **Also copy sounds, videos and pictures** (on by default): those inside the show's folder, only when they are missing there or have changed. Those outside it aren't copied, and below it says how many and which (“1 file(s) of the show are outside its folder and aren't copied: Outro.wav”). The SHOW keeps its pictures by their whole path: they won't be seen on another computer if the folder changes (they are named below).
- Below, how it goes: “Last copy: “EDC” at 19:09”, “Copying “EDC” · Intro.wav (42 %)”, in orange the folder that isn't there or doesn't answer, in red an error (the drive full, write-protected, a file over 4 GB on a FAT32 drive…; a file that can't go, like that one, lets the others go). **“Copy now”** tries again what waits (in Show mode, with its sounds, videos and pictures too) or, when nothing waits, copies the open show.

It never holds the program up: the copy is made apart, after the show is saved; sounds and videos at 4 MB/s at most, and in Show mode only the show file (the rest with “Copy now” or when Show mode ends; if Show mode comes on in the middle of a copy, what is missing waits). If the folder isn't there when you save (the stick isn't plugged in), a message says it once per show, under “Show saved” (“The second folder isn't there (E:\DTC): the copy is made when it's back”), the name of the show in the top bar is followed by **“· no second copy”** in orange until it is copied, and the [health pilot](directo.md#health-pilot) says “Second copy pending” (“Open Options” brings you to this section). It is tried again when you save, when a drive is plugged in, every minute, with “Copy now” and when the program opens again, and it says so when it is done: “Copy made in E:\DTC”. A folder that takes more than 20 s to answer shows in orange (“the folder isn't answering”): nothing is cancelled. A stick that changes letter (it was E: and now it is F:) is found by itself; one formatted again, only if it has the same name and the folder is still on it; otherwise “choose the folder again in Options” (choosing the same folder again, on a new stick with that letter, works too: the drive it is on is looked at again).

It never writes over a copy that changed on another computer (the backup laptop saved there): it first moves it aside under another name, “EDC (changed on another computer 2026-11-21 19.09).qxw”, and a message says so (one for all the files of a copy); the health pilot keeps it (“A copy changed on another computer was kept aside”) until another show is opened. A FAT32 drive keeps local times: after the change to or from summer time its copies don't count as changed. A half-made copy (a stick pulled out while copying) never replaces the one before. If the show couldn't be saved (a full disk), the copy is made anyway with what was being saved: “EDC.qxw couldn't be saved, but there is a copy in E:\DTC\DMXTotalControl\EDC.qxw”. A show opened from the second folder isn't copied. When the program closes it waits at most 3 s for a copy that doesn't end; what is missing is copied when it opens again.

> **Not tested with real equipment:** USB sticks pulled out mid-copy, FAT32 and exFAT drives, drive letters that change, the shared folder of a sleeping laptop, a USB stick hung when the program closes, the “There is no disk in the drive” box of Windows, OneDrive folders and the DMX USB output during a big copy.

### A show saved with a newer version

From this version on, the show file says which parts it carries. When you open a show saved with a newer version of DMX Total Control, a bar says so (the blue and the orange one on the setup pages; in Live, in the SHOW and with the SHOW locked, a message with its text when it opens):

- **Blue** (can be hidden): only the version is newer; it may have parts this one doesn't know.
- **Orange** (can be hidden): it has parts this version doesn't know, which saving over it would lose; **“Save as…”** proposes another name, with the number of this version of the program (“EDC (1.2.0)”).
- **Red**, on every page, also in Live, in the SHOW and with the SHOW locked: it has safety settings this version doesn't apply (protected special effects, parked channels, show stop, protection from the grand master). Update the program before the show; **“Understood”** removes the bar a moment later, so that a double tap doesn't press what is under it. What you save with this version no longer has those settings: saving over it (after the question) removes the bar, and saving it with another name keeps it and says where they still are (the file from before, or its version in “Previous versions”); updating the program doesn't bring them back to the saved show.

Saving over such a file (Save, “Save as…”, “Back to this version”) asks first, once per file in each session, **“Save over “EDC”?”**: **“Save with another name…”** (it proposes “EDC (1.2.0)” in the same folder), “Save over it” (the file that was there is kept as a version) or “Cancel”. Earlier versions of the program don't warn: use the same version on every computer of the show.

> **Not tested with real equipment:** the versions of a show in a OneDrive folder, on a network or on a USB stick, and the Recycle Bin of those drives.

## Playback

- **Default priority of new scenes**: from 0 to 10. If two scenes control the same channel, the one with the higher priority wins (see [Priorities](directo.md#priorities)).
- **Priority of the live edits**: what you set in Program beats the scenes with this priority or lower. With 10, all the scenes.
- **When a scene starts, the live edits**:
  - **“Give the scene its channels back”**: the channels that the scene touches leave the programmer.
  - **“Always stay”**.
  - **“Are all reset”**: the programmer is cleared.
- **Grand master acts on**: **“Intensity channels”** (the light: the dimmers and the colours of fixtures without a dimmer) or **“All channels”**. It never lowers the fixtures [protected from the grand master](patch.md#limits).

## Audio

- **Audio input**: the microphone or line input that **Pulse** and the audio matrices listen to. **“System default”** uses the one set in the operating system. Pulse changes input at once; an audio matrix that is already playing, the next time it starts. A chosen input that is not connected now shows as “(not connected)”, and meanwhile the default one is used.
- **LTC timecode**: the “Timecode” cuelists with an [external timecode](escenas.md#cuelist-options) follow the LTC that comes in on the audio input, forwards and at its normal speed. A stereo input has its two channels mixed: don’t put music on the other one. It belongs to this computer, not to the show.
- **Tempo of the show**: where the BPM comes from. It belongs to this computer, not to the show. The FX at “BPM of the show”, the scenes in BPM and the chases follow it by themselves.
  - **“By hand (Tap)”**: the one you tap or write, as always.
  - **“Listen to the music”**: the one of the music in the audio input.
  - **“MIDI clock”**: the one of a DJ mixer or a music program. Turn its device on first in [Mappings](mapeos.md).
  - **“DJ program (OS2L)”**: the beats of a DJ program over the network. The program finds it by itself; if not, give it the IP of this computer and the port shown below. Windows may ask you for permission for the network.
  - Below you read whether the beats come. If they are lost, the last BPM goes on. When you change it by hand (Tap, **−**, **+**, a fader or a cue) it is **held**: release **Hold** in the [Rhythm](show.md#section-types) section of the SHOW to follow them again.

## Recent shows

The list of the last shows you opened (also in the **▾** arrow of the top bar, with the [previous versions](opciones.md#previous-versions) of the open show). **“Clear list”** clears it. A click on one opens it.

## Remote control

To use the SHOW pages from a phone or a tablet on the same Wi-Fi network, without installing anything:

- **Remote control on**.
- **Port**: change it if another program uses it (8800 by default). If it is in use, you are warned in red.
- **PIN**: asked once on each device. If it is empty, anyone on the network can use it.
- **Name on the network**: the phone opens the remote with `http://dmxtotalcontrol.local:8800/`, even when the address of the computer changes (iPhone, iPad and recent Android phones). If another computer already uses the name, this one takes `dmxtotalcontrol-2`. If it is empty, there is no name. If the network port 5353 is not available, or other computers use the name and `-2` to `-9`, you are warned in red.
- The **addresses** to open in the phone's browser, with a button to copy them. Each one has the name of its network in front, as Windows calls it (“Wi-Fi”, “Ethernet 2”). The **“By name”** address comes first, then Wi-Fi, then cable (Ethernet), and virtual adapters and VPNs last. The list updates by itself a few seconds after a network connects or disconnects. If the computer is on no network, a warning appears instead.
- A **QR code** of the address with the border (at first, the first numeric one), to open it with the camera of the phone. Click another address to change it. If there is a PIN, the code holds it and the phone gets in without asking for it. **“Bigger”** shows it large.
- How many devices are connected.

See [Remote control](remoto.md).

## 3D visualizer

The **3D visualizer** is a separate program, installed on its own: it shows the stage in 3D with the light of this show, while you program it and during the show. When it is on this computer, the [top bar](index.md#the-top-bar) has the **cube** button:

- **A click** on the cube opens the visualizer (or connects to the window it opened before) and gives it the saved show. If next to the show there is a visualizer project with the same name (`.mvr`), it opens that project: the stage you saved there, without the changes you make to the show later. When you open another show here, it opens there too. If the visualizer has unsaved changes, it keeps its project and says so: they are never lost.
- **Connected**, the cube is highlighted and the visualizer gets the DMX output of this computer as it goes out (with the grand master, Blackout and the parked channels), even if [Outputs](salidas.md) has no output. It goes as sACN only inside the computer, never to the network: universe 1 is sACN 1, 2 is sACN 2, and so on. Its priority is 150, so that the visualizer prefers it to an E1.31 output of the same universes.
- Connected, the cube's menu has **“Open this show in the 3D visualizer”** (the show as it is saved: save first to see your changes; or its `.mvr`, if it has one) and **“Disconnect the 3D visualizer”** (it stops sending DMX; the visualizer stays open). If you close the visualizer, the cube goes off and says so. In orange, it is starting, or it lost the connection and is trying again.

In this section:

- **Program**: says whether it is the installed visualizer or one chosen by hand. **“Choose…”** uses another program (`.exe`), for example a test version; **“Use the installed one”** goes back to the installed one.
- **State**: connected (and how many universes it gets) or not connected, with **“Open the 3D visualizer”** or **“Disconnect”**.

## Fixture library

It tells you how many fixture definitions are available (the built-in library, the generic fixtures and your own) and lets you extend it:

- **Fixtures of the open show**: appears when the open show has fixtures without their definition, types your library doesn't have or types with another version in it, and says how many. **“See…”** opens “Fixtures of this show” (see [Fixtures](fixtures.md#fixtures-travel-with-the-show)).
- **Open Fixture Library**: **“Download”** (needs internet access). Once downloaded, you see how many fixtures it has and when it was downloaded, and the button becomes **“Update”**: it brings the new and improved fixtures, and keeps your fixtures and the ones the library no longer has. If there is something new, you are told and the button is highlighted (see [Fixtures](fixtures.md#open-fixture-library)).
- **Import fixture files**: **“Import…”** `.qxf` definitions (the QLC+ format), `.gdtf` files or a `.zip` with them.
- **GDTF fixtures**: **“GDTF-Share…”** searches, downloads and imports fixtures from GDTF-Share (see [Fixtures](fixtures.md#gdtf-share)); **“Import GDTF…”** imports files, folders or the `.zip` of its multiple download. It tells you how many GDTF fixtures are in the library.
- **Fixtures downloaded from GDTF-Share**: appears when there are some. **“Convert again”** converts them again with this version of the program, from the `.gdtf` kept (see [Fixtures](fixtures.md#convert-again)).
- **Newer revisions on GDTF-Share**: shown when GDTF fixtures of the library have a newer revision on GDTF-Share. **“Update”** shows them in GDTF-Share, where **“Update all”** downloads the newest one of each and converts it: the fixtures patched with them get it. It counts the ones you downloaded from GDTF-Share. A file imported by hand counts if the text of its last revision matches exactly one revision on GDTF-Share. It uses the last GDTF-Share list the program has (see [Fixtures](fixtures.md#newer-revisions)).
- **Import my QLC+ fixtures**: **“Import”** copies the fixtures you created in QLC+.
- **User fixtures folder**: **“Open folder”**.

All of this is explained in [Fixtures](fixtures.md).

## Updates

- **Check for updates at startup**: once a day, on GitHub: the program and, if you downloaded the Open Fixture Library, whether it has new fixtures (a notice tells you). If you saved your GDTF-Share account, it also signs in to GDTF-Share and tells you if the fixtures you downloaded from it have newer revisions (each revision is told once). Nothing is downloaded or installed without asking you. With no internet, it does not bother you.
- **Include test versions**: the new features earlier, less tested. It is on when a test version is installed, and the final version arrives as one more update.

Below, you see the status (“You have the latest version”, “Version … is out.”) and the buttons:

- **“Check for updates”**: checks now (the Open Fixture Library too).
- **“What's new”**: what is new in that version.
- **“Download and install”**: downloads the installer and checks its SHA-256 digest before saving it. If a version does not publish its digest, it can only be downloaded from its page (“Open on GitHub”).
- **“Install now”**: the program closes (it first asks whether to save the show), the new version is installed and the program opens again.
- **“When closing”** / **“Not when closing”**: install it when you close the program.
- **“Open on GitHub”**: the page of the version.

When there is a new version, a notice also appears above the pages with the same buttons. **“Later”** hides the notice for that version; the version is still available here.

## Help

- **Manual**: **“Open the manual”** opens this manual at its contents. F12 or the **“?”** button in the top bar open it on the page you are on. It opens in the language of the program (Spanish, English, Portuguese, French, Italian or German); the screenshots are those of the Spanish version.
- **First steps guide**: **“Start the guide”** opens the guide again (see [First steps](primeros-pasos.md#the-guide)).
- **Example shows**: they are in the **▾** arrow next to “Open” in the top bar, in “Examples” (see [the contents page](index.md#the-guide-and-the-example-shows)).
- **Report a fault**: **“Report a fault…”** prepares an English text for a new GitHub issue about a session (the version, Windows, how it closed, the interfaces and the end of its log), without paths, your user name or the computer's name; you read it whole, copy it with “Copy”, and “Open GitHub” opens a new empty issue. The program sends nothing.
- **Session logs**: **“Open the folder”** opens `%LOCALAPPDATA%\DMXTotalControl\DMX Total Control\logs`: one file per session with what the program did (in English, for whoever fixes a fault), the last 20 sessions and 60 days at most. They stay on the computer.

## About

The version of the program, its licence (free software, Apache 2.0) and the credits.
