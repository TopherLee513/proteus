# Platform status

| Target | Current evidence |
| --- | --- |
| Linux | Reference host. Native Workbench and Engine builds and tests, both Workbench renderers, an independent Engine consumer, and dummy-driver sample execution covering PNG, WAV, TTF, JSON, glTF, and SDL software rendering. |
| Wii U | devkitPPC GCC 16.2.0 and SDL2 2.32.10. Engine, testbed, generated starter, and SDL2 geometry bridge compiled/linked. GX2 native clear adapter and independent consumer compiled/linked. Export produced an ELF Homebrew Launcher folder and WUHB from WUT RPX output, with icon and assets. Console execution/installation is unverified; WUP output is unavailable. |
| Wii | devkitPPC GCC 16.2.0 and SDL2 2.28.5. Engine, testbed, generated starter, and SDL2 geometry bridge compiled/linked. GX native clear adapter and independent consumer compiled/linked. Export produced a DOL Homebrew Launcher folder with metadata, icon, and assets; the SDK's FreeType Brotli dependency is handled by the Proteus find module. Console execution is unverified; WAD output is unavailable. |
| PS3 | PS3Dev PPU GCC 7.2.0 and SDL2 2.0.22. Engine, testbed, generated starter, and SDL2 geometry bridge compiled/linked. RSX native clear adapter and independent consumer compiled/linked. Export produced a SELF folder and a 3.0 MiB homebrew PKG with `PARAM.SFO` and `ICON0.PNG`. Console installation/execution is unverified. |
| GameCube | devkitPPC GCC 16.2.0. GX native clear adapter, SDL2 geometry bridge, and independent consumers compiled/linked as 32-bit big-endian PowerPC ELFs. Game runtime, graphics output, packaging, and hardware execution remain unverified. |
| Switch, 3DS, PSP, Vita, PS2, PS4, Dreamcast, Xbox, Xbox 360, Android, Windows | Experimental wrappers. Target compilation and linking are unverified in the publication audit. |

Homebrew export artifacts are verified for Wii, Wii U, and PS3. Wii WAD and Wii U WUP installers, plus emulator/physical hardware installation and execution, remain unverified. SDK detection and library inventory are reported separately from compiler and linker results. See the [verification record](../verification.md) for details.

Cross-target package lookup checks existing SDK/community portlib prefixes
before appending the Proteus-managed `platforms/<target>` prefix. The dispatcher
records detected prefixes in `PROTEUS_SDK_PORTLIB_ROOTS`; see
[`dependencies.md`](../dependencies.md) for supported path conventions and
overrides. Finding a prefix does not imply that a library is present or usable.
