# Outputs

![The Outputs page](../img/salidas.png)

**Outputs** (F7) connects each **universe** of the show (512 DMX channels) to an **interface**: a DMX USB interface, an Art-Net node or an sACN output. It also has the [DMX levels](salidas.md#dmx-levels) monitor, which shows live what goes out.

In the header:

- **“Universes”** / **“DMX levels”**: the two views of the page.
- **“Rescan”**: looks for the connected interfaces again.
- **“Check”**: the [rig check](patch.md#checking-the-rig), with how many serious problems or warnings there are.
- **“Remove universe”** and **“Add universe”**.

## Connecting a universe

1. Connect the interface to the computer (or to the network, for Art-Net and sACN).
2. If it does not appear in **“Detected outputs”**, press **“Rescan”**.
3. In the row of the universe, open the drop-down (it says “Not connected”) and choose the output.

Each output appears with the name of its type and the name of the interface or of the network: “DMX USB — …”, “ArtNet — …”, “E1.31 — …” (E1.31 is sACN). The connected universe is marked in green. To disconnect it, choose “Not connected”.

DMX USB interfaces (FTDI ones such as Enttec, Eurolite or DMXKing, and serial ones) are detected on their own when you plug them in or out while the program runs. If you unplug the one of a universe, the universe waits for that same interface (“Waiting for …”) and goes back to it when you plug it in, even in another order: it never moves to another one. Only two identical interfaces with the same serial number (some clones) can't be told apart: with two of those, open the show with both plugged in. When the interfaces change, the open DMX USB outputs close and open again for a moment. uDMX and Peperoni interfaces plugged in while the program runs appear when you restart it. The [health pilot](directo.md#health-pilot) turns red (“Universe 1 without interface”) until it comes back (orange if the universe has no fixtures or it was already missing when the show opened).

A universe that goes out through a MIDI port (rare) also waits for that port by its name (“Waiting for …”) and goes back to it when you connect it.

Art-Net and sACN outputs are the network addresses of this computer (“ArtNet — 192.168.1.10”). If you open a show whose address is not on any network card of this computer (another laptop, the node's cable not plugged in), the universe waits for that address (“Waiting for 192.168.1.10”) instead of going out through another card, and saving the show keeps it. As soon as a card has that address (you plug the cable in, the network gives it), the universe goes back to it by itself, within a few seconds. An address that appears while the program runs (another card, a VPN) is added at the end of the list without moving the others; one that disappears stays in the list until you restart the program.

If the network card of an Art-Net or sACN output loses its connection or disappears during the show (the cable comes out, the Wi-Fi drops), the [health pilot](directo.md#health-pilot) warns within a few seconds; if the card comes back with another address, choose that output. A row with a problem of the pilot never shows green: its border turns red (orange without fixtures) and under its name it says what is wrong (“The interface isn't connected”, “The interface doesn't open”, “The network 192.168.1.10 isn't there”).

If the output the show asked for can't wait like that (a kind of output that isn't installed on this computer, or an interface that isn't looked for by its name), the universe stays not connected or goes out through the output that has its number: under its name you see in orange which output the show asked for (“The show: ArtNet — 192.168.1.10 (not installed here)”, or “(not here)”), it isn't marked green and [“Check”](patch.md#checking-the-rig) warns of it.

> **Not tested with real equipment:** network cards unplugged and plugged in again, a lost Wi-Fi, address changes, and whether Art-Net and sACN nodes receive again when their address comes back.

The connection is remembered for the next time you open the program, and saved with the show: one the show asked for that isn't on this computer stays saved until you choose another one.

> **Tip:** DMX USB interfaces based on FTDI chips need their drivers. If you do not have them, the program installer offers the page to download them when it finishes.

## Several outputs and network settings

A universe can go out through several places at once, with the same values: for example, the DMX USB interface for the lights and Art-Net for another computer. Press **“Add output”** in its row and choose another one. To remove one, choose “Not connected” in its drop-down. The row is green only when all of them go out.

Under a network output (Art-Net or sACN) you see where it goes. The gear button opens its settings:

- **Universe:** the number it has on the network. In Art-Net it starts at 0, and beside it you see it as net, subnet and universe, the way many nodes ask for it. In sACN it starts at 1. If you don't change it, universe 1 of the program is 0 in Art-Net and 1 in sACN.
- **Send to:** **“Everybody”** on the network or **“One address”**, the IP of a single device. In Art-Net, the nodes that have answered are listed below: click one to use its address.
- **Priority** (sACN only): if two devices send the same universe, the receivers follow the highest one. The usual value is 100; the maximum is 200.
- **With Blind, send what you program:** while “Blind” is on in Program, this output sends what is in the programmer, with its FX, and the others go on with the stage. It is for a visualizer: **don't turn it on for an output with real lights**. When you turn “Blind” off, it sends the same as the others again. The protected special effects never go out of the programmer here either, and Blackout and the show stop darken it too.

The outputs and their settings are saved with the show. Without a saved show, the program only remembers the first output of each universe, without its settings.

> **Not tested with real equipment:** two outputs at once, the settings with Art-Net and sACN nodes, and the list of nodes.

## Mixing the DMX that comes in

A universe can also take the DMX of another desk or program (by Art-Net, by sACN or by a DMX USB interface with an input) and mix it with what goes out: for example, the video program gives the colour of the LED bars and you do the rest. Press **“Add input”** in its row:

- **Comes from:** the network address of this computer or the interface it comes in by. On the network, also choose the universe number, as in the outputs. An interface with a single connector can't send and receive at the same time: if it is already an output, it isn't opened as an input.
- **How it mixes:** **“The highest wins, in the whole universe”**, or **“It rules, on the fixtures you choose”**: on those fixtures you don't see what you launch or program.

The grand master, the limits, the mixer, the parked channels, Blackout and the show stop rule over what comes in, and it never fires a [protected special effect](directo.md#protected-special-effects). The channels without a fixture don't go down with the grand master, but Blackout does turn them off.

**“Stop all”** (Esc) takes it out of the lights, and [“Bring back what was playing”](directo.md#bring-back-what-was-playing) brings it back. The **“DMX input”** button, above the universes, puts it in and takes it out; you can also [map](mapeos.md) it and take it to the SHOW. When you open a show with inputs, they are in.

Under the outputs of the universe you see where it comes from and whether it is coming in. If nothing comes in on the network for 5 seconds, or its interface is unplugged, the lights stay with the last it sent and the [health pilot](directo.md#health-pilot) warns you. With a USB interface, its DMX cable being pulled out isn't noticed. A universe that this same program sends isn't mixed.

> **Not tested with real equipment:** the input of another desk, of another program or of an interface. If nothing comes in, check that the Windows firewall lets DMX Total Control through.

## Universes

- **“Add universe”** adds one at the end. When you patch, you choose which universe each fixture goes in.
- Click the **name** of a universe to change it (the name is saved with the show).
- **“Remove universe”** removes the **last** one (there is always one left). If it has patched fixtures, you cannot: move them to another universe or delete them in the Patch first. If it is the input of a controller, it asks first, because that controller will stop working until you turn it on again in Mappings.

## DMX levels

**“DMX levels”** shows the 512 channels of a universe just as they leave the program, with everything applied (scenes, programmer, mixer, grand master, limits, parked channels, show stop…); a disarmed protected special effect shows 0 even while its scene plays:

- Choose the **Universe** in the drop-down.
- Each box has the channel number and its value (0–255). **“Show as %”** switches to percentages.
- Boxes with a border belong to a fixture. Hover over a channel to see which fixture it belongs to (“Name — channel N”). With **“Fixture names”**, the name of each fixture goes above its channels, once on each row.
- At the top right of the box, a **padlock** marks a [parked](patch.md#parking-channels) channel (“parked at 77”, “· also in blackout”), a **shield** a [protected special effect](directo.md#protected-special-effects) (“protected special effect (disarmed: 0 goes out)”, “(armed)” or, with a padlock, “parked off”) and a **red hand** what the [show stop](directo.md#show-stop) puts (“show stop”, or “show stop: it stays where it is” on pan and tilt). A channel parked under the show stop says “parked at 77, under the show stop”, and during a fade to black one without “also in blackout” says “parked at 77, going down with the fade to black”. The marks are on the fixture's own channel, before the pan/tilt swap. While there is any mark, its legend shows under the channels.

> **Tip:** if a fixture does not respond, check here whether its channel moves. If it moves, the problem is in the cable, in the address of the fixture or in the interface; if not, in the patch or in what you are playing.

The same monitor can be a section of the [SHOW](show.md) (“DMX levels”) and is on the [Monitor](monitor.md#dmx-output) page, with the fixture names.

## DMX input

An interface with a DMX input (or a desk connected to it) can control the program: you turn it on as a device in [Mappings](mapeos.md#devices). To mix what comes in with the lights, see [Mixing the DMX that comes in](salidas.md#mixing-the-dmx-that-comes-in).
