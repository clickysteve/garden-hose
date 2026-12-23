# Garden Hose

Sound goes in. Sound comes out later. A delay, doubler and resonator made of hose, by AMFAS.

![Garden Hose](docs/garden-hose.png)

Two hoses, each with a speaker taped to one end and a microphone to the other. The idea is the 1971 Cooper Time Cube, by way of Sylvia Massy's hardware-store version.

## Get it
**0.5 beta.** Download the installer from [Releases](https://github.com/clickysteve/garden-hose/releases). It is for macOS 12 or later, on Apple silicon and Intel, as an Audio Unit, VST3 and CLAP. It is a beta: settings may still change between versions.

**[Try it in your browser](https://garden-hose.allmyfriendsaresynths.com/)**: an owner's manual you can play with, with sounds from every hose. There is also a [PDF](docs/Garden-Hose-Manual.pdf) (15 pages, mostly pictures).

## What it looks like
| | |
|---|---|
| ![A garden hose and a PVC pipe side by side, on a fine day](docs/images/window.png) | ![A copper pipe and a PVC pipe cut to a note, in the rain](docs/images/window-rain.png) |
| A fine day | Rain, playing two pipes cut to a note |
| ![A pool hose full of bees and a drainpipe full of honey, at night](docs/images/window-night.png) | ![A page of the manual showing all fourteen speakers and microphones](docs/images/ends.png) |
| A still night, with bees in one hose and honey in the other | Things to tape to the ends, from [the manual](docs/Garden-Hose-Manual.pdf) |

## In the garden
- **Drag a hose** right for more, left for less. Shift for fine control.
- **Click a speaker or microphone** to change it.
- **Click the two arrows** between the hoses to make them change places. The words beside HOSE A and HOSE B say what goes where.
- **Drag the clothes peg** along the hose to move the kink, down to pinch.
- **Drag the sun** to warm the air, which shortens the delay.
- **Hold the boot** to stand on both hoses. **Right-click it** to have it stomp in time.
- **Click a hose** to poke a hole in it. Drag the hole along; double-click it, or drag it right off, to patch it.
- **Click a cloud** for different weather: a fine day, rain, a storm, a still night. Rain lands on the hoses and plays them.
- **Click the four-leaf clover** for hoses nobody has thought of. Right-click it to go back, up to 30 steps. It leaves MIX, LEVEL, WIDTH, CUT TO, GARDEN, the weather and the boot alone.

## Per hose
| | |
|---|---|
| Type | Garden (honky), lab tubing (clean), PVC (hollow), pool (boingy), vacuum (chirps), fire (muffled thump), aquarium (tiny and nasal), copper (rings like a bell), drainpipe (cavernous) |
| LENGTH | 1 ft to a mile, or ten seconds, whichever is less. The little `ft/m` switch changes how it reads; either can be typed, as `25 ft` or `7.6 m` |
| FATNESS | A quarter to four times the real bore |
| SOCK | Stops the end echoing. Take it out for ringing pipes |
| KINK, KINK AT | A pinch, and where |
| HOLES | Up to eight early echoes, alternating sides. Where they go is up to you |

## Everything else
| | |
|---|---|
| SPEAKER, MICROPHONE | What is taped to each end: 14 of each |
| HOSES | Off: both hoses have the same speaker, microphone and filling. SPLIT: each has its own, and the menus follow the HOSE A / HOSE B tab |
| PLUMBING | One hose; one per side; one into the other, with a join that leaks until you TIDY UP; middle and sides; both, with the front one close and the back one further off |
| FILLED WITH | Air, helium, heavy gas, water, steam, laughing gas, fizzy lemonade, honey, jelly, sand, ice, bees |
| CUT TO | In time: hose A becomes exactly that long, and B stays in proportion. To a note, C1 to B5: the hoses ring at it. SOCK sets how long for, and B goes to the nearest unison, fourth, fifth or octave |
| TAP | Drives the speaker into distortion |
| ROUND AGAIN | Feedback. Above 100% it plays itself |
| WIGGLE, HOW FAST | Modulation |
| TIDY UP | From duct tape to careful engineer |
| GARDEN | How much of the garden you hear: echoes off the shed, the fence and the house, and the weather |
| WIDTH, MIX, LEVEL | At 50% mix, dry and hose are both at full level |

## Your presets
If you change a preset, a drip hangs off its name. Click the drip, or pick the preset again, to put it back.

SAVE keeps the current settings. Your presets are at the top of the preset menu, which can also delete them. Each is a file in `~/Library/Audio/Presets/AMFAS/Garden Hose`, so copy them to share or back up.

The physics and the sources are in [docs/RESEARCH.md](docs/RESEARCH.md). Building is in [BUILDING.md](BUILDING.md).

## Licence
Copyright (C) 2026 AMFAS. Free software under the [GNU AGPLv3](LICENSE): use it, change it and share it, but share your source under the same terms. Music you make with it is yours.

Built with [JUCE](https://juce.com) (AGPLv3) and [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions) (MIT).
