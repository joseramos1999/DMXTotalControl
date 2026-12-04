# Monitor

**Monitor** brings together on one page what goes out by DMX, what is playing and what comes in from the controllers, to keep it in sight during the show. It is only for looking: nothing on this page changes the show or what goes out.

## How to open it

Monitor has no F key. As it came with an update, it is off the [tab bar](index.md#the-tab-bar), marked “New” in its menu and in **Customize the bar**:

- **Hidden tabs › Monitor** opens it without putting it on the bar.
- **Add a tab › Monitor**, or its **On the bar** switch in Customize the bar, puts it on the bar, before Options.
- **Ctrl+1** … **Ctrl+9** open it if it is among the first nine tabs of the bar. Put on the usual bar it is the tenth: move it up if you want one of those keys.
- A [“Go to a tab”](mapeos.md#go-to-a-tab) mapping (from a key, a pad or OSC) opens it even when it is not on the bar, and in [Options](opciones.md#general) it can be the **Page at startup**.

It is never locked, because it changes nothing: it opens with the Setup locked too. With the SHOW locked (see [Full screen and lock](show.md#full-screen-and-lock)) it is not seen: only the SHOW is left.

It only reads while you see it: on another page, with the SHOW locked or with the window minimised it reads nothing and costs the computer nothing.

## DMX output

The 512 channels of a universe just as they leave the program, as in [“DMX levels”](salidas.md#dmx-levels) on Outputs: choose the **Universe** in the drop-down and, if you like, **“Show as %”**. Only the universe you see is read, so with many universes it costs the same as with one. Monitor chooses its universe independently of Outputs, and the choice is not saved.

**“Fixture names”** comes switched on: the name of each fixture goes in a strip above its channels, once on each row (if a fixture goes on into the next row, it has its name on both), with a line where it begins. Hover over a channel to see its fixture and what its mark says.

The marks are those of DMX levels: a **padlock** on a [parked](patch.md#parking-channels) channel, a **shield** on a [protected special effect](directo.md#protected-special-effects) and a **red hand** on what the [show stop](directo.md#show-stop) puts. While there is any, the legend shows under the channels: “Parked”, “Protected special effect” and “Show stop”.

## What is playing

One row for each scene that plays on its own: the same ones **“Stop all”** stops (see [Pause, release and stop](directo.md#pause-release-and-stop)), and also those a SHOW fader holds. Those that play inside another one (the steps of a scene with steps, the tracks of a super scene) are not listed: the one that holds them is. Neither is the programmer. The list is brought up to date four times a second.

Each row has the colour and the icon of its type, its name and, under it, its type (followed by “Paused” when it is paused) and where it comes from: “Group …” (the group where it plays), “Playback”, “SHOW fader” (a raised SHOW fader holds it) or “Flash” (while a flash is held down); and on a cuelist, the cue on stage and its name (“Cue 2 · Chorus”). On the right, its level: that of its playback or its fader, the master of its group and the dimmer of the scene, before the grand master.

The rows have no buttons: to stop something, use “Stop all”, its group or its playback. With nothing playing, the list says “Nothing is playing”.

## Inputs

It is the same monitor as the [“Monitor” tab of Mappings](mapeos.md#monitor): the time, **IN** or **OUT**, the device (or “Keyboard”), the message and its value, the newest on top. **“Clear”** empties the list here and in Mappings. Here you see it with the Setup locked too. With many messages in a row, the list is brought up to date ten times a second; in a narrow window, the time goes without milliseconds.

> **Not tested with real equipment:** how much CPU Monitor uses on screen with the DMX USB output running and with many Art-Net or sACN universes, and the inputs with many messages in a row from a controller or a DMX desk.
