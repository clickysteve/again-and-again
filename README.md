# Again and Again

Record it. Play it into a room. Record that.

An audio effect (AU, VST3, CLAP) after Alvin Lucier's *I Am Sitting in a Room* (1969), where a recording is played
into a room and re-recorded, over and over, until only the room's own notes are left. Again and Again catches a passage
of whatever you send it and does that up to 32 times, in rooms you can resize, tune, link and slowly squash.

![Again and Again](docs/again-and-again.png)

**[Play with it in your browser](https://again-and-again.allmyfriendsaresynths.com)** · **[Read the manual (PDF)](docs/Again-and-Again-Manual.pdf)**

It isn't a reverb with the feedback up. Every take is a whole new recording of the one before, and all of them stay on
the shelf: jump back to take 3, let take 12 fade up through take 11, or drag take 20 into your project.

## Install

macOS 12 or later, Apple silicon and Intel: download the `.pkg` from the [latest release](https://github.com/clickysteve/again-and-again/releases/latest),
open it, then restart your DAW. It is signed and notarised. On Windows or Linux, [build it yourself](BUILDING.md); nobody has tried it there yet.

## Start here

1. Put it on a track and play something. It starts recording at the first sound and catches **Passage** seconds.
2. It loops what it caught, one take further into the room each time round. The sentence on the tape falls apart as it goes.
3. Click any box on the shelf to jump to that take. Drag the flag to choose the last one.
4. Click a room to look inside. Drag its walls, the speaker, the microphone.

No sound to hand? Click the person, who will clap. Or drop an audio file on the window.

The passage is saved with your project. **Record** catches a new one.

## Tape or live

**Tape** records a passage and works through its takes. This is the piece.

**Live** records nothing: what you play goes through every take at once, straight away. One or two takes is a small,
coloured room. Twenty is a drone that follows your chords. Takes can be a fraction here, so *Just a Little Room*
sits at 0.7.

![Eighteen takes in a water tank tuned to D](docs/images/window-tank.png)

## Controls

| | |
|---|---|
| **Width, Depth, Height** | The walls. Each pair has a note, written beside the room. Smaller is higher. |
| **Furniture** | More of it, less ringing. |
| **Walls Creep** | The room grows or shrinks a little between takes, so its notes never settle. |
| **Mic Wanders** | Someone nudges the microphone between takes. |
| **The Door** | Stay in room 1, move gradually to room 2, change halfway, take turns, or both at once. |
| **Tune the Walls** | Moves the walls to notes of a chord, so the drone you end up in is in key. |
| **Takes** | How many times it is re-recorded. |
| **Passage** | How much it catches. **Cut to Tempo** sets it in beats instead. |
| **Splice** | How long each take fades into the next. |
| **New Take** | How often it moves on, or straight to the last. |
| **After the Last** | Stay there, start again, or walk back to the beginning. |
| **Speaker, Microphone, Tape Machine** | What it is played through and caught with. They count once per take, so by take 20 a Telephone is all telephone. |
| **Wear** | Hiss, wobble and overload, added every generation. |
| **Even Up** | The engineer corrects the tone between takes. Low, and one or two notes win early. High, and more of the room survives. |
| **Ears Apart** | Stereo. |
| **Hold the Reels** | Slows the tape to a stop. |
| **Keep Time** | Pulls each take back to the start, so rhythms stay sharp and only the tone changes. |
| **Turn It Over** | Every other take is recorded backwards. |

Everything but the shelf and the scenery can be automated. There are 22 presets, and **Save** keeps your own in
`~/Library/Audio/Presets/AMFAS/Again and Again`.

## Good to know

- Changing a room, a machine or the wear makes all the takes again from the original. It takes a moment; the old ones play until the new ones are ready.
- A passage can be up to 20 seconds.
- Live follows room changes too, but in steps. For smooth moves, automate Takes, Mix and Level.
- Bounces wait for the takes to be ready, and come out the same each time.

How the rooms work, and where they cheat: [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md). Building and releasing: [BUILDING.md](BUILDING.md).

## Licence

Copyright (C) 2026 AMFAS. Free software under the [GNU AGPLv3](LICENSE): use it, change it and share it, but share your source under the same terms. Music you make with it is yours.

Built with [JUCE](https://juce.com) (AGPLv3) and [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions) (MIT). The web page's lettering is [Jost](site/fonts/OFL.txt) (OFL).

Not affiliated with or endorsed by Alvin Lucier's estate. The words on the tape are not his.
