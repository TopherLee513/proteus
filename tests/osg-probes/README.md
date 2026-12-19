# OpenSceneGraph cross-compile probe

This profile tests compilation of upstream OpenSceneGraph's `osg` core only. It
disables applications, examples, documentation, deprecated serializer
wrappers, and format plugins, and sets OSG's windowing system to `None`. It
builds static OSG and OpenThreads code at `-O0`; desktop profiles use OSG's GL2
profile and Android uses GLES2. OSG core still contains GL calls and requires
the corresponding headers and symbols. This probe does not build osgDB,
graphics plugins, or a Proteus renderer bridge, and does not establish runtime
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
./tests/osg-probes/build-core.sh ps4
./tests/osg-probes/build-core.sh psp
./tests/osg-probes/build-core.sh vita
./tests/osg-probes/build-core.sh xbox
./tests/osg-probes/build-core.sh xbox360-libxenon
./tests/osg-probes/build-core.sh xbox360-xsdk
./tests/osg-probes/build-core.sh switch
./tests/osg-probes/build-core.sh 3ds
./tests/osg-probes/build-core.sh ps2
./tests/osg-probes/build-core.sh dreamcast
./tests/osg-probes/build-core.sh windows
```

The tested source pin is upstream tag `OpenSceneGraph-3.6.5`, commit
`a827840baf0786d72e11ac16d5338a4ee25779db`. The script uses the Proteus
dispatcher and separate build directories under `build/osg/`. It inherits SDK
roots from their normal environment variables; set `PROTEUS_SDK_ROOT` only to
override discovery. These are profiles in the Engine preset matrix, not a
statement that OSG supports their graphics APIs. Some profiles are expected
to fail during upstream OpenGL or OpenThreads configuration. Set
`PROTEUS_OSG_BUILD_ROOT`, `PROTEUS_OSG_WORKSPACE`, and
`PROTEUS_OSG_JOBS` to customize output/workspace paths and bounded parallelism.
By default the script builds the full `osg` core target. To quickly check a
specific source translation unit after configure, set
`PROTEUS_OSG_BUILD_TARGET` to a generated Ninja object target such as
`src/osg/CMakeFiles/osg.dir/GLExtensions.o`; this is only a source-compatibility
probe and does not constitute a library build.

Record configure, compile, link, and target execution separately in
`docs/verification.md` and `docs/platforms/status.md`. A target that has no
locally available SDK is unavailable for this run, not a pass. Never satisfy a
cross-target probe with host OSG headers or libraries.
