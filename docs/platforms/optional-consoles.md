# Optional legacy console exploration

Dreamcast, PlayStation 2, and original PlayStation are exploratory targets,
outside the v1.0 support gate. Existing wrapper names or presets are scaffolding
only; they do not establish an available SDK, a working toolchain, or runtime
support.

## Order of investigation

1. **Dreamcast:** inventory maintained KallistiOS/Community SDK choices and
   legally redistributable host tools. Start with a toolchain doctor and a
   linked C/C++ executable; then inspect SDL2 or a small native video/input
   path before adding the target to runtime claims.
2. **PlayStation 2:** inventory PS2SDK and its compiler, libc, graphics, audio,
   input, and packaging interfaces. Validate SDK setup and a native linked
   executable before choosing SDL2 or a Proteus backend. Keep PS2 separate from
   PS3's PPU/RSX assumptions.
3. **Original PlayStation:** treat PSn00bSDK or other maintained homebrew SDKs
   as a separate constrained profile. First measure tool availability, memory,
   display, controller, audio, and packaging limits. A compact 2D runtime is a
   more realistic initial experiment than the general 3D pipeline.

For each candidate, record SDK provenance/license, installation method,
compiler/linker versions, CMake integration, dependency availability, a
compile-and-link probe, sample packaging, and emulator/hardware evidence in
`docs/platforms/status.md`. Do not add it to the known-working target picker
until the relevant Engine and sample links pass. Do not download or execute an
SDK installer automatically, and do not bundle proprietary SDK components.

These targets must not delay Linux/Android usability or the existing Wii,
Wii U, and PS3 runtime work. A future platform adapter can reuse the Proteus
toolchain and capability registry, but should not inherit a graphics or media
capability based only on API resemblance.
