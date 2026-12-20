# File format dependencies and Godot reuse plan

**Status: schema-v1 runtime scene JSON and a static glTF importer are implemented;
this document tracks remaining format/dependency gaps plus an optional GX2
shader packaging hook.** The Engine does not bundle CafeGLSL. A Wii U cross
build can opt in to calling an explicitly selected host `glslcompiler` to
generate clip-space and MVP color/textured `.gsh` pairs plus a fingerprint
manifest. CafeGLSL v1.0.0-rc1
publishes a Linux x86_64 host bundle with a SHA-256; Proteus records it as a
catalog-only tool, but it has not been downloaded or executed here. The local
WUT installation still lacks the compiler, so Proteus's command wiring has
only been fixture-tested. The JsonCpp-backed scene loader and cgltf importer
are Proteus format slices; they do not provide Godot Variant/resource
serialization or full Godot scene compatibility. Godot-specific work remains
behind the Runtime and Workbench alpha gates in
[AGENTS.md](../AGENTS.md).

## Dependency availability found in this checkout

The SDK Manager must keep “present in an SDK prefix” separate from “found by
CMake,” “consumer linked,” and “feature works at runtime.” These are the
current observations from the local SDK trees and verification notes:

| Target or SDK family | JSON | XML | INI | glTF |
| --- | --- | --- | --- | --- |
| Linux host | The Engine's bounded `proteus-scene-json` target uses pinned host JsonCpp; native scene JSON tests pass. The Proteus cgltf importer and testbed compile/link. | No Proteus TinyXML2 target is wired. | No selected dependency or target is wired. | cgltf 1.15 importer compile/link recorded. |
| GameCube / Wii / Wii U | The Engine's bounded `proteus-scene-json` target uses the devkitPro JsonCpp package. A public API consumer now compiles and links as GameCube, Wii, and Wii U
PowerPC ELFs. No console parser execution is claimed. The catalog also has a shared `ppc-jsoncpp` recipe. | Local shared PPC portlibs contain TinyXML2 10 and Mini-XML. TinyXML2 is not yet a Proteus recipe or Engine target. | No package found in the inspected prefixes. | cgltf importer and testbed compile/link recorded for Wii and Wii U. No target runtime parse/render check. |
| PS3 / PSL1GHT | The PPU portlibs provide json-c, not JsonCpp. Proteus builds pinned JsonCpp 1.9.6 sources with the PS3 `std::snprintf` compatibility header into `proteus-scene-json`; an independent scene JSON consumer links as a big-endian PPU ELF. The binary was not run on PS3. | No TinyXML2 or Mini-XML package found in the inspected PPU prefix. | No package found in the inspected prefix. | cgltf importer and testbed compile/link recorded; no target runtime parse/render check. |
| PSP | JsonCpp source recipes are present in the catalog, but PSPDEV is not installed and no Proteus consumer-link evidence is recorded. | Not audited. | Not audited. | Not audited. |
| Vita | The installed VitaSDK JsonCpp CMake package resolves for `proteus-scene-json`; the public consumer links as a static ARM EABI5 ELF. The parser was not run on Vita. | Not audited. | Not audited. | Not audited. |
| Android | Engine builds pinned JsonCpp 1.9.6 sources when the NDK profile has no target package; a standalone AArch64 scene JSON consumer links. No APK packaging or device parse run is claimed. | Not audited. | Not audited. | Not audited beyond the host and console results above. |
| Original Xbox (NXDK) | Pinned JsonCpp 1.9.6 and the Proteus JSON loader compile with JsonCpp no-exception mode. After adding RTTI-free built-in node dispatch and Variant type tokens, an independent scene JSON consumer links as PE32. It was not run on Xbox; runtime parsing remains unverified. | Local devkitPro 3DS/Switch portlib trees include TinyXML2 files, but this is only local prefix evidence. | Not audited. | Not audited. |

`recipes/portlibs.json` already records JsonCpp upstream and selected devkitPro,
PSP, and Vita package recipes. The catalog is metadata, not a package build
system: it does not by itself install, compile, link, or validate those
dependencies. The available devkitPro package catalog is maintained in
[devkitPro/pacman-packages](https://github.com/devkitPro/pacman-packages).

## Proposed parser and asset choices

| Format | First candidate | Why / constraints | Planned evidence before marking usable |
| --- | --- | --- | --- |
| JSON (`.json`) | Keep JsonCpp as the first compiled C++ candidate; retain nlohmann/json as a header-only alternative for small consumers. Choose one public Engine-facing interface before scene/resource APIs stabilize. | JsonCpp 1.9.6 is already host-pinned; the local PPC SDK has JsonCpp 1.9.5, so version and discovery differ. nlohmann/json 3.11.3 is already host-pinned and MIT, but template compile cost, memory use, exceptions, and old SDK compiler behavior need measurement. PS3's installed json-c is a C API option, not the selected C++ API. | Parse/write round trips, malformed input, Unicode, number ranges, big-endian behavior, heap limits, and a separately linked target consumer for each SDK. |
| XML (`.xml`) | TinyXML2, built as a static Proteus portlib when no compatible SDK package is available. | Local devkitPPC has TinyXML2 10.0.0. Avoid adding both TinyXML and RapidXML without distinct use cases. RapidXML is an older header-only parser and should be treated as a compatibility-only candidate. Mini-XML is present in the PPC SDK but has different API and licensing terms; audit before adopting. | Build from pinned source or validate SDK package provenance, parse/write fixture, malformed and entity handling, encoding, static link, and notice bundle per target. |
| INI (`.ini`, `.cfg`) | A small, pinned parser such as inih, wrapped by a Proteus C++ interface; alternatively use a minimal documented Proteus parser if only simple key/value sections are needed. | No INI port is currently recorded or found in the inspected SDK prefixes. Define duplicate-key, comment, encoding, and value-conversion behavior rather than inheriting platform-specific configuration rules. | Compile and link the parser and consumer on each target; test sections, comments, duplicate keys, escapes, and malformed files. |
| glTF 2.0 (`.gltf`, `.glb`) | Keep the current cgltf 1.15 importer. Do not add TinyGLTF unless a concrete missing capability justifies its additional JSON/STB dependency graph. | The existing parser/importer builds on Linux, Wii, Wii U, and PS3. The current importer is a static-mesh slice, not full glTF rendering. Godot's `modules/gltf` is an Engine/editor module using Godot types and resource/import APIs; it is not a drop-in standalone parser. Study specific code only after file-level license and dependency review. | Keep the existing compile/link matrix; add fixture imports and output validation, texture decoding, node transform tests, malformed/extension cases, and runtime display checks by target. |
| Images, audio, fonts, mesh, archives | Use SDL2_image where available; the Engine has a libpng-only fallback for SDKs such as PS3DEV that provide libpng but lack SDL2_image. Continue SDL2_mixer/SDL2 audio, SDL2_ttf/FreeType, OBJ sample loader, and zlib where SDK ports exist. Assess ZIP/PCK separately for future Godot project/resource compatibility. | The fallback is PNG-only; JPEG/WebP need SDL2_image or another decoder. A file extension is not support by itself: decoding, color space, streaming, memory use, endian conversion, license, and target link closure matter. Godot `.tscn`/`.tres` are not JSON or XML and need Godot Variant/resource serialization semantics. | Test each codec and container independently; record exact input subset and output/platform evidence. Never mark a format supported because its filename parser accepts it. |

The current targets can consume external dependencies through the SDK's own
portlibs or a Proteus-owned sysroot overlay. Do not write into vendor SDK
directories. For an SDK package, record package/version/architecture/license
and verify CMake and pkg-config paths are target-only. For a source build,
pin the upstream revision and hash, build into a temporary prefix, link a
separate consumer, then publish to that target's managed sysroot. Missing
optional parsers must not break unrelated builds.

## OpenSceneGraph evaluation

OpenSceneGraph is not part of the Engine dependency graph. The upstream site
currently identifies 3.6.5 as stable. The OpenMW fork is based on the OSG 3.6
branch and describes animation-oriented changes specific to OpenMW; those
changes are not evidence of a general Proteus renderer benefit. OSG's scene
graph and plugin ecosystem are much broader than the current renderer facade,
and its renderer is OpenGL-oriented. It does not provide Proteus GX, GX2, or RSX
adapters.

The pinned upstream 3.6.5 source was fetched at commit
`a827840baf0786d72e11ac16d5338a4ee25779db`. Linux CMake configuration and a
static source build of `osg` plus OpenThreads completed. A separate consumer
linked against the archives after explicitly adding `-lGL`, then ran a minimal
Group/Geode test successfully. This confirms the core retains GL symbols even
when its `OSG_GL*_AVAILABLE` switches are set off. The build emitted legacy
deprecated-copy and overloaded-virtual warnings under GCC 13. The Linux probe
did not include osgDB, plugins, applications, examples, or documentation.

The Android arm64 profile configured through NDK r30/Clang 21 with GLES2,
compiled static `osg` and OpenThreads archives, and linked an independent
Group/Geode consumer (not run on target).

The full Engine CMake preset matrix was re-evaluated against OSG 3.6.5. The
probe forces OpenThreads' mutex atomics for cross profiles so CMake does not
try to execute target code. GameCube and Wii configure, then compile many OSG
objects before `GLExtensions.cpp` fails because upstream unconditionally
includes unavailable `dlfcn.h`; Switch reaches the same source failure. Wii U
and PS3 generation fails on `OPENGL_INCLUDE_DIR-NOTFOUND`; Vita fails on
`OPENGL_gl_LIBRARY-NOTFOUND`; 3DS fails on `OPENGL_INCLUDE_DIR-NOTFOUND`.
These SDKs provide GX/GX2/RSX/GXM/GU or GLES paths, not the generic desktop GL
environment that this upstream OSG profile expects. Original Xbox toolchain
configuration reaches the SDK link check but fails because `nxdk-link` cannot
find `lld`. PS4, PSP, Xbox 360 XSDK/LibXenon, PS2, Dreamcast, and Windows
profiles cannot configure because their required SDK/toolchain roots are not
available. No console OSG archive or consumer link passed.

Linux full-core source build and Group/Geode consumer run, and Android full
core source build plus consumer link, remain the only successful OSG source
profiles. Other results and exact boundaries are in
[`tests/osg-probes/README.md`](../tests/osg-probes/README.md) and
`docs/verification.md`. A core build does not include osgDB plugins,
applications, a target windowing system, or a Proteus renderer bridge. Require
independent consumer links and runtime tests before any portlib adoption. Do
not use host OSG headers or libraries for a console cross-build.

The system package `libopenscenegraph-dev` 3.6.5 is also installed on this
Linux host; it is host-only package evidence. Source references:
[OSG release status](https://www.openscenegraph.com/),
[upstream CMake build notes](https://github.com/openscenegraph/OpenSceneGraph),
and [OpenMW's OSG fork](https://github.com/OpenMW/osg).

## Per-platform feature decision

Each project import and export should produce a feature requirement set from
its scenes, resources, and build options. Each platform profile should report
format and renderer capabilities with distinct states: `available`,
`source-buildable`, `compile-tested`, `link-tested`, `runtime-tested`, or
`unsupported`, plus the evidence and reason. “Detected package” is not a
supported feature state.

Before configure/export, compare required project features with the selected
profile. Reject the requested target with a direct list of unsupported items
when the project needs a missing parser, codec, renderer operation, or shader
stage. Do not silently remove content, replace a requested material, or claim
the project is portable because the generic runtime compiles. Keep optional
dependencies optional for projects that do not use them.

## Godot source reuse and port plan

Godot Engine code is MIT-licensed, but the Godot source tree includes
third-party components with separate licenses and attribution. Reuse therefore
requires a file/module-level source and license inventory plus shipped notices;
the engine license does not erase third-party terms. Keep a separate Godot
integration repository or isolated source worktree. Do not turn Proteus Engine
or the Workbench into an implicit Godot fork.

Prefer this sequence after both alpha gates:

1. Re-evaluate the chosen Godot upstream version. The current roadmap names
   4.3, but its documentation now marks that version unsupported; pin the
   exact source commit and API before port work starts.
2. Add the generic SCons build adapter and build host tools natively. Godot's
   own build uses SCons; a CMake toolchain profile alone is not enough.
3. Audit and compile isolated leaf code first (for example parser/format
   routines), preserving Godot copyright/license notices and every bundled
   dependency's terms. A `godot-cpp` binding archive is only an extension API,
   not the Godot runtime or scene system.
4. Prototype a Godot-project importer that converts a declared, bounded subset
   of `.tscn`, `.tres`, resources, and project settings into Proteus-owned
   scene/resources. Unknown node classes, scripts, importers, or required
   features must produce diagnostics and an unsupported result.
5. Only if the source/build audit succeeds, create platform OS, filesystem,
   display, input, audio, threading, resource/PCK, and packaging adapters for
   Wii U and PS3. Keep each adapter and feature behind independent per-platform
   probes; no target inherits support from another target.
6. Run the same minimal scene and import corpus through desktop, Wii U, and
   PS3 builds. Separate configure, compile, link, package, emulator, and
   hardware evidence. Do not promise arbitrary Godot projects or full Godot
   compatibility.

Godot 4's Compatibility renderer still targets OpenGL 3.3 / OpenGL ES 3.0 (or
WebGL 2); it is not an abstract renderer that can be pointed at GX2 or RSX.
Godot's own shading language is GLSL-like and is translated through renderer-
specific compiler paths. Reusing the parser does not produce native console
shader binaries or solve GPU state, uniforms, texture formats, synchronization,
or presentation. The Godot 4.3 `GLTFDocument` source uses Godot `FileAccess`,
`JSON`, `Node3D`, mesh, material, and texture resource types; its module also
registers Editor import/export classes. Treat reuse as a source-porting project,
not as linking a self-contained glTF library.

### Shader plan by graphics backend

| Backend | Research finding | Planned support boundary |
| --- | --- | --- |
| Linux / Android GLES | Godot Compatibility emits shaders for OpenGL/GLES; Proteus can use this as the reference for a restricted shader language. | First prove Godot shading-language parsing and a documented GLSL/GLES subset; reject unsupported built-ins and stages. |
| Wii U GX2 | [CafeGLSL](https://github.com/Exzap/CafeGLSL) is a community Mesa-derived GLSL-to-GX2 compiler. It supports offline `.gsh` generation and lacks geometry, compute, and tessellation stages. The v1.0.0-rc1 release includes a Linux x86_64 host compiler bundle (SHA-256 `fdbd561539080f1db74ec3f248edee4e1988d329a4d20f2273c72adf55015f97`) and a separate Wii U library; Proteus catalogs only the host tool for offline builds. Neither asset is installed locally and authentic output/runtime loading remain unverified. | After explicit selection, verify and extract the host bundle into workspace tools, compile and inspect a real `.gsh`, load it through WUT, then verify simple vertex/fragment materials. Do not claim Godot renderer compatibility until shader semantics and runtime pipeline work. |
| PS3 RSX | PSL1GHT documents `.vcg`/`.fcg` to RSX shader binaries through the discontinued proprietary NVIDIA Cg Toolkit, which is not included in PS3DEV. | Treat general user shader compilation as blocked until a redistributable, licensed compiler or validated open implementation exists. Permit only reviewed precompiled shader assets or a deliberately limited fixed-material path in the meantime. |
| Wii/GameCube GX | GX is a fixed-function pipeline with TEV-style material stages, not a programmable GLSL target. | Map a documented subset of unlit/textured/fixed-function materials. Reject custom Godot shaders and unsupported effects; no GLSL compiler claim. |

For all console shader outputs, compile on the host during build/export, pin the
tool version and shader source hash, package target-specific binaries, and
record reflection and compiler logs. Never download or execute a shader
compiler from a project at runtime. Validate output with a linked sample and
target/emulator; compilation alone is not rendering support.

## Research references

- [Godot 4.3 license compliance](https://docs.godotengine.org/en/4.3/about/complying_with_licenses.html)
- [Godot 4.3 SCons build system](https://docs.godotengine.org/en/4.3/contributing/development/compiling/introduction_to_the_buildsystem.html)
- [Godot 4.3 internal rendering architecture](https://docs.godotengine.org/en/4.3/contributing/development/core_and_modules/internal_rendering_architecture.html)
- [Godot 4.3 shading language](https://docs.godotengine.org/en/4.3/tutorials/shaders/shader_reference/shading_language.html)
- [Godot 4.3 GLTFDocument source](https://github.com/godotengine/godot/blob/4.3/modules/gltf/gltf_document.cpp)
- [Godot 4.3 GLTF module registration](https://github.com/godotengine/godot/blob/4.3/modules/gltf/register_types.cpp)
- [Godot 4.3 Compatibility renderer system requirements](https://docs.godotengine.org/en/4.3/about/system_requirements.html)
- [devkitPro package recipes](https://github.com/devkitPro/pacman-packages)
- [wut shader loading helpers](https://github.com/devkitPro/wut/blob/master/libraries/libwhb/src/gfx_shader.c)
- [PSL1GHT shader compiler requirements](https://github.com/ps3dev/PSL1GHT#optional-dependencies)
