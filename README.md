# frank-arcade

Arcade machines on RP2350 boards with PSRAM: one firmware for each machine, all with the
same menus, card layout and drivers. Built on [MURR](https://github.com/rh1tech/murr) (`frank-sdk/`).

Boards: M2, with HDMI.

| Machine | Firmware | State |
|---|---|---|
| Teenage Mutant Ninja Turtles (Konami, 1989) | `m2_frank-arcade-tmnt.uf2` | full speed, 60 fps |
| Ultimate Mortal Kombat 3 (Midway, 1995) | `m2_frank-arcade-umk3.uf2` | full speed, 54.7 fps (its own rate) |
| Street Fighter II' Champion Edition (Capcom, 1992) | `m2_frank-arcade-sf2ce.uf2` | full speed, 59.6 fps (its own rate) |
| Alien vs. Predator (Capcom, 1994) | `m2_frank-arcade-avsp.uf2` | full speed, 59.6 fps (its own rate) |
| 1942 (Capcom, 1984) | `m2_frank-arcade-1942.uf2` | full speed, 59.6 fps |
| 1943: The Battle of Midway (Capcom, 1987) | `m2_frank-arcade-1943.uf2` | full speed, 59.6 fps |
| Ghouls'n Ghosts (Capcom, 1988) | `m2_frank-arcade-ghouls.uf2` | full speed, 59.6 fps |
| Strider (Capcom, 1989) | `m2_frank-arcade-strider.uf2` | full speed, 59.6 fps |
| Final Fight (Capcom, 1989) | `m2_frank-arcade-ffight.uf2` | full speed, 59.6 fps |
| 1941: Counter Attack (Capcom, 1990) | `m2_frank-arcade-1941.uf2` | full speed, 59.6 fps |
| Mercs (Capcom, 1990) | `m2_frank-arcade-mercs.uf2` | full speed, 59.6 fps |
| Magic Sword (Capcom, 1990) | `m2_frank-arcade-msword.uf2` | full speed, 59.6 fps |
| Captain Commando (Capcom, 1991) | `m2_frank-arcade-captcomm.uf2` | full speed, 59.6 fps |
| Knights of the Round (Capcom, 1991) | `m2_frank-arcade-knights.uf2` | full speed, 59.6 fps |
| The King of Dragons (Capcom, 1991) | `m2_frank-arcade-kod.uf2` | full speed, 59.6 fps |
| Warriors of Fate (Capcom, 1992) | `m2_frank-arcade-wof.uf2` | full speed, 59.6 fps |
| Cadillacs and Dinosaurs (Capcom, 1993) | `m2_frank-arcade-dino.uf2` | full speed, 59.6 fps |
| The Punisher (Capcom, 1993) | `m2_frank-arcade-punisher.uf2` | full speed, 59.6 fps |
| Saturday Night Slam Masters (Capcom, 1993) | `m2_frank-arcade-slammast.uf2` | full speed, 59.6 fps |
| Dungeons & Dragons: Tower of Doom (Capcom, 1993) | `m2_frank-arcade-ddtod.uf2` | full speed, 59.6 fps |
| 19XX: The War Against Destiny (Capcom, 1996) | `m2_frank-arcade-19xx.uf2` | full speed, 59.6 fps; a few torn lines in the briefings |
| Battle Circuit (Capcom, 1997) | `m2_frank-arcade-batcir.uf2` | full speed, 59.6 fps |
| 1944: The Loop Master (Eighting/Raizing, 2000) | `m2_frank-arcade-1944.uf2` | full speed, 59.6 fps |
| Super Street Fighter II (Capcom, 1993) | `m2_frank-arcade-ssf2.uf2` | full speed, 59.6 fps |
| Super Street Fighter II Turbo (Capcom, 1994) | `m2_frank-arcade-ssf2t.uf2` | full speed, 59.6 fps |
| X-Men vs. Street Fighter (Capcom, 1996) | `m2_frank-arcade-xmvsf.uf2` | full speed, 59.6 fps |
| Vampire Savior (Capcom, 1997) | `m2_frank-arcade-vsav.uf2` | full speed, 59.6 fps |
| Marvel vs. Capcom (Capcom, 1998) | `m2_frank-arcade-mvsc.uf2` | full speed, 59.6 fps |
| Street Fighter Alpha 3 (Capcom, 1998) | `m2_frank-arcade-sfa3.uf2` | full speed, 59.6 fps |
| Mortal Kombat (Midway, 1992) | `m2_frank-arcade-mk.uf2` | full speed, 54.7 fps (its own rate) |
| NBA Jam (Midway, 1993) | `m2_frank-arcade-nbajam.uf2` | full speed, 54.7 fps (its own rate); a few frames fewer on the screens before a match |
| Mortal Kombat II (Midway, 1993) | `m2_frank-arcade-mk2.uf2` | full speed, 54.7 fps |
| Mortal Kombat 3 (Midway, 1995) | `m2_frank-arcade-mk3.uf2` | full speed, 54.7 fps |
| Teenage Mutant Ninja Turtles: Turtles in Time (Konami, 1991) | `m2_frank-arcade-tmnt2.uf2` | full speed, 60 fps |
| Sunset Riders (Konami, 1991) | `m2_frank-arcade-ssriders.uf2` | full speed, 60 fps |
| X-Men (Konami, 1992) | `m2_frank-arcade-xmen.uf2` | full speed, 60 fps; the versions for two and four players |

## The card

- `/arcade/roms/<set>.zip`: the machine's ROMs, a MAME zip with MAME's name (`tmnt.zip`, `umk3r10.zip`,
  `sf2ceua.zip`; for the others the firmware's: `avsp.zip`, `1942.zip`). Files are found by their
  checksum, so names from older MAME versions work, and so do zips that hold a game's other versions too.
  No ROMs come with the firmware.
- `/arcade/roms/qsound.zip`: the QSound chip's own ROM, `dl-1425.bin`, for the games of 1992 and later
  that have it (below).
- `/arcade/<machine>.ini`, `/arcade/nvram/`, `/arcade/saves/`: written by the firmware.

Midway's machines, X-Men and Capcom's from 1988 on have more graphics than the board has memory: the
first start packs them into the flash (from under a minute to six, once; about nine for the four with 32 MB of them, X-Men vs. Street Fighter,
Vampire Savior, Marvel vs. Capcom and Street Fighter Alpha 3; another machine's firmware puts
its own there). Midway's and Capcom's play at 800x600, each pixel 2x2, and so do their menus; for a monitor that
does not take that, Settings > Picture > Display has 640x480.

The sound chip of the games with QSound (Warriors of Fate, Cadillacs and Dinosaurs, The Punisher, Slam
Masters and all those of CPS-2) has a ROM of its own, `dl-1425.bin`. With it on the card, in `qsound.zip` or
in the game's own zip, the sound is filtered and widened as on the board; without it the game plays the same
music and effects plainly.

1941, 1942, 1943, 19XX and Mercs were upright: their picture stands in the middle of the screen, 3 by 4.

In a game, F12 (Select + Start on a pad) opens the menu: save states, settings, reset.

## Build

```
git clone --recursive https://github.com/rh1tech/frank-arcade
./build.sh M2              # build-m2/m2_frank-arcade-<machine>.uf2
./build.sh M2 tmnt         # one machine
./flash.sh M2 tmnt         # or copy the .uf2 to the board in BOOTSEL mode
```

## On a computer

`tools/host.sh MACHINE` builds the same machine as a command:

```
tools/host.sh tmnt
build-host/host-tmnt tmnt.zip -n 3600 -ppm DIR 60 -wav a.wav
```

`tools/host.sh MACHINE ui` draws its menus to files. `tools/wolf_trace.c` says what Midway's
machines ask of a computer.

## Adding a machine

1. A folder in `src/machines/` (or a header and a ROM table in the folder of its board) that defines `machine` (`src/machines/machine.h`): ROM sets,
   picture, buttons, switches, and `init`, `reset`, `frame`, `draw`, `audio`, `save`, `load`.
2. New chips in `src/cores/`.
3. One `arcade_add_machine()` call in `CMakeLists.txt`, one case in `tools/host.sh`.

## Licence

GPL-3.0-or-later. Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>.
The chips' code taken from other projects keeps its own licence, named in each file: MAME's
(BSD-3-Clause), Musashi (MIT), ymfm (BSD-3-Clause), miniz (MIT).
