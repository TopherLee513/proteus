# Proteus Companion and Debugger

## Purpose and status

Proteus Companion is a console-side diagnostics application, separate from a
Proteus game. The first Wii project now displays a red read-only diagnostics
screen with system/build metadata, a DHCP/IP/network/MAC summary, and an
explicit disconnected SDK session status. Its standalone CMake build emits a
Wii ELF and packages `boot.dol`. The next connection flow is desktop initiated:
the user chooses **Connect Companion**, enters the console IP, then the
Workbench requests diagnostics and displays the session state. Remote file
installation, process control, and live scene editing remain later features
and require a separate explicit design and user action.

The Engine now has a v2 bounded JSON protocol with a server-generated nonce,
HMAC-SHA256 client proof, server-authenticated acceptance, and HMAC-protected
log/performance frames.
The local pairing token is not serialized. Linux schema, RFC 4231 HMAC, and
loopback handshake/telemetry tests pass. Wii, Wii U, and PS3 protocol archives
compile/link against their current network backends. No console session or
hardware behavior has been tested. The transport does not encrypt telemetry;
logs and metrics remain readable to a network observer. The desktop viewer and
console client applications are missing, telemetry collection is not wired up,
and protocol timeouts/redaction remain open work. A per-session limit of 120
telemetry messages per second is enforced; excess traffic closes the session.
Current Wii WPAD and Wii U
VPAD adapters read input data, but they do not grant general Bluetooth access
to the companion application.

## Target order

1. **Wii:** a small libogc homebrew executable using its existing network
   adapter and filesystem support. The first red diagnostics screen and DOL
   package now compile/link; emulator and physical behavior remain unverified.
   Next add bounded logs, counters, manual crash-report export to SD/USB, and
   the authenticated connection endpoint. Keep UI and memory use bounded.
2. **Desktop Linux reference host:** shared protocol library, a Workbench
   **Connect Companion** action that accepts the Wii IP, session recorder, log
   viewer, and a local simulator for protocol and disconnect tests.
3. **Wii U:** a WUT executable with TV and GamePad presentation, network
   session, and the same diagnostics schema. Write reports to an app-owned SD
   directory when mounted, with a clear fallback and storage error.
4. **Other platforms:** add a target adapter only after the platform's network,
   storage, process identity, and package lifecycle are established.

The console applications are separate CMake projects that link only the
target-safe Proteus runtime/service libraries. They must not link the desktop
GUI, Git, package managers, or host dependencies.

### Desktop protocol simulator

The host Engine examples now include `proteus-debug-simulator`. It connects to
`proteus-debug-server`, performs the v2 authenticated handshake, and sends one
synthetic log record and performance sample. Build with
`PROTEUS_ENGINE_BUILD_EXAMPLES=ON`, then run the server and simulator in
separate terminals:

```sh
export PROTEUS_DEBUG_TOKEN='a-local-test-secret-of-at-least-16-bytes'
proteus-debug-server --port 44772
proteus-debug-simulator 127.0.0.1 44772
```

The server binds to loopback by default. The simulator is a protocol fixture,
not the Workbench viewer or a console companion app. It sends synthetic values
and does not read project files or collect runtime metrics.

## Protocol and safety boundary

Keep the explicit version/build/platform handshake and HMAC challenge exchange.
The server uses the operating system RNG on the Linux host, Windows, and the
BSD-family builds currently handled in source; unsupported server platforms
fail closed instead of substituting a timestamp or weak PRNG. Use a fresh
per-session pairing secret, bind the desktop listener to loopback by default,
and require interface selection before accepting remote devices. The HMACs
authenticate the peers and telemetry but do not encrypt it. Apply message-size
and rate limits (currently 120 telemetry frames per second per session),
timeout behavior, and close cleanly on malformed input before
opening the service to a LAN. Do not accept arbitrary shell commands or execute
transferred content.

Initial messages should be limited to `hello`, `heartbeat`, `log_batch`,
`metric_sample`, `capability_report`, and `session_end`. The protocol should
carry monotonic timestamps, severity, category, sequence number, and bounded
UTF-8 text. Keep stable storage outside the wire format and redact configured
secrets before sending. Add compatibility tests for old/new protocol versions,
partial reads, disconnects, oversized messages, and invalid encodings.

Later file transfer should use a separate permission, a manifest with size and
digest, a temporary receive directory, and explicit confirmation before a
file is installed or launched. Do not turn the diagnostics port into a remote
shell or implicit deployment service.

## Logging and crash reports

Provide a target logging facade with bounded in-memory buffering and levels
(`trace`, `debug`, `info`, `warning`, `error`, `fatal`). Each record includes a
monotonic time, subsystem, and optional source location. Flush in batches to
the network so logging does not block render/audio threads. If disconnected,
retain a bounded ring and write to persistent storage only when explicitly
configured and available.

Use an app-owned data directory, not a guessed global path. Linux should use
the user data directory and a per-project/per-device subdirectory. Wii and Wii
U should resolve removable storage at runtime and expose the resolved path to
the UI; never assume SD is mounted or writable. Rotate logs by size and count,
preserve a small number of crash bundles, and provide a manual export action.
Console crash information may be limited to the last application log and
available register/stack metadata; do not claim a full crash dump unless the
SDK/runtime actually captures one. A crash handler must avoid allocation,
locks, network operations, and unsafe filesystem calls in a fatal context.

Each report should contain a schema version, Proteus build ID, platform/SDK
identity when available, application/project ID, recent bounded log tail,
last known scene/node, and selected counters. Do not include credentials or
user files by default. Let users inspect and delete local reports before
uploading them to the Workbench.

## Runtime instrumentation

Start with low-cost optional counters: frame duration and rolling min/mean/max,
present interval, CPU frame time, allocated/peak bytes where the runtime can
measure them, active scene/node counts, resource-cache counts, audio queue
depth, input-device connection/capability changes, and renderer error counts.
Every metric declares units, sample interval, and support status. Sampling is
disabled or reduced by default on constrained consoles. GPU timing, SPU/GX/GX2
hardware counters, and detailed memory maps are platform-specific follow-up
work, not fields to fake in the common schema.

## Bluetooth and controller boundary

The Wii and Wii U companion app should initially use the console SDK's normal
controller services (WPAD/PAD on Wii; VPAD/KPAD on Wii U). Those services expose
supported controller input, including motion data where the API reports it;
they are not a general Bluetooth host API for arbitrary devices. Wii libogc
includes a Bluetooth stack tailored to WPAD. General HID pairing, protocol
access, and coexistence with the console's system services need a separate
platform investigation and hardware validation. Do not promise that an app can
pair arbitrary phones, headsets, or controllers through the internal radio.

The companion's first Bluetooth goal is therefore capability reporting for
SDK-managed controllers, not direct radio management. A future custom Bluetooth
transport would need an isolated experiment, device allow-list, clear user
consent, reconnection tests, and a documented recovery path. Do not interfere
with system pairing or Wiimote/GamePad operation.

## Milestones

- **C0 — protocol fixture:** preserve the versioned schema codec and tests,
  remove plaintext token exposure with challenge/response HMAC and authenticated
  telemetry, then add redaction, rate/timeout handling, disconnect tests, and a
  simulator.
- **C1 — desktop viewer:** add a Workbench **Connect Companion** action with a
  console IP field, then a connection/session panel, log stream,
  capability table, metrics chart, recording, export, and clear disconnect
  state. Use the existing process/network service layer rather than a second
  unrelated socket implementation.
- **C2 — Wii target:** compile/link a minimal libogc diagnostic app; record
  storage path and network availability; test local simulator connection,
  reconnect, ring-buffer flush, and SD/USB report export on hardware.
- **C3 — Wii U target:** compile/link WUT app, report TV/GamePad and input
  capabilities, provide GamePad controls, and validate network/storage and
  suspend/resume on hardware.
- **C4 — runtime hooks:** add optional Engine instrumentation and a debug
  connection setting; test that disabling diagnostics has no network or
  allocation overhead in normal builds.
- **C5 — controlled deployment:** design manifest-verified file transfer and
  explicit installation workflows independently for each platform.

For every target, report configured, compiled, linked, packaged, emulator-
tested, and hardware-tested separately. Start with Linux protocol tests, then
Wii and Wii U compile/link, then physical network and storage checks. No
console SDK should be required to configure the desktop Workbench.

## Current evidence and upstream references

- Proteus's current input state and limits are documented in
  [the input roadmap](engine-input-roadmap.md).
- Existing generic network code and debug-server sample are listed in
  [platform status](platforms/status.md). The v2 protocol authenticates session
  setup and telemetry but does not encrypt data and is not a full debugger UI.
- libogc exposes its Wiimote interface through WPAD and includes its Wii-use
  implementation: [devkitPro libogc WPAD header](https://github.com/devkitPro/libogc/blob/master/gc/wiiuse/wpad.h).
- WUT documents Wii U Wiimote/extension status in
  [KPAD](https://github.com/devkitPro/wut/blob/master/include/padscore/kpad.h)
  and GamePad input in
  [VPAD](https://github.com/devkitPro/wut/blob/master/include/vpad/input.h).

These headers establish available API surfaces, not successful application
behavior on hardware. Proteus's current Wii input adapter samples remote and
extension state, but no gesture classifier or dedicated Nunchuk acceleration
fields are exposed. A later motion-input slice should preserve raw samples and
provide opt-in, timestamped gesture recognition (shake, swing, tilt, pointer
flick) with per-device thresholds and false-positive tests.
