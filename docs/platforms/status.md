# Platform status

| Target | Current evidence |
| --- | --- |
| Linux | Reference host. Native Workbench and Engine builds and tests, both Workbench renderers, an independent Engine consumer, and dummy-driver sample execution covering PNG, WAV, TTF, JSON, glTF, and SDL software rendering. |
| Wii U | devkitPPC GCC 16.2.0 and SDL2 2.32.10. Engine, game testbed, and generated `proteus --init` windowed project configured/compiled/linked; the testbed includes image, mixer, and TTF support. Console execution is unverified. |
| Wii | devkitPPC GCC 16.2.0 and SDL2 2.28.5. Engine, game testbed, and generated `proteus --init` windowed project configured/compiled/linked. The testbed includes image, mixer, and TTF support; the SDK's FreeType Brotli dependency is handled by the Proteus find module. Console execution is unverified. |
| PS3 | PS3Dev PPU GCC 7.2.0 and SDL2 2.0.22. Engine, game testbed, and generated `proteus --init` windowed project configured/compiled/linked. The testbed includes image/TTF; the sample WAV uses queued SDL2 audio because SDL2_mixer is unavailable. Console execution is unverified. |
| GameCube, Switch, 3DS, PSP, Vita, PS2, PS4, Dreamcast, Xbox, Xbox 360, Android, Windows | Experimental wrappers. Target compilation and linking are unverified in the publication audit. |

The console entries have no verified packaging, emulator, or physical hardware results. SDK detection and library inventory are reported separately from compiler and linker results. See the [verification record](../verification.md) for details.

Cross-target package lookup checks existing SDK/community portlib prefixes
before appending the Proteus-managed `platforms/<target>` prefix. The dispatcher
records detected prefixes in `PROTEUS_SDK_PORTLIB_ROOTS`; see
[`dependencies.md`](../dependencies.md) for supported path conventions and
overrides. Finding a prefix does not imply that a library is present or usable.
