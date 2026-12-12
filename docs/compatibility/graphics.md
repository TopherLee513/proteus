# Graphics compatibility

| API or backend | Preview status |
| --- | --- |
| SDL2 | Runtime lifecycle and SDL2-backed samples. Linux tests use SDL's dummy drivers for headless checks. Samples link against the installed Wii, Wii U, and PS3 forks. Console rendering and window behavior require target execution. |
| raylib | Optional runtime integration. The native dependency bundle builds raylib against SDL2. Console support depends on the installed target port. |
| Dear ImGui | The standalone SDL2 and SDLRenderer2 probe links on Wii, Wii U, and PS3 with ImGui's desktop shell launcher disabled. Target rendering and input remain unverified. |
| OpenGL3 | Available as a Workbench renderer on Linux. A GL-style color-clear API is available for native console targets. |
| GX2, RSX | Optional Engine adapters clear caller-owned native color targets. Draw and presentation APIs are planned. |
| Vulkan, GX, GXM, GU, PS4 graphics | Native portable runtime backends are planned. |

See the [console rendering layers](../console-rendering.md) for build instructions, [platform status](../platforms/status.md) for evidence, and the [milestones](../../MILESTONES.md) for the graphics roadmap.
