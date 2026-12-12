# Graphics compatibility

| API or backend | Preview status |
| --- | --- |
| SDL2 | Runtime lifecycle and SDL2-backed samples. Linux tests use SDL's dummy drivers for headless checks. Samples link against the installed Wii, Wii U, and PS3 forks. Console rendering and window behavior require target execution. |
| raylib | Optional runtime integration. The native dependency bundle builds raylib against SDL2. Console support depends on the installed target port. |
| Dear ImGui | The standalone SDL2 and SDLRenderer2 probe links on Wii, Wii U, and PS3 with ImGui's desktop shell launcher disabled. Target rendering and input remain unverified. |
| OpenGL3 | Available as a Workbench renderer on Linux. The portable runtime OpenGL facade is planned. |
| Vulkan, GX, GX2, RSX, GXM, GU, PS4 graphics | Native portable runtime backends are planned. |

See the [platform status](../platforms/status.md) for evidence and the [milestones](../../MILESTONES.md) for the graphics roadmap.
