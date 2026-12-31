# Nuwa Cat.1 examples

Four offline C games for the **1698W badge** and its 360 × 360 round display. Try PondHop or Halo Stack in a browser, or [build the firmware](#build-your-first-game) for NT26F8D0 / F8D_A.

| [PondHop · 荷塘蹦蹦](PondHop/) | [Halo Stack · 星环叠塔](HaloStack/) |
| :---: | :---: |
| [![Frog jumping between lily pads](PondHop/preview/air.png)](PondHop/) | [![Twelve floors of the tower after a perfect drop](HaloStack/preview/play.png)](HaloStack/) |
| Hold to charge and release to jump. Listen to the rising clicks and aim for the gold centre to build a combo. | Tap to place each sliding slab. The overhang falls away. Three precise drops in a row restore some width. |
| [Offline HTML](PondHop/preview/PondHop.html) · [Demo with sound](PondHop/preview/PondHop.mp4) | [Offline HTML](HaloStack/preview/HaloStack.html) · [Demo video](HaloStack/preview/HaloStack.mp4) |

**Play without a badge.** Open either Offline HTML link, choose **Download raw file** on GitHub and open the saved file in a browser. Use touch, the mouse or Space. Each file bundles the game's C logic and renderer as WebAssembly.

| [MoonBun](MoonBun/) | [DiceCup](DiceCup/) |
| :---: | :---: |
| [![Rabbit collecting stars in a meteor shower](MoonBun/meteor.png)](MoonBun/) | [![Five dice on the round display](DiceCup/preview/dice-05.png)](DiceCup/) |
| Tilt the badge or drag the rabbit. Catch five stars to trigger a meteor shower and earn double points. | Shake the badge or tap to roll up to twelve dice. Watch them bounce off each other and the circular rim. |
| [Play guide](MoonBun/#play) · [Host test](MoonBun/#test-on-your-computer) | [Play guide](DiceCup/#play) · [Demo with sound](DiceCup/preview/dicecup.mp4) |

## Build your first game

With [Nuwa](https://github.com/crazyjay97/nuwa) and the SDK [set up](#one-time-setup), run the following from the repository root.

```sh
cd MoonBun
nuwa cat1 build
nuwa cat1 flash --check
```

Look for **Offline package checks passed** and **F8D_A / APP0**. The check reads the package on disk and prints its SHA-256. It leaves USB untouched.

To build another game, switch to its directory with `cd ../DiceCup`, `cd ../PondHop` or `cd ../HaloStack` and repeat the two Nuwa commands. Nuwa reads each project's `nuwa.toml`, compiles the C files directly under `src/`, links the board drivers and creates a versioned application package. You can add a C file there without editing a Makefile.

| Project | Application package inside the project |
| --- | --- |
| [MoonBun](MoonBun/nuwa.toml) | `gccout/MoonBun_NT26F8D0_05.binpkg` |
| [DiceCup](DiceCup/nuwa.toml) | `gccout/DiceCup_NT26F8D0_03.binpkg` |
| [PondHop](PondHop/nuwa.toml) | `gccout/PondHop_NT26F8D0_05.binpkg` |
| [HaloStack](HaloStack/nuwa.toml) | `gccout/HaloStack_NT26F8D0_01.binpkg` |

## One-time setup

These projects target **1698W · NT26F8D0 · F8D_A**. Use a path without spaces. The commands below use a POSIX shell.

1. **Get a compatible CLI.** MoonBun and DiceCup use three-axis input. DiceCup, PondHop and Halo Stack use touch starts and frame timing controls. The v0.5.1 release archives predate these features. Build [Nuwa main](https://github.com/crazyjay97/nuwa/commit/3f9efb8) with Rust and Cargo, or use a newer CLI that includes those changes. Keep `nuwa` and `nuwa-cat1` together.

   ```sh
   git clone https://github.com/crazyjay97/nuwa.git
   git clone https://github.com/crazyjay97/nuwa_cat1_examples.git
   cd nuwa
   cargo build --workspace --locked --bins --release
   export PATH="$PWD/target/release:$PATH"
   cd ../nuwa_cat1_examples
   ```

2. **Set up the build tools.** Install Zig 0.14.1 and extract the full [Cat.1 OpenCPU SDK](https://github.com/lierda-iot/CAT1.bis_OpenCPU) with the F8D_A package. These examples were built with SDK 1.7.0. macOS uses Zig with ARM runtime libraries. Linux and Windows use ARM GCC by default. Follow [Nuwa's platform guide](https://github.com/crazyjay97/nuwa/blob/main/docs/zig-build.md) for tool locations and environment variables.

3. **Register the SDK once.** Replace the path below with the SDK directory containing `Makefile`, `rules/`, `components/` and `tools/`. Skip the first command if you have already registered it.

   ```sh
   nuwa cat1 sdk install --dir /path/to/CAT1.bis_OpenCPU-main
   nuwa cat1 doctor
   nuwa cat1 targets NT26F8D0
   ```

   Check that `F8D_A` is listed as `available`, then [build MoonBun](#build-your-first-game). If the compiler reports a missing `az`, `touched`, `frame_ms` or `skip_refresh` field, check which CLI is on your PATH and rebuild both binaries. Nuwa embeds the board code in the adapter.

## Make a change and see it

Open [MoonBun/src/app.c](MoonBun/src/app.c) and change `BONUS_MS` from `8000` to `4000` to halve the meteor shower. From `MoonBun/`, run `nuwa cat1 build --incremental` and then `nuwa cat1 flash --check`. Compare the SHA-256 with your first build.

After building a game, run its host tests from the project directory. [MoonBun](MoonBun/#test-on-your-computer) produces two still frames. For [DiceCup](DiceCup/tests/main.c), [PondHop](PondHop/tests/play.c) and [Halo Stack](HaloStack/tests/play.c), use `sh tests/run.sh --preview` with FFmpeg to render screenshots and a short playthrough.

To rebuild the offline HTML for PondHop or Halo Stack, run `sh tools/preview.sh` with Zig 0.14.1 and Python 3, then `node tests/preview.mjs` to compare the browser output with the native test frames.

Use a full `nuwa cat1 build` after changing embedded assets, the SDK or the toolchain. Save any packages you want to keep outside `gccout/` first. A full build clears that directory.

## Flash over USB

Connect one badge, close other serial tools and run `nuwa cat1 flash --probe` from the project directory. Continue only if the device matches **NT26F8D0 / F8D_A** and the application passed the offline check.

Run `nuwa cat1 flash` and review the selected package before confirming. This replaces APP0 and restarts the device. Keep USB power connected. Never flash `F8D_A_base.binpkg` as an application or install these packages on an F9D_A badge.

## Start your own project

From the directory where you want to create a new project, run the following.

```sh
nuwa cat1 init MyBadge --board badge1698 --modem NT26F8D0
cd MyBadge
nuwa cat1 config
nuwa cat1 build
nuwa cat1 flash --check
```

Open `src/app.c` and find the callback passed to `badge_display_run`. See [MoonBun](MoonBun/src/app.c) for tilt calibration or [DiceCup](DiceCup/src/app.c) for a loop that keeps reading the sensors while skipping unchanged LCD updates.

## License

These examples are released under the [MIT License](LICENSE). The separately installed SDK and toolchains have their own licenses.
