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
| 2D physics | [Box2D](https://github.com/erincatto/box2d) | MIT; portable C17 core; focused rigid-body simulation | Prefer the C API to avoid C++ ABI exposure. Validate C17 support on legacy SDK compilers and build a linked collision/step sample. |
| 3D physics | [Bullet](https://github.com/bulletphysics/bullet3) | C++03 baseline, zlib license, established collision and rigid-body features | Large dependency surface; disable demos, OpenCL, Python and optional extras. Verify Wii U/PS3/Xbox compiler compatibility and memory footprint before adopting. |
| 3D physics alternative | [Jolt Physics](https://github.com/jrouwe/JoltPhysics) | C++17, MIT, modern rigid-body and collision system | Modern compiler and SIMD assumptions may exclude legacy PowerPC/RSX targets. Keep it as a desktop/modern-platform option until proven on each target. |
| 3D physics alternative | [ReactPhysics3D](https://github.com/DanielChappuis/reactphysics3d) | C++17; smaller, focused alternative for rigid bodies | Compare feature set, allocator/alignment requirements and compiler behavior against Bullet and Jolt; do not enable globally before probes. |
| ECS | [EnTT](https://github.com/skypjack/entt) | MIT, header-only and minimal build integration | Current upstream is C++20; project requires C++17 target runtime. Check pinned older C++17-compatible releases or reject if that means maintaining a fork. |
| ECS | [Flecs](https://github.com/SanderMertens/flecs) | MIT; C99 core and optional C++17 API; relationships and queries | C API may fit older console compilers; trim addons and validate compiler support and storage overhead. Compare node relationship needs with Proteus-owned scene graph. |

The official Box2D documentation describes a portable C17 library under MIT. Bullet's repository identifies a C++03 baseline and zlib license. Jolt's build source requires C++17, so it is a poor default for older toolchains even if it remains useful on modern targets. Flecs provides a portable C99 core and C++17 API; EnTT's current project requirements need a C++17 compatibility check.

## Staged implementation

1. **Probe matrix:** pin revisions and record licenses; configure/compile/link one headless consumer for Linux, Android, Wii, Wii U, PS3 and nxdk where SDKs are available. Start with Box2D and Flecs, then Bullet. Attempt Jolt and ReactPhysics3D only on profiles whose compiler and architecture prerequisites pass.
2. **Benchmarks and behavior:** add deterministic fixed-step, collision, serialization and allocation probes. Measure binary size and peak memory. Cross-build results do not establish runtime correctness; run host tests and later hardware/emulator checks separately.
3. **Proteus APIs:** define small `Physics2D`/`Physics3D` interfaces and component registration hooks only after probe results. Map external bodies to stable Proteus handles; keep serialization in Proteus code.
4. **Optional recipes:** add selected libraries to `recipes/portlibs.json` with immutable revisions, dependency and feature options, license, platform allowlist, patches and evidence. Fetch/build only when explicitly requested by the portlib workflow; never fetch large dependencies while evaluating the CMake toolchain.
5. **Own code where it is smaller:** retain Proteus-owned scene graph, transform propagation, broad-phase-neutral handles, fixed-step scheduler and serialization. Write narrow math/collision helpers only where requirements are clear and testable; do not recreate a full rigid-body solver merely to avoid a viable dependency.

## Current evidence

- **Box2D 2.4.1 / devkitPro PowerPC portlibs:** `tests/portlib-probes/run-consumer-probe.sh ppc-box2d` compiled a small C++17 consumer against the installed `ppc` headers and relocatably linked it with `libbox2d.a` using `powerpc-eabi-g++`. This is compile/link evidence for the installed PowerPC port, not a source rebuild, final executable, or hardware test.
- **Bullet 2.88 / devkitPro Switch portlibs:** `tests/portlib-probes/run-consumer-probe.sh switch-bullet` compiled a headless C++17 `btDiscreteDynamicsWorld` consumer and relocatably linked it with the installed Bullet Dynamics, Collision, and LinearMath archives using `aarch64-none-elf-g++`. This is SDK package consumer evidence only; it does not establish Proteus integration, runtime correctness, or hardware support.
- **Wii U, PS3, original Xbox:** this SDK inventory did not expose these candidates in their active target prefixes. No source fetch/build was performed; network fetches are currently unavailable in this environment.
- **Flecs, EnTT, Jolt, ReactPhysics3D:** not yet compiled. No ECS has been selected, and no physics library has been wired into Engine.

These are narrow consumer link probes, not full Proteus preset builds or runtime support claims. See `docs/platforms/status.md` and `docs/verification.md` for the wider SDK build evidence.
