# Build dependencies

## Native host prefix

The Editor/Manager and native Engine builds share the bundle defined in
[`cmake/HostDepsPins.cmake`](../cmake/HostDepsPins.cmake). It includes SDL2 and
its image, mixer, font and network libraries, SDL2-backed raylib, Dear ImGui,
jsoncpp and nlohmann-json. The first configure fetches the pinned release tags.

CMake options `PROTEUS_HOST_PREFIX` and `PROTEUS_HOST_DEPS_BUILD` select the
installed prefix and dependency build directory. The default host dependency
build tree is under `build/_deps/host-deps-build`; optional Engine FetchContent
sources use `<engine-binary-dir>/_deps`. The GUI's workspace build also keeps
dependency build files under `cache/_deps`. Use a matching pair of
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

Lua is an optional Engine dependency, disabled by default. Configure with
`-DPROTEUS_ENGINE_ENABLE_LUA=ON`; CMake fetches the pinned Lua 5.4.9 source
archive into the Engine build's `_deps` directory, then compiles the modular C
sources into `Proteus::proteus-lua` for the selected compiler/SDK. The Engine
installs the static library and Lua headers with its CMake package. The Editor's
Build Settings checkbox selects this option. Other CMake consumers can link the
exported target when present. The fetch is hash-verified and the source is not
executed during configure.

The portlib manifest tracks the same verified source archive for GameCube,
Wii, Wii U, PS3, and Xbox. The Proteus Lua source archive and C++ consumer
compiled/linked on the first four. Xbox nxdk compiled the archive and consumer
object, but cannot link an executable until `lld` is available. PS3's installed
Lua 5.4.5 archive separately has duplicate object definitions. The
`tests/console-render` `lua` probe links against the Proteus-built target;
cross targets must not run the resulting executable on the host. Enabling Lua
adds the runtime library only: Proteus does not yet implement script loading,
engine bindings, sandboxing, or an OpenMW-compatible scripting API. On PS3 and
Xbox, Proteus selects Lua's C89 integer/stdio configuration consistently for
the archive and its exported consumers.

An OpenMW-inspired design would embed Lua and expose Proteus's own engine APIs,
lifecycle callbacks, script loading, and sandbox policy. It does not imply
OpenMW script compatibility: [OpenMW's current scripting docs](https://openmw.readthedocs.io/en/stable/reference/lua-scripting/overview.html)
describe a Lua 5.1-based language with extensions, while this manifest pins
Lua 5.4.9.

## Physics and ECS candidates

Physics remains optional. Engine builds can enable the Box2D 2.4.1 (MIT)
adapter with `-DPROTEUS_ENGINE_ENABLE_BOX2D=ON`; the default build does not
fetch or link it. The adapter exposes Proteus-owned world/body handles,
provides both C++ and stable C APIs, and keeps Box2D types out of public
headers. Its host simulation and C ABI tests, installed C-only CMake consumer,
and Wii U/PS3 probe links pass. The devkitPro PowerPC prefix
also contains Box2D 2.4.1 and ODE 0.16.4; an ODE consumer linked to a Wii U
executable. Bullet 2.88 has a passing
Switch portlib consumer link probe and source builds plus target executable
links for Wii U and PS3. PS3 uses the tracked `engine/compat/ps3/memory.h`
header, scoped to Bullet targets, to map the legacy `<memory.h>` spelling to
the SDK's `<string.h>` declarations.
The optional Engine Bullet adapter is enabled with
`-DPROTEUS_ENGINE_ENABLE_BULLET=ON` and uses pinned commit
`126b6762200b1a9ec8df39b8fd53cb2ad62fb146`. It wraps box, sphere, and capsule
bodies, transforms, position, linear/angular velocity, friction/restitution, contacts,
raycasts, and stepping behind Proteus-owned C++ and C interfaces. Linux
simulation tests and
an installed C-only consumer pass; Android arm64, GameCube, Wii, Wii U, and PS3
Engine source builds and C consumer links pass. The PS3 build now uses the
tracked include shim rather than an ad hoc compiler flag. These checks do not
establish target runtime behavior or hardware support.
The probes in `tests/portlib-probes/` also validate relocatable links against
installed PowerPC Box2D/ODE and Switch Bullet archives. These results do not
prove target runtime behavior or hardware support. Box2D is opt-in, and no
candidate is required for build-only Engine consumers. See
[`physics-ecs-evaluation.md`](engine/physics-ecs-evaluation.md) for evidence
and the staged source-build, memory, runtime, and ECS evaluation plan.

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

The Engine's static glTF 2.0 importer is enabled by default with
`PROTEUS_ENGINE_ENABLE_GLTF=ON`. CMake pins cgltf to commit
`360db1a95480fe102ae9c69b27c5d101167ff5ba` (v1.15) and declares an
`ExternalProject` source-fetch target in the Engine binary directory's `_deps`
cache. Configure does not access the network; building `proteus-gltf` fetches
the pinned source before compiling it. This supports offline configure and
builds unrelated to glTF. Set `PROTEUS_CGLTF_SOURCE_DIR` to a reviewed v1.15
checkout to skip fetching for offline glTF builds. The Engine installs
cgltf's MIT license notice with its package. Toolchain evaluation itself never
fetches dependencies.
The importer is implemented in C++ around cgltf's parser and unpack helpers;
the only C-language code comes from the upstream single-header implementation.
See the testbed's glTF support notes for the imported core feature subset and
current rendering limits.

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
