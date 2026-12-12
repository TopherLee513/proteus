# Build dependencies

## Native host prefix

The manager and native Engine builds share the bundle defined in
[`cmake/HostDepsPins.cmake`](../cmake/HostDepsPins.cmake). It includes SDL2 and
its image, mixer, font and network libraries, SDL2-backed raylib, Dear ImGui,
jsoncpp and nlohmann-json. The first configure fetches the pinned release tags.

CMake options `PROTEUS_HOST_PREFIX` and `PROTEUS_HOST_DEPS_BUILD` select the
installed prefix and dependency build directory. Use a matching pair of
directories when changing the native compiler or ABI. An existing complete
prefix enables offline builds. Use the same prefix for the CLI, GUI and native
Engine when building all three with the same toolchain.

## Target dependency discovery

Proteus toolchains discover SDK/community portlib directories and place those
before Proteus-managed target prefixes in `CMAKE_PREFIX_PATH`,
`CMAKE_FIND_ROOT_PATH`, package finders, and target-only `pkg-config` search
paths. For example, devkitPro targets use
`DEVKITPRO/portlibs/<platform>`, PS3 checks `PS3DEV/portlibs/ppu` and
`PSL1GHT/portlibs/ppu`, and original Xbox checks `NXDK/portlibs` plus its
`ports` layouts. Existing paths are recorded in the CMake cache as
`PROTEUS_SDK_PORTLIB_ROOTS` and printed during configure. Set
`PROTEUS_PORTLIB_ROOT` or `PROTEUS_PORTLIB_ROOTS` to add explicit SDK/community
locations. The Proteus workspace prefix is appended after these SDK paths, so
an SDK package wins when the same library exists in both places. Native builds
may use host dependencies.

The toolchain does not replace the SDK compiler sysroot or rewrite vendor
package metadata through the Proteus overlay. `PKG_CONFIG_LIBDIR` contains
SDK portlib metadata directories first and Proteus-managed metadata last;
`PKG_CONFIG_SYSROOT_DIR` is left to the SDK/toolchain. Missing SDK directories
are skipped. Discovery is path evidence only and does not validate package
architecture or linking.
Use CMake's built-in find modules for common libraries rather than maintaining
copies of CMake's package logic:

```cmake
find_package(ZLIB REQUIRED)
target_link_libraries(app PRIVATE ZLIB::ZLIB)

find_package(JPEG REQUIRED) # Also discovers libjpeg-turbo's JPEG API.
target_link_libraries(app PRIVATE JPEG::JPEG)

find_package(PNG REQUIRED)
find_package(Freetype REQUIRED)
find_package(Threads REQUIRED)
```

Those find modules honor the target root and the toolchain's cross-build search
modes. The installed SDK/portlib still needs to provide target-architecture
headers and libraries; discovery does not build or validate the package.

Proteus supplies `FindFFmpeg.cmake` for FFmpeg builds that do not install a
CMake package config. It supports `avcodec`, `avformat`, `avutil`, `avdevice`,
`avfilter`, `swresample`, `swscale`, and `postproc` components. For example:

```cmake
find_package(FFmpeg REQUIRED COMPONENTS avformat avcodec avutil)
target_link_libraries(app PRIVATE FFmpeg::FFmpeg)
```

FFmpeg package configs are preferred when installed in the selected target
prefix. Otherwise, the resolver locates target headers and component
libraries. Static FFmpeg builds can depend on additional libraries such as
zlib, bzip2, lzma, iconv, or platform system libraries; set
`FFMPEG_EXTRA_LIBRARIES` on the consumer when the selected SDK requires them.
Finding archives does not prove that their full link closure is available or
that the target platform supports the requested codecs.

Proteus Engine's optional silent SDL video player uses that resolver when
configured with `-DPROTEUS_ENGINE_ENABLE_FFMPEG_VIDEO=ON`. It requires
`avformat`, `avcodec`, `swscale`, and `avutil`, and presents decoded frames
through SDL_Renderer. It does not decode or synchronize video audio.

SDL2, SDL2_image, SDL2_ttf, SDL2_mixer, SDL2_net and raylib use the Proteus
find modules under `proteus-toolchain/modules` in the checkout and `modules/`
alongside the installed toolchain entry point. Raw static portlib fallbacks
report when SDK-specific transitive link dependencies may need to be supplied.

When using Proteus's `FindSDL2.cmake`, link the target returned in
`SDL2_TARGET`. The finder selects the static target when an SDK declares that
its platform cannot link shared libraries. Executables should also link
`SDL2::SDL2main` when the port exports it, as shown in the SDL2 window template.
