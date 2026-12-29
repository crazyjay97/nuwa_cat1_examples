# MoonBun

Tilt the 1698W badge to guide a rabbit between the stars. Collect five stars to start a meteor shower. Every star is worth double until the gold timer runs out.

![MoonBun waiting for input](start.png) ![MoonBun during a meteor shower](meteor.png)

## Play

1. Hold the badge at a comfortable angle while the score reads `CAL`. Calibration takes eight steady samples, about half a second. Tap the score to recalibrate without losing points.
2. Tilt left or right to steer. Tip the top edge toward or away from you to move vertically. You can also tap a star or drag the rabbit. Touch takes priority for about a second after release and works without the accelerometer.
3. Fill the five dots above the rabbit to unlock eight seconds of faster flight and double points. The score tops out at 9,999 and resets on restart.

## Build and check

Follow the [Nuwa setup guide](../README.md#one-time-setup) first. This example needs a build of Nuwa that exposes `BadgeInput.az`. Run these commands from `MoonBun/` with the badge disconnected.

```sh
nuwa cat1 build
nuwa cat1 flash --check
```

The application package is `gccout/MoonBun_NT26F8D0_05.binpkg`. See [USB flashing](../README.md#flash-over-usb) to install it on a matching F8D_A badge. The application version ends in `appV05`.

## Change the game

Start with [src/app.c](src/app.c). In `read_tilt`, the game uses X for horizontal motion and combines Y and Z to track pitch even when the badge is nearly upright. The frame callback reads touch and tilt, updates the game and draws the scene. [src/art.h](src/art.h) draws the rabbit, stars, planets, mountains and pixel lettering in C.

Try changing `BONUS_MS` from `8000` to `4000`. Run `nuwa cat1 build --incremental` to rebuild. The gold bar now runs down in four seconds.

## Test on your computer

After a firmware build, run the following in a POSIX shell with a C11 compiler. The test links Nuwa's generated `paint.c` and feeds simulated input to the same game code that runs on the badge.

```sh
board=gccout/.nuwa/badge1698
cc -std=c11 -O1 -I"$board" tests/play.c "$board/paint.c" -o gccout/play
(cd gccout && ./play)
```

[tests/play.c](tests/play.c) checks calibration, steering, touch, scoring, bonus expiry and 10,000 boundary cases. It also writes `gccout/start.ppm` and `gccout/meteor.ppm`.
