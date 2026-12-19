# OpenSceneGraph cross-compile probe

This profile tests compilation of upstream OpenSceneGraph's `osg` core only. It
disables applications, examples, documentation, and format plugins; disables
OSG's GL/GLES feature options and windowing system; and builds static OSG and
OpenThreads code at `-O0`. It does not build osgDB, graphics plugins, or a
Proteus renderer bridge. It does not establish application linkage or runtime
support.

Fetch the reviewed source separately, then run the target profile explicitly:

```sh
export PROTEUS_OSG_SOURCE_DIR=/path/to/OpenSceneGraph-3.6.5
./tests/osg-probes/build-core.sh linux
./tests/osg-probes/build-core.sh android
./tests/osg-probes/build-core.sh gamecube
./tests/osg-probes/build-core.sh wii
./tests/osg-probes/build-core.sh wiiu
./tests/osg-probes/build-core.sh ps3
```

The tested source pin is upstream tag `OpenSceneGraph-3.6.5`, commit
`a827840baf0786d72e11ac16d5338a4ee25779db`. The script uses the Proteus
dispatcher and separate build directories under `build/osg/`. It inherits SDK
roots from their normal environment variables; set `PROTEUS_SDK_ROOT` only to
override discovery. Set `PROTEUS_OSG_BUILD_ROOT`, `PROTEUS_OSG_WORKSPACE`, and
`PROTEUS_OSG_JOBS` to customize output/workspace paths and bounded parallelism.

Record configure, compile, link, and target execution separately in
`docs/verification.md` and `docs/platforms/status.md`. A target that has no
locally available SDK is unavailable for this run, not a pass. Never satisfy a
cross-target probe with host OSG headers or libraries.
