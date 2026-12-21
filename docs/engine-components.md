# Engine components and project link selection

Proteus Engine is a collection of separately exported static CMake targets.
Projects should link only the targets they use. `Proteus::proteus-engine` is
the small core; input, scene, scene JSON, glTF, renderers, SDL2 integration,
image, audio, fonts, networking, and physics are separate targets when their
SDK dependencies and build options are available.

| Feature | CMake target / option | Current dependency behavior |
| --- | --- | --- |
| Core runtime | `Proteus::proteus-engine` | Portable core, no SDL requirement |
| Input | `Proteus::proteus-input`, `proteus-sdl2`, and SDK adapters | Built separately from core |
| Scene graph | `Proteus::proteus-scene` | Links core and input |
| Scene JSON | `Proteus::proteus-scene-json` | Optional; JsonCpp is target package or pinned `_deps` build |
| glTF import | `Proteus::proteus-gltf`, `proteus-scene-gltf`; `PROTEUS_ENGINE_ENABLE_GLTF` | Optional cgltf 1.15 source, separate import/render targets |
| SDL2 display | `Proteus::proteus-sdl2`, `proteus-gfx-sdl2` | Explicit SDL2 dependency |
| GX2 / RSX UI | `proteus-ui-gx2`, `proteus-ui-rsx` | Enabled only for the matching SDK renderer build |
| Image decode | `Proteus::proteus-sdl2-image` | SDL2_image or the libpng fallback |
| Audio | `Proteus::proteus-sdl2-mixer` | SDL2_mixer when the SDK package exists |
| Font rasterization | `Proteus::proteus-sdl2-ttf` | SDL2_ttf when the SDK package exists |
| Network | `Proteus::proteus-net` | SDL2_net or platform-specific implementation |
| Video | `Proteus::proteus-ffmpeg-video`; `PROTEUS_ENGINE_ENABLE_FFMPEG_VIDEO` | Opt-in and SDK-dependent |
| 2D physics | `PROTEUS_ENGINE_ENABLE_BOX2D` | Off by default; fetch/build and link only when enabled |
| 3D physics | `PROTEUS_ENGINE_ENABLE_BULLET` | Off by default; fetch/build and link only when enabled |
| Lua | `PROTEUS_ENGINE_ENABLE_LUA` | Off by default; fetch/build and link only when enabled |

The Simple Sample intentionally links the media modules it demonstrates. A
consumer that does not use physics does not need to enable or link Box2D or
Bullet. A consumer that does not use glTF, video, or a media library can omit
those targets from its `target_link_libraries` list.

Per-project feature manifests are not implemented yet. The `proteus.project`
schema does not currently control CMake target selection, and the current SDL2
UI renderer still combines some optional media calls in one translation unit.
That can retain image, mixer, font, or video dependencies when a consumer links
the SDL2 UI renderer. This is the next modularity task: record requested
features in project metadata, generate an explicit link plan, and split UI
media adapters so that a UI project can request buttons/text without pulling
unused image or audio libraries.

Every platform claim must continue to distinguish configure, compile, link,
package, emulator, and hardware evidence. An available target archive alone is
not proof that all of its features work on a console.
