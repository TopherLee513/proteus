# Graphics compatibility

| API or backend | Preview status |
| --- | --- |
| SDL2 | Runtime lifecycle and SDL2-backed samples. Linux tests use SDL's dummy drivers for headless checks. The Engine's indexed 2D and painter-order 3D geometry bridge supports textured triangles and compile/links against console SDL2 forks; prior sample execution rendered a textured Wavefront OBJ mesh. The SDL bridge has no depth buffer, triangle clipping, lighting, or general shader/material system. Console rendering and window behavior require target execution. |
| glTF 2.0 | Engine `Proteus::proteus-gltf` uses pinned cgltf v1.15 to parse/validate `.gltf` and `.glb`, reject absolute/traversal resource URIs, preserve node hierarchy/local transforms, and unpack static triangle/strip/fan meshes with position/normal/UV/color/index data plus metallic-roughness factors and external base-color image paths. The importer and sample compile/link on Linux, Wii, Wii U, and PS3; runtime rendering is not yet exercised. Embedded images, PBR shading, animation, skinning, morph targets, compression extensions, and unknown required extensions are unsupported. |
| raylib | Optional runtime integration. The native dependency bundle builds raylib against SDL2. Console support depends on the installed target port. |
| Dear ImGui | The standalone SDL2 and SDLRenderer2 probe links on Wii, Wii U, and PS3 with ImGui's desktop shell launcher disabled. Target rendering and input remain unverified. |
| OpenGL3 | Available as a Workbench renderer on Linux. A GL-style color-clear API is available for native console targets. |
| GX, GX2, RSX | Optional Engine adapters expose a C ABI query for backend identity and color-clear support, then accept caller-owned native targets and issue a color clear. The query and adapters compile/link on GameCube, Wii, Wii U, and PS3; query values and rendering remain unverified on target. GX copies the EFB into the supplied XFB; GX2 uses a color buffer; RSX clears a caller-bound A8R8G8B8 surface. Drawing and presentation APIs remain planned. |
| Vulkan, GX beyond color clear, GXM, GU, PS4 graphics | Native portable runtime backends are planned. |

See the [console rendering layers](../console-rendering.md) for build instructions, [platform status](../platforms/status.md) for evidence, and the [milestones](../../MILESTONES.md) for the graphics roadmap.
