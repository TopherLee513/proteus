# Console rendering layers

| Engine target | Interface | Scope |
| --- | --- | --- |
| `Proteus::proteus-raylib-sdl2` | `proteus/raylib_sdl2.h` | SDL2 window, events, color clear, solid rectangles and presentation. Prefers the port's accelerated renderer with software fallback. |
| `Proteus::proteus-gfx-sdl2` | `proteus/gfx_sdl2.h` | RGBA8 texture create/update/destroy, indexed colored/textured 2D triangles, and MVP-transformed 3D triangles submitted to SDL_Renderer. 3D uses painter sorting, without a depth buffer or geometric clipping. |
| `Proteus::proteus-imgui-sdl2` | `proteus/imgui_sdl2.h` and `imgui.h` | Dear ImGui context, SDL events, frame lifecycle and draw-list rendering through SDLRenderer2. |
| `Proteus::proteus-imgui-gx2` | `proteus/imgui_gx2.h` and `imgui.h` | Wii U ImGui context and SDL2 input/time with caller-prepared WUT textured shader group, RGBA textures, and clipped indexed GX2 draws. |
| `Proteus::proteus-imgui-rsx` | `proteus/imgui_rsx.h` and `imgui.h` | PS3 ImGui context and SDL2 input/time with caller-owned RSX pipeline, RGBA textures, and clipped indexed RSX draws. |
| `Proteus::proteus-gfx-clear` | `proteus/gfx_clear.h` | Clear-color state and native color clear through GX on Wii/GameCube, GX2 on Wii U, or RSX on PS3. |
| `Proteus::proteus-gfx-gx2` | `proteus/gfx_gx2.h` | Experimental Wii U WUT adapter for indexed colored/textured triangles, managed meshes/textures, and owned RGBA8+D24S8 render targets with a sampleable texture view. |
| `Proteus::proteus-gfx-rsx` | `proteus/gfx_rsx.h` | Experimental PS3 adapter for embedded Cg shaders, indexed color/textured meshes, viewport/scissor/depth/alpha state, and owned RSX-memory A8R8G8B8+Z24S8 render targets. |
| `Proteus::proteus-gfx-vulkan` | `proteus/gfx_vulkan.h` | Optional native Vulkan 1.0 offscreen RGBA8 renderer with indexed clip-space colored triangles and synchronous pixel readback. |
| `Proteus::proteus-gfx` | `proteus/gfx.h` | Versioned C facade with SDL2 and optional native OpenGL 3.3 device profiles, RGBA8 textures/render targets, owned/updateable 2D/3D meshes, clear, indexed draws, blending, and presentation. Capability reporting identifies each profile's limits. |
| `Proteus::proteus-raylib-gx` / `Proteus::proteus-raylib-gx2` / `Proteus::proteus-raylib-rsx` | `proteus/raylib_native.h` | Accepts raylib `Color` for native color clear. Exported when native clear and a target raylib port are present. |

The SDL layers need a target SDL2 port that implements the functions they use.
Their draw calls use SDLRenderer2, with the platform behavior provided by the
SDK's SDL2 fork. The native clear adapter takes a borrowed, ready GX XFB, GX2
color buffer, or RSX context. GX copies the current EFB into the supplied XFB
as part of its clear operation. The RSX caller binds an A8R8G8B8 surface first.
Callers own display setup, submission, synchronization, and presentation.
`proteus_gfx_get_capabilities()` reports which native clear backend was
compiled and the currently implemented `PROTEUS_GFX_FEATURE_COLOR_CLEAR`
bit. It does not report geometry or other unsupported features as available.
The GX/GX2/RSX clear adapter only clears; the separate experimental GX2 target
below adds one narrow draw path. Depth, stencil, shader translation, and
general native GPU geometry remain outside the implemented API.

### Initial portable graphics C facade

`Proteus::proteus-gfx` provides a versioned C ABI over SDL2 and optional native
OpenGL 3.3 renderers. Create an SDL2 facade device from an initialized,
borrowed `SDL_Renderer`; the
device reports output dimensions and a feature mask, then exposes RGBA8
texture ownership, clear, indexed draw, and present calls. Textures are
facade-owned handles; device teardown releases outstanding textures. The SDL
renderer itself remains caller-owned and must outlive its facade device. The
facade can select disabled or standard source-alpha blending when the active
renderer supports it, and reports that capability per device. It is included in
console Engine packages when their SDL2 fork is available and the consumer
link probe can verify C ABI availability per platform.

The facade can also copy caller arrays into device-owned 2D or 3D mesh handles,
replace their vertex/index data with validated updates, and report CPU storage
bytes. Meshes and textures are released automatically with their device, or
can be destroyed explicitly. This gives portable applications a persistent
geometry resource lifetime even where an SDL renderer ultimately submits CPU
geometry on each draw.

These are working immediate-mode profiles, not yet the full
resource/pipeline/command/synchronization API. SDL reports depth testing as
unsupported and uses the painter-order fallback for 3D. OpenGL reports depth
testing and uses the optional `Proteus::proteus-gfx-opengl` renderer. Neither
profile exposes programmable pipelines or GPU-idle waits. GX, GX2, RSX, and
Vulkan adapters remain available through their backend-specific APIs until
common semantics and native resource lifetime rules can be implemented without
understating their limits.

The SDL2 geometry target uses `SDL_RenderGeometry` (SDL 2.0.18 or newer). The
2D path supports indexed colored or textured triangles. The initial 3D path
transforms positions and UVs by a column-major MVP, rejects triangles outside
the near/far range or crossing the camera plane, and sorts remaining triangles
back-to-front. This is a portability fallback for simple meshes; intersecting
geometry, correct depth testing, perspective-correct interpolation, lighting,
skinning, and shader pipelines require native backends and are not implemented.

### Optional native Vulkan offscreen renderer

Enable `PROTEUS_ENGINE_ENABLE_VULKAN=ON` for a native host Engine build. CMake
requires Vulkan development headers/loader and host `glslangValidator`; when
either is unavailable it reports the backend skipped. The build compiles the
checked-in GLSL 450 vertex/fragment shaders for Vulkan 1.0, embeds their SPIR-V
in the Engine library, and exports `Proteus::proteus-gfx-vulkan`. Installed
consumers discover the Vulkan dependency through `find_dependency(Vulkan)`.

The C API owns a Vulkan instance, selected graphics device and queue, command
pool/buffer, render pass/pipeline, RGBA8 offscreen target, vertex/index buffers,
readback memory, and a frame fence. It accepts indexed triangle geometry in
Vulkan clip space, with Z in `[0,1]` and RGBA8 vertex colors. Each render clears
the image, draws the triangles with source-alpha blending, copies the image to
host-visible memory, and waits for completion. `read_pixels()` returns tightly
packed top-to-bottom RGBA8 rows. See the [Khronos render pass specification](https://docs.vulkan.org/spec/latest/chapters/renderpass.html)
for attachment operations and [Vulkan synchronization guidance](https://docs.vulkan.org/tutorial/latest/03_Drawing_a_triangle/03_Drawing/02_Rendering_and_presentation.html)
for the explicit queue/fence model used by native renderers.

Build, test and install the backend with:

```sh
cmake -S engine -B build/engine-vulkan -G Ninja \
  -DPROTEUS_ENGINE_ENABLE_VULKAN=ON \
  -DPROTEUS_ENGINE_ENABLE_GLTF=OFF \
  -DPROTEUS_ENGINE_BUILD_TESTS=ON -DPROTEUS_ENGINE_BUILD_EXAMPLES=OFF
cmake --build build/engine-vulkan --parallel 4
ctest --test-dir build/engine-vulkan -R gfx_vulkan_reference --output-on-failure
cmake --install build/engine-vulkan --prefix "$PWD/build/vulkan-workspace/platforms/linux"
cmake -S tests/console-render -B build/vulkan-consumer -G Ninja \
  -DCMAKE_PREFIX_PATH="$PWD/build/vulkan-workspace/platforms/linux" -DPROBE=vulkan
cmake --build build/vulkan-consumer --parallel 2
```

The reference CTest creates an offscreen triangle, checks a covered green pixel
and an untouched clear pixel, and reports the selected device. Mesa llvmpipe
passes in this workspace. This target has no SDL window surface or swapchain,
depth attachment, texture sampling, public shader/pipeline API, or cross-build
profile. It is a backend reference, not a Vulkan call compatibility layer.

### Optional Wii U shader asset generation

Wii U projects can opt into compiling the reference color and textured shader
pairs with an externally supplied host CafeGLSL executable:

```sh
cmake -S engine -B build/engine-wiiu \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=wiiu -DPROTEUS_WORKSPACE="$PWD/build/console-layers" \
  -DPROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON \
  -DPROTEUS_ENGINE_BUILD_GX2_RENDERER=ON \
  -DPROTEUS_ENGINE_BUILD_GX2_SHADER_ASSETS=ON \
  -DPROTEUS_GX2_GLSL_COMPILER=/absolute/path/to/glslcompiler
cmake --build build/engine-wiiu --target proteus-gx2-shader-assets
```

The target writes `gx2/proteus_shaders.gsh` and a source/compiler hash
manifest in the build tree; installation stages both under
`share/proteus/shaders/gx2`. The GFD file has clip-space color and textured
pairs at indices 0 and 1, and MVP color and textured pairs at indices 2 and 3.
CafeGLSL isn't bundled or downloaded by CMake.
The asset is not automatically loaded by the renderer API. This hook does not
initialize GX2 or configure render-target/display state; see the experimental
triangle adapter below for its narrow caller-loaded shader path.

### Experimental GX2 triangle submission

Enable `-DPROTEUS_ENGINE_BUILD_GX2_RENDERER=ON` together with
`-DPROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON` in a Wii U Engine build. The adapter
does not initialize WHB/GX2 or render targets. Applications can use
`proteus_gfx_gx2_set_render_state()` to set the viewport, mandatory scissor,
full OpenGL-style Z clipping, depth test/write, and standard source-alpha
blending for color target 0. This changes global GX2 state without restoring
it. Depth testing requires an already-bound and cleared depth buffer.
The app loads the generated GFD shader pair with WUT, zero-initializes and
retains its `WHBGfxShaderGroup`, then calls
`proteus_gfx_gx2_prepare_color_shader()` once and
`proteus_gfx_gx2_draw_triangles_clip()` for indexed triangle batches. Positions
must already be GX2 clip-space coordinates; RGBA8 vertex colors are supported.
The raw draw call binds the shader/fetch state and invalidates caller-written
vertex/index ranges. For reusable geometry, `proteus_gfx_gx2_mesh_create()`
copies data into GX2R-managed buffers; `proteus_gfx_gx2_mesh_memory_bytes()`
reports the SDK's allocation sizes, and `proteus_gfx_gx2_draw_mesh_clip()`
submits the mesh. This follows WUT's [GX2R buffer API](https://github.com/devkitPro/wut/blob/master/include/gx2r/buffer.h).
Destroy meshes explicitly with
`proteus_gfx_gx2_mesh_destroy()`. Draw calls leave GX2 state changed. The app
owns the shader group, render target, synchronization, presentation, and total
memory budget. The actual CafeGLSL output and console pixels are not yet
verified.

#### Wii U TV and GamePad display passes

When the application has initialized WUT `WHBGfx` and is handling ProcUI
foreground/release events, the GX2 adapter can begin a frame, render a TV pass,
render a separate GamePad pass, and finish the frame. Call
`proteus_gfx_gx2_wiiu_display_size()` after WHBGfx initialization to get the
SDK-selected surface dimensions; the TV surface can vary with system video
mode, while the DRC surface is normally 854x480. Begin each pass with
`proteus_gfx_gx2_wiiu_begin_display()`, which binds and clears the WHBGfx-owned
color/depth buffers; draw using the existing GX2 shader and mesh calls, then end
the pass to copy its color buffer to the matching scan buffer. End the frame
once after all desired passes. The caller owns `WHBGfxInit/Shutdown`, ProcUI,
input dispatch, and audio routing. `Proteus::proteus-ui-gx2` connects the
selected `SceneDisplayTarget` to the matching pass. It draws Button fills,
TextureRects (including Keep/KeepCentered/Cover sizing), and Button/Label text
when SDL2_ttf is present. Load and prepare GFD shader group 0 with
`proteus_gfx_gx2_prepare_color_shader()` and group 1 with
`proteus_gfx_gx2_prepare_textured_shader()`, then construct
`Gx2UiRenderer(color_group, textured_group)`. Call `set_font()` before drawing
text. Call `draw(root, Primary)` within the TV pass and
`draw(root, WiiUGamePad)` within the DRC pass. Meshes and image/text textures
are cached separately for each display and released by `clear()` or the
renderer destructor. This adapter and its link probe cross-compiled and linked;
no DRC output has been run on a Wii U or emulator.

```cpp
WHBGfxShaderGroup group{};
if (!WHBGfxLoadGFDShaderGroup(&group, 0, gfd_bytes)) {
    // Handle invalid or unavailable shader asset.
}
ProteusGfxGx2Mesh *mesh = nullptr;
if (proteus_gfx_gx2_prepare_color_shader(&group) == PROTEUS_GFX_GX2_OK &&
    proteus_gfx_gx2_mesh_create(vertices, vertex_count, indices, index_count,
                                 &mesh) == PROTEUS_GFX_GX2_OK) {
    uint64_t allocation_bytes = 0;
    proteus_gfx_gx2_mesh_memory_bytes(mesh, &allocation_bytes);
    proteus_gfx_gx2_draw_mesh_clip(&group, mesh);
}
proteus_gfx_gx2_mesh_destroy(mesh);
WHBGfxFreeShaderGroup(&group);
```

Check each result in production code and keep the shader group alive through
all its draws. For textured draws, load shader group 1, call
`proteus_gfx_gx2_prepare_textured_shader()`, create a texture with
`proteus_gfx_gx2_texture_create_rgba8()`, then submit with
`proteus_gfx_gx2_draw_mesh_textured_clip()`. For object-space draws, load pair
2 or 3, prepare it with the corresponding `prepare_mvp_*` function, and call
`proteus_gfx_gx2_draw_mesh_mvp()` or
`proteus_gfx_gx2_draw_mesh_textured_mvp()` with a column-major MVP matrix.
Release textures after GPU work completes. These calls assume the app has set
up its own render target and valid GX2 output buffers.

### Experimental PS3 RSX color meshes

Enable `PROTEUS_ENGINE_BUILD_RSX_RENDERER=ON` together with
`PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON` in a PS3 Engine build. CMake discovers
the host-side PSL1GHT `cgcomp` and `bin2s` tools from `PS3DEV`/`PSL1GHT` or
accepts explicit `PROTEUS_RSX_CGCOMP` and `PROTEUS_RSX_BIN2S` paths. The build
compiles the checked-in `.vcg`/`.fcg` color shaders, embeds their binaries, and
assembles them with the selected PPU compiler. It does not download the
proprietary Cg toolkit. PSL1GHT's upstream documentation says other setups may
require NVIDIA's separately installed Cg toolkit; this workspace's installed
`cgcomp` compiled all four shader stages, which is evidence for this SDK
installation only ([PSL1GHT README](https://github.com/ps3dev/PSL1GHT)). The
generated shader object is linked into
`Proteus::proteus-gfx-rsx`.

The caller owns the RSX context, bound A8R8G8B8 surface, depth surface, display
setup, command submission, synchronization, and presentation. Create a
pipeline for a live context, create a mesh from clip-space `ProteusGfxVertex3D`
vertices and triangle indices, optionally call
`proteus_gfx_rsx_set_render_state()`, then submit it with
`proteus_gfx_rsx_draw_mesh()`. Mesh positions are already in clip space; vertex
RGBA8 is passed through the embedded shaders. For a textured draw, create a
texture with `proteus_gfx_rsx_texture_create_rgba8()` from RGBA8 CPU pixels and
call `proteus_gfx_rsx_draw_mesh_textured()`; the adapter converts the input
channels to the PS3 A8R8G8B8 memory word layout and pads rows for linear texture
storage. The mesh UV fields are sampled with clamp-to-edge and linear filtering.
The render-state call changes global RSX state and does not restore it. Destroy
meshes, textures, and pipelines only after queued GPU work has finished. Mesh
and texture allocation sizes can be queried, but the adapter does not yet
report shader allocations or a combined budget.

Build the adapter and an installed-package consumer with:

```sh
cmake -S engine -B build/engine-ps3-rsx -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=ps3 -DPROTEUS_WORKSPACE="$PWD/build/ps3-rsx-workspace" \
  -DPROTEUS_ENGINE_ENABLE_GLTF=OFF \
  -DPROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON \
  -DPROTEUS_ENGINE_BUILD_RSX_RENDERER=ON \
  -DPROTEUS_ENGINE_BUILD_TESTS=OFF -DPROTEUS_ENGINE_BUILD_EXAMPLES=OFF
cmake --build build/engine-ps3-rsx --parallel 2
cmake --install build/engine-ps3-rsx
cmake -S tests/console-render -B build/rsx-consumer-ps3 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=ps3 -DPROTEUS_WORKSPACE="$PWD/build/ps3-rsx-workspace" \
  -DPROBE=rsx
cmake --build build/rsx-consumer-ps3 --parallel 2
```

The adapter and consumer have compile/link evidence only. The SDK compiler
produced nonempty shader binaries, but the consumer was not executed; GPU cache
visibility, raster output, texture channel order, state interaction, emulator
behavior, and physical PS3 rendering remain unverified. The consumer probe
only references API symbols and does not initialize or call RSX.

### PS3 RSX scene UI

When `proteus-gfx-rsx`, `proteus-scene`, and the Proteus image target are
available, the Engine also exports `Proteus::proteus-ui-rsx` and
`proteus/ui_rsx.hpp`. Construct `RsxUiRenderer` with the application's live
RSX context, matching Proteus RSX pipeline, and target surface dimensions, then
call `draw(scene_root, error)` while that surface is bound. The adapter caches
per-node quads and decoded textures, submits Button fills and TextureRects, and
supports all four `TextureRect::AspectMode` values. Cover mode uses an RSX
scissor. `set_font()` enables Label and Button captions only when the target
SDL2_ttf port was found. The renderer changes viewport/scissor/blend state and
does not restore prior state; the application remains responsible for surface
binding, presentation, and lifetime ordering.

PS3DEV currently builds and links the adapter, but the inspected SDK has no
SDL2_ttf target, so text nodes return an explicit error. The image fallback is
PNG-only. No RSX UI pixels have been validated on an emulator or PS3 hardware.

## Build the Engine and use it from a separate project

Install the Engine into the matching platform overlay. Set `imgui_src` to a
reviewed checkout of Dear ImGui v1.91.9b before running these commands.

```sh
platform=wiiu
workspace="$PWD/build/console-layers"
toolchain="$PWD/cmake/toolchains/Proteus.cmake"

cmake -S engine -B "build/engine-layers-$platform" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DPROTEUS_PLATFORM="$platform" \
  -DPROTEUS_WORKSPACE="$workspace" -DCMAKE_BUILD_TYPE=Release \
  -DPROTEUS_ENGINE_IMGUI_SOURCE="$imgui_src" \
  -DPROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON
cmake --build "build/engine-layers-$platform" --parallel 2
cmake --install "build/engine-layers-$platform"

cmake -S tests/console-render -B "build/imgui-layer-$platform" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DPROTEUS_PLATFORM="$platform" \
  -DPROTEUS_WORKSPACE="$workspace" -DCMAKE_BUILD_TYPE=Release -DPROBE=engine-imgui
cmake --build "build/imgui-layer-$platform" --parallel 2
```

Use the same procedure for PS3. For Wii or other SDL2 targets, leave the native
clear option off. Use a separate binary directory with `-DPROBE=native-clear`
to check native driver linkage on Wii U or PS3. This probe links the driver
calls without creating display buffers.

An application calls `find_package(ProteusEngine CONFIG REQUIRED)` and links
only the layers it uses. On SDL2 ports with SDL 2.0.18 or newer, to render
ImGui through SDLRenderer2, initialize SDL and create an SDL window and
renderer. Pass the window and renderer to
`proteus_imgui_sdl2_create`, forward SDL events, call
`proteus_imgui_sdl2_begin`, submit ImGui widgets, call
`proteus_imgui_sdl2_render`, and present through SDL. Destroy the ImGui
context before destroying its SDL renderer. The target build includes the
official SDL2 backends and disables ImGui's desktop shell launcher.

PS3 SDL2 2.0.13 lacks `SDL_RenderGeometryRaw`, which ImGui's SDLRenderer2
backend requires. CMake detects that capability and omits
`Proteus::proteus-imgui-sdl2` on this profile. The alternate
`Proteus::proteus-imgui-rsx` target uses the official ImGui SDL2 platform
backend for event/time input and submits ImGui indexed draw ranges through
Proteus RSX. It uploads the font atlas and supports registered RGBA textures
and clipped command lists. A frame's GPU mesh is retired synchronously before
replacement, so this preview may stall; rendering, texture lifetime under
application load, input, and hardware output still need runtime validation.

The Wii U `Proteus::proteus-imgui-gx2` target follows the same frame sequence
using `proteus_imgui_gx2_create(window, textured_group, width, height)`. The
caller loads and prepares GX2 shader group 1 with
`proteus_gfx_gx2_prepare_textured_shader()`, binds the desired WHBGfx TV or
GamePad surface, then calls begin, submits widgets, renders, and performs the
WHBGfx finish/swap operations. Its C ABI copies the ImGui font atlas and
registered RGBA textures to GX2 textures, batches vertices/indices into one
GX2R mesh per frame, and sets a full viewport with per-command clipping and
alpha blending. The previous frame mesh is synchronously retired before it is
replaced. Wii U source/link probes and an independent installed-package C
consumer link successfully; visual output, font sampling, touch/controller input and TV /
GamePad behavior remain untested. The application owns shader-group lifetime,
surface binding, frame lifecycle, and input-event forwarding.

## Build upstream raylib as a console portlib

The standalone recipe takes a reviewed raylib 5.5 source checkout. The recipe
builds raylib's SDL desktop platform as a static library with audio disabled.

```sh
cmake -S engine/ports/raylib -B "build/raylib-port-$platform" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DPROTEUS_PLATFORM="$platform" \
  -DPROTEUS_WORKSPACE="$workspace" -DCMAKE_BUILD_TYPE=Release \
  -DPROTEUS_RAYLIB_SOURCE="$raylib_src"
cmake --build "build/raylib-port-$platform" --parallel 2
cmake --install "build/raylib-port-$platform"
```

Reconfigure Engine after installing raylib to enable its optional
`Proteus::proteus-raylib` target. Use the matching SDL2 static target when
linking a raylib executable, as shown by the
[console rendering probes](../tests/console-render/README.md). This
upstream raylib port still requests an OpenGL context. The software SDL
helper and native clear adapter are independent entry points. Neither
implements raylib's OpenGL draw calls. See the
[verification record](verification.md) for compile and link evidence.
