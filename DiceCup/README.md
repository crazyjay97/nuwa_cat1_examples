# DiceCup

Shake the 1698W badge and watch porcelain dice bounce off each other and the circular rim. The game runs entirely on the badge, including the roll sound.

![Five dice at rest](preview/dice-05.png) ![Twelve dice at rest](preview/dice-12.png)

[Watch the 12.5-second demo with sound](preview/dicecup.mp4) · [See a single die](preview/dice-01.png) · [Hear the roll](preview/roll.mp3)

## Play

- Start with five dice. Touch the screen to skip the silent opening roll. Press **−** or **+** to choose between one and twelve dice. Each press changes the count once, even if you hold or slide your finger. Adding a die leaves the others unchanged.
- Shake the badge back and forth or tap the dice. Keep shaking to keep them airborne. The controls disappear during a roll.
- Stop for about 650 ms to see the total at the top. Count the large face on each die. Tap the speaker or total to mute and unmute. Sound turns back on at startup.
- If the accelerometer is unavailable, tap to roll. If audio initialization fails, the speaker stays muted and the game remains playable.

## Build and check

Complete the [Nuwa setup](../README.md#one-time-setup) first. This version uses `az`, `touched`, `skip_refresh` and `frame_ms` from the 1698W board driver. From `DiceCup/`, run the following.

```sh
nuwa cat1 build
nuwa cat1 flash --check
sh tests/run.sh
```

The application is `gccout/DiceCup_NT26F8D0_03.binpkg`. Follow the [USB instructions](../README.md#flash-over-usb) for a matching NT26F8D0 / F8D_A badge. The optional [tools/nuwa.sh](tools/nuwa.sh) wrapper prefers a release build in a sibling `nuwa/` checkout and falls back to the CLI on PATH.

## Follow a roll through the code

Nuwa picks up each C file directly under `src/`. There is one firmware entry point, `user_main`.

| File | What happens |
| --- | --- |
| [app.c](src/app.c) | Starts the display loop, reads touch and motion, and skips LCD transfers when the picture is unchanged. |
| [shake.c](src/shake.c) | Looks for three alternating pulses, then accepts motion along any axis. |
| [game.c](src/game.c) | Handles taps, dice counts, sound timing and scoring. The SDK seeds the roll generator with `liot_true_rand()`. Animation has its own random sequence. |
| [flight.c](src/flight.c) | Advances motion and collisions in 25 ms steps and guides each die to a landing spot. |
| [display.c](src/display.c) | Restores the background behind moving dice, draws shadows and sorts the sprites by height. |
| [sound.c](src/sound.c) | Plays a PCM sample through the ES8375 on I2S0 in a background task. |
| [perf.c](src/perf.c) | Reports frame timing through a read-only AT command. |

**Tune a gesture.** In [shake.c](src/shake.c), lower `START_LEVEL` to start a roll with a gentler shake. Lower `KEEP_LEVEL` to keep one going with less effort. The defaults assume an SC7A20H at ±4 g. Starting pulses must be at least 80 ms apart and less than 280 ms apart. After the last movement, the dice coast for 350 ms and settle for 300 ms. Shake again during landing to continue the roll.

**Measure frame rate.** The game requests a 25 ms frame period, targeting 40 fps. Send `AT+DICEFPS?` over the USB AT port after a roll. The four values are dice count, frame count, elapsed milliseconds and longest frame in milliseconds. For a nonzero interval, calculate `frames × 1000 / elapsed_ms`. Continuous rolls produce a sample about every two seconds.

## Rebuild the preview

After the firmware build, run `sh tests/run.sh --preview` with a C99 compiler and FFmpeg. The [host tests](tests/) simulate taps and three-axis motion, render through the firmware's drawing code and mix the roll sound at the times requested by the game. The resulting PNGs and MP4 go into `preview/`.

## Change the artwork or sound

The generated graphics and labels are included. You only need these tools to edit them.

- [tools/bake.cpp](tools/bake.cpp) renders five resting sizes and three tumbling sizes with 36 poses each. From this folder, run `c++ -std=c++17 -O3 tools/bake.cpp -o /tmp/dice-bake && /tmp/dice-bake` to regenerate the RGB565 assets and [atlas.h](src/atlas.h).
- [tools/labels.py](tools/labels.py) uses Pillow and DIN Alternate Bold on macOS. Run `python3 tools/labels.py` to regenerate [labels.h](src/labels.h).
- [assets/roll.wav](assets/roll.wav) contains 640 ms of 16 kHz mono, little-endian PCM16. Keep the standard 44-byte header and sample length when replacing it. The game spaces repeated sounds at least 680 ms apart.

Run a full `nuwa cat1 build` after changing embedded assets. The assembler includes the graphics and PCM data directly in APP0.
