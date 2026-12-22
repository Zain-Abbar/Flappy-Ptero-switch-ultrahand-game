# Pixel Pet

A virtual pet you can open over any game on a modded Switch.

**Status: not yet built or run on a real console.** The pet rules and drawing
are tested on a PC. Back up your SD card before trying the first build.

## Requirements
- Atmosphere, nx-ovlloader and Ultrahand Overlay, all up to date

## Build it on GitHub (nothing to install)
1. Create a new GitHub repository and upload everything in this folder,
   including the hidden `.github` folder.
2. Open the **Actions** tab and wait for "Build Pixel Pet" to finish.
3. Open that run and download **pixelpet** under Artifacts.

## Build it on your computer
Install devkitPro with `switch-dev switch-curl switch-zlib switch-minizip switch-mbedtls`, then:

    git clone https://github.com/ppkantorski/libultrahand lib/libultrahand
    git -C lib/libultrahand checkout 7572558d23537a983711b99686fe1f6f5782467c
    make

## Install
Copy the `switch` folder from the build to the root of your SD card, so you have
`/switch/.overlays/pixelpet.ovl`. Then open Ultrahand and pick Pixel Pet.

To remove it, delete that file. The save is `/config/pixelpet/pet.sav`.
Delete the `/config/pixelpet` folder to start again with a new egg.

## How it works
- Any action warms the egg; ten hatch it.
- It evolves after 1 day and again after 4. There are three adult forms, and
  how well you look after it decides which one you get.
- It can't die, but it sulks if you leave it for a day.
- Nothing runs in the background. The pet catches up with the clock on opening,
  counting at most a week away.

Difficulty settings are at the top of `source/pet.hpp`.

## Test on a PC
    g++ -std=c++20 -Isource tests/test.cpp -o pettest && ./pettest

GPLv2. Uses libultrahand by ppkantorski, based on libtesla by WerWolv.
