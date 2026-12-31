# Proteus documentation map

Start with the [root README](../README.md) for build commands and project
status. The documents below group by what you are trying to do:

## Build and use Proteus

- [Features and evidence](features.md) — user-facing capabilities and limits.
- [Verification record](verification.md) — dated commands, results, and gaps.
- [Dependencies](dependencies.md) — host bundle and target dependency policy.
- [Release/update behavior](releases.md) — versions and update boundaries.
- [Branch and release policy](release-and-branch-policy.md) — temporary
  branches and independent SemVer streams for Toolchain, Engine, and Editor/GUI.
- [Project Library](project-library.md) — project discovery and metadata.
- [Engine-backed projects](../projects/README.md) — bundled sample and Project Manager inventory.
- [CLI feature resolution](cli-feature-resolution.md), [scene validation](cli-scene-validation.md), and [project inspection](cli-project-inspection.md).

## Platforms and runtime

- [Platform status](platforms/status.md), [SDK management](platforms/sdk-management.md),
  and [optional legacy consoles](platforms/optional-consoles.md).
- [Compatibility](compatibility/) — platform feature evidence.
- [Engine components](engine-components.md), [rendering](console-rendering.md),
  [input roadmap](engine-input-roadmap.md), and [media strategy](video-media-strategy.md).
- [File-format dependencies](file-format-dependencies.md).

## Architecture and roadmap

- [Milestones](../MILESTONES.md) — ordered work and alpha gates.
- [Standalone Proteus Toolchain](../proteus-toolchain/README.md) — SDK and platform CMake dispatch.
- [v1.0 roadmap](roadmap-v1.0.md) and [world/UI/debugger roadmap](roadmap/world-ui-debugger.md).
- [Workbench UI](workbench-ui.md), [Editor roadmap](editor-roadmap.md),
  [Node Inspector](ui-node-inspector.md), and [runtime scenes/UI](runtime-scene-ui.md).
- [Installation layout](architecture/install-layout.md),
  [repository boundaries and Engine artifacts](architecture/repository-boundaries-and-engine-artifacts.md),
  [Godot licensing notes](godot-licensing.md), and
  [Companion/Debugger plan](companion-app.md).
- [Codebase, build, install, and documentation audit](audits/codebase-build-docs-2026-12.md) — current findings, verification limits, and recommended next work.
