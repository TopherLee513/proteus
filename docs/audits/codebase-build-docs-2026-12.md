# Codebase, build, install, and documentation audit

**Reviewed:** 2026-12-30
**Scope:** current checkout, including its pre-existing working-tree changes. This is a static architecture/build/install/docs review plus the limited verification listed below. It is not a line-by-line correctness or security certification.

## Executive assessment

Proteus has a substantial native Workbench, a separately configurable Engine, an explicit platform registry and dispatcher, SDK-specific adapters, installable CMake packages, and extensive dated compile/link evidence. The repository generally keeps host and target dependencies distinct and is careful to distinguish compile/link evidence from target execution.

The main gap is release readiness rather than absence of implementation. The source and docs describe many ambitious subsystems, but the authoritative M0–M10 acceptance gates still contain unchecked work. In particular, the current evidence does not establish the dual Runtime/Workbench alpha gate: real Wii U hardware validation, full Workbench CLI/GUI parity, transactional package behavior end to end, and the required independent external-project workflow are not all demonstrated together. The current version is still labeled a development preview.

## Audit coverage

- Read the root build and presets, Workbench CMake, Engine install/export sections, toolchain dispatcher/install script, dependency setup entry points, Linux workflow, documentation map, platform status, and recent verification entries.
- Reviewed current working-tree diffs in the Manager, SDL2 discovery, toolchain overlay/PS3 adapter, Engine, and their focused test files. These changes were already present and were preserved.
- Scanned local Markdown links in `README.md`, `docs/**/*.md`, `MILESTONES.md`, and `PLANS.md`; fixed three broken relative links in the documentation map and roadmap.
- Checked `git diff --check`; it reported no whitespace errors.
- Reconfigured `build/proteus-cli` successfully during an incremental `cmake --build build/proteus-cli --parallel 2` invocation. The build began recompiling the CLI but did not complete in this audit session; no fresh build or test pass is claimed from that run. The earlier configure attempt was interrupted without output and is not evidence.

## Findings

### Release gates and evidence

1. **Alpha gates remain open.** `MILESTONES.md` is the right source of truth and records broad progress, but it still has unchecked M0/M1 foundation tasks as well as open M2–M10 requirements. The many later M11+ implementation slices do not satisfy or replace those gates. Keep gate status explicit and avoid treating feature count as alpha readiness.
2. **Evidence is strong but fragmented.** `docs/verification.md` has detailed, dated results, including the new PS3 SDL2 provider evidence. Platform status and feature summaries duplicate some of that information, making drift likely. Each summary should point to a canonical evidence entry and retain only the current capability statement.
3. **Compile/link dominates console evidence.** The docs correctly label many console slices as compile/link only. Alpha acceptance still needs a repeatable hardware evidence bundle for Wii U (and the specified Linux workflow), recording SDK/tool versions, exact commands, artifact hashes, launch outcome, and observed capabilities. Missing hardware must remain a blocked gate.
4. **CI gives limited pre-merge feedback.** The Linux workflow was changed to run for pull requests targeting `dev` or `main`, including updates before merge. Its current job still performs a full host build, both GUI renderer builds, and the Engine consumer check, so consider splitting quick validation from slower jobs if queue time becomes a problem. This trigger change is recorded in the working tree after the audit; it has not yet been exercised by a GitHub Actions run.

### Build and dependency management

5. **The build graph has two real projects but some coupling remains at the Manager layer.** Root CMake builds the native Manager; Engine is built as a separate project through Workbench services and is also installed as source/data with the Manager. This is documented, but the native Manager configure invokes the pinned native dependency setup. Make the exact first-configure network/offline behavior and the distinction between build-only consumers, Manager dependencies, and Engine dependencies prominent and consistent.
6. **Fresh-build reproducibility is not yet proven for the default path.** Existing records explain unavailable network fetches and successful runs using prepared dependency prefixes or disabled optional features. Add a clean, network-disabled fixture that uses only pinned local sources, and separately test the documented online bootstrap. Record the dependency lock inputs and resulting compiler/tool versions.
7. **Preset/configuration identity needs a single documented contract.** Root presets use source-tree `build/` paths and `$HOME/.local` for host installation; target installs default to a workspace prefix. Engine presets have their own directory and identity rules. Document a concise matrix of source/build/install/workspace locations and explicitly state which cache variables require a new binary directory. Keep machine paths in ignored `CMakeUserPresets.json`.
8. **Cross-toolchain and package isolation are well represented but need broader consumer proof.** The dispatcher is explicit and records platform/profile context; portlib discovery and SDL2 provider selection now have focused tests. Continue testing emitted pkg-config paths, SDK-vs-overlay selection for each supported provider, relocatable installed packages, and target-only dependency resolution with a minimal independent consumer. A compiler identity or archive link is not runtime support.
9. **The Manager install bundles broad source trees.** `manager/CMakeLists.txt` installs Engine, tests, dependencies, recipes, templates, schemas, and toolchain files under `share/proteus`. This supports relocatable application workflows, but increases package size and couples runtime data layout to the source tree. Measure the installed footprint and consider a curated runtime data manifest with explicit exclusions and integrity/version metadata.
10. **Transactional portlib claims should stay bounded by implementation evidence.** The docs describe stage/promote/ownership/uninstall behavior, while broader recipe fetching, patch orchestration, rollback, and conflict handling remain incomplete in the roadmap. Keep user-facing labels tied to the implemented subcommand and tested failure modes; do not imply that all catalog recipes are reproducibly buildable.

### Codebase and architecture

11. **Scope has expanded beyond the original ordered plan.** The repository includes substantial scene/editor, media, physics, debug, and console renderer work while core generic Workbench services and M3 portlib completion remain incomplete. This creates maintenance and validation load. Prioritize one complete vertical slice through import → plan → configure → build → install → independent consume, then freeze adjacent feature expansion until its evidence is repeatable.
12. **The host GUI is a large integration surface.** Some reusable helpers have been extracted, but the GUI frame/panel implementation remains concentrated in `manager/gui/main.cpp` per the verification log. Continue extracting service-backed panels and keep UI calls off the build/process thread; add interaction coverage for the shipped critical workflows rather than only compile checks.
13. **Target graphics/runtime interfaces need capability-by-capability status.** The Engine has broad headers and backend adapters, but many are experimental compile/link paths. Keep exported capabilities conservative and distinguish implemented API surface, linked backend, runtime-tested behavior, emulator-tested behavior, and hardware-tested behavior in generated diagnostics and docs.
14. **Security-sensitive process boundaries deserve an explicit audit pass.** The supplied project rules require argv-based launches, credential redaction, explicit approval for imported build scripts, and no claims of sandboxing. This documentation audit did not validate every process launch, log path, or recipe execution branch. Before alpha, trace those boundaries end to end and add tests for hostile paths/arguments, cancellation, exit propagation, and secret redaction.
15. **The public API/package stability story is incomplete.** CMake exports and a C ABI exist, but the repository remains a preview and includes many evolving optional APIs. Identify supported headers/targets, ABI/version policy, ownership/thread rules, and deprecation policy before publishing an alpha package contract.

## Suggested documentation changes

- Keep `MILESTONES.md` authoritative for completion and blocked gates; link each checked gate to the smallest relevant verification section.
- Keep `docs/verification.md` as the evidence ledger. Add exact configure/build/install/consumer commands and SDK/dependency fingerprints to new entries, and mark incomplete runs as incomplete.
- Keep `docs/platforms/status.md` and `docs/features.md` concise: present state, evidence date/link, and the next missing validation stage.
- Publish a build/install matrix in `README.md` or `docs/dependencies.md` for Manager, Engine, target projects, native dependency bootstrap, offline mode, and install destinations.
- Add `docs/alpha-readiness.md` with a checklist mapped directly to M10 and owner/evidence links; update it only from verified evidence.
- Add a process/security boundary document covering imported source trust, argv execution, approval gates, credential handling, logs, cancellation, and package ownership.

## Recommended next steps

1. Complete the interrupted native CLI build and run the focused changed tests, then the full native Manager and Engine suites. Preserve failures and skipped tests as distinct outcomes.
2. Verify both host GUI renderer configurations and run the installed GUI/CLI in a clean temporary prefix. Configure, install, and build the independent Engine consumer from that prefix.
3. Close or explicitly defer the highest-priority M1/M2 gaps: SDK/sysroot isolation and a generic project pipeline with process cancellation, structured results, and independent CMake consumer validation.
4. Turn one portlib into a fully evidenced Linux vertical slice, including lock input, staged promotion, collision refusal, uninstall, and independent linked consumer; then repeat the same workflow for Wii U only when the SDK is available.
5. Run PR CI before merge, with native CLI tests always required and GUI renderer jobs either required or clearly labeled optional by dependency availability.
6. Schedule the Wii U physical-device validation and retain PS3 as the next console priority. If a device is unavailable, record the alpha gate as blocked.
7. Reduce the documentation duplication and update current-state summaries after each evidence run. Do not mark M0–M10 complete based on later Editor or renderer feature work.

## Audit limitations

No new hardware/emulator test was run. The current incremental native build did not finish in this session, so this audit does not establish fresh compilation, CTest, GUI, installation, or independent consumer results. No SDK installer, remote mutation, or imported project recipe was executed. The pre-existing working-tree edits were not reverted or committed.
