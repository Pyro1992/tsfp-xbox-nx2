# Switch 2 build (kaiHEN, libounce, OunceVK)

Status: **built from source only, not yet run on a Switch 2.** Every item
below is "untested" until a hardware log confirms it.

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

## First hardware test: what to look for in `clx_log.txt`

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
