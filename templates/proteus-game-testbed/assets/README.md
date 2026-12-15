# Proteus Engine sample assets

This package is copied beside the sample executable and is intended to exercise
the Engine's common target paths on Linux, Wii, Wii U, and PS3.

- `mascot.png` is original Proteus artwork. It is the default SDL2_image load
  and texture upload sample.
- `icon.png` is the refreshed red, charcoal, and ivory Proteus Engine mascot.
  It is used by console launcher exports and shown during the sample startup.
- `brand/proteus-engine-logo.svg` is an editable, original vector wordmark.
- `sound.wav` is a short original synthesized melody. It uses plain PCM so
  SDL2 audio can play it without an MP3 decoder or SDL2_mixer. When present,
  SDL2_mixer is tried first; WAV falls back to SDL2's queued audio API.
- `DejaVuSans.ttf` is provided under the upstream license in
  `DejaVuSans-LICENSE.txt`; it is used by SDL2_ttf when that target is present.
- `model.gltf` is the rendered glTF importer fixture. It embeds triangle
  geometry, references the sibling `mascot.png` as its base-color texture, and
  exercises the default scene, node/mesh/material links, UV accessor, and
  indexed draw path. `.glb` and external-buffer loading are also implemented
  by the Engine importer.
- `model.obj` remains a small fallback rendered by the sample when explicitly
  selected. Its parser only handles positive vertex/UV indices and polygon
  triangulation. `config.json` remains an optional JSON parser fixture.

Optional SDK libraries remain optional. The glTF importer uses pinned cgltf
1.15; its source is fetched into the Engine build's `_deps` folder unless
`PROTEUS_CGLTF_SOURCE_DIR` points at a reviewed local checkout. Cross-compiled
binaries must be run on the target or an appropriate emulator to validate
actual video and audio output.
