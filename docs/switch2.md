# Switch 2 build (kaiHEN, libounce, OunceVK)

Status (2026-12-14): **boots and plays on a Switch 2 in handheld** (kaiHEN,
title takeover): 1920x1080 swapchain, render scale 225%, 55-60 fps, 94 s
session, quit from the port menu. Docked output (1440p/4K), dock/undock
switching and a clean exit are not confirmed yet.

## What changes against the Switch 1 build

| Area | Switch 1 | Switch 2 | Where |
|---|---|---|---|
| Toolchain | `cmake/Switch.cmake`, libnx, Cortex-A57 | `libounce/cmake/Switch2.cmake`, libounce, `-mcpu=cortex-a78c+crypto`, `__SWITCH2__` | `switch/build.sh SWITCH2=1` |
| Vulkan | mesa-switch NVK (`NVK_SDK`, built by `tools/build_nvk.sh`) | OunceVK from `$DEVKITPRO/portlibs/switch2` | `xboxrecomp/src/nv2a_vk/CMakeLists.txt` |
| Guest memory at base + VA | code-memory objects (`svcCreateCodeMemory` + `MapOwner`) | kaiHEN RO images (`kaihenMapJitImage`, one `Perm_Rw` range): the host game's syscall policy has no code- or shared-memory SVCs | `xboxrecomp/src/platform/switch2_guest_mem.c`, `win32_compat.c` (`NX_KAIHEN`) |
| CPU/GPU/memory clocks | clkrst / pcv (`NFSU2_*_MHZ`, `CLX_DOCK_BOOST`) | off, settings ignored with a log line | `src/switch_nx.c` `clk_apply` |
| SaltyNX FPS block | on | off (no SaltyNX on Switch 2); the port's own OSD shows FPS and resolution | `src/switch_nx.c` |
| 1 kHz profiler | `RECOMP_NX_PROFILE` | only when the loader hints SVC 0x32/0x33 | `src/switch_nx.c` |
| Output | 1280x720 window | 1080p handheld, up to 2160p docked, switched on dock/undock | `nv2a_vk.c`, options below |
| Render scale | up to 4x | up to 4.5x (480 x 4.5 = 2160 lines) | `nv2a_vk.c`, `clx_options.c`, `clx_menu.c` |

No aliasing views either way: the RAM mirrors stay off and the tiled
aperture is folded in software (`RECOMP_FOLD_TILED`), exactly as on Switch 1.

## Options (`sdmc:/switch/tsfpx/clx_options.txt`, port menu − and +)

| Key | Values | Switch 2 default |
|---|---|---|
| `output_handheld` | `720`, `1080` | `1080` |
| `output_docked` | `1080`, `1440`, `2160` | `2160` (4K) |
| `scale_handheld` | 150-300 (%) | `225` (1920x1080 at 16:9 with square pixels, native for the panel; 1440x1080 at 4:3) |
| `scale_docked` | 200-450 (%) | `300`; `450` = native 2160 lines |
| `fps_counter` | `0`, `1` | `1` |
| `dynamic_res` | `0`, `1` (menu: DYNAMIC RESOLUTION) | `0` |
| `refresh` | `60`, `120` (menu: REFRESH RATE, "120 HZ + VRR") | `60` |

A new install gets `switch/clx_options_switch2.txt`. `RECOMP_VK_WINDOW=WxH`
in `clx_env.txt` fixes the output size and turns the option off. If the
driver refuses a size at a dock/undock, the log says so and the output stays
at the last size that worked until the next start.

The FPS counter now has a second line: `<render w>x<render h> <output w>x<output h>`
(cyan). `RECOMP_OSD_RES=0` hides it.

## Build (WSL, ounce-devkit installed)

```bash
# once: devkitPro + ounce-devkit (libounce, ouncevk, libkaihen), switch-sdl2,
# and glslang for the Switch (C++ only, the Switch 1 build links unchanged)
tools/build_glslang_switch.sh            # GLSLANG_DIR=out/work/glslang-switch

# lifted C from your EU default.xbe (same for both consoles)
CLX_XBE=/home/kevin/TSFP/default.xbe tools/regen.sh

# the NRO; STAGE_GAME=1 copies the disc too
SWITCH2=1 NFSU2_GAME_SRC=/home/kevin/TSFP switch/build.sh
```

Output: `switch_sd/switch/tsfpx/tsfpx-switch2.nro`. Start it through
kaiHEN with R held on a game (title takeover).

## First hardware test: what to look for in `clx_log_vk.txt`

The Switch 2 build is a Vulkan build, so its log is
`sdmc:/switch/tsfpx/clx_log_vk.txt` (the run before: `clx_log_vk.prev.txt`),
not `clx_log.txt`. If a start ends with no last lines in it (an SVC outside
kaiHEN's policy ends the process without the exception handler, and the
in-memory part of the log with it), set `NFSU2_LOG_SYNC=1` in `clx_env.txt`:
every line then goes to the card at once, at ~25 ms a line (frame hitches).

If there is no log at all, `sdmc:/tsfpx_boot.txt` (card root) shows how far
the start got, one line per step:

| Last line | The start ended in |
|---|---|
| (no file) | libounce/kaiHEN start-up before any constructor, or the NRO was not started at all |
| `ctor101 ...` | another static constructor (glslang, libstdc++) |
| `main: switch_boot` | `socketInitializeDefault` |
| `socketInitializeDefault rc=...` | `nxlinkStdio` |
| `nxlinkStdio rc=...` | opening the log (`log_open`) |
| `log_open FAILED ...` | the log could not be opened; the rc lines above say why |
| `log_open ok ...` / `load_env done` | after that: see `clx_log_vk.txt` |

1. `[NX2] kaiHEN ldr:ro session found` and `[NX] reserved 4096 MB at ...`.
2. No `[NX2] RO image ... failed` lines. A failure here is the memory
   backend; send the result code.
3. `[VK] Switch 2 window 3840x2160` (docked) and `[VK] swapchain ...`.
4. `[mode] docked: render scale 300%` / `[mode] output 2160p`.
5. Dock and undock once: `[VK] output now 1920x1080` or a refusal line.

## Not done (on purpose)

- drako3d: the renderer builds its shaders from the NV2A programs at run
  time with glslang; drako3d (deko3d API) has no runtime shader compiler and
  would mean a second renderer. Revisit once the Vulkan build runs and only
  if a profile shows driver overhead as the limit.
- MSAA: the NV2A surfaces are single-sampled render targets that the title
  reads back; supersampling through the render scale is the safe route.

## Build log: fixes made while building (2026-12-14)

1. **`tools/build_glslang_switch.sh` installed to `/opt/glslang-switch`**, which
   is not writable without root (`file cannot create directory:
   /opt/glslang-switch/lib`), while `switch/build.sh` looks in
   `out/work/glslang-switch`. The script's default `GLSLANG_DIR` is now
   `<repo>/out/work/glslang-switch`; an explicit `GLSLANG_DIR` still wins.
2. The shell scripts are checked in as 0644 (not executable), so
   `tools/foo.sh` gives "Permission denied": run them as `bash tools/foo.sh`
   (or `chmod +x` them locally). No repo change.
3. **Link error: 21 undefined `egl*` symbols** (`eglGetDisplay`,
   `eglInitialize`, `eglGetError`, ...) from switch-sdl2's `SDL_egl.o`
   (`/opt/devkitpro/portlibs/switch/lib/libSDL2.a`). The Switch 1 Vulkan build
   resolves them with `xboxrecomp/src/nv2a_vk/switch_egl_stubs.c` (SDL is only
   the audio output, its video driver never starts); the Switch 2 branch of
   `xboxrecomp/src/nv2a_vk/CMakeLists.txt` had dropped that file together with
   `switch_elf_stubs.c`. It now builds `switch_egl_stubs.c` too. Not linked
   instead: ounce-devkit's `libEGL.a` (`INPUT(-louncevk-gl)`, 44 MB), a second
   Mesa next to OunceVK. `switch_elf_stubs.c` stays out: OunceVK needs no
   libelf.

Result: `SWITCH2=1 NFSU2_GAME_SRC=/home/kevin/TSFP switch/build.sh` links and
stages `switch_sd/switch/tsfpx/tsfpx-switch2.nro` (45,775,752 bytes) with
`clx_options.txt` from `switch/clx_options_switch2.txt`. Still untested on
hardware.
4. **First start on hardware: crash right away, no log.** Nothing in the
   logs to go on, so `src/switch_nx.c` got start-up diagnostics for Switch 2
   (all `#if defined(__SWITCH2__)`, the Switch 1 build is unchanged):
   breadcrumbs in `sdmc:/tsfpx_boot.txt` (see the table under "First hardware
   test"), from a `constructor(101)` on; the per-line synchronous log by
   default (an SVC outside kaiHEN's policy ends the process without the
   exception handler, which used to lose the last 0.5 s of the in-memory
   log). For all builds, `log_open` now creates `sdmc:/switch` and
   `sdmc:/switch/tsfpx` if missing. Also found: the doc named the log
   `clx_log.txt`; the Vulkan builds write `clx_log_vk.txt`.
5. **Cause of the crash at start (first hardware log).** `clx_log_vk.txt`
   ended at `[NX2] kaiHEN ldr:ro session found ... (0x0)`, 39 ms in.
   `xbox_MemoryLayoutInit` calls `CreateFileMappingA` first; that probes the
   mode (the line above) and then handled only `NX_PHYSICAL` without a
   shared-memory object, so `NX_KAIHEN` fell through to
   `svcCreateSharedMemory`, an SVC outside the host game's policy: the kernel
   ends the process, no exception handler, no further log line. Fixed in
   `xboxrecomp/src/platform/win32_compat.c`:
   - `CreateFileMappingA`: `NX_KAIHEN` takes the `NX_PHYSICAL` path (no
     object; the first view is committed through `nx_commit`, i.e. kaiHEN RO).
   - `MapViewOfFileEx`: no `svcMapProcessMemory` alias under `NX_KAIHEN`; a
     second view (RAM mirror) fails and the layout carries on without it,
     as the plan above says.
   - `nx_probe` logs the loader's hints for 0x50/0x74/0x32/0x33.
6. **Syscall hints are not reliable under kaiHEN.** The same log shows the
   1 kHz profiler started, so `envIsSyscallHinted(0x32)` and `(0x33)` were
   both true, although the game's policy is not known to grant them. On
   Switch 2 the profiler is now off unless `RECOMP_NX_PROFILE_S2=1`
   (`src/switch_nx.c`, `prof_start`). Open: `switch_exit_now` still pauses
   threads with `svcSetThreadActivity` (0x32) before `__appExit`; if 0x32 is
   not granted, quitting ends the process there (error screen at exit at
   worst).
7. **Second hardware start: runs.** Log (handheld): `[NX] reserved 4096 MB`,
   guest RAM mapped through kaiHEN RO, `second view of a mapping refused`
   and `Mirror 1..28: FAILED` / `tiled aperture ... failed` as expected
   without aliasing (as on Switch 1), `[VK] Switch 2 GPU (NVK model 0x808),
   Vulkan 1.4.0`, `[VK] Switch 2 window 1920x1080`, swapchain 1920x1080,
   `[perf] 54.7 fps` / `[ft] 60 fps`, then `[quit] exit from the menu`.
   Loader hints on this console: CreateSharedMemory 0, MapProcessMemory 0,
   SetThreadActivity 1, GetThreadContext3 1. Frame hitches of 50-70 ms came
   from the synchronous log of fix 4 (~25 ms per line on the card), so
   `NFSU2_LOG_SYNC` is back to off by default on Switch 2; the boot
   breadcrumbs (`sdmc:/tsfpx_boot.txt`) stay (start-up only).
8. **Frame drops in handheld (275 s session, 1080p output, 225%, fps 60).**
   That run still had the synchronous log of fix 4 (build 08:42) and
   `RECOMP_QUIET=0` (a `[NV2A] DMA_PUT` line every ~33 ms): 437 `[hitch]`
   lines. From `[ft]`: GPU 14-20 ms per frame in races (budget 16.7 ms), 31 ms
   on one 25-draw screen; game thread up to 20-26 ms in busy scenes; Vulkan
   recording only 1-6 ms (so a deko3d/drako3d renderer would not help).
   Change: `xbox_nx_spread_thread` (`win32_compat.c`) cut the process core
   mask to Switch 1's three cores (`& 0x7`), so the game thread shared core 2
   with the renderer. On Switch 2 it now logs `[NX2] process core mask` and
   spreads over every core but 1 (executor) and 2 (renderer) when at least
   two others are left; otherwise as before. Settings advice: handheld scale
   200% or 175% (GPU), `RECOMP_QUIET=1`, `fps 30` for a steady frame rate.
9. **Result of 8 (150 s session, same settings: 225%, fps 60,
   `RECOMP_QUIET=0`).** `[NX2] process core mask 0x3F`: the Switch 2 gives
   the application six cores; spread threads now on 0x39 (0, 3, 4, 5),
   executor core 1, renderer core 2. `[hitch]` lines 437 -> 4 (three on
   loading), 109 of 149 one-second intervals at 60 fps, movies smooth. Every
   remaining drop (31-49 fps) is GPU-bound: frame time = GPU time (20-32 ms
   at 205-400 draws), the game thread waits on the fence, CPU per frame
   stays under the budget. Next lever: the handheld render scale.
10. **Dynamic resolution and 120 Hz + VRR (menu options, both off by
    default).** Handheld drops in 9 were all GPU-bound at 225% (native
    1920x1080 at 16:9).
    - `dynamic_res=1` (`nv2a_vk.c`, `dynres_pct`): the render scale follows
      the GPU time per frame (timestamps, now also taken when only dynres
      wants them). Down 25 points when the smoothed GPU time passes 92% of
      the frame budget (16.7 ms, 33.3 at a 30 fps swap interval), up 25 when
      the next step is predicted under 75%; limits: the option's scale and
      two thirds of it (225% -> 150%, i.e. 720p at 16:9); at least 1.5 s
      after a step down and 3 s after a step up, since each change rescales
      every surface. Log: `[VK] dynamic resolution: <pct>% (GPU <ms> ms)`;
      the OSD's resolution line shows the current render size.
    - `refresh=120`: the pacing (`pace_flip`) uses libounce's
      `nwindowSetFrameRates(win, 0, 60, true)` instead of
      `nwindowSetSwapInterval`, which withdraws a 120 Hz request. 0 at
      120 Hz presents at every refresh, so a late frame waits for the next
      8.3 ms refresh instead of 16.7 ms; VRR is declared too. OunceVK takes
      the interval from `nwindowGetPresentInterval`. The game logic stays at
      the title's 60 (or 30) fps: no interpolation. `[VK] display <hz> Hz,
      VRR active|off` is logged when VI2 reports a change.
    - From the two ports the user pointed at: SW2PS2 offers 60/120 Hz/VRR;
      OunceWakerHD has dynamic resolution (off by default) and renders with
      deko3d from a shader cache built ahead of time, which this port cannot
      do as is (its shaders come from the title's NV2A programs at run time).
11. **First test of 10 (handheld, 225%, 120 Hz + VRR, dynres switched on in
    the menu).** `[VK] display 120 Hz, VRR active` 0.5 s after start: the
    request through `nwindowSetFrameRates` works with OunceVK. Dynamic
    resolution works (OSD shows e.g. 17xx x 9xx at 60 fps) but swung between
    175% and 225% every ~3 s (steps up predicted fine, then the scene got
    heavier). Changes:
    - `dynres_pct`: step up only when predicted under 70% of the budget
      (was 75%); a step down within 6 s of a step up doubles the wait after
      the next step up (3 s -> 6 -> 12 -> 24, at most 30 s); a step up that
      holds for 20 s resets it to 3 s.
    - OSD: a third line under the resolution with the display's refresh rate
      from VI2 (`vi2QueryDisplayRefreshRate`, read every 120 frames): green
      while VRR is active, white otherwise. `RECOMP_OSD_RES=0` hides it with
      the resolution line.
    - Reported, not yet understood: no music in an arcade practice round
      (sound effects fine). The log shows `musicts.pak` opened, no file
      errors except the usual `overlay.pak`, the audio output without gaps
      or underruns and the APU at real time; README lists music as working
      on Switch 1.
    - The run before (`refresh=60`, dynres on) already logged `[VK] display
      120 Hz, VRR active`: libounce allows VRR by default and the handheld
      screen chose 120 Hz + VRR by itself. So `refresh=120` does not decide
      whether the panel runs at 120 Hz + VRR; it decides the present
      interval (every 120 Hz refresh instead of a fixed 1/60 s swap
      interval), i.e. how soon a late frame can show.
12. **Second dynres test (logs from the card, build 09:08, before 11's
    damping).** Steps down to 175% and 150% while `[ft]` showed a steady
    60 fps (59-66 s, 84-88 s, 138-141 s): the GPU time read exactly
    16.7 ms there and did not fall after a step down. The measure is a span
    (first command buffer start to last end of a frame) and counts the gaps
    between the frame's early submits, so when the game thread is busy
    (27 ms CPU per frame in those phases, spread over the frame) it reads
    the whole frame interval with the GPU partly idle. Fix: `dynres_pct`
    steps down only while frames are actually late, i.e. the smoothed time
    between flips is over 104% of the budget, and the GPU time is high; the
    log line now has both (`GPU <ms> ms, frame <ms> ms`). Known limit: in
    such phases the span also keeps it from stepping back up until the
    scene gets lighter.
    - OSD: the refresh line reads `120HZ` (new seven-segment `H`, and a `Z`
      from two bars and a stepped diagonal, since a seven-segment Z looks
      like a 2).
13. **Homebrew menu author.** `CMakeLists.txt`: the Switch 2 NRO's NACP
    author is `Pyro1992` (Switch 1 keeps `tsfpx`; an explicit
    `-DNFSU2_SWITCH_AUTHOR=...` still wins).
14. **Title and German menus.**
    - `CMakeLists.txt`: the Switch 2 NRO's title is the game's own,
      `TimeSplitters: Future Perfect` (was `... (Xbox recomp), Switch 2`;
      an explicit `-DNFSU2_SWITCH_APP_NAME=...` still wins).
    - The port's settings menu (`clx_menu.c`) and cheat menu
      (`clx_cheats.c`) follow the language setting: German when
      `language=german`, at once (the game's own text still changes at the
      next start). `clx_tr()` in `clx_options.c` holds the table; strings it
      does not list (FXAA, CHEATS, SWITCH, values like 16:9 or 120 HZ + VRR)
      read the same. Not translated: the PC-only key names of the remap
      wizard.
    - `overlay.c`: the 5x7 menu font gets Ä, Ö, Ü (UTF-8, upper and lower
      case), and `ovl_text_width` counts characters instead of bytes.
      Affects every build, not only Switch 2; only the Switch 2 build was
      compiled for this change.
15. **120 fps: tried and removed.**
    - Found first: FRAME RATE 30/60 does nothing in this port. `fps60` only
      sets the Android performance-hint budget (`main.c`); the 2 -> 1 flip
      interval rewrite in `recomp_manual.c` reads `CLX_FPS_CAP`, which
      nothing sets (a Conker leftover). TSFP flips on every vblank by
      itself, so it runs up to 60 fps either way (the first console log had
      `fps 30` and showed 60 fps).
    - Tried: a menu value FRAME RATE "120 (EXPERIMENTAL)" that ran the
      emulated vblank at 119.88 Hz (`RECOMP_VBLANK_HZ=120` in
      `kernel_bridge.c`) with 120 Hz + VRR at every refresh. On the console
      the whole game ran about twice as fast and the FPS counter still
      showed 60: the title counts vblanks as game time, so a faster vblank
      only speeds up the simulation. Real 120 fps would need the game logic
      decoupled from the vblank (or interpolated frames), a project of its
      own. All of it was taken out again; `fps=120` in a card's
      `clx_options.txt` (from that test build) now reads as 60.
16. **README.** A "Nintendo Switch 2" section: status (handheld), the
    packages (devkitPro: `devkitA64 switch-cmake switch-tools switch-sdl2
    general-tools`; the `[ounce]` repository at `https://pkg.ouncebrew.org`:
    `libounce ouncevk libkaihen`; host: cmake, ninja, git, Python 3 with
    capstone and Pillow), the three build commands, start through kaiHEN,
    the Switch 2 menu options and where the logs are. The Docker build stays
    Switch 1 only. The Switch 1 sections are kept and marked as such.
17. **Dock/undock did not switch on Switch 2.** `mode_apply` (render
    scale, and on Switch 2 the output height) runs from the clock keeper
    thread (`clk_keeper`: every second, and at once on the applet's
    operation-mode hook). The patch's Switch 2 branch of `clk_apply`
    returned before `clk_start_keeper()`, so the thread never started: the
    build took the mode it started in, and changed only when the scale or
    output was changed in the menu. `clk_apply` now starts the keeper on
    Switch 2 too (it sets no clocks there: none are chosen). Expected on a
    dock: `[mode] output 2160p`, `[mode] docked: render scale 300%`,
    `[VK] output now 3840x2160` (or a refusal line, see "First hardware
    test"). Untested on hardware.
18. **TV-mode test (Switch 2, docked, 4K output).** Gameplay at a steady
    60 fps with dynamic resolution (about 23xx x 1xxx). The display reported
    `60 Hz, VRR off`, matching the console's own video settings on a 120 Hz
    TV: docked the console outputs 60 Hz, so REFRESH RATE 120 has no effect
    there. The intro movies stuttered (18 fps, `rec 91 ms` per frame):
    `ovl_composite` converted the PVIDEO overlay (YUV) on the CPU at the
    surface size, ~2 million pixels a frame at 300%. It now converts at the
    overlay's own size in Xbox pixels (at most 640x480) into a small image
    and scales that onto the surface with `vkCmdBlitImage` (linear), so the
    CPU work no longer grows with the render scale. Untested on hardware.
