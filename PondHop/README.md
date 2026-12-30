# PondHop · 荷塘蹦蹦

A one-touch frog game for the 360 × 360 round 1698W badge. The graphics, jumping and sound effects run locally in C.

[![Title](preview/title.png)](preview/PondHop.mp4) [![Jump](preview/air.png)](preview/PondHop.mp4)

[Play offline](preview/PondHop.html) · [Watch 13.8 seconds with sound](preview/PondHop.mp4) · [Crouch](preview/charge.png) · [Combo](preview/hit.png)

## Play

在首页或结算页点右上角的小喇叭，可循环切换静音、小声、中等和大声。重启时会恢复上次的音量。

按住圆屏蓄力，松开起跳。听逐渐升高的蓄力声判断距离，连续命中叶心会加分。落水后等“按住再来一局”出现，按住就能重新蓄力。

- Tap the speaker in the upper right on the title or results screen to cycle through mute, low, medium and high. High is the original volume. The badge saves the setting in `pondhop.vol`. Muting also silences the startup chime.
- Hold elsewhere on the display and release to jump. Use the rising clicks and the frog’s crouch to judge distance. A short tap bounces in place. Maximum charge waits for release and overshoots the leaf.
- A landing earns one point. Consecutive gold hits earn 2, 3, 4, 5 and then 6 points each. The pads shrink as you score. The run ends in the water or at 9,999 points.
- The badge sends 2.4 seconds of silent PCM during the [opening animation](preview/intro.png), then plays a chime before the first jump. A four-second timeout lets play continue if the audio task stalls. Replays skip the intro. Listen for a chirp at takeoff, a soft thump or a combo chime on the leaf, and bubbles in the water. The device uses the ES8375 on I2S0. If audio startup fails the game continues silently.
- The badge saves a new high score to `pondhop.best` at the end of a record run. The offline HTML keeps a separate browser record when storage is available.

Download and open [PondHop.html](preview/PondHop.html) directly. Hold the round screen with a mouse or finger, or hold Space. The first gesture enables Web Audio. Use the speaker or the volume button beside the title. The browser stores its own volume setting when local storage is available.

## Firmware

Follow the [Nuwa setup](../README.md#one-time-setup) for SDK 1.7.0 and the 1698W touch and timing controls. Run from this folder.

```sh
nuwa cat1 build
nuwa cat1 flash --check gccout/PondHop_NT26F8D0_05.binpkg
sh tests/run.sh
```

For a hardware update, follow [Flash over USB](../README.md#flash-over-usb). Check that the connected badge is NT26F8D0 / F8D_A. Flashing replaces APP0. Only use the versioned application package.

## Development

- [pond.c](src/pond.c) handles touch, flight, landing and scoring. Change `MS_PER_UNIT` in [pond.h](src/pond.h) to adjust the hold time. The first leaf is 130 units away, or 650 ms at the default setting.
- [scene.c](src/scene.c) draws into the board's RGB565 framebuffer. The text masks are included. To change them, edit and run [tools/fonts.py](tools/fonts.py) with Python 3 and Pillow on macOS.
- [effects.c](src/effects.c) synthesizes 16 kHz mono PCM16. [speaker.c](src/speaker.c) prepares the clips once and feeds the SDK from a background task.
- After building, use `sh tests/run.sh --preview` with a C99 compiler and FFmpeg to regenerate the stills and the video with audio. Use `sh tools/preview.sh` with Zig 0.14.1 and Python 3 for the standalone WebAssembly page. Then run `node tests/preview.mjs` to compare the first jump's frames, score and audio with the native test.

## Check audio on the badge

After startup, send `AT+PONDAUD?` on the AT port. This read-only command reports I2C0 and codec initialization results (`bus` and `init`, both zero on success), codec volume read after each change (`vol`), the selected level (`level`, 0–3), elapsed milliseconds from audio task startup through the chime wait (`boot_ms`), effects accepted by the SDK (`queued`), playback callbacks (`start` and `end`) and detected errors (`err`). The silent pre-roll and chime share a playback queue. Callbacks describe driver activity and cannot measure the acoustic output.

## Check touch on the badge

Send `AT+PONDTP?` to read the number of touches since startup and the last four touch origins, oldest first. These coordinates come from the board driver before application-level hit testing. The badge keeps them in RAM only. Use the first position of a press (`x - dx`, `y - dy`) to avoid tracking a finger that slid between frames. The volume target extends to the rim in the upper right of the title and results screens.
