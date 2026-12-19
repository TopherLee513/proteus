# ECS console portability probes

These probes compile and link a small parent/child plus component use case for
Flecs and EnTT. They do not add either library to Proteus Engine. The consumer
tests whether the APIs can represent data and hierarchy used by Proteus scene
nodes; target executables are not run on the host.

Fetch pinned upstream sources separately, then select one SDK profile and
library:

```sh
git clone --depth 1 --branch v4.2.0 https://github.com/SanderMertens/flecs.git /tmp/proteus-flecs-v4.2.0
git clone --depth 1 --branch v3.14.0 https://github.com/skypjack/entt.git /tmp/proteus-entt-v3.14.0
FLECS_SOURCE_DIR=/tmp/proteus-flecs-v4.2.0 \
ENTT_SOURCE_DIR=/tmp/proteus-entt-v3.14.0 \
bash tests/ecs-probes/build-console.sh wiiu entt
```

Use `ps3` instead of `wiiu` for the PS3 compiler. The `flecs` selection builds
Flecs and its consumer; `all` attempts both. Override `PROTEUS_ECS_BUILD_ROOT`,
`PROTEUS_ECS_WORKSPACE`, and `PROTEUS_ECS_JOBS` to control output locations and
parallelism. Source revisions are pinned by release tag; record the resolved
commit when repeating the probe.

Current evidence: EnTT v3.14.0 linked consumers for Wii U and PS3. Flecs v4.2.0
does not build for Wii U in this profile: its amalgamated OS API assumes
`execinfo.h` exists on unknown non-Windows/non-Android targets, but devkitPPC
does not provide it. No upstream source was modified to work around this
assumption. Flecs remains unverified on PS3. These are compile/link checks only;
they do not validate runtime behavior or establish an ECS selection.
