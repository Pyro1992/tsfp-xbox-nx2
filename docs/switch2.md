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
| `scale_handheld` | 150-300 (%) | `225` (1440x1080 for 4:3) |
| `scale_docked` | 200-450 (%) | `300`; `450` = native 2160 lines |
| `fps_counter` | `0`, `1` | `1` |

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
