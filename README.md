# Ptero Flap

A one-button flying game that opens over any game on a modded Switch. Guide the
pterodactyl between the cacti.

![Flying toward the first cacti](screenshots/flying.jpg)

| Mid-run | Game over |
|---|---|
| ![Flying with a score of 6](screenshots/score.jpg) | ![Game over screen showing the score and best score](screenshots/game-over.jpg) |

*Screenshots from a real Switch.*

## Playing

- **A**, **Up**, **ZR** or a tap: flap. **B**: leave.
- **+**: pause, with a 3-2-1 countdown when you carry on. You can also tap Pause.
- **Left / Right** on the title screen: choose a skin.
- The sky changes every 10 points, and it slowly gets faster and tighter.
- The game underneath keeps running, so pause it first.

## Skins

Eight skins, unlocked by your best score. They only change how you look.

![The eight skins and the scores that unlock them](screenshots/skins.png)

## Installing

Get the zip from the [latest release](../../releases/latest), unzip it, and
copy the `switch` folder to the root of your SD card, merging it
with the one there. Needs up-to-date Atmosphere, nx-ovlloader and Ultrahand.
Remove: delete `/switch/.overlays/pteroflap.ovl`. The best score is in `/config/pteroflap`.

Difficulty settings are at the top of `source/game.hpp`.
PC tests: `g++ -std=c++20 -O3 -Isource tests/test.cpp -o pterotest && ./pterotest`

GPLv2. Uses libultrahand by ppkantorski, based on libtesla by WerWolv.
