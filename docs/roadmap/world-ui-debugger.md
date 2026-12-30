# Engine UI, world rendering, and remote debugging roadmap

This roadmap extends the Engine and Workbench milestones. It records planned
work separately from the existing compile/link evidence in
[`ui-node-inspector.md`](../ui-node-inspector.md) and
[`platforms/status.md`](../platforms/status.md).

## NodeUI packaging and Project Manager feature table

`proteus-ui-*` are optional, in-tree Engine modules exported by the Engine's
CMake package. They are not third-party portlibs and must not be inserted into
the community recipe catalog as though they were independent upstream
libraries. The Engine build should install each applicable target, headers,
feature metadata, and dependency edges. A project links only the UI backend it
uses. Missing platform implementations must show `unavailable`, not a fake
installed portlib.

The Editor Build Settings now shows the first Project Feature Status table for
NodeUI, input, image, font, audio, video, glTF, 2D/3D physics, and Wii U GamePad
output. It derives four
values per feature:

| Field | Source of truth |
| --- | --- |
| Required | Project manifest plus a scan of loaded scene node types and resources |
| Linked | The selected platform target is named inside a root `target_link_libraries(...)` command |
| Verified | A successful project build in the current Editor session for the selected SDK profile and saved scene |
| Status | Explicit state such as available, missing, unsupported, stale, or unverified |

Start with `proteus-ui`, `proteus-audio`, `proteus-image`, `proteus-font`,
`proteus-video`, `proteus-gltf`, `proteus-network`, `proteus-physics2d`, and
`proteus-physics3d`. A dependency declaration alone is not a verification
receipt. Display the reason and the relevant target/portlib when a feature is
missing. The table must stay read-only until the user chooses a build or
install action.

The initial UI backend mapping is SDL2 for Linux/Android and eligible SDL2
ports, GX for GameCube/Wii, GX2 for Wii U, RSX for PS3, and NXDK's SDL2 path
for original Xbox where the target build resolves it. Xbox 360 remains
unavailable until a reproducible SDK/backend build exists. Every mapping is
conditional on its required packages and compiler profile. The first table
version is conservative: it marks Verified only after a successful project
build, and a false Linked value means no root `target_link_libraries(...)`
command names the selected target. Comments and unrelated message text do not
count as links. It does not inspect subdirectory CMake files or
external edits made after the build, and Verified remains compile/link
evidence, not runtime evidence. Persisted, fingerprinted build receipts and a
complete CMake target graph are the next improvements.

`WiiUGamePadViewport` has a separate feature row. Wii U scenes requiring it
currently show the output feature as unlinked because the native DRC display
backend is not implemented. Exports for other platforms ignore that
Wii U-specific requirement.

Interactive UI nodes also resolve an input adapter target. This detects a
missing platform library independently from the renderer, but linked status is
not proof of controller runtime behavior. Xbox 360 currently has no mapped
input adapter target.

## 3D world and environment rendering

Implement in vertical slices against `Proteus::gfx`, retaining explicit
backend capability checks:

1. **Environment resource:** serializable clear color, ambient color/intensity,
   one directional light, fog mode/color/range, and an optional sky source.
   Begin with clear color, ambient/directional lighting, and linear fog that
   can be represented by each backend. Report ignored fields explicitly.
2. **Sky:** add a `Sky`/environment background resource and a procedural
   gradient first. Add a cubemap only where texture upload and sampling are
   verified. GX fixed-function gets a bounded color/texture implementation;
   GX2 and RSX use their native shader paths. No general-purpose GLSL promise.
3. **Terrain:** begin with a CPU-generated indexed heightfield mesh, bounded
   grid resolution, normal generation, UVs, and collision mesh export to the
   optional physics adapter. Add chunking, frustum culling, and LOD after
   baseline geometry and memory measurements on Wii-class hardware.
4. **Water:** first provide a material with base color, alpha, and a static
   scrolling UV option. Animated waves and reflection/refraction are later
   capabilities and require per-backend shader support. Do not silently map an
   unsupported shader to a different visual result.
5. **Default environments:** ship small, permissively licensed sample
   environments and material presets only after asset license and target
   memory review. Keep sample defaults opt-in for projects.

Acceptance requires deterministic host geometry tests, backend compile/link
probes, target captures or emulator screenshots where available, and documented
resolution/mesh memory limits. Compile/link status is separate from rendered
output.

## Proteus Debugger and debug protocol

The target-side `proteus-debugger` companion should use the Proteus Engine and
remain optional. The host SDK Manager/Editor owns the connection UI and
telemetry viewer. Initial scope is logs, target/build identity, scene tree,
frame time, draw calls, memory counters, input state, and optional screenshots.
Remote file install, arbitrary command execution, and code injection are out
of scope for the first protocol version.

Use a versioned length-prefixed protocol over TCP for the first transports,
with JSON control messages and bounded binary payloads for images or bulk
data. Keep transport behind an adapter so platforms without a usable TCP stack
can report the feature unavailable or later use a supported platform channel.
The target can connect outbound to the host's displayed IP/port to avoid
requiring inbound listener setup on consoles; manual IP and port entry remains
available in the Editor. Require an explicit per-session pairing token and
show the connected target identity before streaming. The host should bind to
loopback by default and require a user action to listen on the LAN.

Protocol milestones:

- **D0 (partial):** the in-tree `proteus-debug-protocol` library has bounded
  JSON identity/WELCOME codecs, strict message validation, version-range
  negotiation, HMAC-SHA256 nonce challenge authentication, authenticated
  welcome and telemetry frames, log-record codecs, and a compact frame/memory
  sample codec. RFC 4231, schema, and framed TCP loopback tests pass on Linux.
  Wii, Wii U, and PS3 compile/link probes pass. Traffic remains unencrypted;
  disconnect and timeout handling remain open.
- **D1 (partial):** target TCP client and host accepted-session APIs negotiate
  HELLO/CHALLENGE/AUTH/WELCOME and exchange authenticated log/performance
  frames. Linux loopback covers acceptance and wrong-secret refusal; Wii,
  Wii U, and PS3 compile/link probes pass. A native single-peer console monitor
  binds to loopback by default.
  Workbench integration, listener scheduling, timeouts, and reconnect remain
  open.
- **D2:** UI status, scene tree snapshot, live frame timing and memory counters;
  console SDK transports added only after TCP/API probes. The current log and
  performance structures are codecs only; they are not sampled or streamed by
  an Engine service yet.
- **D3:** optional frame capture and resource summaries, explicit session
  recording, and reconnect behavior.
- **D4:** GameCube/Wii, Wii U, PS3, original Xbox, and Xbox 360 adapters, each
  with its own network availability and runtime evidence. Do not claim a
  platform from the common protocol alone.

The UI should expose address, port, pairing state, target profile, SDK/build
identity, latency, and stale-data state. Telemetry access must not imply that
the host can install or modify software on the target.

## Agent-friendly CLI and Editor automation

Build on the shared Workbench services rather than exposing GUI internals.
Add stable `--json` output and documented schemas for project inspection,
scene validation, feature resolution, SDK diagnostics, build planning,
build execution, artifact inventory, and debugger sessions. Each result should
include a stable code, human-readable message, exact command/build receipt,
and paths to logs. Support dry-run and bounded output. A read-only project
inspection command must not configure or execute project build scripts.

Candidate command groups:

```text
proteus project inspect --json
proteus scene validate --project PATH --json
proteus features resolve --project PATH --platform PLATFORM --json
proteus build plan --project PATH --platform PLATFORM --json
proteus debug connect --host ADDRESS --port PORT --json
proteus debug snapshot --session ID --json
```

The read-only `proteus features resolve --project PATH --platform PLATFORM
--json` command calls the same feature resolver as the GUI and reports
required, direct root-CMake linked, verified, target, and status fields. It
always reports `build_verified: false` because the CLI does not yet consume
persisted build receipts. The `proteus scene validate --project PATH --json`
command also uses the shared project and scene validators and returns a
versioned hierarchy summary or structured failure. Native CLI build and CTest
integration for valid and malformed scenes pass. `proteus project inspect`
combines validated project metadata, main-scene summary, and optional feature
rows; its valid and malformed-manifest cases are covered by CTest. SDK
diagnostics, build planning, artifact inventory, and debugger commands remain
planned.

The GUI and CLI should call the same validation and protocol services. Keep
commands versioned and deterministic so local automation and AI agents can
inspect plans and results without scraping ImGui text or launching a build
implicitly.
