# Platform media and rendering compatibility

This table records the strongest evidence currently available for the sample
runtime. “Build/link” means the dependency and/or consumer compiled for the
target; it does not prove decoding, playback, input delivery, or pixels on the
device. “Runtime” means the behavior was exercised on the named host profile.
Unknown or untested cells are intentionally not described as supported.

| Platform | Display / 2D draw | Images | Audio | Video | 3D assets | Input |
| --- | --- | --- | --- | --- | --- | --- |
| Linux | SDL2 dummy sample and OpenGL/Vulkan offscreen pixels runtime-tested; interactive display not covered by this record | PNG load and textured OBJ/glTF rendering exercised in sample/offscreen tests | WAV playback started with dummy SDL audio; MP3 dependency available in host media bundle, decode/playback not separately verified | Optional FFmpeg path only; no end-to-end video test recorded | OBJ and static glTF/GLB import and textured rendering tested | SDL keyboard/mouse/controller event tests; physical devices not covered |
| Android arm64 | SDL2 and Engine sample `libmain.so` compile/link; APK/device display unverified | SDL2_image with PNG/JPEG backends compiles and links; device decode unverified | SDL2_mixer with WAV/minimp3 compiles and links; device playback unverified | No Android MediaCodec adapter or playback test recorded | cgltf importer compiles/links in Engine; device load/render unverified | NDK sensor and SDL input code compile/link; device delivery unverified |
| Wii | SDL2 2.32.10 OGC port and geometry consumer compile/link; GX geometry adapter compile/link; no device pixels | SDK SDL2_image package is discoverable; Proteus image decode/render not target-tested | SDL2 audio bridge compiles; no confirmed mixer/device playback test | No Proteus video playback; host-conversion/THP strategy only | cgltf importer and sample compile/link; target asset load/render unverified | PAD/WPAD adapters compile/link; device buttons/motion unverified |
| GameCube | SDL2 2.32.10 OGC port and geometry consumer compile/link; GX geometry adapter compile/link; no device pixels | SDK SDL2_image package is discoverable; Proteus image decode/render not target-tested | SDL2 audio bridge compiles; no confirmed mixer/device playback test | No Proteus video playback; host-conversion/THP strategy only | cgltf importer and sample compile/link; target asset load/render unverified | PAD adapter compiles/link; controller behavior unverified |
| Wii U | SDL2 2.32.10, Proteus SDL2 portlib check, SDL UI/image consumer, and GX2 geometry probe compile/link; no device pixels | SDK SDL2_image config and Proteus UI/image consumer link; decode and texture upload unverified | SDL2_mixer package and UI consumer link; device decode/playback unverified | Wii U FFmpeg/H.264 projects are research leads; Proteus decoder and playback are unavailable | cgltf importer and sample compile/link; target asset load/render unverified | VPAD adapter compiles/link; GamePad, touch, motion, and audio behavior unverified |
| PS3 | SDK SDL2 2.0.13 consumer, Proteus SDL2 renderer, and RSX renderer compile/link; no target pixels. Patched upstream SDL 2.0.18 and 2.32.10 build/install in isolated prefixes and link geometry consumers. SDL2 2.32.10 plus rebuilt SDL2_ttf 2.24.0 also compile/link through the Engine RSX UI LineEdit probe when both workspace configs are selected. `PROTEUS_SDL2_PROVIDER=auto` now prefers a staged overlay SDL2 2.0.18+ when the SDK package is 2.0.13; `sdk` and `overlay` force either package. Target output/runtime remain unverified | Proteus SDL2_image 2.8.4 with stb PNG/JPEG and the Engine image consumer compile/link; decode/render unverified; WebP unavailable | Proteus SDL2_mixer consumer links MikMod/Vorbis/Ogg; SDL audio and WAV code compile/link, playback unverified | `vdecQueryAttr` SDK probe links as PPU ELF; no decode/playback adapter yet. FFmpeg route unverified | cgltf importer compile/link; target asset load/render unverified | `io/pad.h` adapter compiles/link; controller delivery and SIXAXIS behavior unverified |
| Original Xbox (nxdk) | Patched SDL2 2.0.9 and official SDL2 2.32.10 static archives compile; software `SDL_RenderGeometry` consumers link as PE32. SDL 2.32.10 includes the framebuffer backend, but target pixels/execution remain unverified. Upstream 2.0.18 trial did not produce an archive because of Win32/NXDK thread/semaphore incompatibilities | NXDK SDL2_image sources exist in the SDK, but Proteus integration/decode test is not recorded | SDL 2.32.10 XAudio source compiles and an audio-device consumer links; playback and mixer integration are untested | No Proteus video playback | cgltf importer is not established for this target; no model load/render test | SDL 2.32.10 includes the XID joystick backend and controller API consumer links; device enumeration, input, and rumble are unverified |
| Xbox 360 (LibXenon / XSDK / OXDK / RXDK-360) | No Proteus display build. XSDK's SDL-xenon is SDL3. The pinned `Wolf3s/SDL2x360` Visual Studio project includes SDL 2.32.10 headers but its root license is absent and its RXDK-360 migration is listed as TODO; Proteus has not built it. OXDK and RXDK-360 need user-supplied Microsoft XDK content | Not established | Not established | Not established | Not established | Not established |
| Vita | Earlier Engine and SDL2 portlib consumers linked as static ARM EABI5 ELFs, and SDL2 2.32.10 with native Vita/Piglet sources built in a separate profile. The current `VITASDK=/opt/vitasdk` path is absent, so no fresh configure is possible until the active SDK root is restored | Historical image/UI consumer linked with PNG/JPEG/WebP deps; current environment cannot reproduce | Historical mixer consumer linked; current environment cannot reproduce | Not established | Historical cgltf compile/link; target load/render unverified | Historical SDL2 input compile/link; no Vita controls tested |
| PSP | PSPDEV and its CMake toolchain are present, but its `psp-gcc` host executable requires x86-64-v3 and cannot execute on the current AMD E-300 host. No Proteus Engine compile/link or display test. PSPDEV package catalog evidence for SDL2 geometry is upstream-only | Not established | Not established | Not established | Not established | Not established |

## Font support status

| Platform | Font build/runtime evidence |
| --- | --- |
| Linux | SDL2_ttf/FreeType is in the native Engine bundle; the sample rendered the bundled font under SDL's dummy driver. Interactive visual output is not part of that test. |
| Android arm64 | SDL2_ttf 2.24.0 with bundled FreeType compiles/links, including an installed Engine consumer and APK-profile sample shared object. Device glyph output is unverified. |
| GameCube / Wii / Wii U | devkitPro SDL2_ttf archives are present. Fresh GameCube and Wii Engine TTF target builds pass; Wii U TTF target is up-to-date. No independent font consumers or target glyph output were checked in this turn. |
| PS3 | The standard v0.0.19 workspace lacks SDL2_ttf. A separate Proteus-owned PS3 TTF overlay contains SDL2_ttf 2.24.0; rebuilding the current Engine and sample against it links the TTF adapter and FreeType symbols into the sample PPU ELF. Glyph output is unverified. |
| PSP | PSPDEV SDK contains SDL2_ttf and FreeType archives, but the host-side `psp-gcc` cannot execute on the current AMD E-300 host because it requires x86-64-v3. No font consumer build can be completed until the compiler host-ISA issue is resolved. |
| Vita | Current `VITASDK=/opt/vitasdk` root is absent. Earlier build records are historical and cannot establish the current SDK's font package. |
| Original Xbox / Xbox 360 | No current Proteus SDL2_ttf/FreeType consumer build is recorded. |
| Other experimental profiles | No current evidence for PS4, Switch, 3DS, PS2, Dreamcast, or Windows console-style font support. |
| PS4 / other experimental profiles | No end-to-end media/display evidence in the current platform audit | Not established | Not established | Not established | Not established | Not established |

## SDL_RenderGeometry status

The upstream API is available starting in SDL 2.0.18. Current SDK versions
inspected here remain PS3 SDL 2.0.13 and NXDK SDL 2.0.9; neither installed
package exposes that API. Patched upstream SDL 2.32.10 libraries and independent
geometry consumers compile/link for Wii and GameCube, but target output has not
been tested. The PS3 2.0.18 patch now includes a PSL1GHT geometry queue using
SDL's software triangle rasterizer; both flat and textured consumer samples
compile/link, but target pixels and runtime behavior remain unverified. The Xbox 2.0.18 attempt stopped before archive creation on Win32/NXDK threading
APIs. A smaller NXDK SDL 2.0.9 backport builds and links flat/textured geometry;
a host dummy-video probe verifies clipped software-raster pixels and clip reset.
The official SDL 2.32.10 port patch also enables NXDK framebuffer video, XAudio,
and XID joystick sources; its archive and an independent geometry/audio/input
consumer link as PE32. The NXDK display, audio, and controller paths have not
run on the console. See the [SDL patch notes](../../recipes/patches/README.md)
and [platform build status](../platforms/status.md).

Current Proteus evidence shows SDL 2.32.10 compiled and geometry consumers
linked for GameCube, Wii, and PS3. This does not establish Proteus as the first
project to compile that version on those targets; that claim needs a dated
historical search of community ports and published artifacts. Wii/GameCube use
the OGC patch series, while PS3 uses the tracked PSL1GHT series. No target
pixels have been checked.

## Network API status

Proteus has a bounded TCP framing/client/listener C API. Native Linux loopback
exchange is exercised by CTest. The Wii U SDL2_net and PS3 PSL1GHT `libnet`
profiles have compile/link probes, but no target network operation is
verified. There is no equivalent compile/link evidence for GameCube, Wii,
PSP, Vita, Xbox, or Xbox 360 in this matrix; Android network delivery and
console-to-console exchange are also unverified. These results prove a shared
API shape, not cross-platform network interoperability.

## Interpretation and next validation

- Keep format support per decoder/backend, not just per platform. For example,
  “PNG” requires a working decoder and texture upload; finding SDL2_image or
  libpng alone is not runtime evidence.
- Treat audio codec availability separately from the audio device. SDL2_mixer
  can decode a format while a platform audio callback or mixer route still
  needs validation.
- Video remains unavailable in Proteus on all listed consoles. Wii U FFmpeg,
  Wii THP, and PS3 decoder/SPU work are investigation paths, not supported
  playback claims. See [video strategy](../video-media-strategy.md).
- Next tests should use a single sample package containing a known PNG, WAV,
  MP3, font, OBJ, and glTF; each platform should report load/decode, submit,
  and presentation/playback results separately. Console output requires an
  emulator or physical device and cannot be inferred from cross-linking.

