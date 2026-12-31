# Repository boundaries and Engine artifacts

## Intended projects

Proteus has three independently versioned deliverables:

1. **Proteus Toolchain** resolves an explicitly selected platform to an SDK,
   compiler, sysroot conventions, and target dependency search paths. It can be
   consumed from a source checkout or an installed bundle without the SDK
   Manager. It reads explicit CMake settings and platform SDK environment
   variables, then includes an existing vendor toolchain file or a maintained
   fallback. It does not acquire SDKs during CMake evaluation.
2. **Proteus Engine** is portable source built for one selected profile at a
   time. Linux x86_64 is the native host reference, Android uses the NDK, and
   homebrew console profiles use their selected SDK adapters. Portability
   comes from platform-specific implementations behind the Engine interfaces;
   it does not mean one binary runs on every platform.
3. **Proteus SDK Manager** discovers and links local SDKs to Toolchain
   profiles, validates them, and manages approved SDK, Toolchain, Engine, and
   portlib downloads and updates where redistribution and upstream terms
   permit. It orchestrates Engine builds against SDK-provided and
   Proteus-managed portlibs. It should not be required to configure or build
   the Toolchain or Engine projects themselves.
4. **Proteus Project Manager** lists, creates, and loads Proteus Engine Editor
   projects. It is a separate application component from the SDK Manager.
5. **Proteus Project Editor** is the Godot-style scene, UI, and project editor.
   Its intended workflow authors Engine scenes and exports compiled, runnable
   projects for selected targets. It consumes the SDK Manager's selected
   profile; it does not own SDK lifecycle.

The present checkout already separates `proteus-toolchain/`, `engine/`, and
the root Manager build. The Project Manager has a distinct Engine-backed
application target. The current Project Editor is an early scene/NodeUI slice,
not yet the complete scene builder, UI editor, and cross-platform compiled
export workflow described above. The public `cmake/toolchains/Proteus.cmake` is a
source-checkout entry point. `proteus-toolchain/InstallToolchain.cmake`
assembles an installable bundle with its registry, wrappers, modules, and
recipe metadata. The Manager's SDK discovery and installation UI is a client
of this contract, not the owner of it.

## Environment and explicit selection

Cross builds must select `PROTEUS_PLATFORM`. SDK roots can be supplied with
`PROTEUS_SDK_ROOT` or discovered from platform variables such as `DEVKITPRO`,
`PS3DEV`, `VITASDK`, and Android NDK variables. `PROTEUS_SDK_TOOLCHAIN` can
select an exact vendor CMake toolchain file. Explicit command-line/cache
settings take precedence over environment discovery. The resolver validates
that a candidate exists and then includes it; a detected path is not proof
that the SDK can compile or link the Engine. A profile's configure, compile,
link, package, emulator, and hardware evidence must remain distinct.

## Release artifacts

`.github/workflows/component-artifacts.yml` prepares a standalone Toolchain
bundle, a Linux x86_64 Engine development package, and a Linux x86_64
Editor/GUI suite package. Manual runs upload workflow artifacts;
`toolchain-v*`, `engine-v*`, and `editor-v*` tags publish GitHub releases.
Each release uploads the package archive alongside a SHA256 file and a JSON
manifest separating configure, compile, link, package, emulator, and hardware
evidence. The Engine package is a relocatable CMake development package
(headers, libraries, package config, and target metadata), not a runnable game
binary. The Editor/GUI archive contains the native Manager/Editor applications
and installed Proteus resources. Android NDK and console artifacts are not
configured by this workflow yet. An upload is not target runtime validation.

The SDK Manager's current GitHub release check reports whether a Toolchain,
Engine, or Editor/GUI release has an archive, manifest, and SHA256 asset. The
manifest format is defined by `schemas/component-artifact.schema.json`.
Download, digest
verification, manifest validation, staged versioned installation, and profile
switching are still separate implementation work; the release check does not
claim those actions completed.

CI can build only profiles whose SDK and required dependencies are available
and legally usable by that runner. User-provided proprietary SDKs stay local;
their profiles can be built by a self-hosted runner or by the user's Manager.
No SDK payload should be included in a public Engine release. Android NDK
artifacts may be built with a pinned, license-compliant NDK setup. Host Linux
artifacts can be produced on hosted Linux runners.

The SDK Manager should check release indexes for compatible Toolchain, Engine,
and portlib packages, show the target/ABI/version and verification status,
then install a selected bundle into its workspace with a manifest and
collision checks. It should support offline use and explicit version
selection. Updates must not replace an existing package in place: stage a
versioned package, validate it, then update the selected profile reference.
SDK discovery, SDK linking, and SDK acquisition are separate operations.
Vendor SDK downloads require an authorized source and a reviewed provider
workflow; a GitHub release is not a license bypass.

## Suggested rollout

1. Document and test the standalone toolchain install bundle with tiny external
   CMake consumers, including SDK environment discovery and explicit overrides.
2. Move the current Engine project to its own repository while preserving CMake
   target and package names. Add a pinned revision/source mechanism for Manager
   development builds.
3. Move the toolchain project to its own repository and publish versioned
   bundles. Keep a temporary compatibility wrapper in the Manager repository
   until consumers migrate.
4. Add CI for native Linux and Android first, then opt-in/self-hosted console
   profiles where SDK terms and runner access permit. Publish package manifests
   with each artifact.
5. Add Manager release discovery, compatibility checks, staged installation,
   rollback-safe profile selection, and offline/manual artifact import. The
   current artifact workflow does not yet connect releases to Manager updates.
6. Continue Project Manager and Project Editor as separate components: first
   complete scene authoring and project build/export flows against the selected
   profile, then add platform targets as each Engine/SDK vertical slice is
   validated.

Repository extraction remains planned work. The current in-tree workflow can
prepare and publish component-tagged packages from the Manager repository; it
does not create the separate repositories or connect package downloads to the
SDK Manager. See [Branch and release policy](../release-and-branch-policy.md)
for stable promotion and independent version streams.
