# Physics library console probes

The CMake project builds upstream source and links a minimal consumer for the
selected library. It does not modify or install upstream source and does not
add a physics dependency to Proteus Engine.

Pinned sources used for the current evaluation:

```sh
git clone --depth 1 --branch v5.2.0 https://github.com/jrouwe/JoltPhysics.git /tmp/proteus-jolt-v5.2.0
git clone --depth 1 --branch v0.10.2 https://github.com/DanielChappuis/reactphysics3d.git /tmp/proteus-reactphysics3d-v0.10.2
```

Run one platform/library pair at a time:

```sh
PROTEUS_PHYSICS_SOURCE_DIR=/tmp/proteus-jolt-v5.2.0 \
  bash tests/physics-probes/build-console.sh wiiu jolt
PROTEUS_PHYSICS_SOURCE_DIR=/tmp/proteus-reactphysics3d-v0.10.2 \
  bash tests/physics-probes/build-console.sh ps3 reactphysics3d
```

`PROTEUS_PHYSICS_BUILD_ROOT`, `PROTEUS_PHYSICS_WORKSPACE`, and
`PROTEUS_PHYSICS_JOBS` select isolated output paths and bounded parallelism.
These probes do not run target executables. Current Wii U/PS3 compile and link
outcomes are recorded in `docs/engine/physics-ecs-evaluation.md` and
`docs/verification.md`.
