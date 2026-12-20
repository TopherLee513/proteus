# Xbox 360 development paths

Proteus tracks three materially different Xbox 360 workflows. Their compiler
ABIs, runtime libraries, launch formats, and licensing requirements do not
interchange. A compiler probe for one path cannot validate the others.

| Path | Build model | Output/runtime | SDL2 position | Proteus status |
| --- | --- | --- | --- | --- |
| LibXenon | Open bare-metal PowerPC toolchain and libraries | ELF/XELL workflow | Historical SDL/Xenon ports exist; current SDL2 2.32.x integration is not established | Recipe metadata exists; no local compiler or Proteus link evidence |
| XSDK (`xenosworks/xsdk`) | Open PowerPC toolchain and SDK | XEX for RGH/JTAG retail-kernel titles | Upstream SDL-xenon is SDL3; SDL2 through `sdl2-compat` is an experiment, not a native SDL2 port | Pinned source recipe and synthetic dispatch fixtures; no real SDK build |
| OXDK + supplied Microsoft XDK | Unix-host Clang/LLD with Xenon ABI patches; Microsoft XDK files supplied by the user | XEX2 | Community reports show SDL2 video/input samples; this depends on user-provided XDK content | No Proteus adapter, local XDK, or compile/link evidence |

## SDL2 2.32.x investigation

The `Wolf3s/SDL2x360` repository describes an Xbox 360 SDL2 work in progress
based on RXDK SDL2 sources and lists SDL2, image, mixer, net, and ttf
subprojects. Its own TODO list calls out mixer improvements and crashes on
real hardware. The public repository page has no visible root license file,
and does not establish an SDL version or reproducible build revision. Treat it
as a research lead only: do not vendor, patch, or redistribute its changes
until provenance and license terms are confirmed with the maintainers.

OXDK is another useful route for people who have a lawful XDK installation.
Its current upstream documentation describes Xbox 360 XEX2 builds using
Xenon-ABI-patched Clang/LLD, while explicitly requiring the user to supply the
Microsoft XDK. It is not a redistributable SDK and Proteus must never download,
bundle, or install those files. OXDK's Make integration would need an explicit
Workbench adapter; it is separate from both LibXenon and XSDK.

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

At the last local audit, `DEVKITXENON`, `XENON_ROOT`, `XSDK_ROOT`,
`XSDK_TOOLCHAIN`, `XDK_DIR`, and `OXDK_DIR` were unset, and the usual XSDK,
LibXenon, and XDK directories were absent. No Xbox 360 SDK source recipe was
executed. See [platform status](status.md), [SDL compatibility](../compatibility/graphics.md),
and the [verification record](../verification.md) for dated compile/link
evidence and remaining gates.

## Upstream references

- [LibXenon](https://github.com/Free60Project/libxenon)
- [XSDK](https://github.com/xenosworks/xsdk)
- [OXDK](https://github.com/Horrible-Dev/OXDK) and its
  [Xbox 360 setup](https://github.com/Horrible-Dev/OXDK/blob/main/docs/xbox360.md)
- [SDL2x360 work in progress](https://github.com/Wolf3s/SDL2x360)
- [SDL2 SDL_RenderGeometry API](https://wiki.libsdl.org/SDL2/SDL_RenderGeometry)
