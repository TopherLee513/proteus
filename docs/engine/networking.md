# Proteus TCP networking

`Proteus::proteus-net` provides a C ABI for a persistent TCP client, listener,
nonblocking accept polling, raw byte transfer, and framed messages. It uses
SDL2_net where available and PSL1GHT `libnet` on PS3. The existing
`proteus_net_connect` helper remains as a deprecated connectivity probe. Linux
uses native POSIX TCP sockets so host tools can bind loopback safely; console
profiles use SDL2_net where available, and PS3 uses PSL1GHT `libnet`.

## Frame format

Version 1 frames have a fixed 16-byte big-endian header followed by a bounded
payload:

| Field | Bytes | Value |
| --- | ---: | --- |
| Magic | 4 | ASCII `PRNT` |
| Protocol version | 2 | `1` |
| Message type | 2 | Application-defined |
| Sequence | 4 | Application-defined sequence number |
| Payload length | 4 | 0 through 1 MiB |

The receiver consumes the complete payload before reporting an output buffer
that is too small, so the next frame stays aligned. Invalid magic, an unknown
version, or an oversized declared length is a protocol error; close that
connection after such an error. Framed reads and writes block. The caller owns
the server loop, retries, thread scheduling, and reconnection policy.

## Current limits

- There is no encryption or cryptographic peer authentication, lobby/discovery service,
  reliability layer beyond TCP, or application-level RPC policy. Do not send
  secrets over an untrusted network. The debug pairing token is sent in
  plaintext and is only a session-matching check; it does not protect the
  connection from interception or impersonation.
- TCP operations can block. SDL_net 2.x has no portable per-socket timeout in
  this API; callers must put work on an appropriate thread and provide
  cancellation at the application layer.
- The current listener binds to all interfaces. Applications must choose
  firewall policy and avoid opening listeners on untrusted networks unless
  they add authentication at the application layer.
- `proteus_net_listen_on(address, port)` can bind to one local address. The
  debug host service uses `127.0.0.1` by default; selecting a LAN address is an
  explicit opt-in. The legacy `proteus_net_listen(port)` keeps its wildcard
  binding behavior. SDL_net cannot bind to a specific address, so that backend
  returns an explicit error for anything except `0.0.0.0`; Linux POSIX and PS3
  libnet support specific IPv4 binds.
- The host loopback test validates framing, sequence/type fields, client/server
  exchange, debug hello/welcome negotiation, and too-small receive buffers. It
  does not establish console availability or compatibility.
- Wii U SDL2_net and PS3 libnet compile/link probes pass. Wii/GameCube have no
  recorded SDL2_net port. None of these target transports has been run on
  hardware.
- PS3 currently accepts numeric IPv4 addresses only. Hostname resolution is
  unavailable in this first libnet adapter. `netInitialize()` starts the
  PSL1GHT network library; a configured network interface and device-side
  connectivity are still prerequisites for actual communication.
- `Proteus::proteus-debug-protocol` currently provides bounded JSON hello and
  welcome messages, protocol version negotiation, platform/build/SDK identity,
  a caller-supplied pairing-token match, bounded log records, and compact frame
  time/draw-call/memory samples. It is built only when both the networking
  transport and JsonCpp are available. The telemetry codecs do not collect
  Engine state themselves. It must not expose the host GUI or an
  arbitrary-command API.
- The target-side debug client can open TCP, send HELLO, validate WELCOME, and
  send log/performance frames. Network initialization is the caller's
  responsibility; connect, handshake receive, and sends can block. The API has
  no timeout, reconnect, background queue, or thread-safety guarantee. The
  host can consume an accepted socket with `proteus_debug_session_accept` and
  receive validated log/performance records with
  `proteus_debug_session_receive`. Accept consumes socket ownership on every
  result; close the returned session before `proteus_net_quit`. There is still
  no listener loop, session scheduler, timeout, reconnect, background queue,
  or thread-safety guarantee.
- A native `proteus-debug-server` example is available when Engine examples
  are enabled. It reads the token from `PROTEUS_DEBUG_TOKEN`, binds to
  `127.0.0.1` by default, handles one peer at a time, prints target identity
  and telemetry, then waits for another peer. `--bind ADDRESS` is an explicit
  opt-in to another interface and prints an unencrypted-transport warning.
  It is a console monitor example, not yet integrated into the Workbench.

Build the Engine with SDL2_net enabled, then run CTest's `network_tcp_framing`
and `debug_protocol_schema` cases on the host. Console cross-builds should only
compile/link the target adapter and debug protocol; actual network
interoperability needs two devices and a recorded test topology.
