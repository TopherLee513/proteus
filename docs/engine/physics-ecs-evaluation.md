# Physics and ECS evaluation

Status: Box2D 2.4.1 has an optional Engine 2D adapter. 3D physics and ECS remain evaluation-only; the default Engine build does not fetch or link physics packages.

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
| 3D physics alternative | [Jolt Physics](https://github.com/jrouwe/JoltPhysics) | C++17, MIT, modern rigid-body and collision system | v5.2.0 rejects Wii U PPC as an unsupported CPU architecture. PS3 setup fails on upstream `-pthread`, which PS3Dev GCC 7.2 does not recognize. Not a legacy-console candidate without substantial port work. |
| 3D physics alternative | [ReactPhysics3D](https://github.com/DanielChappuis/reactphysics3d) | C++17, zlib license; focused rigid-body API | v0.10.2 compiles its Wii U library but consumer link fails on unavailable `posix_memalign`; PS3 compilation fails on missing `std::to_string` in the selected libstdc++. Could be revisited with reviewed allocator and standard-library compatibility patches. |
| ECS | [EnTT](https://github.com/skypjack/entt) | MIT, header-only and minimal build integration | Current upstream is C++20; v3.14.0 remains C++17-compatible and its Wii U/PS3 consumers link. Runtime and memory behavior are still unmeasured. |
| ECS | [Flecs](https://github.com/SanderMertens/flecs) | MIT; C99 core and optional C++17 API; relationships and queries | v4.2.0 builds and its consumer runs on Linux. Wii U compilation fails because upstream OS detection assumes `execinfo.h` for unknown non-Windows/non-Android targets. |

The pinned Box2D 2.4.1 CMake target requires C++11 and uses MIT licensing. Bullet's repository identifies a C++03 baseline and zlib license. Jolt's build source requires C++17, and its supported architecture list currently excludes the PPC consoles. Flecs provides a C99 core and C++17 API; EnTT's current upstream needs C++20, while v3.14.0 fits the Proteus C++17 baseline.

## Staged implementation

1. **Probe matrix:** pin revisions and record licenses; configure/compile/link one headless consumer for Linux, Android, Wii, Wii U, PS3 and nxdk where SDKs are available. Start with Box2D and Flecs, then Bullet. Attempt Jolt and ReactPhysics3D only on profiles whose compiler and architecture prerequisites pass.
2. **Benchmarks and behavior:** add deterministic fixed-step, collision, serialization and allocation probes. Measure binary size and peak memory. Cross-build results do not establish runtime correctness; run host tests and later hardware/emulator checks separately.
3. **Proteus APIs:** define small `Physics2D`/`Physics3D` interfaces and component registration hooks only after probe results. Map external bodies to stable Proteus handles; keep serialization in Proteus code.
4. **Optional recipes:** add selected libraries to `recipes/portlibs.json` with immutable revisions, dependency and feature options, license, platform allowlist, patches and evidence. Fetch/build only when explicitly requested by the portlib workflow; never fetch large dependencies while evaluating the CMake toolchain.
5. **Own code where it is smaller:** retain Proteus-owned scene graph, transform propagation, broad-phase-neutral handles, fixed-step scheduler and serialization. Write narrow math/collision helpers only where requirements are clear and testable; do not recreate a full rigid-body solver merely to avoid a viable dependency.

## Current evidence

- **Box2D 2.4.1 / devkitPro PowerPC portlibs:** `tests/portlib-probes/run-consumer-probe.sh ppc-box2d` compiles a small C++17 consumer against the installed `ppc` headers and relocatably links it with `libbox2d.a` using `powerpc-eabi-g++`. This is package consumer evidence; source build and executable links are also separately recorded for Wii U/PS3 below.
- **Box2D 2.4.1 upstream source / Wii U and PS3:** fetched tag `v2.4.1` at commit `9ebbbcd960ad424e03e5de6e66a40764c16f51bc`; CMake built the static library with tests, testbed, and docs disabled under both Proteus toolchains. It was installed into temporary prefixes and independent CMake consumer executables linked. Wii U output is static big-endian ELF32 PowerPC; PS3 output is static big-endian ELF64 PPU. Neither was run on hardware. Exact commands are in `docs/verification.md`.
- **Proteus Box2D adapter:** `PROTEUS_ENGINE_ENABLE_BOX2D=ON` fetches the pinned commit into CMake's `_deps` directory; `PROTEUS_BOX2D_SOURCE_DIR` supports offline builds. `proteus::physics::PhysicsWorld2D` uses Proteus-owned 64-bit body handles and a private implementation so public headers do not expose Box2D. Linux CTest covers simulation and the stable C ABI. An installed C-only `find_package(ProteusEngine)` consumer linked and ran. Wii U and PS3 compiled and linked both C++ and C ABI probes; neither target was run on hardware.
- **ODE 0.16.4 / devkitPro PowerPC portlibs:** `tests/portlib-probes/run-consumer-probe.sh ppc-ode` compiles a C++17 world-step consumer and relocatably links it with `libode.a`. A separate CMake consumer also linked a Wii U PowerPC executable through the Proteus toolchain. ODE headers emit enum-arithmetic deprecation warnings with GCC 16; runtime behavior is unverified.
- **Bullet 2.88 source / Wii U and PS3:** built `LinearMath`, `BulletCollision`, and `BulletDynamics` static archives from pinned upstream source; tracked CMake consumers linked ELF32 big-endian Wii U and ELF64 big-endian PS3 executables. PS3 needs a compatibility `memory.h` shim mapping the unavailable header to `<string.h>` during both library and consumer compilation; the tracked test shim is not yet an installed package patch. Neither executable was run on target hardware.
- **Bullet 2.88 / devkitPro Switch portlibs:** `tests/portlib-probes/run-consumer-probe.sh switch-bullet` compiled a headless C++17 `btDiscreteDynamicsWorld` consumer and relocatably linked it with the installed Bullet Dynamics, Collision, and LinearMath archives using `aarch64-none-elf-g++`. This is SDK package consumer evidence only; it does not establish Proteus integration, runtime correctness, or hardware support.
- **PS3 portlibs:** no Box2D, Bullet, Jolt, or ODE library is installed in the inspected PS3 prefixes; Box2D was therefore built from pinned upstream source.
- **EnTT v3.14.0:** pinned tag resolves to `4a2d1a8541228a90e02a873dba6a980506c42c03` (MIT). A registry consumer with `Position` and an explicit parent component compiled and linked as Wii U ELF32 big-endian PowerPC and PS3 ELF64 big-endian PPU using the Proteus toolchains. Neither target executable was run.
- **Flecs v4.2.0:** pinned tag resolves to `6566d4b7bdc597d0b74d5e0a4104d4ae6ac49402` (MIT). Its C99 amalgamation and C++17 consumer build and run on Linux. Wii U compilation fails because the upstream OS implementation includes unavailable `execinfo.h`; no upstream source workaround was applied. Flecs remains unverified on PS3.
- **ECS decision:** EnTT is the stronger current candidate for a minimal optional prototype because its C++17 consumer links on both priority consoles. This is not an Engine selection: runtime semantics, binary size, memory use, and scene serialization behavior need measurement. No ECS is integrated.
- **Jolt v5.2.0:** pinned commit `a63aa3b8e24cf95f3fab2613f9a3015b164ef62c` (MIT). Wii U compile fails at Jolt's `Unsupported CPU architecture` and `Unknown platform` guards. PS3 setup reaches compilation but upstream adds `-pthread`, which PS3Dev GCC 7.2 rejects. No library built or consumer linked.
- **ReactPhysics3D v0.10.2:** pinned commit `cd958bbc0c6e84a869388cba6613f10cc645b3cb` (zlib). All 88 library objects compiled for Wii U, with ignored-`posix_memalign` and missing-return warnings; the consumer link fails on undefined `posix_memalign`. PS3 compilation fails because the selected PS3 libstdc++ has no `std::to_string`. Neither target executable was produced.
- No physics library has been wired to Engine. See `tests/physics-probes/` for the reproducible profiles.

These are narrow consumer links, not Engine integration or runtime support claims. See `docs/platforms/status.md` and `docs/verification.md` for the wider SDK build evidence.
