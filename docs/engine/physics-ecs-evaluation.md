# Physics and ECS evaluation

Status: evaluation plan only. No physics or third-party ECS package is enabled in Engine builds yet.

## Design constraints

- Keep the serialized scene tree and node lifecycle as the user-facing composition model. An ECS may provide storage and scheduling beneath nodes, but must not make node identity, parent order, or scene serialization depend on an external library.
- Keep physics behind Proteus-owned 2D and 3D interfaces. A backend is optional per platform and reports capabilities; projects without physics must continue to build.
- Build every candidate as a pinned, isolated portlib and link a small consumer. Record configure, compile, link and runtime results separately for each SDK. Do not infer support from upstream platform claims.
- Exclude demos, viewers, SIMD paths and host utilities from target builds unless they are required and validated. Check compiler age, CPU features, threading assumptions, alignment, floating point behavior and memory use on legacy consoles.
- Respect upstream licenses and preserve notices. The initial candidates below use permissive licenses, but the exact pinned revision and source tree still need a license audit before vendoring or redistribution.

## Candidates

| Area | Candidate | Initial fit | Risks and validation |
| --- | --- | --- | --- |
| 2D physics | [Box2D](https://github.com/erincatto/box2d) | MIT; pinned v2.4.1 is C++11 and focused on rigid-body simulation | Wrap its C++ API behind Proteus-owned handles/types. The newer C API belongs to another upstream major version and needs a separate audit. |
| 3D physics | [Bullet](https://github.com/bulletphysics/bullet3) | C++03 baseline, zlib license, established collision and rigid-body features | Large dependency surface; disable demos, OpenCL, Python and optional extras. Verify Wii U/PS3/Xbox compiler compatibility and memory footprint before adopting. |
| 3D physics alternative | [Open Dynamics Engine (ODE)](https://github.com/odedevs/ode) | C/C++ API; dual BSD-3-Clause or LGPL-2.1-or-later; devkitPro `ppc-ode` installed locally | Shared PowerPC portlib is available to GameCube/Wii and found by the Wii U toolchain. Check LGPL implications, package ABI, and old-header warnings before choosing it. |
| 3D physics alternative | [Jolt Physics](https://github.com/jrouwe/JoltPhysics) | C++17, MIT, modern rigid-body and collision system | Modern compiler and SIMD assumptions may exclude legacy PowerPC/RSX targets. Keep it as a desktop/modern-platform option until proven on each target. |
| 3D physics alternative | [ReactPhysics3D](https://github.com/DanielChappuis/reactphysics3d) | C++17; smaller, focused alternative for rigid bodies | Compare feature set, allocator/alignment requirements and compiler behavior against Bullet and Jolt; do not enable globally before probes. |
| ECS | [EnTT](https://github.com/skypjack/entt) | MIT, header-only and minimal build integration | Current upstream is C++20; project requires C++17 target runtime. Check pinned older C++17-compatible releases or reject if that means maintaining a fork. |
| ECS | [Flecs](https://github.com/SanderMertens/flecs) | MIT; C99 core and optional C++17 API; relationships and queries | C API may fit older console compilers; trim addons and validate compiler support and storage overhead. Compare node relationship needs with Proteus-owned scene graph. |

The pinned Box2D 2.4.1 CMake target requires C++11 and uses MIT licensing. Bullet's repository identifies a C++03 baseline and zlib license. Jolt's build source requires C++17, so it is a poor default for older toolchains even if it remains useful on modern targets. Flecs provides a C99 core and C++17 API; EnTT's current project requirements need a C++17 compatibility check.

## Staged implementation

1. **Probe matrix:** pin revisions and record licenses; configure/compile/link one headless consumer for Linux, Android, Wii, Wii U, PS3 and nxdk where SDKs are available. Start with Box2D and Flecs, then Bullet. Attempt Jolt and ReactPhysics3D only on profiles whose compiler and architecture prerequisites pass.
2. **Benchmarks and behavior:** add deterministic fixed-step, collision, serialization and allocation probes. Measure binary size and peak memory. Cross-build results do not establish runtime correctness; run host tests and later hardware/emulator checks separately.
3. **Proteus APIs:** define small `Physics2D`/`Physics3D` interfaces and component registration hooks only after probe results. Map external bodies to stable Proteus handles; keep serialization in Proteus code.
4. **Optional recipes:** add selected libraries to `recipes/portlibs.json` with immutable revisions, dependency and feature options, license, platform allowlist, patches and evidence. Fetch/build only when explicitly requested by the portlib workflow; never fetch large dependencies while evaluating the CMake toolchain.
5. **Own code where it is smaller:** retain Proteus-owned scene graph, transform propagation, broad-phase-neutral handles, fixed-step scheduler and serialization. Write narrow math/collision helpers only where requirements are clear and testable; do not recreate a full rigid-body solver merely to avoid a viable dependency.

## Current evidence

- **Box2D 2.4.1 / devkitPro PowerPC portlibs:** `tests/portlib-probes/run-consumer-probe.sh ppc-box2d` compiles a small C++17 consumer against the installed `ppc` headers and relocatably links it with `libbox2d.a` using `powerpc-eabi-g++`. This is package consumer evidence; source build and executable links are also separately recorded for Wii U/PS3 below.
- **Box2D 2.4.1 upstream source / Wii U and PS3:** fetched tag `v2.4.1` at commit `9ebbbcd960ad424e03e5de6e66a40764c16f51bc`; CMake built the static library with tests, testbed, and docs disabled under both Proteus toolchains. It was installed into temporary prefixes and independent CMake consumer executables linked. Wii U output is static big-endian ELF32 PowerPC; PS3 output is static big-endian ELF64 PPU. Neither was run on hardware. Exact commands are in `docs/verification.md`.
- **ODE 0.16.4 / devkitPro PowerPC portlibs:** `tests/portlib-probes/run-consumer-probe.sh ppc-ode` compiles a C++17 world-step consumer and relocatably links it with `libode.a`. A separate CMake consumer also linked a Wii U PowerPC executable through the Proteus toolchain. ODE headers emit enum-arithmetic deprecation warnings with GCC 16; runtime behavior is unverified.
- **Bullet 2.88 source / Wii U and PS3:** built `LinearMath`, `BulletCollision`, and `BulletDynamics` static archives from pinned upstream source; tracked CMake consumers linked ELF32 big-endian Wii U and ELF64 big-endian PS3 executables. PS3 needs a compatibility `memory.h` shim mapping the unavailable header to `<string.h>` during both library and consumer compilation; the tracked test shim is not yet an installed package patch. Neither executable was run on target hardware.
- **Bullet 2.88 / devkitPro Switch portlibs:** `tests/portlib-probes/run-consumer-probe.sh switch-bullet` compiled a headless C++17 `btDiscreteDynamicsWorld` consumer and relocatably linked it with the installed Bullet Dynamics, Collision, and LinearMath archives using `aarch64-none-elf-g++`. This is SDK package consumer evidence only; it does not establish Proteus integration, runtime correctness, or hardware support.
- **PS3 portlibs:** no Box2D, Bullet, Jolt, or ODE library is installed in the inspected PS3 prefixes; Box2D was therefore built from pinned upstream source.
- **Flecs, EnTT, Jolt, ReactPhysics3D:** not yet compiled. No ECS has been selected, and no physics library has been wired into Engine.

These are narrow consumer links, not Engine integration or runtime support claims. See `docs/platforms/status.md` and `docs/verification.md` for the wider SDK build evidence.
