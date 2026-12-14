# Proteus v1.0 roadmap

Proteus v1.0 is the first release where the Engine, Toolchain, SDK Manager,
build services, and ProteusSDK project workflow work together as documented
products. The current repository is a development preview, not a v1.0-ready
editor or a universal console engine. Results below distinguish existing
evidence from work that remains.

## Product layers

| Layer | Responsibility | Current evidence |
| --- | --- | --- |
| Proteus Engine | Portable runtime APIs, SDL2 support, optional renderer/port adapters | Linux tests and Wii/Wii U/PS3 compile/link probes; no console device validation |
| Proteus Toolchain | CMake SDK selection, target compiler environment, dependency search roots | Native and real Wii/Wii U/PS3 configure/link probes recorded in verification docs |
| SDK Manager | SDK discovery, validation, setup guidance, devkitPro package operations | Environment discovery tests and GUI/CLI build evidence; SDK install transactions remain incomplete |
| Workbench services | Project configure/build/install, logs, inventory and artifact workflows | Native CMake workflow works; transactional portlib ownership, cancellation, and full source-management parity remain open |
| ProteusSDK | Project browser, `proteus.project`, scenes and editor | Initial metadata bootstrap and Editor screen compile on Linux; scene runtime, viewport, and interactive validation remain incomplete |

## What is verified now

See [verification.md](verification.md) for exact commands and qualifications.
Current recorded checks include native manager and Engine builds/tests,
independent Engine and external CMake consumers, both host GUI renderer builds,
SDK discovery fixtures, and cross compile/link probes for selected Wii, Wii U,
and PS3 SDL2, ImGui, raylib, and Engine adapter targets. Linux fixture tests
exercise PNG/WAV/MP3 loading and JSON/glTF parsing, including malformed input.
The opt-in `godot-cpp` binding compile test is available but was not run.

These records do not establish console rendering, controller/audio behavior,
packaging, emulator behavior, or physical hardware support. GX, GX2, and RSX
native clear adapters compile and link on their selected SDKs; they are not a
complete renderer. The SDL2 geometry layer pixel-tests basic 2D triangles and
a painter-order 3D path on Linux and compile/links on console SDL ports; it has
no depth buffer or hardware validation. SDL2 platform behavior is provided by
each SDK's SDL2 port and needs device testing. The first `proteus.project` Editor shell is now
present; the project browser, scene runtime, and viewport remain incomplete.

## Milestones to v1.0

The existing M0–M10 checklist in [MILESTONES.md](../MILESTONES.md) remains
authoritative for foundation, toolchain, generic builds, portlibs, Workbench,
runtime, graphics, target ImGui, platform expansion, and the two alpha gates.
Do not skip the alpha gate to start Godot-specific integration.

### V1 — Close preview gaps and stabilize contracts

- Resolve any native build/CI regressions and keep the independent manager and
  Engine configurations healthy.
- Finish toolchain identity/fingerprint and target dependency-isolation tests.
- Document exact SDK versions and status per capability, including absent
  SDKs and unavailable dependencies.
- Approve stable Engine C ABI, capability reporting, package exports, and
  command/manifest formats; keep build-only use independent of the Engine.

### V2 — Workbench alpha

- Shared CLI/GUI services for SDK selection, local/Git projects, build
  configuration, configure/build/cancel, logs, artifacts, and reproducible
  provenance.
- Safe recipe discovery and staged portlib installs with ownership, collision
  checks, uninstall/rebuild, ABI isolation, and explicit approvals for scripts.
- Demonstrate arbitrary external CMake project builds without Engine linkage
  and a Linux-to-Wii U project workflow with a linked third-party library.

### V3 — Runtime alpha

- Independently installable Engine packages and documented C ABI.
- Linux reference plus a physical Wii U GX2 vertical slice spanning lifecycle,
  filesystem, timing, memory, threads, input, audio, textured indexed geometry,
  and target-side ImGui.
- Keep SDL2 accelerated rendering preferred where functional and SDL2 software
  rendering as fallback. Implement native GX2 paths where the SDL renderer
  cannot meet the required capabilities.
- Report PS3/RSX separately; no hardware claims without recorded evidence.

### V4 — ProteusSDK project foundation

- Finalize `proteus.project` JSON schema, compatibility policy, path security,
  project-relative assets, and ignore rules.
- Shared project discovery/parser and CLI JSON output, then GUI project browser
  listing valid projects and showing manifest diagnostics.
- Separate project identity/scene data from SDK, compiler, and per-user build
  settings. Support create/open/validate and portable project relocation.
- Add scene document schema and runtime loading for an empty `Node` root.

### V5 — Node/scene vertical slices

- Specify lifecycle, ownership, transforms, coordinate systems, serialization,
  resource references and error handling before stabilizing node APIs.
- Add `Node2D`, `Node3D`, and `Control` roots and hierarchy editing.
- Add texture/sprite and audio resource/node slices, asset import metadata and
  sample projects. Validate Linux first, then Wii U, then PS3 as capability and
  hardware access allow.
- Provide editor hierarchy/inspector, save/reopen, resource previews, and
  undo/redo. Node types remain Proteus-native; Godot interoperability is not
  implied by a similar architecture.

### V6 — v1.0 release candidate

- Pass both Runtime and Workbench alpha gates and the ProteusSDK project/scene
  acceptance checks above.
- Publish separate Runtime, Toolchain/Workbench, and ProteusSDK status pages,
  known limitations, exact toolchain versions, reproducible builds and test
  evidence.
- Verify clean installation and an independent consumer; provide migration
  policy for every public manifest/API change.
- Package only artifacts allowed by their licenses and SDK terms. Mark hardware
  or emulator coverage explicitly; unavailable hardware remains an open
  limitation, not an implicit pass.

### Downstream Godot integration

Godot 4.3 project import, `godot-cpp`, OS/display/audio/input adapters, export
templates, and console packages remain a separate post-alpha initiative. The
existing optional binding compile smoke test is only an ABI/compiler probe.
ProteusSDK v1.0 does not promise arbitrary Godot project loading or Godot
export compatibility.

## Release tracking

Do not mark a milestone complete from a configure alone. Record the command,
tool versions, artifact type and the highest verified stage: detected,
configured, compiled, linked, packaged, emulator-tested, or hardware-tested.
Missing SDKs and hardware are reported as blocked or unverified for that
capability, without blocking unrelated native use.
