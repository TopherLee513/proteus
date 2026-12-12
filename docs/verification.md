# Foundation verification
Linux GCC 14.2, CMake 3.31.6, Ninja 1.12.1: native configure, build, core CTest, install and independent find_package consumer passed. Mock Wii U SDK selected via DEVKITPRO and configured/built using host compiler; this is not console compilation. No real console SDK or hardware tested. Host GUI/CLI, community portlibs, rendering and audio are not implemented. M0/M1 remain partial. Automatic SDK identity does not fingerprint compiler binaries; specify a versioned PROTEUS_TOOLCHAIN_ID. Candidate SDK filenames are unverified hints. Cross pkg-config and dependency isolation need further tests.

## 0.0.2
Native CLI compiled; external static C library configured, built and installed into a temporary workspace. Local Git clone and fast-forward update (already up to date) succeeded. GUI dependencies unavailable due to DNS/network restrictions; GUI not compiled. No console hardware or SDK tests.

## 0.0.3 verification
Native host CLI and core compiled; CTest core passed. A fixture CMake project configured, built and installed through CLI; registry listed one file and detected its removal. SDL2 headers are absent in this environment, so the SDL2 backend was not compiled. GUI, console builds, and static SDK dependency closure remain unverified. Registry records installs but does not prevent collisions or roll back partial installs.

## 0.0.4
Host CLI compiled and presets validated. GUI configure blocked by missing SDL2 development headers/library; neither renderer compiled or executed. Official ImGui backends replace rlImGui.


## v0.0.4a — SDK discovery and project import

- Shared host discovery checks DEVKITPRO, DEVKITPPC, PS3DEV, PSL1GHT, NXDK, PSPDEV, VITASDK, OO_PS4_TOOLCHAIN and Android NDK variables. Explicit paths take precedence; candidate files must exist. Xbox uses the original Xbox nxdk wrapper, not Xbox 360.
- `proteus discover wiiu` reports detected paths; GUI Detect SDK rescans. Saved paths remain overrides.
- Project selection validates the root CMakeLists.txt (or an explicitly supplied CMakeLists.txt path), expands ~/ and keeps configuration/options separate. No recursive guessing of nested projects.
- Configure uses the installed Proteus.cmake, out-of-source build directory and target prefix. Both stdout and stderr are captured; GUI reports exit status.
- Verified native CLI build, synthetic SDK path discovery for Wii U/PS3/Xbox, native external configure/build, missing CMakeLists rejection and intentional configure failure output. GUI and real console SDKs remain unverified. Candidate toolchain locations are hints, not proof of SDK compatibility.

## SDL2 console portlib link probes (2026-12-06)

A real linked consumer probe was prepared to resolve SDL2 and SDL2_image on Wii, Wii U, and PS3, with SDL2_mixer added where the installed port provides it. Proteus.cmake selected the installed Wii and Wii U devkitPro toolchains and the installed PS3 toolchain. All three compiler probes stopped before C compilation because the toolchain executables require newer host glibc versions: devkitPPC requires GLIBC_2.36 and the PS3 compiler requires GLIBC_2.38. No SDL2 library link result is claimed. Portlib files are present under `/opt/devkitpro/portlibs/{wii,wiiu}` and `/home/topher/bin/ps3dev/portlibs/ppu`. Proteus.cmake now adds these platform-specific portlib prefixes to target package search. Retest on a compatible host before claiming compile or link support.

## Source-checkout toolchain entry point (2026-12-11)

The `find_sdl2_target_prefix` fixture configured through `cmake/toolchains/Proteus.cmake` and linked an SDL2 bridge consumer with GCC 13.3.0. The fixture used a synthetic Wii U SDK and host compilers. It verifies dispatcher and package lookup behavior with the synthetic SDK.

The independent native Engine configure, build, and CTest run also passed all six tests (`cmake -S engine -B build/resume-engine -G Ninja`, `cmake --build build/resume-engine --parallel 2`, and `ctest --test-dir build/resume-engine --output-on-failure`).

The native manager build passed all eight CTest checks (`cmake --preset host-cli -B build/resume-cli`, `cmake --build build/resume-cli --parallel 2`, and `ctest --test-dir build/resume-cli --output-on-failure`).

## Publication audit (2026-12-11)

Host environment: Linux x86-64, glibc 2.39, GCC 13.3.0, CMake 3.28.3, and Ninja 1.11.1.

- The native manager passed eight CTest checks, and the standalone Engine passed six. The Engine package installed into a staging prefix, an independent consumer linked and ran, and the game testbed ran three frames with SDL's dummy drivers. A package built with no SDL2 in a synthetic SDK also linked into an independent consumer.
- SDLRenderer2 and OpenGL3 Workbench binaries built and remained running through five-second startup checks with `SDL_VIDEODRIVER=offscreen`. Interactive GUI actions remain unverified.
- The standalone installer staged a toolchain into a path containing spaces. An independent C project configured and built through that installed toolchain. The CLI also configured, built, installed and listed the external library in a fresh workspace. A recursive vendor toolchain was rejected with an explicit error.
- The optional FFmpeg configuration failed with a missing-component diagnostic on a host with stale cached paths and without the required `avformat` and `avcodec` development files. FFmpeg playback remains unverified in this audit.
- Real Wii and Wii U builds used devkitPPC GCC 16.2.0. The Wii SDL2 2.28.5 window template linked as a PowerPC ELF. The Wii U Engine built with SDL2 2.32.10, its SDL2 probe linked, and the independent game testbed linked against the installed Engine package and the SDK's static SDL companion libraries. PS3Dev PPU GCC 7.2.0 linked the SDL2 2.0.22 window template, Engine SDL2 probe, and game testbed as 64-bit big-endian PowerPC ELFs. The PS3 testbed linked the Engine's SDL2_image and SDL2_ttf support. These checks ended at link and artifact inspection.
- Workbench `sdk-verify` configured and linked C/C++ probes for Linux, Wii, Wii U, and PS3. The PS3 check passed with an explicit path and with automatic discovery of the installed vendor file. The probe reads CMake's actual artifact path, including the `.elf` suffix used by devkitPPC.
- Native application and test builds used the existing fetched dependency prefix. A separate empty-cache run fetched SDL2 and built and installed both JSON dependencies. The full clean dependency bundle was still building at the end of the local audit. The GitHub workflow exercises the complete first-run build on a clean runner.

To reproduce the Wii U Engine and testbed link checks with devkitPro configured, run from the repository root.

```sh
toolchain="$PWD/cmake/toolchains/Proteus.cmake"
workspace="$PWD/build/verify-wiiu-workspace"
cmake -S engine -B build/verify-wiiu-engine -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DPROTEUS_PLATFORM=wiiu \
  -DPROTEUS_WORKSPACE="$workspace" -DCMAKE_BUILD_TYPE=Release \
  -DPROTEUS_ENGINE_BUILD_SDL2_TESTS=ON -DPROTEUS_ENGINE_BUILD_EXAMPLES=OFF
cmake --build build/verify-wiiu-engine --parallel 2
cmake --install build/verify-wiiu-engine --prefix "$workspace/platforms/wiiu"
cmake -S templates/proteus-game-testbed -B build/verify-wiiu-game -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DPROTEUS_PLATFORM=wiiu \
  -DPROTEUS_WORKSPACE="$workspace" -DCMAKE_BUILD_TYPE=Release
cmake --build build/verify-wiiu-game --parallel 2
file build/verify-wiiu-engine/proteus_sdl2_portlib_test.elf \
  build/verify-wiiu-game/proteus_game_testbed.elf
```

## Console rendering probes (2026-12-11)

The separate [rendering probe project](../tests/console-render) links the
installed Engine SDL2 bridge and its SDL2 software-renderer helper. Its
executables linked for Wii, Wii U, and PS3 with the SDKs and SDL2 versions above.
The expected artifacts were 32-bit big-endian PowerPC ELFs on Wii and Wii U,
and a 64-bit big-endian PowerPC ELF on PS3.

Upstream raylib 5.5 with `PLATFORM=SDL` failed with audio enabled on all three
SDKs. Its miniaudio code requires `dlfcn.h` and pthread interfaces unavailable
in these SDK builds. The audio-disabled build linked a window and rectangle
probe on all three targets. On PS3, the link used a staged archive with
`rtextures.c` compiled at `-O0` and the other objects reused from the Release
build. A full optimized PS3 raylib build remains unverified. The SDL desktop
renderer still requests an OpenGL context, which requires target validation.

Dear ImGui v1.91.9b compiled with its official SDL2 platform and SDLRenderer2
backends on all three targets. The initial executable links failed because
ImGui's default desktop launcher referenced `execvp` and `waitpid`. The probe
linked on all three targets after enabling ImGui's
`IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS` option for cross builds. These probes
verify compilation, linking, and artifact architecture. Console rendering,
controller input, packaging, and hardware execution remain unverified.
