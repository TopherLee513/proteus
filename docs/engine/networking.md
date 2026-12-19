# Proteus TCP networking

`Proteus::proteus-net` provides a C ABI for a persistent TCP client, listener,
nonblocking accept polling, raw byte transfer, and framed messages. It uses
SDL2_net where available and PSL1GHT `libnet` on PS3. The existing
`proteus_net_connect` helper remains as a deprecated connectivity probe.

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

- There is no encryption, peer authentication, lobby/discovery service,
  reliability layer beyond TCP, or application-level RPC policy. Do not send
  secrets over an untrusted network.
- TCP operations can block. SDL_net 2.x has no portable per-socket timeout in
  this API; callers must put work on an appropriate thread and provide
  cancellation at the application layer.
- The current listener binds to all interfaces. Applications must choose
  firewall policy and avoid opening listeners on untrusted networks unless
  they add authentication at the application layer.
- The host loopback test validates framing, sequence/type fields, client/server
  exchange, and too-small receive buffers. It does not establish console
  availability or compatibility.
- Wii U SDL2_net and PS3 libnet compile/link probes pass. Wii/GameCube have no
  recorded SDL2_net port. None of these target transports has been run on
  hardware.
- PS3 currently accepts numeric IPv4 addresses only. Hostname resolution is
  unavailable in this first libnet adapter. `netInitialize()` starts the
  PSL1GHT network library; a configured network interface and device-side
  connectivity are still prerequisites for actual communication.
- The upcoming debug service should use a separate opt-in endpoint and a
  versioned telemetry message set (logs, frame timing, memory, and capabilities).
  It must not expose the host GUI or an unauthenticated arbitrary-command API.

Build the Engine with SDL2_net enabled, then run CTest's `network_tcp_framing`
case on the host. Console cross-builds should only compile/link the target
adapter; actual network interoperability needs two devices and a recorded
test topology.
