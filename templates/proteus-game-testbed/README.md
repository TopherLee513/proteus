# Proteus Engine game testbed

This is a small game-shaped project for using the Workbench's Projects mode to
configure and build against Proteus Engine. It uses the SDL2 window/input
backend and links optional Proteus support targets when the selected Engine
install contains them.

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

Run the executable without arguments for a window and input check, or supply
your own image and WAV files for the optional media checks.

```sh
./_build/game-linux/proteus_game_testbed \
  --image assets/sample.png --sound assets/sample.wav \
  --connect 127.0.0.1 12345 --frames 120
```

The window opens through SDL2, loads an image through SDL2_image and displays
it when the SDL2 port provides a renderer, plays a WAV through SDL2_mixer, and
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

The testbed reports the selected SDL renderer. It tries accelerated rendering
with vsync, accelerated rendering, and then SDL software rendering. A frame
clear or texture draw error makes the probe fail.

```sh
./proteus_game_testbed --frames 120 --image /path/to/image.png --sound /path/to/sound.wav
./proteus_game_testbed --frames 120 --sound /path/to/sound.mp3
./proteus_game_testbed --frames 120 --json /path/to/config.json --gltf /path/to/model.gltf
./proteus_game_testbed --frames 300 --require-input
```

The audio path uses SDL2_mixer. MP3 playback requires that the target mixer
include an MP3 decoder. Use headphones or the device's audio output when
checking playback. The input test reports the first key, pointer, touch,
joystick button, or joystick axis event above the dead zone. The background
color changes when an event arrives. The program returns failure if
`--require-input` expires without an event.

Enable the asset parsers with
`-DPROTEUS_TESTBED_JSONCPP_SOURCE=/path/to/jsoncpp` pointing to a reviewed
jsoncpp source checkout (the testbed builds its three parser sources for the
selected target) and
`-DPROTEUS_TESTBED_CGLTF_INCLUDE=/path/to/headers` containing `cgltf.h`.
The JSON probe parses the file. The glTF probe parses and validates glTF or GLB,
including referenced buffers. It reports node and mesh counts. Use reviewed
test assets with their buffers in the expected relative locations.

For a launcher that supplies no arguments, configure
`-DPROTEUS_TESTBED_ASSET_DIR=/target/path/to/fixtures`. The program looks for
`image.png`, `sound.wav`, `config.json`, and `model.gltf` for the features
included in that build. Set `-DPROTEUS_TESTBED_DEFAULT_SOUND=sound.mp3` to use
an MP3 fixture. The directory must be accessible on the target filesystem.
