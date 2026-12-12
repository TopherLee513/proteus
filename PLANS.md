# Proteus roadmap

Proteus has two release deliverables, the native Workbench and the portable runtime. The standalone toolchain supports both and can build external CMake projects without linking the runtime.

| Component | Source | Current scope |
| --- | --- | --- |
| Workbench | `manager/` | Shared host services, CLI, and Dear ImGui GUI with SDL2. SDK profiles, source acquisition, CMake jobs, logs, and install inventory. |
| Toolchain | `proteus-toolchain/` | Platform selection, vendor toolchain discovery or overrides, managed target prefixes, and dependency find modules. |
| Runtime | `engine/` | C ABI core, SDL2 and companion libraries where available, raylib integration, and optional silent FFmpeg video. |
| Host dependencies | `host-deps/` | Shared native prefix for build dependencies. Console builds use target SDKs and portlibs. |

Follow [MILESTONES.md](MILESTONES.md) in order. First close the foundation and toolchain verification gaps, then improve project orchestration and portlib ownership. The Workbench alpha requires reproducible Linux and Wii U build workflows. The runtime alpha requires a Linux reference and a physical Wii U sample, including the GX2 vertical slice. PS3 is the next priority console. Godot integration follows both alpha gates in a separate downstream project.

Use [verification.md](docs/verification.md) for recorded results and [platform status](docs/platforms/status.md) for current support. [AGENTS.md](AGENTS.md) defines engineering constraints and acceptance criteria.
