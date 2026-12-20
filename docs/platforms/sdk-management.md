# SDK detection and setup

`recipes/sdk_manifest.json` is the Workbench's source for supported SDK names,
environment variables, vendor CMake toolchain candidates, install guidance,
update guidance, and community links. Detection checks the declared environment
roots and verifies that a candidate toolchain file exists. A detected toolchain
is a discovery result, not proof that the compiler can compile, link, package,
or run an application. The SDK selection uses green text when discovery finds
the expected tools and toolchain.

The SDK view is split into **Select SDK**, **SDK Install / Updates**, and (for
DevkitPro target profiles only) **DevkitPro** tabs. The output pane has its own
lower area so SDK forms do not consume its height. Android NDK discovery
accepts `ANDROID_NDK_ROOT`, `ANDROID_NDK_HOME`, `ANDROID_NDK`, `NDK_ROOT`, and
`NDK_HOME`; it searches each root for `build/cmake/android.toolchain.cmake`.
Original Xbox discovery accepts both `NXDK` and `NXDK_ROOT`. The SDK detector
and CMake wrappers also accept SDK-specific aliases such as `DEVKITPRO_ROOT`,
`PS3DEV_ROOT`, `PSPDEV_ROOT`, and `VITA_SDK` as profile environment overrides.

## Android

Install Android command-line tools, platform-tools, a platform, CMake, and a
side-by-side NDK using Android Studio's SDK Manager or Google's `sdkmanager`.
Use `sdkmanager --list` to choose versions, then install explicit version IDs,
for example `ndk;<version>`, `cmake;<version>`, and `platforms;android-<api>`.
This lets each project pin the NDK and CMake versions it needs. Set
`ANDROID_SDK_ROOT` for Android SDK tools and set `ANDROID_NDK_ROOT`,
`ANDROID_NDK_HOME`, `ANDROID_NDK`, `NDK_ROOT`, or `NDK_HOME` to the selected NDK
directory. Proteus locates `build/cmake/android.toolchain.cmake`. Choose an ABI (`arm64-v8a`,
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

Install devkitPro pacman using the current OS-specific official setup. The SDK
Manager does not bootstrap pacman itself. Once installed, its package browser
can update packages or install the target group (Wii U `wiiu-dev`, Wii
`wii-dev`, GameCube `gamecube-dev`) after confirmation. The equivalent commands
are `dkp-pacman -Syu` and `dkp-pacman -S <group>`. Keep `DEVKITPRO` and the
toolchain-specific root such as `DEVKITPPC` set to the installed tree. Use
devkitPro pacman to maintain SDK and portlib packages instead of rebuilding
those vendor packages manually. The official pacman release notes provide
OS-specific installation guidance and warn against manually installing its
Debian package on other distributions.

## PS3

The supported community path is the `ps3dev/ps3dev` orchestrator, which brings
together `ps3dev/ps3toolchain`, PSL1GHT, and `ps3libraries`. Upstream recommends
its prebuilt release as the quickstart: extract it into the `PS3DEV` prefix,
set `PSL1GHT` (normally the same prefix), and add its `bin`, `ppu/bin`, and
`spu/bin` directories to `PATH`. Verify with `ppu-gcc --version`. The SDK
Manager can install a selected HTTPS archive when its URL and SHA256 are
entered; it will not choose an ambiguous release asset or execute an upstream
installer automatically. Choose a new user-owned prefix for each update.

For a source build, clone the orchestrator, install its documented host
prerequisites, and review the scripts before running them. `prepare.sh` invokes
the host package manager, so do not run it from the manager as an unreviewed
step. Set absolute `PS3DEV` and `PSL1GHT` values and use `build-all.sh 1` then
`build-all.sh 2 3` for staged builds. Set `LOCAL_TOOLCHAIN_BUILD=1` when stage 1
should build the compiler from source; otherwise it uses a prebuilt toolchain
release. Pin `PS3TOOLCHAIN_REF`, `PSL1GHT_REF`, and `PS3LIBRARIES_REF` for a
repeatable source build. The upstream project documents Debian 12 as a Docker
build environment. Its default component refs can move, so an unpinned build
is not reproducible.

For a source build, clone the orchestrator and install its host prerequisites
separately. `prepare.sh` installs host packages; it is not an SDK-prefix
installer. Then set `PS3DEV="$HOME/opt/ps3dev/<release>"`, set
`PS3DEV_BUILD_DIR` to a separate build cache, and run `build-all.sh 1` followed
by `build-all.sh 2 3`. For source toolchain compilation, set
`LOCAL_TOOLCHAIN_BUILD=1` and supply reviewed full commit IDs using
`PS3TOOLCHAIN_REF`, `PSL1GHT_REF`, and `PS3LIBRARIES_REF`. Use a distinct prefix
for each candidate build.

In the SDK Manager, choose **archive** acquisition, enter the selected release
asset's HTTPS URL and published SHA256, review **Plan SDK install**, then confirm
**Install selected SDK**. The manager extracts into its managed SDK directory
and verifies toolchain discovery. The PS3 source orchestrator requires multiple
separately pinned repositories, so its source build is a manual workflow at
present.

Proteus checks `PS3DEV` before `PSL1GHT`, searches PS3Dev PPU toolchain paths,
and reports `ppu-gcc` and `ppu-g++` separately. CMake environment references
use `$ENV{PS3DEV}`; `${PS3DEV}` is a CMake variable and can be stale in a reused
build directory. The wrapper now resolves C and C++ drivers from the selected
SDK root after loading the vendor file when its compiler path does not exist.
Always use a fresh CMake binary directory after changing SDK roots. Portlibs
under `PS3DEV/portlibs/ppu` and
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
Within nxdk, `nxdk-link` is the executable linker wrapper, `nxdk-lib` is the
archive librarian wrapper, and `nxdk-cmake` calls the host CMake executable
with nxdk's toolchain file. Proteus uses its own dispatcher to select the
vendor toolchain and does not need a different CMake binary. See the detailed
[NXDK integration notes](nxdk.md), including the state of the local install.
LibXenon documents Linux prerequisites (`flex`, `bison`, multilib GCC on x86_64,
GMP, MPFR, MPC, texinfo, Git, build tools, wget, and file), then
`toolchain/build-xenon-toolchain toolchain`; follow with `libxenon` and
optionally `libs`. Set a user-owned `PREFIX` and `DEVKITXENON` to that same
prefix. The SDK Manager has a source recipe for those stages; enter a reviewed
full commit in **Pinned source commit**, inspect the generated plan, then
confirm. The upstream script also downloads compiler and auxiliary sources
without a complete digest lock, and has a privilege fallback for unwritable
prefixes. Keep the prefix writable by the current user and review the script
and URLs first. The recipe pins only the main checkout, so dependency downloads
are not fully reproducible yet. XSDK is a separate actively developed Xbox 360
SDK at `xenosworks/xsdk`, in addition to LibXenon. Its source tree and compiler
prefix are distinct: set `XSDK_ROOT` to the SDK checkout containing
`cmake/xsdk.cmake`, and `XSDK_TOOLCHAIN` to the compiler prefix (upstream
default `~/xsdk-gcc`) containing `bin/powerpc-xsdk-elf-gcc` and
`powerpc-xsdk-elf-g++`. Proteus discovery checks both roots and forwards
`XSDK_TOOLCHAIN` to the vendor CMake toolchain. The project documents a
GCC/binutils/newlib build and CMake/XEX workflow. Treat this as an independent
target, not interchangeable with LibXenon; compile, link, package, and hardware
evidence are still required before marking its profile usable. Pin revisions
and build into a new prefix when updating. The newer
[`openpak/x360-sdk`](https://github.com/openpak/x360-sdk) repository is a small
MIT-licensed fork of XSDK with its own C/C++ runtime, GPU layer, test title and
`cmake/xsdk.cmake`; it appears compatible with the same compiler-prefix model.
Treat it as an alternate XSDK source revision/fork until its diverging toolchain
and package requirements are separately checked. The current `xenosworks/xsdk`
project is a materially different Xbox 360 option: upstream documents a
GCC/binutils/newlib `powerpc-xsdk-elf` toolchain, CMake/XEX packaging, and a
direct Xenos GPU API, along with console-tested system and graphics milestones.
It is MIT licensed with BSD notices for some incorporated code. Upstream's
hardware results require an RGH/JTAG console and do not establish Proteus
compatibility. Proteus has no local `xsdk` checkout or compiler, and this
profile has not passed a configure/link/package probe against that upstream
tree. Keep the compiler prefix and SDK source checkout separate. The SDK
Manager currently catalogs but does not bootstrap the compiler, pin its
downloaded source components, or validate XEX output. Microsoft XDK binaries
and leaked SDK sources are not part of Proteus acquisition or support.

For SDL on XSDK, a second route is now worth a separate probe: XSDK's
[`SDL-xenon`](https://github.com/xenosworks/SDL-xenon) is SDL 3, while
upstream [`libsdl-org/sdl2-compat`](https://github.com/libsdl-org/sdl2-compat)
implements the SDL2 API on top of SDL3. The
[`Ship of Harkinian Xbox 360 port`](https://github.com/Matherzinho/Zelda-Ocarina-of-Time-HD---Xbox-360/blob/main/docs/STATUS.md)
reports a static `sdl2-compat` + SDL-xenon link by patching symbol lookup and
renaming the lower-layer SDL symbols, with a probe XEX linking. This is upstream
integration evidence only; Proteus has not fetched or built this stack, and it
does not establish a native SDL2 2.32 port. The adapter is XSDK-specific and
does not establish a LibXenon path. Keep the native 2.32 patch, compatibility
adapter, SDL3 platform library, and LibXenon experiments as distinct recipes.

The `xbox360-xsdk` Engine hello example now calls upstream
`xsdk_add_xex()` after linking and assigns a Proteus title ID/name. This uses
XSDK's own ELF-to-XEX packaging path; it does not add the function to the
LibXenon profile. Since this workstation has no XSDK checkout or compiler,
Proteus has not configured, linked, or packaged this example with XSDK yet.

For LibXenon, the documented build sequence is `build-xenon-toolchain toolchain`,
then `libxenon`, and optionally `libs`. Pass the same user-owned `PREFIX` each
time and point `DEVKITXENON` at it. Commit `6be28d945d6a26919ec451db62c2b23bda0cd6a4`
is the reviewed checkout used on this workstation
(`~/.local/proteus/src/libxenon`). That script runs `sudo apt install` unless
`FREE60_DOCKER_BUILD=true`, and its GCC configure lines hardcode
`--with-gmp=/opt/local` and `--with-mpfr=/opt/local`. This machine had GMP
headers but not MPFR/MPC headers, `gcc-multilib`, or passwordless sudo.
GMP 6.3.0, MPFR 4.2.1, and MPC 1.3.1 are built from the GNU release tarballs
into `~/.local/proteus/sdks/xenon-host-libs` and bind-mounted over `/opt/local`
inside a user namespace for the toolchain build. As of this note, that
toolchain has not produced `xenon-g++`, and no Proteus sample has been linked
for `xbox360-libxenon`. Do not treat the profile as usable until that link
exists. The toolchain downloads binutils 2.32, GCC 16.2.0,
and newlib 3.1.0 from the URLs in that script; those archives are not digest-locked.

ReXGlue is not an Xbox 360 target compiler. v0.15.0 for Linux amd64 is
installed at `~/.local/proteus/sdks/rexglue-0.15.0/linux-amd64`, with
`rexglue` on `~/.local/bin`. The zip SHA256 is
`d017bc343f212b590623a155c4aceec1e26a05d34e4f8667ae23f47c40425fc9`.
`rexglue --version` prints 0.15.0. It recompiles an Xbox 360 XEX into C++ that
runs on the PC, and the binary is GPL-2.0-or-later. Do not link it into the
MIT Proteus Engine. Compiling a ReXGlue project needs Clang 20 or newer; this
Ubuntu install has Clang 18 and no `clang-20` package. ReXGlue does not
produce a libXenon ELF or a retail dashboard title.

BadUpdate is a non-persistent software exploit for dashboard 17559. It does
not survive power-off, and it is not a Proteus deployment target. The stock
Xbox 360 dashboard does not list or launch arbitrary homebrew as native games.
A homebrew menu can run only during that powered-on session, from a separate
loader, and a libXenon ELF is still not a retail game-library entry. Do not
write or flash a modified NAND from that session. Proteus does not download,
package, or invoke that exploit.

For nxdk, use a recursive checkout and run
its activation script before building a sample:

```sh
git clone --recursive https://github.com/XboxDev/nxdk.git
cd nxdk
./bin/activate
```

`nxdk-link` invokes an `lld` executable from `PATH`. Keep this host tool
separate from NXDK: the inspected installation does not contain LLD. Proteus
Workbench checks `PATH`, then scans `ANDROID_NDK_ROOT`, `ANDROID_NDK_HOME`,
`ANDROID_NDK`, `NDK_ROOT`, and `NDK_HOME` for the NDK host LLD and passes the
resolved directory to configure/build subprocesses. This works for nested
CMake compiler probes; the toolchain file alone cannot change the parent
process environment for a standalone CMake invocation. Android NDK r30's LLD
linked a minimal NXDK object as PE32. C/C++ `sdk-verify` passed with the
workspace NXDK overlay that contains the separately built `libc++.lib`; using
the raw SDK root still fails its C++ link because that library is absent. The
SDL 2.32.10 now has an experimental NXDK patch with adapted thread and timer
sources; compile/link evidence and limits are recorded below.

### Xbox 360 SDL support status

Track SDL versions separately. The maintained `xenosworks/SDL-xenon` branch is
SDL 3.4.10 for `xsdk`; it supplies platform audio, controller, path, thread,
and timer work according to its upstream description. Proteus targets SDL2 for
the current Engine API, so this is useful evidence and a future adapter
candidate, not an SDL2 drop-in. A separate `Wolf3s/SDL2x360` community project
reports SDL2 plus image/mixer/net/ttf subprojects but calls itself work in
progress and lists real-hardware crashes. Treat it as a source investigation
until the exact base revision, license, reproducible build, and runtime behavior
are checked.

For the original Xbox, Proteus' experimental patch series applies to official
SDL 2.32.10 and compiles the NXDK framebuffer video and XAudio source sets. An
independent software-renderer consumer using `SDL_RenderGeometry` and opening
an audio device links as PE32 when LLD is available on the host PATH. That is
compile/link evidence only: the executable has not run, sound/pixels are
unverified. The SDL archive and consumer now include the XID joystick backend,
including API calls to initialize, open, poll, read button/axis state, and
request rumble; actual controller discovery, input, and rumble still need
hardware verification. Keep the SDL 2.0.9 geometry-backport path as a separate
compatibility baseline; neither result proves complete SDL2 support.

### SDK update channels

- **PS3DEV:** upstream publishes dated, signed GitHub Actions pre-releases;
  releases are frequent but not reliably monthly (latest checked 2026-12-20:
  `nightly-2026-12-18`). Select and record a specific tag and asset digest,
  install it side by side, then verify the compiler and link a consumer.
  Proteus should model stable/release and nightly channels instead of assuming
  a monthly cadence. Never replace a working PS3DEV prefix in place.
- **PSPDEV:** use the aggregate `pspdev/pspdev` release/build instructions,
  not the PSPSDK component repository alone. The official site provides
  host-specific Linux, macOS, and Windows guides plus a Docker route. Set
  `PSPDEV`, put its `bin` first on `PATH`, and verify
  `psp-config --pspdev-path` and `psp-gcc --version`. The PSP package index
  checked on 2026-12-20 lists SDL2 2.32.10-3; the v20261202 release notes call
  out a textured `SDL_RenderGeometry()` fix. Treat it as an SDK-native
  candidate until Proteus links an independent consumer. Update into a new
  prefix; this machine has no detected PSP compiler, so no compile/link claim
  is made.
- **VitaSDK:** use signed, versioned `vdpm` channels. The current `vdpm`
  release checked is v0.1.6 (2026-08-28), which is the package-manager version,
  not a compiler SDK version. Install/bootstrap into a new prefix, then use
  `vdpm status`; `vdpm upgrade` updates packages within the selected release,
  while `vdpm refresh <series>` explicitly selects or resynchronizes a release.
  `nightly` is a moving development channel. The old March 2023 local SDK has
  not been replaced. SDK acquisition and bootstrap execution remain explicit
  actions.

These provider-specific flows should appear through one Proteus SDK inventory,
but each provider owns its updater, signing, and package database. Do not
flatten them into a fake universal pacman interface.

### SDK maintenance and adoption policy

Track each provider as `active`, `maintenance`, `inactive`, or `unknown`, with
the check date, upstream URL, release/update mechanism, license, supported host
architectures, and the latest Proteus evidence. “Active” means recent upstream
releases or commits, not that Proteus has validated the SDK. PS3DEV and PSPDEV
publish frequent dated releases; VitaSDK has signed supported and development
channels; XSDK is a new and actively evolving Xbox 360 project. LibXenon remains
a distinct Xbox 360 bare-metal option whose current build and package status
must be rechecked before calling it active or adopting it. Do not infer that an
SDK is abandoned from a stale local install.

For an inactive, redistributable open-source SDK, Proteus may maintain pinned
build recipes, patches, mirrored documentation, and eventually a community
fork after checking license obligations, provenance, and upstream ownership.
Keep the upstream identity and revision visible, publish patches separately,
and retain reproducible source builds. Do not import proprietary binaries,
leaked SDK code, or assets. SDK Manager catalog entries must never imply that
Proteus owns or maintains an upstream project.

Xbox 360 also has [OXDK](https://github.com/Horrible-Dev/OXDK), Unix-host glue
for building against a separately supplied Microsoft XDK. Its upstream README
reports Xbox 360 XEX2 builds and samples; this is upstream evidence, not
Proteus verification. OXDK builds a patched Clang/LLD toolchain for the Xenon
ABI and exposes its own Make integration, not a standalone redistributable SDK
or CMake toolchain. Proteus must not acquire or redistribute Microsoft XDK
contents. Keep OXDK as a future user-supplied build adapter investigation,
distinct from LibXenon and XSDK. [RXDK-360](https://github.com/Team-Resurgent/RXDK360)
is another user-XDK route, currently Windows-only with Visual Studio 2022/2026.
See the [Xbox 360 path comparison](xbox360.md).

The open XSDK path is the preferred new Proteus integration candidate because
its toolchain, runtime, GPU layer, and XEX packaging are developed as an open
project. Its upstream status page reports console-tested milestones through
58 as of 2026-10-21 and describes title services, audio, networking,
controller support, and a direct Xenos GPU layer. This is upstream evidence,
not Proteus validation. The upstream SDL port is SDL3; using `sdl2-compat`
would be a distinct compatibility experiment and cannot be described as a
native SDL2 2.32 port. Proteus still needs an actual local XSDK
compile/link/package probe before marking it usable. LibXenon remains a
separate bare-metal workflow and also needs a real Proteus link and packaging
check.

## PSP / PSPDEV

PSPDEV is actively maintained; the latest release checked on 2026-12-20 is
`v20261203`. The preceding `v20261202` release notes include a PSP SDL2 fix
for textured `SDL_RenderGeometry()`, relevant to Proteus's common 2D submission
path. This is upstream evidence; the local workstation has no PSPDEV compiler
and Proteus has not built the PSP port.
Use the aggregate `pspdev/pspdev` project rather
than installing only the `pspdev/pspsdk` library repository. Upstream publishes
host-specific SDK archives on its releases page and documents building the
complete toolchain from its component repositories. For a source build, review
the PSPDEV bootstrap and pin the toolchain, PSPSDK, and package repository
revisions before running it. Install or extract into a fresh user-owned prefix,
set `PSPDEV` to that root, and add `$PSPDEV/bin` to `PATH`. Verify
`psp-config --pspdev-path`, `psp-gcc --version`, and the vendor CMake toolchain
before compiling a Proteus consumer. Update by selecting a reviewed PSPDEV
release or pinned source revision into a second prefix; keep the old prefix
until the compiler and sample link are validated. The inspected workstation has
no `PSPDEV`, `psp-gcc`, or `psp-config`, so PSP compilation has not been tested.
On Linux and macOS, `proteus sdk-auto-plan psp` resolves an unambiguous
host-matched GitHub release asset with a published SHA-256. Review the URL and digest, then
pass those exact values to `sdk-auto-install`; it rejects values that differ
from the preview. Other hosts or ambiguous releases can use a manually
selected PSPDEV release archive with its HTTPS URL and SHA-256. The installer downloads with HTTPS-only
curl settings, checks the digest before extraction, extracts into a temporary
prefix, and refuses to overwrite an existing SDK. It does not yet resolve
host-specific GitHub release assets automatically outside Linux and macOS; select a
release asset from upstream and verify its published digest before supplying
the values. PSP package updates through `psp-pacman -Syu` are a separate
in-place operation within the selected SDK.
Upstream's [v20261202 release notes](https://github.com/pspdev/pspdev/releases) report a fix for textured
`SDL_RenderGeometry()` in the PSP renderer; the inspected `v20261203` release
is a small PSPSDK fix release. This is upstream package evidence only: Proteus
has not built or run PSP SDL2.

PSPDEV's package repository is also a practical first dependency source for a
PSP vertical slice. Its current catalog includes SDL2 and companion SDL2
image, mixer, net, and ttf packages; the package index checked on 2026-12-20
lists SDL2 2.32.10-3. Prefer those SDK-managed packages before maintaining a
Proteus SDL fork. The package build files live in `pspdev/psp-packages` and
are installed with `psp-pacman`; they use PSPDEV's package build format, so
they are currently catalogued as SDK-native packages rather than recipes that
Proteus can rebuild/stage itself. First validation should be an independent
consumer link for SDL2 geometry, followed by image/audio/font consumers and a
PPSSPP or hardware run. Availability in the upstream catalog is not Proteus
build evidence. The upstream package index and update procedure are documented
in the [PSP packages repository](https://github.com/pspdev/psp-packages).

When a PSPDEV install is available, use the isolated Engine preset to compile
the existing SDL2/Proteus graphics consumer against the SDK's packages:

```sh
cd engine
cmake --preset psp-sdl2-probe
cmake --build --preset psp-sdl2-probe
```

The preset requires PSPDEV's SDL2 package and builds a consumer that references
timer/event, audio queue, software renderer, `SDL_RenderGeometry`, BMP decode,
and Proteus graphics-facade APIs. A successful cross build proves compilation
and linking only; run the result separately with PPSSPP or on hardware to check
device behavior.

The SDK Manager's **Update selected SDK** action now invokes the selected
`bin/psp-pacman -Syu --noconfirm` with `PSPDEV` set to that SDK root. This
updates PSPDEV packages in the existing install; it does not replace the
compiler/toolchain release. For a PSPDEV release change, install the reviewed
host-specific archive into a new prefix and validate it before selecting it.
The update path has a fake `psp-pacman` test fixture; no real PSPDEV SDK or
package database was modified. Upstream documents `psp-pacman -Syu` for updating
packages ([PSP Pacman](https://pspdev.github.io/psp-pacman/)) and the aggregate
PSPDEV release packages ([PSPDEV releases](https://github.com/pspdev/pspdev/releases)).

SDK Manager discovery reads `VITASDK`/`VITA_SDK` and searches for
`share/vita.toolchain.cmake`, `bin/arm-vita-eabi-gcc`, and
`bin/arm-vita-eabi-g++`. PSP discovery reads `PSPDEV`/`PSPDEV_ROOT` and
checks `psp/share/pspdev.cmake` and `share/pspdev.cmake` plus `psp-gcc` and
`psp-g++` (with `mipsel-sony-psp-*` compiler aliases). These checks validate
file presence; compiler verification still performs the separate compile,
link, and architecture probe. The desktop GUI inherits environment variables
from the process that starts it, so restart the GUI after changing `.bashrc`.

Each manifest SDK entry supplies a **Website** destination. GitHub-backed
SDK entries also expose **Check releases**. PSPDEV's **Download latest
verified release** action is host-aware, accepts only one matching archive
with a published SHA-256, and saves the checked archive under the workspace
cache. **Install selected SDK** then extracts it into the workspace-managed
`sdks/psp` path after confirmation. It does not install to `/usr/local` or
replace an existing SDK. VitaSDK is not offered as a raw GitHub archive: its
current bootstrap/channel workflow assembles a complete SDK, and an arbitrary
vdpm release asset is not a complete SDK root. Other providers currently
expose release metadata and documented acquisition instructions; a generic
Download action requires a provider-specific host and integrity resolver.

## Other SDKs

- **VitaSDK:** current upstream has moved from the old `vitasdk-update` flow to
  signed, versioned `vdpm` channels. As of this documentation check, `2026.08`
  is the supported series and `nightly` is development. Install into a new
  directory with the official `vitasdk/vdpm` bootstrap, setting `VITASDK` or
  `--install-dir` and optionally `VITASDK_CHANNEL=2026.08`; the bootstrap
  verifies its package/channel metadata. Set `VITASDK` and add
  `$VITASDK/bin` to `PATH`, then check `vdpm status`. Use `vdpm install <package>`
  for portlibs. `vdpm upgrade` updates packages within the installed release;
  `vdpm refresh <series>` explicitly selects or resynchronizes a release.
  `vitasdk-update` is obsolete in 2026.08. Older pre-pacman installations need
  a fresh side-by-side bootstrap to gain the new update workflow. This
  workstation has `/opt/vitasdk` built March 17, 2023; its legacy `vdpm` does
  not implement the current status command. A status check attempted to fetch
  over the unavailable network and failed, and the SDK was not updated. This
  legacy script accepts a package name as its sole positional argument;
  `vdpm --version` is interpreted as a package install request, not a version
  query. Identify old installs from their SDK build date and compiler version,
  and do not use generic `--version` probing on this legacy script.
  Proteus's Vita install plan pins `vdpm` v0.1.6 at commit
  `74112e6d2c8d120f4e8fe3dc9e1df88d214537f7` and sets
  `VITASDK_CHANNEL=2026.08` for a side-by-side install into the workspace.
  The current `sdk-plan vita` prints this exact commit, environment, source
  path, destination, and bootstrap command. The install action has not yet
  been run against this workstation. The SDK Manager's explicit Update action now invokes the
  selected SDK's `bin/vdpm upgrade` with `VITASDK` set to that SDK root, but
  first checks for the modern private package client at
  `libexec/vdpm/pacman` (or the Windows `share/vdpm/msys/usr/bin/pacman.exe`).
  Legacy archive-only `vdpm` installs are rejected before execution with a
  side-by-side bootstrap instruction. The manager does not switch the channel
  of an existing SDK in place; selecting a different channel requires a new
  side-by-side install.
- **PSPDEV:** use `pspdev/pspdev` for the supported prebuilt release or complete
  source bootstrap; `pspdev/pspsdk` alone is only the SDK library component.
  Upstream lists each PSPDEV release and documents host-specific archives,
  environment setup, and `psp-config --pspdev-path`. Update by choosing a
  reviewed release or pinned source rebuild in a new `PSPDEV` prefix.
  `sdk-plan psp` now describes the aggregate host-specific release path and
  its exact URL/SHA-256 inputs. Source installation is rejected because the
  aggregate contains multiple repositories and no single pinned source recipe.
- **PSPSDK, PS2DEV, KallistiOS, OpenOrbis:** use their upstream install/build
  documentation and package/release managers, keep each SDK in a separate
  prefix, and pin source refs for source builds. OpenOrbis requires Clang/LLD
  and `OO_PS4_TOOLCHAIN`; it describes release installers and host prerequisites.
  These are discovery recipes, not claims that the current Proteus adapters
  compile or package applications for those targets.

## Upstream setup references

- [Android NDK with CMake](https://developer.android.com/ndk/guides/cmake) and
  [Android SDK Manager](https://developer.android.com/tools/sdkmanager)
- [devkitPro setup](https://devkitpro.org/wiki/Getting_Started) and
  [devkitPro pacman releases and OS-specific setup](https://github.com/devkitPro/pacman/releases/latest)
- [PS3Dev toolchain](https://github.com/ps3dev/ps3toolchain) and
  [PS3Dev build environment](https://github.com/ps3dev/ps3dev),
  [PSL1GHT](https://github.com/ps3dev/PSL1GHT), and the
  [PS3Dev toolchain Dockerfile](https://github.com/ps3dev/ps3toolchain/blob/master/Dockerfile) and
  [current PPU GCC build stage](https://github.com/ps3dev/ps3toolchain/blob/master/scripts/002-gcc-newlib-PPU.sh)
- [nxdk prerequisites](https://github.com/XboxDev/nxdk/wiki/Install-the-Prerequisites)
- [LibXenon install guide](https://github.com/Free60Project/libxenon) and
  [XSDK](https://github.com/xenosworks/xsdk) and its
  [OpenPak fork](https://github.com/openpak/x360-sdk). `xenosworks/xsdk` is
  an active retail-kernel/Xenos implementation; its upstream build and hardware
  results are not Proteus test evidence.
- [VitaSDK package manager/bootstrap](https://github.com/vitasdk/vdpm)
- [PSPDEV installation](https://pspdev.github.io/installation.html) and
  [release archives](https://github.com/pspdev/pspdev/releases)
- [devkitPro pacman releases](https://github.com/devkitPro/pacman/releases/latest)
- [OpenOrbis PS4 toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)

The URLs identify upstream documentation or source projects. They do not
guarantee that a current revision builds on every host, that a package is
redistributable, or that an SDK is legally available to every user.

### Xbox 360 XSDK source recipe

The XSDK catalog pins upstream commit
`9e6de98f6b5d737bce0fecd2864edae94bdd2637` (checked 2026-12-20). Its reviewed
source recipe builds the compiler into `<prefix>/toolchain`, then builds the
SDK tree at `<prefix>`. The dispatcher accepts the explicit two-root layout
(`XSDK_ROOT` plus `XSDK_TOOLCHAIN`) and the bundled layout where the compiler
is at `<XSDK_ROOT>/toolchain`. Explicit compiler-prefix overrides still win.
The recipe planner prints commands without executing them; executing the
downloaded upstream build scripts remains an explicit user action.

Do not update this SDK with `git pull`: that would leave compiler and SDK
artifacts out of sync. Proteus rejects generic in-place update for both Xbox
360 source-built profiles. Build a reviewed revision into a new prefix, then
run compiler, link, XEX/ELF packaging, and runtime checks before selecting it.
The source recipe and synthetic dispatch fixtures are not evidence that the
XSDK compiler or an Xbox 360 title has been built by Proteus.

On 2026-12-20, the command

```sh
proteus sdk-plan xbox360-xsdk --revision 9e6de98f6b5d737bce0fecd2864edae94bdd2637
```

resolved the source checkout to
`<workspace>/sources/xbox360-xsdk-sdk` and the SDK to
`<workspace>/sdks/xbox360-xsdk`. At that pinned revision,
[`tools/toolchain/build.sh`](https://github.com/xenosworks/xsdk/blob/9e6de98f6b5d737bce0fecd2864edae94bdd2637/tools/toolchain/build.sh)
uses fixed SHA-256 values for binutils, GCC, and newlib archives, requires a
user-selected `PREFIX` and `WORK`, and does not call `sudo`. The source recipe
also refuses to overwrite an existing source checkout or SDK destination.
Proteus has not executed this script; the exact workspace build still needs
explicit approval and completion evidence.
