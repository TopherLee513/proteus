# Xbox 360 development paths

Proteus tracks three materially different Xbox 360 workflows. Their compiler
ABIs, runtime libraries, launch formats, and licensing requirements do not
interchange. A compiler probe for one path cannot validate the others.

| Path | Build model | Output/runtime | SDL2 position | Proteus status |
| --- | --- | --- | --- | --- |
| LibXenon | Open bare-metal PowerPC toolchain and libraries | ELF/XELL workflow | Historical SDL/Xenon ports exist; current SDL2 2.32.x integration is not established | Recipe metadata exists; no local compiler or Proteus link evidence |
| XSDK (`xenosworks/xsdk`) | Open PowerPC toolchain and SDK | XEX for RGH/JTAG retail-kernel titles | Upstream SDL-xenon is SDL3; SDL2 through `sdl2-compat` is an experiment, not a native SDL2 port | Pinned source recipe and synthetic dispatch fixtures; no real SDK build |
| OXDK + supplied Microsoft XDK | Linux/macOS Clang/LLD with Xenon ABI patches; Microsoft XDK files supplied by the user | XEX2 | Community reports show SDL2 video/input samples; this depends on user-provided XDK content | No Proteus adapter, local XDK, or compile/link evidence |
| RXDK-360 + supplied Microsoft XDK | Windows and Visual Studio 2022/2026 integration; Microsoft XDK files supplied by the user | XEX2 | `Wolf3s/SDL2x360` currently has Xbox 360 Visual Studio project files and a 2.32.10 version header; its README says migration to RXDK-360 is TODO | No Proteus adapter or local Windows/XDK build evidence |

## XSDK graphics and SDL direction (2026-12-20)

The current upstream XSDK documentation describes a direct Xenos GPU API,
offline shader compilation through xost, command streams, indexed/instanced
draws, textures, depth/blend state, render targets, and presentation. Its
documented CMake path uses the SDK's `cmake/xsdk.cmake` and
`xsdk_add_xex()`. These are upstream features and upstream console-test claims;
Proteus has not built or run them.

The XSDK project reports that its console validation has passed through
milestone 58 as of 2026-10-21, with stated exceptions for milestones 40 and 42
in its scope notes. This is a strong upstream candidate for Proteus's retail-
kernel Xbox 360 profile, but it is not evidence for a Proteus build. Its
repository also lists SDL-xenon, FAudio, ImGui, curl, Mono, and mbedTLS ports;
each remains tied to XSDK's APIs and needs independent license, build, and
integration review before becoming a Proteus dependency.

The related upstream SDL-xenon project reports SDL **3.4.10**. Its current
documented Xbox 360 support covers audio, up to four controllers, paths,
threads, and timers. Its parity notes explicitly leave video/render/GPU work
to XSDK's GPU API or vulkan4xenon. This means XSDK already offers useful SDL
platform services, but does not provide an SDL renderer that can directly
implement `SDL_RenderGeometry` for Proteus.

The Proteus path should keep its portable geometry calls and implement an
XSDK-backed `Proteus::gfx` adapter over the direct Xenos API. Mapping
`SDL_RenderGeometry` to that adapter can be a later SDL2 compatibility layer;
SDL3's audio/controller support must not be described as native SDL2 or as a
complete renderer. This matches the current backend boundary: SDL2 remains the
preferred API on other targets, while Xbox 360 may use XSDK services and
graphics behind the same Proteus facade.

Upstream reports that its test title and recent milestones have been checked
on RGH hardware, but those results do not validate Proteus's wrappers,
resource ownership, geometry mapping, shaders, or packaging. The first
Proteus acceptance slice remains an XSDK compiler/link probe, an XEX containing
a clear and textured indexed geometry sample, and an independent package/run
check on a user-owned RGH/JTAG console.

The MIT-licensed [`xbox-360-port-enablers`](https://github.com/Stu1dd3m0n9/xbox-360-port-enablers)
repository at `c541aae8ec1f475d8b38c5c73bd4961d679b2ae8` is a reference
implementation built with RXDK-360 and a user-owned
XDK, not a separate SDK and not SDL2. Its `sdl360` API is a small SDL-like
subset: D3D9 video, CPU framebuffer upload through a tiled texture, XAudio2
PCM push, XInput polling, timers, and threads. Separate modules cover TCP and
basic Lua tests. The upstream README reports real-hardware checks, but
Proteus has not independently verified them. Its own hardware notes document
important constraints: runtime shader compilation hangs, framebuffer locking
is unsafe, textures need `XGTileTextureLevel`, `fopen()` can hang, and target
titles must not return from `main()`. The build script is Windows-specific and
contains developer-local paths, so this is not currently a Proteus portlib.
Its code may be a useful MIT-licensed reference for an eventual native
Proteus Xbox 360 display/audio/input backend, after a source review and a
separate toolchain adapter.

## SDL2 2.32.x investigation

The `Wolf3s/SDL2x360` repository's current head at the audit is
`c559fbe96ab5a986471fac8eca9fdc51b677bd83` (2026-12-18). Its checked-in
`SDL_version.h` reports SDL 2.32.10. The repository has SDL2, image, mixer,
net, ttf, sample, and Windows solution/project trees. The project targets the
Xbox 360 Visual Studio platform, while its README says migration to RXDK-360
is still TODO. Its mixer notes and earlier repository status flag work in
progress and real-hardware crashes. The root tree has no license file. The
SDL version header confirms version, not backend completeness or a successful
reproducible build. Treat the source as a research lead: do not vendor, patch,
or redistribute platform changes until provenance and license terms are
confirmed with the maintainers.

OXDK and RXDK-360 are additional routes for people who have a lawful XDK
installation. OXDK targets Linux/macOS with a Xenon-ABI Clang/LLD and a Make
integration. RXDK-360 currently targets Windows with Visual Studio 2022/2026.
Both require Microsoft XDK content supplied by the user; they are not
redistributable SDKs and Proteus must never download, bundle, or install those
files. They are separate from both LibXenon and XSDK.

Proteus's existing experimental SDL2 2.32.10 archive patch is for the original
Xbox NXDK profile, not Xbox 360. Its framebuffer/XAudio/XID backends cannot be
assumed to work on Xenon. A real Xbox 360 SDL2 2.32.x port needs platform
video, audio, controller, timing/thread, and filesystem backends selected for
one supported SDK, followed by a linked geometry/media sample. First compare
the RXDK-derived community code against SDL2 2.32.10, verify its license and
exact upstream revision, and build in a disposable user-owned SDK prefix.
Then validate flat/textured `SDL_RenderGeometry`, clipping, input, audio, and
package launch. Static library success alone is not the support gate.

## Local evidence

At the local environment recheck, `DEVKITXENON`, `XENON_ROOT`, `XSDK_ROOT`,
`XSDK_TOOLCHAIN`, `XDK_DIR`, and `OXDK_DIR` were unset. A LibXenon source
checkout is present at `/home/topher/.local/proteus/src/libxenon`, commit
`6be28d945d6a26919ec451db62c2b23bda0cd6a4`; this is source availability only.
No Xenon compiler was found under the inspected `/home/topher/bin`, `/opt`, or
Proteus workspace paths. The managed `platforms/xbox360/libxenon` prefix
contains only its Proteus marker and dependency metadata, not an SDK sysroot.
The checkout's `toolchain/build-xenon-toolchain` downloads dependencies without
hash checks, can escalate through `sudo`, removes its local `build` directory,
and contains hard-coded `/opt/local` dependency paths. It was not executed.
There is no XSDK checkout or XSDK toolchain installed. See [platform
status](status.md), [SDL compatibility](../compatibility/graphics.md), and the
[verification record](../verification.md) for dated compile/link evidence and
remaining gates.

## Upstream references

- [LibXenon](https://github.com/Free60Project/libxenon)
- [XSDK](https://github.com/xenosworks/xsdk)
- [OXDK](https://github.com/Horrible-Dev/OXDK) and its
  [Xbox 360 setup](https://github.com/Horrible-Dev/OXDK/blob/main/docs/xbox360.md)
- [RXDK-360](https://github.com/Team-Resurgent/RXDK360)
- [Xbox 360 port enablers](https://github.com/Stu1dd3m0n9/xbox-360-port-enablers)
- [SDL2x360 work in progress](https://github.com/Wolf3s/SDL2x360)
- [SDL2x360 SDL version header](https://github.com/Wolf3s/SDL2x360/blob/main/SDL2x360/include/SDL_version.h)
- [XSDK GPU and build overview](https://github.com/xenosworks/xsdk)
- [XSDK SDL parity matrix](https://github.com/xenosworks/xsdk/blob/main/docs/PARITY.md)
- [XSDK scope and milestone status](https://github.com/xenosworks/xsdk/blob/main/SCOPE.md)
- [SDL-xenon Xbox 360 port](https://github.com/xenosworks/SDL-xenon)
- [SDL2 SDL_RenderGeometry API](https://wiki.libsdl.org/SDL2/SDL_RenderGeometry)
