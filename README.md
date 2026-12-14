### TimeSplitters: Future Perfect for Nintendo Switch and Switch 2

![License: MIT](https://img.shields.io/badge/license-MIT-blue) ![Platform: Nintendo Switch](https://img.shields.io/badge/platform-Nintendo%20Switch-red) ![Platform: Nintendo Switch 2](https://img.shields.io/badge/platform-Nintendo%20Switch%202-red) ![No game data](https://img.shields.io/badge/game%20data-not%20included-lightgrey)

An unofficial port of the original Xbox game **TimeSplitters: Future Perfect** (Free Radical
Design, 2005) to a hacked Nintendo Switch. It is not an emulator: a script lifts the game's x86
code to C and builds it as a native Switch program. The Xbox GPU commands go to Vulkan (NVK).

This fork adds a native **Nintendo Switch 2** build (libounce, OunceVK, kaiHEN): see
[Nintendo Switch 2](#nintendo-switch-2) below. It is based on
[Zumoly/tsfp-xbox-nx](https://github.com/Zumoly/tsfp-xbox-nx), the Switch 1 port.

> **This repository has no game code and no game data.** You build the program from your
> **own** copy of the game. No ready-made build is published yet.

## Nintendo Switch 2

A build of its own for the Switch 2, started through
[kaiHEN](https://github.com/ouncebrew/kaihen): [libounce](https://github.com/ouncebrew/libounce)
instead of libnx, [OunceVK](https://github.com/ouncebrew/ouncevk) (NVK for the Switch 2 GPU) for
Vulkan, and kaiHEN's RO service for the guest memory. The full log of the bring-up, every fix
and what to look for in a log is in [docs/switch2.md](docs/switch2.md).

### Status (December 2026, Switch 2 handheld)

| What | State |
|---|---|
| Boot, menus, arcade | works |
| Frame rate | up to 60 fps; drops in busy scenes come from the GPU at native 1080p (dynamic resolution helps) |
| CPU | all six application cores used (the game thread no longer shares the renderer's core) |
| Display | 1920x1080 handheld; the screen runs at 120 Hz with VRR |
| Sound, movies | work; music in an arcade practice round was reported missing (being checked) |
| Docked (1440p / 4K output) | built in, not tested yet |
| 120 fps | not possible: the game counts vblanks as game time, a faster vblank only speeds it up |

### What you need (Switch 2)

- A Switch 2 that runs homebrew through kaiHEN, and about 5 GB free on the microSD card.
- Your **own** Europe disc, as for the Switch 1 build (see [What you need](#what-you-need)).
- A Linux PC or Windows with WSL2 (the Docker build below is Switch 1 only), with:
  - [devkitPro pacman](https://devkitpro.org/wiki/devkitPro_pacman) and the packages
    `devkitA64`, `switch-cmake`, `switch-tools`, `switch-sdl2`, `general-tools`
    (`sudo dkp-pacman -S devkitA64 switch-cmake switch-tools switch-sdl2 general-tools`);
  - the ouncebrew packages `libounce`, `ouncevk` and `libkaihen` (the ounce-devkit), from the
    `[ounce]` repository. Add it to `/opt/devkitpro/pacman/etc/pacman.conf`:

    ```ini
    [ounce]
    Server = https://pkg.ouncebrew.org
    ```

    then `sudo dkp-pacman -Sy libounce ouncevk libkaihen`. The build checks for
    `$DEVKITPRO/libounce/cmake/Switch2.cmake` and `$DEVKITPRO/portlibs/switch2/lib/libvulkan.a`;
  - `cmake`, `ninja`, `git`, and Python 3 with `capstone` and `Pillow`
    (`pip install capstone pillow`).

### How to build (Switch 2)

```bash
export DEVKITPRO=/opt/devkitpro

# once: glslang for the Switch (the renderer compiles its shaders at run time)
bash tools/build_glslang_switch.sh            # -> out/work/glslang-switch

# lift the game's x86 code to C (from your own default.xbe; same for both consoles)
CLX_XBE=/path/to/tsfp-disc/default.xbe bash tools/regen.sh

# the NRO; it also copies the disc to the staging folder (STAGE_GAME=0: NRO only)
SWITCH2=1 NFSU2_GAME_SRC=/path/to/tsfp-disc bash switch/build.sh
```

The scripts are checked in without the executable bit, hence `bash ...`. The warning
`no FFmpeg ... lifted VP6 decoder` can be ignored: this game's movies are XMV, which the game
decodes itself.

Copy `switch_sd/switch/tsfpx/` (`tsfpx-switch2.nro`, `clx_env.txt`, `clx_options.txt`,
`game/`) to `sdmc:/switch/tsfpx/`, and start the NRO through kaiHEN with **title takeover**
(hold R on a game). It shows in the homebrew menu as *TimeSplitters: Future Perfect*.

### Switch 2 options (port menu, **−** and **+** together)

| Option | Values | Notes |
|---|---|---|
| Scale handheld / TV mode | 150-300% / 200-450% | 225% handheld = native 1920x1080 at 16:9 |
| Output handheld / TV mode | 720p, 1080p / 1080p, 1440p, 4K | the window and swapchain size |
| Dynamic resolution | off, on | the render scale follows the GPU, down to two thirds of the set scale, only while frames are late |
| Refresh rate | 60 Hz, 120 Hz + VRR | 120: a late frame shows at the next 8.3 ms refresh instead of waiting 16.7 ms |

The menus follow the language setting (German included). The FPS counter has two more lines:
render and output size, and the screen's refresh rate (`120HZ`, green while VRR is active).

Logs on the card: `sdmc:/switch/tsfpx/clx_log_vk.txt` (and `clx_log_vk.prev.txt`, the run
before). If a start ends before the log opens, `sdmc:/tsfpx_boot.txt` shows the last start-up
step reached.

## Status (December 2026, work in progress)

Tested on a real Switch 1 (handheld):

| What | State |
|---|---|
| Boot, intro, main menu, profiles, saves | works |
| Arcade | plays, up to 60 fps |
| Story mode (campaign) | plays; about 40-60 fps depending on the scene (GPU-bound in handheld) |
| Sound, music, movies | work |
| Port Menu | Press **−** and **+** together to access it and change aspect ratio, etc, not all menu items tested|
| Sun / lens-flare flicker | fixed (vertex programs multiply like the Xbox GPU: 0 x anything = 0) |
| First campaign mission | The intermittent dark polygon near the crashed ship is fixed. Verified on a physical Switch with build 15. |
| Gyro aim | works on hardware while zoomed: R3 or L toggles it (sensitivity and flips in the port menu, **−** and **+** together) |
| Cheats menu | off; `CLX_CHEATS=1` in `clx_env.txt` turns on a test list (unlock everything, untested) |
| Local split screen | works on hardware, up to four controllers; gyro is player 1 only |
| Network multiplayer, Xbox Live | no |

## What you need

For the Switch 1 build (Switch 2: [above](#what-you-need-switch-2)):

- Your **own** copy of the game for the original Xbox: the **Europe** disc
  (En, Fr, De, Es, It). Its `default.xbe` must have this SHA-1:
  `c8d2cd76b5abbc17202ab963c4dc1ce28aed1fca`. The build script stops on any other file.
- A PC with Docker to build on: 16 GB of RAM and about 20 GB of free disk.
- A Switch with [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere) and hbmenu, and
  about 5 GB free on the microSD card.

## How to build

Switch 1 build (Switch 2: [above](#how-to-build-switch-2)):

1. Unpack your disc image to a folder, for example with
   [extract-xiso](https://github.com/XboxDev/extract-xiso), and check the SHA-1 of
   `default.xbe`.
2. Clone this repository.
3. Build in Docker:

   ```bash
   docker build -t tsfpx-build .
   docker run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp -e VARIANTS=vulkan \
     -v "$PWD:/src" -v "/path/to/tsfp-disc:/xbe:ro" \
     tsfpx-build ./build_from_xbe.sh /xbe/default.xbe
   ```

   The script checks the XBE, makes the homebrew icon and the loading logo from it, lifts the
   x86 code to C and builds the Vulkan NRO.
4. Copy `out/sdmc/switch/tsfpx/` to `sdmc:/switch/tsfpx/` on the SD card, and your unpacked
   disc (`default.xbe`, `pak/`, `xmv/`) to `sdmc:/switch/tsfpx/game/`.
5. Start the NRO from hbmenu with **title takeover** (hold R while starting a game), so the
   port gets the full memory.

The from-scratch build path is inherited from the port this one started from and has not yet
been re-run end to end for TSFP from a fresh clone. Reports are welcome.

**Do not share what you build:** it contains code generated from the game.

## Controls

- **Players**: each controller is a player in the order it connects, up to four. The
  console's attached Joy-Cons count as one. `RECOMP_NX_JOYCON=single` in `clx_env.txt` makes
  each detached Joy-Con its own sideways pad (one stick, so no aiming).
- **− and + together**: opens the port menu, at any time in game. It has the render scale,
  aspect, FXAA, FPS counter, volume, and gyro sensitivity and axis flips.
  While the menu is open the game gets no input. **−** or **B** closes it and saves
  `clx_options.txt`.
- **R3 or L** while zoomed: turns gyro aim on or off.
- The game's own controls are unchanged from the Xbox version.

## Settings

- Port menu in game: press **−** and **+** together (see Controls).
- `sdmc:/switch/tsfpx/clx_options.txt`: render scale per mode, aspect, FXAA, anisotropic
  filtering, FPS counter, volume.
- `sdmc:/switch/tsfpx/clx_env.txt`: runtime switches. `RECOMP_ASYNC_IO=1` is required: the
  game's pak streamer expects Xbox-style pending reads, and without it story mode and the
  arcade character select hang.
- Clocks: if you run a clock manager (sys-clk, Horizon OC), set this game's clocks in its
  profile; the port's own clock lines are then ignored.

## How it works

- `xboxrecomp/`: the lifter (x86 → C) and the runtime: Xbox kernel, NV2A GPU → Vulkan,
  MCPX audio. Vendored from sp00nznet's xboxrecomp, with changes from earlier ports.
- `config/`: function seeds and split-function merges found for TSFP's `default.xbe`.
- `src/recomp_manual.c`: hand-written replacements for a few game and XDK library functions.
- `switch/`: the Switch build script and the default `clx_env.txt`.

The code base is a retarget of an earlier Xbox port that started from
[conker-lr-recomp](https://github.com/rashevskyv/conker-lr-recomp). Some pages in `docs/`
still describe the Conker port and will be rewritten.

## Licence

MIT for the port's own code ([LICENSE](LICENSE)); third-party parts and their licences are in
[THIRD_PARTY.md](THIRD_PARTY.md). TimeSplitters: Future Perfect belongs to its owners.
Nothing from the game is in this repository.
