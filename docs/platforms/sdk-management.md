# SDK detection and setup

`recipes/sdk_manifest.json` is the Workbench's source for supported SDK names,
environment variables, vendor CMake toolchain candidates, install guidance,
update guidance, and community links. Detection checks the declared environment
roots and verifies that a candidate toolchain file exists. A detected toolchain
is a discovery result, not proof that the compiler can compile, link, package,
or run an application. The SDK selection uses green text when discovery finds
the expected tools and toolchain.

## Android

Install the Android SDK and NDK through Android Studio's SDK Manager or Google's
`sdkmanager`, then set `ANDROID_NDK_HOME`, `ANDROID_NDK_ROOT`, or `ANDROID_NDK`
to the selected NDK directory. Proteus locates
`build/cmake/android.toolchain.cmake`. Choose an ABI (`arm64-v8a`,
`armeabi-v7a`, `x86_64`, or `x86`) and pass it as `ANDROID_ABI`; also choose the
minimum `ANDROID_PLATFORM` supported by the application. Use a fresh CMake
binary directory when changing NDK, ABI, or API level.

## devkitPro

Install devkitPro using its documented installer/package-manager setup, then
install the platform group recorded in the manifest (`wii-dev`, `wiiu-dev`,
`gamecube-dev`, and so on). The Workbench checks `DEVKITPRO` and the platform
compiler root such as `DEVKITPPC`. The package browser uses dkp-pacman when it is
available. Proteus does not install or update devkitPro on its own; package
changes remain explicit user actions.

## PS3

The supported community path is PS3Dev with PSL1GHT. Keep `PS3DEV` pointed at the
toolchain root and `PSL1GHT` pointed at the PSL1GHT source or installation as
required by its setup. Proteus checks `PS3DEV` before `PSL1GHT`, searches the
PS3Dev PPU toolchain locations, and reports `ppu-gcc` and `ppu-g++` separately.
The CMake wrapper corrects a vendor toolchain that leaves C++ on the C driver
when the matching PPU C++ compiler is present.

## Xbox variants

Original Xbox nxdk (`NXDK`), Xbox 360 LibXenon (`DEVKITXENON`), and Xbox 360
XSDK (`XSDK_ROOT`) are separate SDK profiles. Their compiler and toolchain
layouts are not interchangeable. Community source build links are shown from
the manifest; Proteus does not fetch or execute the SDK build instructions
automatically.

## Upstream setup references

- [Android NDK with CMake](https://developer.android.com/ndk/guides/cmake) and
  [Android SDK Manager](https://developer.android.com/tools/sdkmanager)
- [devkitPro setup](https://devkitpro.org/wiki/Getting_Started)
- [PS3Dev toolchain](https://github.com/ps3dev/ps3toolchain) and
  [PSL1GHT](https://github.com/ps3dev/PSL1GHT)
- [nxdk prerequisites](https://github.com/XboxDev/nxdk/wiki/Install-the-Prerequisites)
- [LibXenon](https://github.com/Free60Project/libxenon) and
  [XSDK](https://github.com/xenosworks/xsdk)

The URLs identify upstream documentation or source projects. They do not
guarantee that a current revision builds on every host, that a package is
redistributable, or that an SDK is legally available to every user.
