# SDK detection and setup

`recipes/sdk_manifest.json` is the Workbench's source for supported SDK names,
environment variables, vendor CMake toolchain candidates, install guidance,
update guidance, and community links. Detection checks the declared environment
roots and verifies that a candidate toolchain file exists. A detected toolchain
is a discovery result, not proof that the compiler can compile, link, package,
or run an application. The SDK selection uses green text when discovery finds
the expected tools and toolchain.

## Android

Install Android command-line tools, platform-tools, a platform, CMake, and a
side-by-side NDK using Android Studio's SDK Manager or Google's `sdkmanager`.
Use `sdkmanager --list` to choose versions, then install explicit version IDs,
for example `ndk;<version>`, `cmake;<version>`, and `platforms;android-<api>`.
This lets each project pin the NDK and CMake versions it needs. Set
`ANDROID_SDK_ROOT` for Android SDK tools and set `ANDROID_NDK_HOME`,
`ANDROID_NDK_ROOT`, or `ANDROID_NDK` to the selected NDK directory. Proteus
locates `build/cmake/android.toolchain.cmake`. Choose an ABI (`arm64-v8a`,
`armeabi-v7a`, `x86_64`, or `x86`) and pass it as `ANDROID_ABI`; also choose the
minimum `ANDROID_PLATFORM` supported by the application. Use a fresh CMake
binary directory when changing NDK, ABI, or API level. Use `sdkmanager --update`
to update installed SDK packages deliberately; retain the exact NDK version in
build provenance rather than following a moving latest package implicitly.

Example command shape (replace the version placeholders with values shown by
`sdkmanager --list`):

```sh
"$ANDROID_SDK_ROOT/cmdline-tools/latest/bin/sdkmanager" --install \
  "platform-tools" "platforms;android-<api>" "cmake;<cmake-version>" "ndk;<ndk-version>"
```

## devkitPro

Install devkitPro pacman using the current OS-specific official setup, then
update the package databases and install the target group (for Wii U,
`wiiu-dev`; for Wii, `wii-dev`; for GameCube, `gamecube-dev`). On supported
setups, use `dkp-pacman -Syu` for a system update and `dkp-pacman -S <group>` for
a platform group. Keep `DEVKITPRO` and the toolchain-specific root such as
`DEVKITPPC` set to the installed tree. Use devkitPro's pacman for package
updates instead of rebuilding vendor portlibs manually. The Workbench package
browser invokes package operations only on explicit user action.

## PS3

The supported community path is the `ps3dev/ps3dev` build orchestration with
`ps3dev/ps3toolchain`, PSL1GHT, and `ps3libraries`. Install prerequisites from
its `prepare.sh` after reviewing it; it runs the host package manager. Choose a
user-owned absolute `PS3DEV` prefix, keep `PSL1GHT` pointed where the selected
build expects it, and pin the orchestrator and component refs for repeatable
source builds. `build-all.sh` defaults to a prebuilt toolchain release. Set
`LOCAL_TOOLCHAIN_BUILD=1` only when intentionally building the compiler from
source; that path is slower and more sensitive to host compiler, Python,
autotools, and library discovery. The project publishes prebuilt releases and a
Debian 12 Docker build recipe as alternative ways to get a consistent host
environment. Keep the installed SDK path outside the checkout/build path.

The workflow can build from a checkout or use the upstream prebuilt compiler
release. For a prebuilt update, use a new `PS3DEV` directory and select an
explicit release tag; avoid overlaying a working toolchain. For a source build,
set `LOCAL_TOOLCHAIN_BUILD=1` and pin `PS3TOOLCHAIN_REF`, `PSL1GHT_REF`, and
`PS3LIBRARIES_REF` to reviewed full commits before running the appropriate
`build-all.sh` stages. The upstream `prepare.sh` and build scripts execute
host package/build commands, so review them before running.

Typical prebuilt flow after reviewing the scripts and selecting a new prefix:

```sh
git clone https://github.com/ps3dev/ps3dev.git
cd ps3dev
./prepare.sh
export PS3DEV="$HOME/opt/ps3dev/<release>"
export PS3DEV_BUILD_DIR="$HOME/.cache/ps3dev/<release>"
PS3TOOLCHAIN_RELEASE_TAG="<reviewed-release-tag>" ./build-all.sh 1
./build-all.sh 2 3
```

For source builds, set `LOCAL_TOOLCHAIN_BUILD=1` and supply reviewed full
commit IDs via `PS3TOOLCHAIN_REF`, `PSL1GHT_REF`, and `PS3LIBRARIES_REF` before
the corresponding stages. `prepare.sh` installs host packages; it is not a
Proteus SDK-prefix installer. Use a distinct prefix for each candidate build.

Proteus checks `PS3DEV` before `PSL1GHT`, searches PS3Dev PPU toolchain paths,
and reports `ppu-gcc` and `ppu-g++` separately. The CMake wrapper corrects a
vendor toolchain that leaves C++ on the C driver when the matching PPU C++
compiler is present. Portlibs under `PS3DEV/portlibs/ppu` and
`PSL1GHT/portlibs/ppu` are searched before the Proteus-managed prefix.

### PS3DEV host-library version conflicts

The PS3 toolchain uses old compiler sources but that does not mean the host
must downgrade its installed libraries. The Debian package name `libgmp3-dev`
is historical naming and does not mean it installs GMP 3; this environment
reports GMP 6.3.0 through that package. The current PS3Dev PPU GCC stage pins
GCC 13.2.0 and Newlib 1.20.0 and runs GCC's `contrib/download_prerequisites`
script. Host prerequisites such as GMP and ncurses development headers are
separate.
The upstream Docker recipe uses Debian 12 with `libgmp-dev` and
`libncurses5-dev` as a known build environment.

If configuration says a dependency is “too new,” capture the exact failing
check and its `config.log` before changing packages. Check the selected header,
library, and pkg-config paths together; stale `/usr/local` copies or environment
flags can make a configure test combine different installations. Do not remove
or downgrade the system library as the first fix. Prefer the published
prebuilt PS3Dev release, or reproduce the source build in the upstream Debian
12 container. If you share the failing stage, full error, `config.log` excerpt,
distribution release, and package/version output, we can identify whether it is
a host prerequisite conflict, a bundled GCC prerequisite, or a PS3 target
library constraint. The repository currently contains an installed PS3Dev
release, but no local source-build failure log, so the precise conflict is not
yet confirmed.

Useful read-only diagnostics:

```sh
pkg-config --modversion gmp
pkg-config --cflags --libs gmp
dpkg-query -W 'libgmp*' 'libncurses*' 'libmpfr*' 'libmpc*'
env | grep -E '^(CC|CXX|CPP|CFLAGS|CPPFLAGS|LDFLAGS|LD_LIBRARY_PATH|PKG_CONFIG_PATH)='
```

Do not paste private tokens or credentials from environment output.

## Xbox variants

Original Xbox nxdk (`NXDK`), Xbox 360 LibXenon (`DEVKITXENON`), and Xbox 360
XSDK (`XSDK_ROOT`) are separate SDK profiles. Their compiler and toolchain
layouts are not interchangeable. nxdk prerequisites are host tools (LLVM/Clang,
LLD, make, bison/flex, Git, CMake); clone with submodules, activate with
`bin/activate`, and use a reviewed source revision. Update by selecting a
reviewed new commit and rebuilding, rather than mutating a dirty SDK checkout.
LibXenon documents a source build via `build-xenon-toolchain toolchain`, then
`libxenon` and optionally `libs`; select a user-owned `PREFIX` and set
`DEVKITXENON` to that same prefix. These recipes can download and compile code,
so Proteus requires explicit review/approval before execution. XSDK is a
separate project whose provenance and licensing need review.

For LibXenon, the documented build sequence is `build-xenon-toolchain toolchain`,
then `libxenon`, and optionally `libs`. Pass the same user-owned `PREFIX` each
time and point `DEVKITXENON` at it. For nxdk, use a recursive checkout and run
its activation script before building a sample:

```sh
git clone --recursive https://github.com/XboxDev/nxdk.git
cd nxdk
./bin/activate
```

## Other SDKs

- **VitaSDK:** the current `vitasdk/vdpm` bootstrap installs into a new
  directory, selects the newest supported package series by default, and checks
  archive digests. Select `VITASDK_CHANNEL` or an exact archive plus SHA256 for
  reproducibility. Set `VITASDK` and add `$VITASDK/bin` to `PATH`; install
  packages with `vdpm install ...`. For updates, inspect `vdpm channels`, run
  `vdpm refresh <series>`, then `vdpm upgrade`. Legacy pre-pacman installs need
  a fresh separate directory.
- **PSPSDK, PS2DEV, KallistiOS, OpenOrbis:** use their upstream install/build
  documentation and package/release managers, keep each SDK in a separate
  prefix, and pin source refs for source builds. OpenOrbis requires Clang/LLD
  and `OO_PS4_TOOLCHAIN`; it describes release installers and host prerequisites.
  These are discovery recipes, not claims that the current Proteus adapters
  compile or package applications for those targets.

## Upstream setup references

- [Android NDK with CMake](https://developer.android.com/ndk/guides/cmake) and
  [Android SDK Manager](https://developer.android.com/tools/sdkmanager)
- [devkitPro setup](https://devkitpro.org/wiki/Getting_Started)
- [PS3Dev toolchain](https://github.com/ps3dev/ps3toolchain) and
  [PS3Dev build environment](https://github.com/ps3dev/ps3dev),
  [PSL1GHT](https://github.com/ps3dev/PSL1GHT), and the
  [PS3Dev toolchain Dockerfile](https://github.com/ps3dev/ps3toolchain/blob/master/Dockerfile) and
  [current PPU GCC build stage](https://github.com/ps3dev/ps3toolchain/blob/master/scripts/002-gcc-newlib-PPU.sh)
- [nxdk prerequisites](https://github.com/XboxDev/nxdk/wiki/Install-the-Prerequisites)
- [LibXenon install guide](https://github.com/Free60Project/libxenon) and
  [XSDK](https://github.com/xenosworks/xsdk)
- [VitaSDK package manager/bootstrap](https://github.com/vitasdk/vdpm)
- [devkitPro pacman releases](https://github.com/devkitPro/pacman/releases/latest)
- [OpenOrbis PS4 toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)

The URLs identify upstream documentation or source projects. They do not
guarantee that a current revision builds on every host, that a package is
redistributable, or that an SDK is legally available to every user.
