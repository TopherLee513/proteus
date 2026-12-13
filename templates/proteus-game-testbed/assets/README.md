# Proteus Engine sample assets

This package is copied beside the sample executable and is intended to exercise
the Engine's common target paths on Linux, Wii, Wii U, and PS3.

- `mascot.png` is original Proteus artwork. It is the default SDL2_image load
  and texture upload sample.
- `brand/proteus-engine-logo.svg` is an editable, original vector wordmark.
- `sound.wav` is a short original synthesized melody. It uses plain PCM so
  SDL2 audio can play it without an MP3 decoder or SDL2_mixer. When present,
  SDL2_mixer is tried first; WAV falls back to SDL2's queued audio API.
- `DejaVuSans.ttf` is provided under the upstream license in
  `DejaVuSans-LICENSE.txt`; it is used by SDL2_ttf when that target is present.
- `config.json` and `model.gltf` are parser fixtures. glTF embeds its triangle
  data and does not require a sidecar file.

Optional SDK libraries remain optional. The package carries all fixture data,
while each target only runs the parsers and render helpers that were compiled
into its Engine install. Cross-compiled binaries must be run on the target or
an appropriate emulator to validate actual video and audio output.
