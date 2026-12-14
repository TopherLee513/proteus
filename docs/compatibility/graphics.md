# Graphics compatibility

| API or backend | Preview status |
| --- | --- |
| SDL2 | Runtime lifecycle and SDL2-backed samples. Linux tests use SDL's dummy drivers for headless checks. The Engine's indexed 2D and painter-order 3D geometry bridge pixel-tests on Linux and compile/links against GameCube, Wii, Wii U, and PS3 SDL2 forks. Console rendering and window behavior require target execution. |
| raylib | Optional runtime integration. The native dependency bundle builds raylib against SDL2. Console support depends on the installed target port. |
| Dear ImGui | The standalone SDL2 and SDLRenderer2 probe links on Wii, Wii U, and PS3 with ImGui's desktop shell launcher disabled. Target rendering and input remain unverified. |
| OpenGL3 | Available as a Workbench renderer on Linux. A GL-style color-clear API is available for native console targets. |
| GX, GX2, RSX | Optional Engine adapters expose a C ABI query for backend identity and color-clear support, then accept caller-owned native targets and issue a color clear. The query and adapters compile/link on GameCube, Wii, Wii U, and PS3; query values and rendering remain unverified on target. GX copies the EFB into the supplied XFB; GX2 uses a color buffer; RSX clears a caller-bound A8R8G8B8 surface. Drawing and presentation APIs remain planned. |
| Vulkan, GX beyond color clear, GXM, GU, PS4 graphics | Native portable runtime backends are planned. |

See the [console rendering layers](../console-rendering.md) for build instructions, [platform status](../platforms/status.md) for evidence, and the [milestones](../../MILESTONES.md) for the graphics roadmap.
