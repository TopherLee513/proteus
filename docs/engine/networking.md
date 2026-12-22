# Proteus TCP networking

`Proteus::proteus-net` provides a C ABI for a persistent TCP client, listener,
nonblocking accept polling, raw byte transfer, and framed messages. It uses
SDL2_net where available, libogc/lwIP on Wii, and PSL1GHT `libnet` on PS3. The existing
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

- The debug protocol authenticates both peers with a nonce challenge and
  HMAC-SHA256, then authenticates telemetry frames. Pairing secrets are not
  serialized. TCP content is still unencrypted, so log/metric text is visible
  to network observers. There is no general transport encryption, lobby or
  discovery service, reliability layer beyond TCP, or application RPC policy.
- TCP operations can block. SDL_net 2.x has no portable per-socket timeout in
  this API; callers must put work on an appropriate thread and provide
  cancellation at the application layer.
- The low-level listener can bind to all interfaces. The debug server binds to
  loopback by default and requires explicit `--bind` to listen elsewhere.
- `proteus_net_listen_on(address, port)` can bind to one local address. The
  debug host service uses `127.0.0.1` by default; selecting a LAN address is an
  explicit opt-in. The legacy `proteus_net_listen(port)` keeps its wildcard
  binding behavior. SDL_net cannot bind to a specific address, so that backend
  returns an explicit error for anything except `0.0.0.0`; Linux POSIX and PS3
  libnet support specific IPv4 binds.
- The host loopback test validates framing, sequence/type fields, client/server
  exchange, debug hello/welcome negotiation, and too-small receive buffers. It
  does not establish console availability or compatibility.
- Wii libogc/lwIP, Wii U SDL2_net, and PS3 libnet compile/link evidence exists.
  None of these target transports has been run on hardware.
- PS3 currently accepts numeric IPv4 addresses only. Hostname resolution is
  unavailable in this first libnet adapter. `netInitialize()` starts the
  PSL1GHT network library; a configured network interface and device-side
  connectivity are still prerequisites for actual communication.
- `Proteus::proteus-debug-protocol` provides protocol v2 bounded JSON identity,
  welcome, log, and performance messages; a challenge-response handshake;
  authenticated welcome and telemetry frames; and platform/build/SDK identity.
  It is built only when both networking and JsonCpp are available. The codecs
  do not collect Engine state themselves. It must not expose the host GUI or an
  arbitrary-command API.
- The target-side debug client can open TCP, send HELLO, prove possession of
  the pairing secret against a host nonce, verify the accepted WELCOME, and
  send authenticated log/performance frames. Network initialization is the caller's
  responsibility; connect, handshake receive, and sends can block. The API has
  no timeout, reconnect, background queue, or thread-safety guarantee. The
  host can consume an accepted socket with `proteus_debug_session_accept` and
  receive validated log/performance records with
  `proteus_debug_session_receive`. Linux loopback tests cover the challenge,
  authenticated acceptance, telemetry, and wrong-secret refusal. Accept
  consumes socket ownership on every
  result; close the returned session before `proteus_net_quit`. There is still
  no listener loop, session scheduler, timeout, reconnect, background queue,
  or thread-safety guarantee.
- A native `proteus-debug-server` example is available when Engine examples
  are enabled. It reads the token from `PROTEUS_DEBUG_TOKEN`, binds to
  `127.0.0.1` by default, handles one peer at a time, prints target identity
  and telemetry, then waits for another peer. `--bind ADDRESS` is an explicit
  opt-in to another interface and prints an unencrypted-transport warning.
  The installable `proteus-debug-simulator` sends one synthetic log and
  performance sample and is useful for a two-process loopback check. These
  are console fixtures, not yet integrated into the Workbench.

Build the Engine with SDL2_net enabled, then run CTest's `network_tcp_framing`
and `debug_protocol_schema` cases on the host. Console cross-builds should only
compile/link the target adapter and debug protocol; actual network
interoperability needs two devices and a recorded test topology.
