# Experimental port patch sets

## SDL2 2.0.18+ migration work (PS3 and original Xbox)

The PS3 and NXDK SDKs inspected for this workspace currently provide older
SDL2 ports (2.0.13 and 2.0.9 respectively). They predate
`SDL_RenderGeometry`, introduced upstream in 2.0.18. A version bump alone is
not sufficient: upstream SDL's renderer ABI and platform backend selection
changed, and the PS3 fork has its own PSL1GHT RSX renderer while NXDK has its
own Xbox video/input/audio integration.

The source baselines should remain upstream references plus reviewable patch
series, not maintained Proteus forks. Pin each exact base revision and archive
hash. A full port requires a compiled archive, an independent target consumer
link, a working geometry queue or tested software fallback, and separate
runtime pixel/input/audio checks. A public geometry symbol alone is not a
working renderer implementation.

Do not mark either migration complete until the patch series applies to its
pinned source, the SDL archive compiles, and an independent target C consumer
links `SDL_RenderGeometry`. Then separately verify draw output and input/audio
on emulator or hardware. Until then, the Engine's portable indexed-geometry
API is the shared fallback; it does not make every SDL2 call interchangeable.

Patch series should preserve upstream license/copyright headers. Do not update
vendor SDK installs; stage candidate builds under the Proteus workspace.

### PS3 SDL 2.0.18 port trial

`sdl2-2.0.18-psl1ght.patch` applies to the official `SDL2-2.0.18.tar.gz`
archive (SHA256
`94d40cd73dbfa10bb6eadfbc28f355992bb2d6ef6761ad9d4074eff95ee5711c`). It
grafts the pinned PSL1GHT audio, video, renderer, joystick, thread, and timer
drivers into the upstream release and adapts the driver-registration and
internal callback APIs. Apply it with `patch -p3` from the extracted source
directory. The generated `configure` is included so the release tarball can
configure without regenerating Autotools files.

With PS3DEV PPU GCC 7.2.0, the static archive compiled and installed into the
ignored Proteus probe prefix. A standalone consumer that creates an SDL
window/renderer and calls `SDL_RenderGeometry` compiled and linked with
`--no-undefined` as a big-endian PPU ELF. The trial exposed and fixed stale
PSL1GHT joystick callback ordering and the old timer implementation's duplicate
`SDL_GetTicks` symbol. The patch also avoids duplicate renderer source
registration, removes two unused legacy callbacks, handles geometry commands as
unsupported, and fixes a duplicated `const` qualifier for the PS3 compiler.
The configure profile disables haptic, HIDAPI and sensor drivers because this
port does not provide those backends. The clean archive build and install pass
serially. An initial `make -j2` hit a race in SDL's upstream revision-header
helper, so use `make -j1` for this patch until that build rule is made
parallel-safe. The consumer was relinked against the freshly installed
archive. No compiler warnings or errors were reported by the serial build.

The PSL1GHT renderer now installs `QueueGeometry` and uses SDL's software
triangle rasterizer to draw flat and textured triangles into its framebuffer
surface before RSX presents it. The library rebuilds cleanly with `make -j1`,
and independent flat and textured consumers link as big-endian PPU ELFs with
`--no-undefined`. This proves the callback code compiles and links, not that
pixel output is correct on target. No PS3 binary was run, and the
SDK-installed SDL 2.0.13 is untouched. The PSL1GHT renderer retains viewport
state across separately flushed SDL command queues, then applies
`SDL_RENDERCMD_SETCLIPRECT` to the framebuffer surface. An independent consumer
using clip set, geometry, and clip reset compiles and links as a PPU ELF. No
PS3 binary was run, so pixel-level clipping, blending, and textured output
still need checking on emulator or hardware.

### Xbox SDL 2.0.18 port attempt

The upstream release was tried with NXDK's pinned Xbox audio, video, joystick,
and software-renderer sources. No complete archive was produced. SDL 2.0.18
selects generic Win32 paths that NXDK does not provide, including SAL and
Unicode annotations, Win32 debugger logging, file-error APIs, memory queries,
newer SIMD intrinsics, and dynamically selected thread primitives. Targeted
workspace-only changes passed those initial errors but the build then stopped
at the Win32 semaphore/thread ABI. This is not an SDL 2.0.18 Xbox port and no
2.0.18 consumer link is claimed. The workable Xbox path is the separately
documented SDL 2.0.9 geometry backport, not this release graft.

### Xbox SDL 2.32.10 experimental patch

`sdl2-2.32.10-nxdk-experimental.patch` applies to pristine SDL 2.32.10 source.
It adds CMake selection for the existing NXDK/Xbox framebuffer video backend,
ports that backend's bootstrap signatures, and reuses/adapts SDL 2.0.9 NXDK
Windows thread, timer, and XID/USB joystick sources. The joystick driver was
adapted to SDL 2.32's driver table and rumble callback ABI, and uses NXDK's
external `usbh_config_xbox.h` configuration. The patch also carries core
compatibility adjustments for NXDK's limited Win32/POSIX surface. The build must pass
`-DNXDK` as a compiler definition for both SDL and consumers; setting a CMake
variable named `NXDK` alone does not activate SDL's static dynamic-API mode.

The patch was dry-run and applied to a fresh copy of pristine SDL 2.32.10. Its
SDL2 static archive compiled with the Xbox framebuffer and XAudio backends
enabled, with the NXDK USB/XID joystick backend selected. An independent
consumer initializes video, audio, and joystick subsystems, conditionally opens
joystick 0, and references poll, button, axis, and rumble APIs. It selects
`SDL_VIDEODRIVER=xbox` and `SDL_AUDIODRIVER=xbox`, opens an audio device,
creates a software renderer, and calls `SDL_RenderGeometry`. It linked as PE32
with NXDK LLD and the NXDK USB archive. This is compile/link evidence only. No
Xbox executable was run; screen pixels, audio
playback, actual joystick discovery/input/rumble, texture/blend/clipping output,
and SDL companion libraries are unverified. Treat this as an experimental port
patch, not a verified Xbox SDL release. Test source and build trees remain
ignored under `build/port-probes/`.

`sdl2-2.32.10-nxdk-cond-dispatch.patch` is applied after the experimental
patch. SDL 2.32's generic condition-variable implementation is built with
suffixes on NXDK, but SDL's public condition API needs unsuffixed dispatch
symbols. The patch adds wrappers that forward public calls to the generic
implementations and excludes `GlobalMemoryStatusEx`, which NXDK does not
provide. With both patches applied to SDL 2.32.10, the full static SDL2
archive built with NXDK video, XAudio, and XID joystick selected. `llvm-nm`
confirmed public condition symbols, and the Proteus `proteus_threading_link_probe`
linked as a PE32 executable against the staged archive using NXDK LLD. This is
compile/link evidence; the probe was not run on Xbox, and it does not establish
condition scheduling behavior or device output. The SDK installation is
unchanged.

### NXDK SDL 2.0.9 geometry backport

Apply `nxdk-sdl2-workspace-output.patch` first, then
`nxdk-sdl2-geometry-backport.patch` to the pinned
`XboxDev/nxdk-sdl` commit `ac96ebbfa6ea1bfe6f27575f3d8b8a018a0141f8`. The
second patch adds `SDL_Vertex`, `SDL_RenderGeometry` and its raw API, extends
the render command queue, and adds software triangle fill/texturing based on
SDL's later triangle rasterizer. It removes the later-only multiply blend
branch so the helper builds against 2.0.9's blit flags. Xbox's default SDL
configuration disables SDL's dynamic API, so the backported symbols are
directly linked from the static archive.

The patched SDL2 source set compiles with NXDK and creates an isolated
`libSDL2.lib`. The software renderer retains viewport state across SDL's
separately flushed viewport and clip calls. A host-side dummy-video pixel test
using the same patched software renderer passes flat and textured clipped
geometry and clip reset. The updated Xbox archive and an independent geometry
consumer relink as PE32 with NXDK LLD 18.1.3. This host pixel test does not
exercise the NXDK display driver; Xbox framebuffer output, blending, and
runtime still need emulator or hardware checks. The SDK install is untouched.

### PS3 first compatibility patch

`sdl2-2.0.13-psl1ght-rsxinit.patch` is based on
`sergiou87/SDL2_PSL1GHT` commit
`efbc3a495099647939c1f939331d528c6687d918`. It changes the PSL1GHT video
driver to the four-argument `rsxInit` API used by the inspected PS3DEV SDK and
returns an initialization error instead of relying only on assertions. The
patch applies cleanly to the pinned source. The unpatched baseline build
failed at that call; with the patch, the full static SDL2 library builds and
installs into the ignored Proteus probe workspace. A separate consumer using
SDL initialization, window/renderer creation, clear, and present links as a
64-bit big-endian PowerPC ELF with `--no-undefined`. No target binary was run.
This compatibility patch does not yet update SDL2 or add `SDL_RenderGeometry`.

### NXDK workspace output patch

`nxdk-sdl2-workspace-output.patch` is based on `XboxDev/nxdk-sdl` commit
`ac96ebbfa6ea1bfe6f27575f3d8b8a018a0141f8` (SDL 2.0.9). It adds
`SDL2_OUTPUT_DIR` to `Makefile.xbox`, defaulting to the existing
`$NXDK_DIR/lib` behavior. For Proteus builds, set that variable to a staged
workspace directory so compilation does not write into the SDK. The patch
applies cleanly to the pinned makefile. Using it, the Xbox-specific SDL2 static
archive compiled and an independent init/window/renderer/present consumer
linked as PE32. No Xbox binary was run. SDL 2.0.9 does not provide
`SDL_RenderGeometry` in its baseline; see the following section for the
experimental API/renderer backport and remaining graphics validation.

## SDL2 2.32.10: OGC (GameCube/Wii)

`sdl2-2.32.10-ogc.patch` adds
the devkitPro OGC audio, video/GX, input, timer, threading, and filesystem
port to upstream SDL2 2.32.10. It was adapted from the Wii SDL2 2.28.5
community patch and adjusted for the newer SDL renderer callback ABI, joystick
GUID API, CMake platform selection, and current OGC bootstrap points.

The complete patch applies to the official `SDL2-2.32.10.tar.gz` source with
`patch -p1`. The archive SHA256 used for the compile/link probe was
`5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165`. The
source patch used as the port baseline had SHA256
`605c3065e6848a7f9754229ef675e10f9a5d9f99d8a1f46eea147c85d6e62d94`.

The OGC static libraries were built with devkitPPC GCC 16.2.0 for GameCube and
Wii. Separate CMake consumers using each installed package compiled and linked
`SDL_Init`, window/renderer creation, and `SDL_RenderGeometry`. No resulting
ELF was executed. Audio output, controller behavior, mouse behavior, GX pixels,
and hardware compatibility remain unverified. This patch is a source artifact,
but the Portlibs Manager does not yet have a safe staged source-build executor;
the existing SDK-installed SDL2 packages remain unchanged.

The patch contains upstream SDL and devkitPro-derived source with its existing
copyright and license notices. Keep those notices intact and review all
upstream terms before redistributing a built library or package.

Sources:

- [SDL2 2.32.10 release](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10)
- [devkitPro Wii SDL2 package recipe](https://github.com/devkitPro/pacman-packages/blob/master/wii/SDL2/PKGBUILD)
- [devkitPro pacman package repository](https://github.com/devkitPro/pacman-packages)

## SDL2 2.32.10: Vita HID report compatibility

`sdl2-2.32.10-vita-hid-report.patch` removes the Vita mouse-wheel read from
`SDL_vitamouse.c`. The current inspected VitaSDK `SceHidMouseReport` declares
buttons, relative X/Y, and reserved bytes; it has no `tilt` or `wheel` members.
Patch SHA256: `0f909cfedadc4317d73fa8a76a434f377b0a9ad5d5baf2ff839d70e5cbb95dc8`.
Mouse button and relative motion handling stay enabled. The Vita 2.32.10
cross-build, static archive build, staged install, and independent C++ geometry
consumer link passed. The consumer was not packaged or executed. Do not infer
hardware mouse-wheel support from this patch.

The recipe pins the same official SDL2 2.32.10 source archive and checksum as
the Wii/GameCube port. This compatibility change is a patch on upstream SDL,
not a separate maintained fork.
