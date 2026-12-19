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
| Android | NDK variables; ABI and API selected per build | Proteus dispatcher includes the NDK's CMake toolchain | Editor debug APK template uses Gradle, the installed Engine/SDL2 package, and SDL2's Android Java project; AAB and release signing remain future work |
| Wii U | `DEVKITPRO`, `DEVKITPPC`; prefer `DEVKITPRO/portlibs/wiiu` | Proteus dispatcher includes devkitPro/wut toolchain | Homebrew Launcher folder; starter requests WUT RPX generation for optional WUHB bundle; WUP install packages remain separate |
| PS3 | `PS3DEV`, `PSL1GHT`; prefer PPU portlibs | Proteus dispatcher includes PS3Dev toolchain | ELF can be exported as a SELF folder or homebrew PKG when PSL1GHT package tools and Python 2 are installed |

The Editor's **Project → Export Project…** screen offers homebrew/launcher
folders separately from installable packages. Wii and GameCube exports use
`elf2dol` to create an `apps/<project>/boot.dol` folder. Wii U exports create a
Homebrew Launcher folder with `app.elf`; the generated starter asks WUT for an
RPX too and exports an Aroma WUHB bundle when WUT produces it. PS3 exports can
use PSL1GHT's `make_self` for a standalone SELF folder or `make_self_npdrm`,
`sfo.py`, `pkg.py`, and `package_finalize` to produce a homebrew PKG with an
XMB icon, when those tools and Python 2 are present. These are homebrew
workflows; Proteus does not make retail-signed packages. A PS3 project sets its
9-character application ID in Project Settings.

Wii installable WAD and Wii U installable WUP outputs are currently unavailable
because the required package adapters and validation are not implemented.
Exports include project assets and scenes. Hardware installation and launcher
execution still need device validation. See [console export formats](console-exports.md).

Android should pin NDK, CMake, platform/API level, and ABI per reproducible
profile. Console profiles should record the SDK source commit or release, C and
C++ compiler versions, sysroot identity, and exact portlib roots. Do not reuse
one build directory after changing any of those values.

Proteus toolchain builds write `proteus-toolchain-fingerprint.txt` into the
binary directory after `project()` identifies the compilers. It records the
resolved platform, ABI/profile, SDK/toolchain paths and hashes, sysroot,
compiler paths/IDs/versions, and Android ABI/API fields where applicable.

The Android APK template is at `templates/android-apk`. It requires JDK 17,
Gradle 8.9 or compatible, SDK platform 35, NDK, CMake 3.22.1, a matching
installed Proteus Engine/SDL2 package, and SDL2's Android Java project. Set
`PROTEUS_SDL2_ANDROID_PROJECT` to the SDL2 `android-project` directory before
using the Editor's APK action. The action currently exports the bundled sample
as a debug APK only; AAB generation, release signing, arbitrary project
adaptation, and device/emulator launch are not part of this initial slice. The
native Android `libmain.so` sample target has now been cross-linked against a
separate shared SDL2 profile; Gradle packaging remains unverified. The local
verification host currently has API 33, Java 21, no Gradle executable, and no
SDL2 Java project, so it does not meet the template's packaging prerequisites.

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
