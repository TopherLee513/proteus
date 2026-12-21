# Proteus Android APK template

This Gradle project is the starting APK export template for Proteus Editor. It
uses Android Gradle Plugin 8.7.3, CMake 3.22.1, the Android NDK, the Engine's
installed CMake package, and SDL2's Android Java `SDLActivity`. It builds the
same sample CMake project used by desktop and console profiles. The CMake
target becomes `libmain.so`; Gradle packages that library with the sample
assets, SDL2 shared libraries, and SDL2's Android activity into a debug APK.

Requirements: JDK 17, Gradle 8.9 or compatible, Android SDK platform 35,
Android build tools, NDK, CMake 3.22.1, SDL2 source containing
`android-project/app/src/main/java/org/libsdl/app/SDLActivity.java`, and a
Proteus Engine installation built for the selected Android ABI. The Engine
installation must contain a matching shared `libSDL2.so` and its transitive
target shared libraries. The template stages all `.so` files from the Engine
prefix into the APK. Keep each ABI in an isolated Engine prefix; do not reuse a prefix
between `arm64-v8a`, `x86_64`, or other ABIs.

For this checkout, the SDL2 2.32.0 Java project is available in the Engine's
FetchContent cache at `build/_deps/host-deps-build/sdl2/android-project` after
that host dependency has been prepared. This cache is a local build artifact;
users should point `-Psdl2AndroidProject` at their own pinned SDL2 source tree.

From this directory, run:

```sh
gradle --no-daemon :app:assembleDebug \
  -PproteusSampleRoot=/path/to/proteus/templates/proteus-game-testbed \
  -PproteusEnginePrefix=/path/to/android/engine-prefix \
  -Psdl2AndroidProject=/path/to/SDL2/android-project \
  -PproteusAndroidAbi=arm64-v8a \
  -PproteusAndroidApi=24 \
  -PproteusApplicationId=org.proteus.sample \
  -PproteusVersionName=0.1.0
```

The debug APK is written to `app/build/outputs/apk/debug/app-debug.apk` and is
signed with the local Android debug key. This is a development APK, not a
release-signed Play Store artifact. Configure a release signing key outside
the repository before publishing. The sample uses SDL Android asset paths for
its bundled media and exposes audio, texturing, input, and the current limited
3D geometry bridge. Platform/API support still requires a successful target
build and device or emulator run; a Gradle APK alone does not verify runtime
behavior.

The Engine prefix must come from the APK profile with shared SDL2:
`SDLActivity` loads SDL2 separately from the sample's `libmain.so`. The
static-SDL2 Android Engine profile is useful for CMake consumers but cannot be
used with this template. SDL2_image, SDL2_mixer, and SDL2_ttf may be static
archives linked into `libmain.so`; they must be built against the same shared
SDL2 prefix and installed into the same ABI overlay.
