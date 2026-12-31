# Engine input, sensors, haptics, and device output roadmap

## Current state

The Engine now exposes an initial stable C event ABI in
`engine/include/proteus/input.h`, implemented by the SDL2 bridge. It translates
quit, keyboard, mouse, touch, SDL GameController and raw joystick events;
controller axes are normalized to `[-1, 1]`, and touch events preserve device
and contact IDs. SDL2 2.0.14 or newer also supplies timestamped controller
accelerometer samples in m/s^2 and gyroscope samples in radians/second; their
three axes are carried in `x`, `y`, and `value`. Timestamped samples are
available through the additive `ProteusInputEventV2` API, preserving the v1
event-struct layout. A synthetic SDL event test checks acceleration
translation and timestamp handling; gyro mapping compiles but has no physical
sensor test. The host regression test uses SDL's
virtual joystick to verify the event queue, stable add IDs and axis normalization. SDL key,
GameController button and vertical-axis values map into portable navigation,
accept and cancel actions. `SceneTree` dispatches these actions to enabled UI
buttons, tracks initial/current focus, and activates on accept; mouse and touch
events use the same scene dispatch method. The sample menu uses that path.
This is an initial event/action slice, not a complete input service: there is no gamepad
profile database, sensor state sampler, remapping UI, advanced haptics API, or
controller-speaker routing. `proteus-input` now includes a bounded,
SDL-independent device registry for adapter-reported connections, capability
bits, and player assignment. The registry preserves adapter-defined IDs for the
connected session and reports duplicate IDs, missing devices, and capacity
exhaustion explicitly. `proteus_sdl2_update_device_registry()` applies SDL
joystick/controller add and remove events, ignores duplicate add notifications,
and reports button, axis, sensor, and rumble capabilities when SDL can query
them. `proteus_sdl2_poll_event_with_registry()` applies those updates while
translating one queued event. Native platform adapters still require caller
updates; device names and persistence are not included. Applications can now add SDL
GameController mapping strings or load SDL mapping database files through the
C bridge; the host virtual-device test verifies an added mapping is recognized.
The stable session ID on controller-added events can open a mapped
`SDL_GameController` even if SDL's transient device indices have changed. The
bridge exposes owned handle lifecycle, instance-ID lookup, sensor capability
checks/enabling, and basic rumble capability/output. The host virtual
controller has no motion sensor or rumble output, and the API reports those as
unsupported. No physical controller or console input hardware was tested.

The optional `proteus-controller-lab` sample enumerates devices already present
at startup and follows later hot-plug events. It prints capability bits,
normalized button/axis events, and accelerometer/gyroscope samples. It accepts
an SDL mapping file and sends a brief rumble only after an accept action and a
positive rumble capability query. `--duration-ms` bounds smoke runs (default
15 seconds; `0` runs until quit). This is a diagnostic surface, not a persistent
profile editor or sensor visualizer.

Portable action bindings also have a dependency-free text codec in
`proteus/input.h`. Version 1 uses one binding per line after the header
`PROTEUS_INPUT_PROFILE 1`; each row contains event type, device ID, control,
modifiers, action ID, dead zone in millionths, scale in millionths, and flags
separated by whitespace. This integer representation keeps profiles
locale-independent.
Blank lines and `#` comments are accepted. Decode validates the same bounds as
the action-map evaluator and reports the required output count on a small
buffer. Encode emits a canonical representation and reports the required size
including NUL. Applications remain responsible for file I/O and persistence
locations.
The optional `Proteus::proteus-input-profile-sdl2` adapter composes that codec
with the Engine's SDL2 file service to load and save selected files. It rejects
files over 1 MiB and checks capacity before writing any decoded bindings. Save
uses the file service's direct write operation, so callers should choose a
writable path and provide their own atomic replacement policy when needed.

The independent `Proteus::proteus-input` library now evaluates ordered C
`ProteusInputBinding` arrays without SDL. Bindings select event type, device,
control, and exact modifier chord; controller-axis values support a normalized
dead zone, rescaling, inversion, and a multiplier. The evaluator reports one
action at a time and allocates no memory. Linux tests cover key press/release,
device filtering, modifier matching, axis transforms, and malformed values. The
public C header compiles and links in C and C++ tests and in an independently
configured consumer of the installed Engine package. SceneTree can
use bindings to remap keyboard/controller navigation and accept input; mouse
and touch still use pointer dispatch. Bindings are not yet persisted or exposed
in the Editor.

Android builds can opt into `Proteus::proteus-input-android` (enabled by
default under the Android NDK toolchain). Its separate C header,
`proteus/input_android.h`, provides an `ALooper`-backed event queue for the
accelerometer and gyroscope. The application owns and pumps the looper; queue
reads yield sensor IDs, xyz values, and Android monotonic timestamps in
nanoseconds. Acceleration uses m/s^2 and angular velocity uses radians/second.
This keeps Android's clock units explicit instead of squeezing them into the
SDL millisecond field. Availability and sampling calls compile/link with NDK
r25b for arm64-v8a; no phone or emulator sensor stream has been tested and no
coordinate-system transform or permission/lifecycle integration is provided.
Sampling uses API 24-compatible enable/rate calls; nonzero event batching is
reported unsupported at the current minimum Android API.

Wii U builds with WUT detected can enable the standalone
`Proteus::proteus-input-wiiu` adapter. Its C API samples the VPAD channel-0
GamePad: held/pressed/released buttons, both sticks, calibrated 854x480 touch,
acceleration converted from g to m/s^2, gyro converted from degrees/second to
radians/second, raw battery code, and headphone state. Rumble accepts a
duration up to one second and uses WUT's binary 120 Hz motor pattern; it has no
strength control. The target compiles and links with installed WUT; runtime
polling, coordinate orientation, sensor calibration, battery interpretation,
and rumble have not been validated on hardware. This adapter does not yet
cover KPAD/Wiimotes, other pads, or the DRC audio route.

PS3 builds with PSL1GHT `io/pad.h` detected can enable the separate
`Proteus::proteus-input-ps3` adapter. It reads a caller-selected controller
port and reports mapped digital buttons, normalized sticks, raw pressure-button
values, raw SIXAXIS fields, and per-device sensor/pressure/rumble capability
bits. Pressure and sensor modes can be toggled explicitly. Small and large
motor controls are separate, and unsupported capabilities are reported before
attempting output. The adapter compiles and links against the installed PS3Dev
`libio`; no controller behavior, SIXAXIS units/transforms, hot-plug policy, or
rumble has been verified on hardware. Port initialization remains the
application's responsibility.

GameCube and Wii builds with libogc detected can enable the native
`Proteus::proteus-input-pad` target. It scans all four PAD channels once per
call, reports per-channel held/pressed/released controls, normalized sticks,
analog trigger values and basic motor rumble. Wii builds also enable
`Proteus::proteus-input-wpad`: it reports remote and supported Classic/Nunchuk
button masks, calibrated extension sticks/triggers, libogc gravity/orientation
values, IR position/validity, expansion type and battery code, plus rumble.
Applications own PAD/WPAD initialization; WPAD data-format selection is an
explicit API call. The channel scans compile and link against libogc for Wii
and GameCube, but pairing, sensor units/orientation, IR calibration, expansion
behavior, rumble, battery interpretation and hardware execution remain
unverified. WPAD speaker control and streamed speaker audio are not included.

This is not full Wiimote gesture support. The current adapter gives the caller
button edges, extension sticks/triggers, raw remote gravity-force values,
libogc orientation values, and IR position. It does not preserve a timed sample
history, expose the Nunchuk accelerometer independently, classify shake/swing
gestures, provide MotionPlus angular-velocity samples through the Proteus ABI,
or verify the values on hardware. A shake is an application-level event that
must be detected from timestamped acceleration samples and tuned against real
devices; it should not be inferred from one gravity snapshot. Add raw sensor
sample events first, then opt-in recognizers with thresholds/cooldowns and
tests using recorded traces. The companion app has its own staged plan in
[`companion-app.md`](companion-app.md).

The audio C API currently opens one SDL_mixer device and plays one WAV or MP3
at a time. It has no bus mixer, spatial audio, independent output routes, or
controller speaker path. Wii U TV/GamePad display presentation is not in the
Engine graphics API; native GX/GX2/RSX work currently stops before general
geometry and presentation.

## Design before platform work

Keep gameplay input independent of device protocols. Add a stable C ABI, with
C++ implementation, for:

- Device discovery, connection changes, stable per-session device IDs, player
  assignment, device names/types, battery and capability reporting.
- Raw controls plus standardized controls: buttons, signed/unsigned axes,
  hats, pressure buttons, touch contacts, and system/guide buttons where the
  target API exposes them.
- An action map for gameplay (`move`, `jump`, `confirm`) separate from physical
  bindings. Support multiple bindings, chords, dead zones, sensitivity curves,
  inversion, user remaps, and saveable per-device profiles.
- Timestamped accelerometer, gyroscope, orientation, compass, IR pointer, and
  touch samples. Report sensor availability and units per device; use a
  documented Proteus coordinate system and explicit per-backend transforms.
- Output capabilities and controls: basic rumble, trigger rumble, richer
  haptics, LEDs, and speaker/audio routing only when the platform reports
  support. Unsupported features return a specific status.

Preserve raw data and native extensions alongside common controls. Do not
discard pressure, touch, motion, IR, paddle/extension, or system-button data
just because the common action map does not use it. Avoid per-frame heap
allocation; sample or queue events into bounded buffers and handle disconnects
without invalidating game-owned references.

SDL's GameController mappings are the starting point for button/axis naming,
not the complete engine input system. SDL supports adding and loading mappings
for controllers it does not recognize, and SDL2 exposes controller sensor data
where the selected port implements it. Mapping a device does not add Bluetooth
pairing, a missing HID driver, or unsupported controller output.

Windows builds should retain SDL2's XInput joystick driver and expose those
devices through the same SDL GameController events and Proteus action mapping
used elsewhere. Proteus does not need a second game-facing XInput API for
ordinary Xbox controller input. Raw XInput access belongs in an optional
Windows-only adapter only if a concrete feature is missing from SDL (for
example, a device-specific output capability); no such gap has been validated
yet. Console SDL ports and native adapters continue to own their platform
drivers, while projects use the portable controller API and can inspect raw
platform data when available.

## Platform capability plan

| Platform | Best first input path | Useful native features to preserve | Limits and evidence needed |
| --- | --- | --- | --- |
| Linux | SDL2 GameController and mapping database | Hot plug, remapping, rumble, touchpad/sensor support when available | Implement and test the reference API with SDL virtual devices and real USB/Bluetooth controllers. |
| Android | SDL2 gamepads plus Android NDK sensor adapter | Phone accelerometer, gyro, gravity/rotation vector, gamepad controls | Sensor inventory and event queue are provided by the NDK; phone Bluetooth pairing belongs to Android system settings. Test on physical devices and report each sensor independently. |
| Wii | libogc WPAD for Wiimotes; PAD for GameCube controllers | Buttons, accelerometer, IR, extensions, MotionPlus, rumble, battery/status; Wii Remote speaker effects | Keep Wiimote protocol behind WPAD. Do not assume arbitrary Bluetooth HID pairing. Test remote revisions, extensions, multiple remotes, sensor bar and speaker on hardware. |
| Wii U | WUT VPAD for GamePad; KPAD/WPAD for Wiimotes and supported pads | GamePad touch, accelerometer/gyro, rumble, LCD state; Wiimote IR/extensions; separate TV and GamePad presentation/audio | Model the GamePad screen as a second display target and the speakers as an audio route. Compile/link is not proof that both outputs work; test on hardware and an emulator that implements DRC. |
| PS3 | PSL1GHT `cellPad` | SIXAXIS motion data, pressure-sensitive buttons, sticks/triggers, DualShock 3 rumble; optional Move/GEM and camera | Normal controller pairing is system-owned. SIXAXIS/DUALSHOCK 3 has no integrated speaker. Move/camera is a separately tested optional device backend. |
| Original Xbox | nxdk SDL2/XID and USB stack | Wired USB Xbox/XID pad input and rumble where the target SDL port exposes it | This is the original Xbox target only. The local nxdk executable link is currently blocked by missing host `lld`; no runtime input claim yet. |
| Xbox One / Series X\|S | Microsoft GDK GameInput backend | Connected gamepads, sensors and haptic/output features exposed by the selected GameInput API | Separate from nxdk. Requires the GDK target profile and its supported build/deploy environment. Use platform-managed pairing; do not build a private Bluetooth stack into the game. No Proteus target integration or build evidence yet. |
| PS4 | OpenOrbis `scePad` adapter as a separate experimental/homebrew profile | DualShock 4 buttons, sticks, motion, touch data, light bar, vibration, subject to API support | OpenOrbis is community homebrew tooling, not evidence of licensed retail deployment. Audit its GPL-3.0 license and separate any derived code from MIT runtime modules. Build/link, firmware and hardware evidence are missing. |
| PS5 | Separate experimental Prospero investigation | Public homebrew SDK work is emerging; DualSense feature coverage must be measured API by API | The public PS5 Payload SDK describes payload and simple-homebrew use. Do not treat this as an official retail SDK or infer adaptive triggers, speaker, mic, or haptics from controller hardware alone. No Proteus backend evidence. |

The normalized gamepad layer should not hide platform-specific devices. Track
optional device families separately: Wii Balance Board and instrument
extensions; Wii U GamePad camera/microphone/NFC and Wii U Pro controller; PS3
PlayStation Move, Eye camera, keyboard/mouse, and Blu-ray remote; PS4 DualShock
4 touch surface, motion, light bar and speaker; PS5 DualSense touch, motion,
microphone, speaker and adaptive trigger/haptic effects; Xbox accessibility
controllers, headsets and (where the target SDK permits it) Kinect-era sensors.
Each requires its own device/API/capability investigation. A device feature
should never be inferred from the console family or from an SDL gamepad name.

Wii libogc's `WPADData` includes accelerometer/orientation/IR/extension state,
and its API exposes `WPAD_ControlSpeaker`, `WPAD_SendStreamData`, pairing,
rumble and MotionPlus controls. The Wii Remote speaker is suited to short,
low-fidelity effects; it is not a substitute for the game's main audio mix.

Wii U WUT's `VPADStatus` includes touch and motion data and exposes motor and
LCD controls. `KPADStatus` covers Wiimote-class motion/pointing input. The
renderer/audio system must separately route a view and mix to the GamePad; the
GamePad's screen is not just another SDL window. Start with distinct TV and
DRC render targets and audio buses, then verify frame pacing, sync, device
sleep/resume, and output selection on actual hardware.

For modern Xbox, Microsoft documents GameInput as the Xbox One and Series
controller API, with sensor and haptics support; Xbox One GDK titles use
GameInput as their input API. SDL mappings can still normalize action names,
but native GameInput should remain available for capability-specific output.

## Bluetooth and controller profiles

Do not begin with one universal Proteus Bluetooth library. Bluetooth hardware,
system pairing, HID permissions, supported transports, and app-facing APIs are
controlled by each SDK. SDL mappings solve control layout only. First use
platform-native pairing and device APIs; add a transport/HID backend only where
the SDK explicitly permits it and a target test proves it.

Ship an SDL-compatible base mapping set with clear attribution and add Proteus
profile metadata for display names, glyphs, control labels, dead zones, and
known capabilities. Keep user profiles outside Engine binaries. Profiles must
include VID/PID/version matching where possible, tolerate unknown revisions,
and allow user remapping. Never identify a device from a friendly name alone.

For console targets, prioritize the controllers the platform SDK already
supports: Wiimote/GameCube on Wii; Wii U GamePad/Wiimote/Wii U Pro through WUT;
PS3 pads through `cellPad`; XID USB pads on original Xbox; GameInput devices on
GDK Xbox. Treat generic USB HID and third-party Bluetooth support as separate
capabilities for each SDK, not as an automatic consequence of compiling SDL.

## Speaker and secondary-display plan

### Wii U GamePad scene structure

Treat the Wii U GamePad as a second display/audio target, not as another
full-scene root and not as a normal SDL window. Keep one main `SceneTree`; the
runtime now recognizes a `WiiUGamePadViewport` node with a separate `Control`
subtree for the DRC layout. SceneTree input dispatch can target that subtree
independently, and the SDL renderer can draw it in a separate preview surface.
`WiiUSceneInputRouter` translates portable VPAD samples: A/B/D-pad buttons use
default semantic actions, user bindings can override matching buttons, and
callers choose whether buttons go to TV or GamePad UI. Calibrated touch defaults
to GamePad UI and generates one down event per contact. A typical loop polls
`proteus_wiiu_input_poll()` and passes successful samples to
`WiiUSceneInputRouter::dispatch()` with the TV and DRC viewport sizes. The GX2
adapter exposes WHBGfx TV/DRC display passes and the native UI renderer draws
the selected subtree into either pass. Wii U homebrew should use WUT VPAD/KPAD
and the console's own DRC framebuffer/audio path; it does not need to spoof a
different Wii U title. GamePad speaker routing and physical output validation
remain open.

Using the GamePad as a remote display/input device for a PC is a different
feature. The `libdrc` project reports video/audio streaming to the GamePad and
input delivery from it, plus a mode that simulates a GamePad communicating with
a Wii U. Its documented host support is Linux and requires a paired GamePad,
special Wi-Fi/AP setup and kernel/driver support. This should be a separate
opt-in host transport/service, not linked into console runtime builds and not
treated as proof that Proteus can impersonate a Wii U. Its reverse-engineered
network protocol and device requirements need independent review before an
adapter is planned.

Mark the node and subtree with a `requires_platform: ["wiiu"]` constraint.
Wii U builds compile the concrete viewport/audio adapter; other platform
exports prune that marked subtree before code/resource generation, so the
GamePad-only nodes and their resources are omitted. The editor should keep the
nodes visible and label them Wii U-only while a non-Wii-U target is selected.
Do not silently reinterpret a GamePad viewport as a TV viewport. On other
platforms the rest of the scene continues to build, with a diagnostic listing
the omitted subtree.

The Editor can author a `WiiUGamePadViewport` node. Console export staging
removes that node and its entire child subtree on non-Wii-U targets, while Wii U
staging preserves it. Arbitrary nodes can use a `requires_platform` string
property for the same filtering rule. The runtime loader/input dispatch and
SDL preview now recognize this node; VPAD sample routing and GX2 display passes
compile and link. End-to-end scene rendering, physical VPAD delivery, GamePad
audio buses, ProcUI reacquisition, and hardware/emulator verification remain
open.

- **Wii Remote speaker:** add an effect-only controller-output API over WPAD.
  Encode/stream short PCM effects, limit duration/rate, expose device speaker
  status, and test with the speaker enabled/disabled. Keep game music and
  narration on the normal audio backend.
- **Wii U GamePad screen and speakers:** add a display enumeration/selection
  API and a second presentation target. Add separate TV and DRC audio buses
  through the platform audio path. Support touch as pointer input. Mark this
  vertical slice unverified until screen, audio and input work together on
  hardware; mock/window tests cannot establish DRC streaming correctness.
- **Controller speaker scripting:** expose an audio output reference containing
  a route kind and stable device ID (for example, Wii Remote speaker, Wii U
  GamePad, or a controller speaker when a native backend reports one). Scripts
  should hold normal node/resource references and pass the selected output to
  a one-shot playback call. The mixer reports `unsupported` for an absent
  route; it must not silently send the effect to TV/master audio. Treat Wii
  Remote output as short low-rate effects and preserve the regular audio bus for
  music/voice. Add PS4/DualShock 4 and PC/Android controller speaker routes only
  after the paired device and OS API expose an actual audio-output capability;
  a gamepad mapping or Bluetooth connection alone is not sufficient evidence.
- **PS3:** route game audio through PS3 system outputs. Do not add a
  DualShock 3/SIXAXIS speaker feature; that controller has no built-in speaker.
- **DS4/DualSense:** if their backends become available, investigate controller
  speaker, headset, microphone, touch and haptics as distinct output/input
  features. Do not promise these through a generic SDL mapping.

## Other engine systems still missing

Input breadth alone will not make Proteus a game engine. The next major
vertical slices are:

1. A fixed-step frame loop, time scaling, pause/focus lifecycle and event
   dispatch; deterministic input snapshots and optional input recording/replay.
2. Scene/node ownership and lifecycle, serialization, transforms, groups,
   signals/events, resource references, and runtime loading. The current sample
   scene is descriptive JSON, not a scene runtime.
3. Resource management: asset registry/import pipeline, asynchronous loading,
   caches/refcounts, streaming, packaging, and platform path abstraction.
4. Renderer beyond the tested SDL painter-order geometry: depth, blend/scissor,
   render targets, shader/material pipeline, meshes, lighting, animation,
   skeletons and per-platform presentation.
5. Audio beyond one-at-a-time sample playback: channel mixer, buses, effects,
   looping/streaming, 3D spatialization, device selection and explicit output
   routing.
6. Gameplay services: physics/collision, animation state machines, UI/input
   focus, localization, save data, networking, platform lifecycle, logging and
   crash diagnostics.
7. A Controller Lab sample and Editor panels for device status, profile/remap,
   sensor visualization, rumble/speaker tests, and truthful capability
   diagnostics.

Proteus also needs to finish its keyboard, mouse, touch, text-entry and
accessibility input path. Alternate devices should be remappable through the
same action-map layer, but screen readers, system overlays, microphones, and
console accessibility services must stay behind platform APIs and capability
checks.

## Suggested implementation order

1. Define `proteus/input.h` and the C++ service behind it; test Linux with SDL
   virtual controllers, hot plug, profile loading, action maps and recorded
   events.
2. Add SDL GameController mappings, remap persistence and normalized sensor
   samples. Add Android NDK sensors as a separate adapter and compare units,
   timestamps and coordinate transforms.
3. Add GameCube/Wii native WPAD/PAD, then Wii U VPAD/KPAD. Build a Controller
   Lab executable that reports raw/common state and tests all advertised output.
4. Add PS3 `cellPad`, pressure inputs, SIXAXIS and rumble; add Move/GEM only as
   an opt-in extension after camera and hardware validation.
5. Add Xbox GDK/GameInput and PS4/PS5 adapters only when corresponding SDK
   access, licensing, toolchain configuration and hardware or emulator
   validation are available. Keep original Xbox nxdk as its own target.
6. Add Wii Remote speaker effects and the Wii U two-display/two-audio-bus slice
   only after controller state and main audio lifecycles are stable.

For every feature, report separately: SDK/API detected, configured, compiled,
linked, packaged, emulator-tested and hardware-tested. Keep per-device
capabilities explicit, and do not advertise hardware features solely because
the controller itself contains them.

## Primary references

- [SDL2 controller mappings](https://wiki.libsdl.org/SDL2/SDL_GameControllerAddMapping)
- [SDL2 controller sensor API](https://wiki.libsdl.org/SDL2/SDL_GameControllerGetSensorData)
- [devkitPro libogc WPAD API](https://github.com/devkitPro/libogc/blob/master/gc/wiiuse/wpad.h)
- [devkitPro WUT VPAD API](https://github.com/devkitPro/wut/blob/master/include/vpad/input.h)
- [devkitPro WUT KPAD API](https://github.com/devkitPro/wut/blob/master/include/padscore/kpad.h)
- [OpenOrbis PS4 Pad API](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/docs/MD/PS4%20Libraries/Pad.md)
- [Microsoft GameInput overview](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/input/overviews/input-overview)
- [Microsoft Gamepad sample for Xbox One, Series, and PC](https://learn.microsoft.com/en-us/samples/microsoft/xbox-gdk-samples/gamepad/)
- [Android NDK sensor API](https://developer.android.com/ndk/reference/group/sensor)
- [PS5 Payload SDK scope](https://github.com/PS5Dev/PS5SDK)
