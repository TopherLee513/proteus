# ProteusSDK build profiles

`templates/proteussdk/build_profiles.json` defines initial profile templates
for Linux, Android, Wii U, and PS3. These profiles describe CMake settings and
SDK discovery inputs. The Workbench does not yet read this JSON; they are
reviewable templates for the ProteusSDK project workflow, not working GUI
presets. The Project Editor loads `proteus.project` and provides Engine,
project, and combined build actions. SDK Manager and Portlibs open as separate
screens under Managers. The Engine sample remains available from the CLI and
as a project-build fixture.

Profiles are selected per build and kept outside the portable
`proteus.project` identity and scene metadata. A project can therefore select
different SDK profiles without embedding machine-specific SDK paths. The
Workbench should resolve variables, show the exact configure command, validate
SDK/toolchain presence, use a fresh build directory for each ABI/toolchain, and
record the resolved compiler, SDK revision, portlib paths and output artifact.

| Profile | SDK discovery | CMake selection | Output status |
| --- | --- | --- | --- |
| Linux | Host compiler; no SDK | Native CMake configure | Native executable/library; packaging belongs to host workflow |
| Android | NDK variables; ABI and API selected per build | Proteus dispatcher includes the NDK's CMake toolchain | Native library/executable; APK/AAB packaging requires a Gradle/export step |
| Wii U | `DEVKITPRO`, `DEVKITPPC`; prefer `DEVKITPRO/portlibs/wiiu` | Proteus dispatcher includes devkitPro/wut toolchain | ELF compile/link artifact; RPX/WUHB conversion and packaging remain separate and unverified |
| PS3 | `PS3DEV`, `PSL1GHT`; prefer PPU portlibs | Proteus dispatcher includes PS3Dev toolchain | PPU ELF compile artifact; SELF/PKG packaging remains separate and unverified |

Android should pin NDK, CMake, platform/API level, and ABI per reproducible
profile. Console profiles should record the SDK source commit or release, C and
C++ compiler versions, sysroot identity, and exact portlib roots. Do not reuse
one build directory after changing any of those values.

## Godot export templates

The Godot export template goal is to let Godot Editor choose Wii U or PS3 and
build/export a project from its existing UI. That requires a downstream Godot
platform integration: editor export registration, platform OS/display/audio/
input adapters, renderer, resources/PCK behavior, artifact conversion, and
console packaging. A Proteus CMake profile alone is not a Godot export template.

The repository's engineering gate defers Godot implementation until both
Proteus Runtime and Workbench pass alpha. Planning can track the intended
Wii U and PS3 export workflows, but implementation and compatibility claims
must wait for that gate and for platform-specific runtime validation. Keep the
Godot 4.3 integration separate from Proteus Engine and ProteusSDK.
