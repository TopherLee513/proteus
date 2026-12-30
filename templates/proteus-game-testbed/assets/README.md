# Simple Sample assets

This package is copied beside the sample executable and is intended to exercise
the Engine's common target paths on Linux, Wii, Wii U, and PS3. Source assets
are grouped by purpose: `audio/`, `data/`, `fonts/`, `images/`, and `models/`.
The editable wordmark stays in `brand/`; `icon.png` stays at the root for
launcher conventions.

- `images/mascot.png` is original Proteus artwork. It is the default SDL2_image load
  and texture upload sample.
- `icon.png` is the refreshed red, charcoal, and ivory Proteus Engine mascot.
  It is used by console launcher exports and shown during the sample startup.
- `brand/proteus-engine-logo.svg` is an editable, original vector wordmark.
- `audio/sound.wav` is a short original synthesized melody. It uses plain PCM so
  SDL2 audio can play it without an MP3 decoder or SDL2_mixer. When present,
  SDL2_mixer is tried first; WAV falls back to SDL2's queued audio API.
- `audio/music.wav` is an original, procedurally generated eight-second loop and
  `audio/jump.wav` is an original short game action cue. Both use uncompressed PCM so
  the sample does not require an MP3 decoder.
- `fonts/DejaVuSans.ttf` and `fonts/DejaVuSansMono.ttf` are provided under the upstream
  license in `fonts/DejaVuSans-LICENSE.txt`; they are used by SDL2_ttf when that
  target is present.
- `images/hero-atlas.png` is a 4x4 transparent pixel-art atlas for the platformer
  sample: idle, run, jump, and coin rows. `hero-atlas.json` records the cell
  size and frame timing. The sample renders these regions with SDL2 when the
  target image decoder is available and falls back to primitive graphics
  otherwise. The atlas was generated with OpenAI image generation via Codex;
  it is original sample art, not third-party game artwork.
- `models/model.gltf` is the rendered glTF importer fixture. It embeds triangle
  geometry, references `images/mascot.png` as its base-color texture, and
  exercises the default scene, node/mesh/material links, UV accessor, and
  indexed draw path. `.glb` and external-buffer loading are also implemented
  by the Engine importer.
- `models/model.obj` remains a small fallback rendered by the sample when
  explicitly selected. Its parser only handles positive vertex/UV indices and
  polygon triangulation. `data/config.json` remains an optional JSON fixture.

Optional SDK libraries remain optional. The glTF importer uses pinned cgltf
1.15; its source is fetched into the Engine build's `_deps` folder unless
`PROTEUS_CGLTF_SOURCE_DIR` points at a reviewed local checkout. Cross-compiled
binaries must be run on the target or an appropriate emulator to validate
actual video and audio output.
