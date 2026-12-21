# Console video playback strategy

Proteus should not make `VideoStreamPlayer` depend on one universal FFmpeg
build. Keep demuxing/decoding behind a `VideoDecoder` interface and implement
platform adapters. `VideoStreamPlayer` needs to become an asynchronous state
machine (`open`, `play`, `pause`, `seek`, `stop`, frame/audio queues, errors),
not call a decoder-to-completion function inside the game loop.

## Wii

The Wii has no practical general-purpose H.264 hardware decode path for
homebrew. The realistic options are (a) convert assets on the host to a narrow,
low-resolution format and software-decode it on Wii, or (b) target a format
already used by Wii software such as THP (MJPEG plus audio). Video must be
pre-scaled to the output size; even Wii Linux documentation cautions that
runtime scaling and audio can make playback stutter. A small Wii Mobiclip Player
project demonstrates on-device decoding of Mobiclip and THP and describes a
standalone decoder derived from FFmpeg code, but that project is a format
reference, not a Proteus dependency or proof of our playback performance.

For the first Proteus vertical slice, prefer host-side asset conversion to a
documented codec/container profile. Avoid embedding all of FFmpeg on Wii until
memory, throughput, licensing configuration, and actual console playback are
measured.

## Wii U

There is a Wii U-specific FFmpeg fork that advertises integration with the Wii
U H.264 decoding library, and an experimental Wii U media player uses that
fork. This makes Wii U the best candidate for an FFmpeg-based adapter. Proteus
still needs to pin and review the upstream revision/license, create a portlib
recipe and codec-minimal build, map decoded frames into GX2 textures, and test
audio/video sync and suspend/resume on hardware. The existence of the port does
not mean it is installed in the SDK or already works in Proteus.

## PS3

PS3 media projects demonstrate both software FFmpeg decoding and a claimed
`cellVdec`/SPU-assisted H.264 path. The installed PS3DEV profile does expose
`codec/vdec.h` and `libvdec.a`. Proteus has now compiled and linked a PPU probe
calling `vdecQueryAttr`; this establishes an SDK API link path only, not a
working decoder session, firmware availability, decoded frame delivery, audio
sync, or RSX upload. Next implement an optional VDEC adapter and check legal
runtime requirements, callback/thread behavior, and YUV-to-RSX costs on
hardware. Do not copy GPL-licensed media-player code into Proteus's MIT runtime
without a separate license decision; use external projects as technical
references only.

## Shared asset and runtime design

- Add an Editor import/transcode step that produces separate, platform-tagged
  artifacts; preserve the original source asset and record converter/version.
- Define a conservative Wii profile first (fixed dimensions, fixed frame rate,
  bounded bitrate, a tested codec/container, and separate audio profile).
- Prefer native decode acceleration only where the SDK adapter is verified.
- Decode on a worker where platform threading permits, keep bounded queues, and
  upload YUV/RGB frames using the target renderer's texture path. Never block
  the render/UI loop while waiting on file reads or decode.
- Add per-platform capability reporting for codecs, dimensions, audio formats,
  seeking, and subtitles. Unsupported profiles should fail at import time with
  a useful message.
- Record compiled, linked, emulator-tested, and hardware-tested statuses
  separately. Current Proteus Wii/Wii U/PS3 video status remains unavailable.

## Research references

- [FFmpeg-wiiu](https://github.com/GaryOderNichts/FFmpeg-wiiu) (Wii U H.264
  decoder integration; project describes itself as work in progress)
- [CaféMP](https://github.com/whateveritwas/cafemp) (experimental Wii U player
  using the Wii U FFmpeg configure fork)
- [Wii Mobiclip Player](https://github.com/quatric/wii-mobiclip-player) (Wii
  on-device Mobiclip and THP decoding reference; MIT)
- [Wii Linux video playback notes](https://wiki.wii-linux.org/wiki/Video_Playback)
  (resolution and throughput constraints; Linux behavior is not homebrew API
  evidence)
- [PS3 Movian Next](https://github.com/Cruslan/PS3-Movian-Next) (PS3 media
  pipeline reference; GPL-3.0, not a drop-in Proteus dependency)
