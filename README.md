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
- The sky changes every 10 points, and it slowly gets faster and tighter.
- The game underneath keeps running, so pause it first.

Install: get the zip from the [latest release](../../releases/latest), unzip it, and
copy the `switch` folder to the root of your SD card, merging it
with the one there. Needs up-to-date Atmosphere, nx-ovlloader and Ultrahand.
Remove: delete `/switch/.overlays/pteroflap.ovl`. The best score is in `/config/pteroflap`.

Difficulty settings are at the top of `source/game.hpp`.
PC tests: `g++ -std=c++20 -O3 -Isource tests/test.cpp -o pterotest && ./pterotest`

GPLv2. Uses libultrahand by ppkantorski, based on libtesla by WerWolv.
