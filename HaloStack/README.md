# Halo Stack · 星环叠塔

A one-touch stacking game for the 360 × 360 1698W badge. The firmware draws the tower in C and reads the touchscreen. No network, phone or motion calibration is needed.

![Title screen](preview/title.png) ![Tower and score](preview/play.png)

[Demo video](preview/HaloStack.mp4) · [Offline playable file](preview/HaloStack.html) · [A falling slice](preview/cut.png) · [Three-hit repair](preview/repair.png)

## Play

Tap the round display to start. Tap again as the sliding slab lines up with the top of the tower. A tap locks the position you just saw. Lifting your finger does not drop another block.

- Each landing adds a floor and switches between two perpendicular axes. Only the overlap remains. A complete miss ends the run.
- The three diamonds count consecutive precise drops. Light all three to recover up to 12 units on both axes, capped at the starting size. Narrow pieces move more slowly.
- Tap after the replay prompt appears to restart. The badge attempts to write a new record to `halostack.best` once at the end of a record run. The offline preview keeps a separate record in browser storage when available.

Download and open `preview/HaloStack.html` in a browser to try it without a device. Click the round screen, tap, or press Space. The page embeds a WebAssembly build of the firmware's C game logic and renderer.

## Build

Use [Nuwa](https://github.com/crazyjay97/nuwa) with the 1698W touch and frame controls from commit `3f9efb8` or later. The project targets **NT26F8D0 / F8D_A** using SDK 1.7.0 and Zig 0.14.1. See the [one-time setup](../README.md#one-time-setup). Run these commands from this directory.

```sh
nuwa cat1 doctor
nuwa cat1 build
nuwa cat1 flash --check gccout/HaloStack_NT26F8D0_01.binpkg
sh tests/run.sh
```

The check runs offline. For an authorized device update, first use `nuwa cat1 flash --probe` and confirm the model and partition. Flashing replaces APP0 and restarts the badge. Use only the versioned application package on F8D_A. Never select the base package or an F9D_A device.

## Development

- [stack.c](src/stack.c) implements timing, intersections, repair and score. The renderer keeps at most 48 recent layers even during a 9,999-floor run.
- [scene.c](src/scene.c) projects the tower into the round framebuffer and animates falling fragments, landings and the final camera pullback.
- [app.c](src/app.c) handles the touch edge, frame timing, idle LCD and local best score.
- Run `sh tests/run.sh --preview` after a firmware build to generate PNGs and a simulated playthrough using a C99 compiler and FFmpeg.
- Run `sh tools/preview.sh` with Zig 0.14.1 and Python 3 to rebuild the offline page. After running the host tests, `node tests/preview.mjs` compares its title and first live frame with the native renders and tests a drop.
- The sky and glyphs are included. To change them, use `python3 tools/bake.py` on macOS with Pillow, then run a full firmware build.
