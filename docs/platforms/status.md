# Platform status

| Target | Current evidence |
| --- | --- |
| Linux | Reference host. Native Workbench and Engine builds and tests, both Workbench renderers, and an independent installed Engine consumer. |
| Wii U | devkitPPC GCC 16.2.0 and SDL2 2.32.10. The Engine's SDL2 probe and game testbed linked as 32-bit big-endian PowerPC ELF files. The testbed consumed the Engine package from the managed target prefix. |
| Wii | devkitPPC GCC 16.2.0 and SDL2 2.28.5. The SDL2 window template linked as a 32-bit big-endian PowerPC ELF. |
| PS3 | PS3Dev PPU GCC 7.2.0 and SDL2 2.0.22. The SDL2 window template, Engine SDL2 probe, and game testbed linked as 64-bit big-endian PowerPC ELFs. The testbed used the installed Engine with SDL2_image and SDL2_ttf. |
| GameCube, Switch, 3DS, PSP, Vita, PS2, PS4, Dreamcast, Xbox, Xbox 360, Android, Windows | Experimental wrappers. Target compilation and linking are unverified in the publication audit. |

The console entries have no verified packaging, emulator, or physical hardware results. SDK detection and library inventory are reported separately from compiler and linker results. See the [verification record](../verification.md) for details.

Cross-target package lookup checks existing SDK/community portlib prefixes
before appending the Proteus-managed `platforms/<target>` prefix. The dispatcher
records detected prefixes in `PROTEUS_SDK_PORTLIB_ROOTS`; see
[`dependencies.md`](../dependencies.md) for supported path conventions and
overrides. Finding a prefix does not imply that a library is present or usable.
