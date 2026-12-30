# Proteus Engine game testbed

This is a small game-shaped project for using the Workbench's Projects mode to
configure and build against Proteus Engine. It uses the SDL2 window/input
backend and links optional Proteus support targets when the selected Engine
install contains them. Open this directory in Proteus Editor to use it as the
bundled feature sample; `proteus.project` provides the sample's title and
metadata for desktop, Android, and homebrew export flows.

## Build the matching Engine first

Build and install Proteus Engine for the same platform, SDK, ABI, and workspace
that will be used for the game. The Workbench's **Build engine** action does
this for the selected platform. For a direct Linux toolchain build:

```sh
cmake -S engine -B _build/engine-linux \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=linux -DPROTEUS_WORKSPACE="$PWD/_workspace" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build _build/engine-linux --parallel 2
cmake --install _build/engine-linux
```

Then select this directory as the project source in ProteusGUI, or configure
it directly with the same target identity:

```sh
cmake -S templates/proteus-game-testbed -B _build/game-linux \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=linux -DPROTEUS_WORKSPACE="$PWD/_workspace" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build _build/game-linux --parallel 2
```

Use a fresh build directory whenever platform, SDK, ABI, or profile changes.
For consoles, build Engine with its SDK portlibs first; missing optional
SDL2_image, SDL2_mixer, SDL2_net, or FFmpeg support is reported by the Engine
configure and omitted from this testbed.

## Run checks

Run the executable without arguments for the authored NodeUI sample menu. It
shows the mascot, project title, feature summary, player-name field, music
toggle, and Start/Exit actions. **Start Sample** enters the small platformer;
move with A/D or arrows and jump with Space, W, Up, mouse, touch, or controller
button 0. This no-argument path is also the default for desktop and homebrew
exports so a launcher opens a visible project screen. `--sample --frames 120`
keeps the finite feature-probe path for smoke runs. Audio uses SDL2_mixer when
present and falls back to SDL2 queued WAV playback.

Use `--menu` to explicitly run the main-menu sample built from Proteus `Node`,
`TextureRect`, `AudioStreamPlayer`, `Label`, `LineEdit`, and `Button` nodes. It
draws the mascot, editable player-name field, and Start/Exit controls; accepts
mouse/touch, keyboard, and generic joystick button input; forwards SDL text,
Backspace, and Return events to `LineEdit`; plays the bundled WAV through SDL
queued audio; and enters the existing engine test scene on Start. The
platformer uses the separate `jump.wav` cue when a grounded jump is requested.
When the scene JSON target is built, `--menu` loads
`scenes/main.scene.json` (or the path given to `--scene`). Without that target
it builds the same menu from C++ nodes. Console ports must
still be checked on their emulator or hardware, and controller mappings vary
by SDL2 fork.

The scene document binds Start and Exit button signals and player-name submit
to named C++ methods through `SceneTree`. Projects can author those supported
connections in JSON, but the Editor does not yet provide a signal connection
panel or script methods.

With the Engine's default `PROTEUS_ENGINE_ENABLE_GLTF=ON` build, the sample
imports `assets/models/model.gltf` through `Proteus::proteus-gltf` and renders its
textured triangle through `Proteus::proteus-gfx-sdl2`; arrow keys rotate it.
The same importer accepts `.glb`, external or embedded buffers, node hierarchy
and local transforms, triangle/strip/fan primitives, positions, normals,
`TEXCOORD_0`, `COLOR_0`, indices, metallic-roughness factors, external
base-color image paths, and embedded base-color images (`data:` URI or buffer
view, capped at 32 MiB). CMake pins cgltf v1.15. For offline builds, set
`-DPROTEUS_CGLTF_SOURCE_DIR=/path/to/cgltf-v1.15`.

This is a static mesh import slice, not full glTF support. Metallic-roughness
PBR shading, alpha modes, animation, skins, morph targets, Draco/meshopt
decoding, and unknown required extensions are not implemented. Unsupported
primitive modes are reported and skipped. The SDL 3D path clips triangles in
homogeneous coordinates and then painter-sorts them; it still has no depth
buffer, so intersecting geometry can draw in the wrong order. The OBJ
fixture and limited reader remain available with `--model path/to/model.obj`.

```sh
./_build/game-linux/proteus_game_testbed \
  --image assets/images/mascot.png --sound assets/audio/sound.wav --font assets/fonts/DejaVuSans.ttf \
  --connect 127.0.0.1 12345 --frames 120
```

The window opens through the Proteus SDL2 renderer bridge, which tries the
platform's accelerated renderer before software fallback. It loads an image
through SDL2_image and displays it, plays a WAV through SDL2_mixer or SDL2's
queued audio API, renders platform and Engine information with SDL2_ttf, and
opens then closes a TCP connection through SDL2_net. A TCP connect attempt may
block according to the target OS network timeout. Escape or a close event
exits the window.

FFmpeg video support is opt-in when configuring Engine:

```sh
cmake -S engine -B _build/engine-linux \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=linux -DPROTEUS_WORKSPACE="$PWD/_workspace" \
  -DCMAKE_BUILD_TYPE=Release \
  -DPROTEUS_ENGINE_ENABLE_FFMPEG_VIDEO=ON
```

When the selected target provides FFmpeg's `avformat`, `avcodec`, `swscale`,
and `avutil` components, `--video assets/sample.mp4` decodes and presents its
video stream through SDL_Renderer. Playback is currently silent; audio/video
synchronization is not implemented. If those target libraries are unavailable,
Engine configuration fails when the explicit option is enabled.

Cross builds compile and link only. Run the executable on the intended host,
emulator, or hardware to verify windowing, media, audio, and networking there.

## Media and input probes

## Simple platformer sample

Run the bundled game slice with:

```sh
./proteus_game_testbed --platformer
```

This mode uses a bounded-timestep 2D platform loop with running, jumping,
platform collisions, coins, a camera, and a finish gate. It uses a generated
4x4 transparent sprite atlas for idle/run/jump/coin frames when the target image
decoder is present, with primitive fallback otherwise. It uses Proteus's SDL2
window/renderer bridge and the bundled WAV, logo, font, JSON, and glTF probes;
the game view draws portable SDL2 geometry so it does not require the newer
`SDL_RenderGeometry` API. Move with A/D or the arrow keys, jump with Space/W/Up,
the primary mouse button, or controller button 0. On touch screens, the left
and right screen thirds move and the upper area jumps. Controller input uses
SDL's joystick layer; native GameCube/Wii/Wii U/PS3 adapters still need target
hardware validation. The optional network probe remains a separate TCP
connect test and is not online play or LAN discovery.

The testbed reports the selected SDL renderer. It tries accelerated rendering
with vsync, accelerated rendering, and then SDL software rendering. A frame
clear or texture draw error makes the probe fail.

```sh
./proteus_game_testbed --frames 120 --image /path/to/image.png --sound /path/to/sound.wav
./proteus_game_testbed --frames 120 --sound /path/to/sound.mp3
./proteus_game_testbed --sample --frames 120
./proteus_game_testbed --frames 120 --json /path/to/config.json --gltf /path/to/model.gltf
./proteus_game_testbed --frames 300 --require-input
```

The WAV path works through SDL2 audio or SDL2_mixer. MP3 playback requires that
the target mixer include an MP3 decoder. Use headphones or the device's audio when
checking playback. The input test reports the first key, pointer, touch,
joystick button, or joystick axis event above the dead zone. The background
color changes when an event arrives. The program returns failure if
`--require-input` expires without an event.

The JSON probe uses the Engine's bounded scene JSON loader and loads
`scenes/main.scene.json` in the sample mode. The Engine finds a target JsonCpp
package or fetches pinned JsonCpp 1.9.6 into its build-local `_deps` directory.
For offline builds, set `PROTEUS_JSONCPP_SOURCE_DIR` to an existing 1.9.6 source
checkout. glTF import is provided by the Engine dependency and is enabled by
default; it parses, validates, imports, and submits the sample's mesh through
the SDL geometry bridge. External resource URIs must be relative and cannot
contain parent-directory traversal.

The `--sample` switch loads the bundled fixtures while allowing finite frame
counts for smoke runs. Assets are grouped under `assets/audio`, `assets/data`,
`assets/fonts`, `assets/images`, and `assets/models`; see `assets/README.md`.
The glTF fixture contains embedded geometry and references the mascot image in
`assets/images/`. The editable wordmark is in `assets/brand/`. The authored
menu is in `scenes/main.scene.json`. Linux/console exports keep it in `scenes/`;
Android assets also get an `assets/scenes/` copy for SDL's APK asset lookup.
Proteus loads a bounded `.scene.json` subset, but does not implement
general Godot scene compatibility, serializable signal connections, or a full
Node runtime. To use a different target data
directory, configure `-DPROTEUS_TESTBED_ASSET_DIR=/target/path/to/fixtures`.
