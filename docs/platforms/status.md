# Platform status

| Target | Current evidence |
| --- | --- |
| Linux | Reference host. Native Workbench and Engine builds and tests, both Workbench renderers, and an independent installed Engine consumer. |
| Wii U | devkitPPC GCC 16.2.0 and SDL2 2.32.10. Engine and the Proteus game testbed configured, compiled, linked, and installed from the Workbench pipeline; the testbed consumed `Proteus::proteus-engine`. The C/C++ compiler/link/architecture probe passed. |
| Wii | devkitPPC GCC 16.2.0 and SDL2 2.28.5. Engine and the Proteus game testbed configured, compiled, linked, and installed from the Workbench pipeline. The C/C++ compiler/link/architecture probe passed. |
| PS3 | PS3Dev PPU GCC 7.2.0 and SDL2 2.0.22. Engine and the Proteus game testbed configured, compiled, linked, and installed from the Workbench pipeline. The C/C++ compiler/link/architecture probe passed. SDL2_mixer, SDL2_net, and raylib are unavailable in the selected portlib prefix. |
| GameCube, Switch, 3DS, PSP, Vita, PS2, PS4, Dreamcast, Xbox, Xbox 360, Android, Windows | Experimental wrappers. Target compilation and linking are unverified in the publication audit. |

The console entries have no verified packaging, emulator, or physical hardware results. SDK detection and library inventory are reported separately from compiler and linker results. See the [verification record](../verification.md) for details.

Cross-target package lookup checks existing SDK/community portlib prefixes
before appending the Proteus-managed `platforms/<target>` prefix. The dispatcher
records detected prefixes in `PROTEUS_SDK_PORTLIB_ROOTS`; see
[`dependencies.md`](../dependencies.md) for supported path conventions and
overrides. Finding a prefix does not imply that a library is present or usable.
