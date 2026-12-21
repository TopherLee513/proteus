# Proteus installation layout and migration plan

## Goals

Proteus should have a predictable machine-wide home for managed tools and SDKs,
while keeping projects, caches, logs, and user settings writable by the current
user. `/opt/proteus` is the proposed default root for Proteus-managed
installations on Linux. This is a design target, not the current install
contract: existing CMake installs still use `CMAKE_INSTALL_PREFIX` (the host
presets currently use `~/.local`) and the Workbench workspace currently
defaults to `~/.local/proteus`.

The layout must remain relocatable and configurable. Code must not hardcode
`/opt`; installers and CMake packages must derive their paths from the selected
prefix, `PROTEUS_HOME`, or explicit workspace/profile settings.

## Proposed Linux layout

```text
/opt/proteus/
  bin/                         proteus, proteus-gui, proteus-project-manager,
                               proteus-editor
  lib/                         shared host libraries, when enabled
  share/proteus/
    templates/                 project and platform templates
    schemas/                   project, recipe, and workspace schemas
    icons/ fonts/ licenses/    shared resources and notices
  toolchain/
    Proteus.cmake              public dispatcher and platform wrappers
    modules/                   CMake find modules
  engine/<platform>/<abi>/     Engine headers, libraries, CMake packages,
                               and build provenance
  portlibs/<platform>/<abi>/   Proteus-owned target libraries and manifests
  sdks/<sdk-name>/<version>/   only SDKs installed and managed by Proteus
```

Mutable user data remains outside the installation prefix:

```text
~/.config/proteus/             settings and UI layouts
~/.local/state/proteus/        workspace registry, job history, logs
~/.cache/proteus/              source archives, dependency sources, build cache
~/dev/ProteusProjects/         suggested default project library; user-selectable
```

The SDK Manager should support a configurable SDK root, with
`/opt/proteus/sdks` as the proposed default for Proteus-managed SDK installs.
Profiles must record the actual SDK root and version, so users can retain
vendor-standard paths or select another root. Proteus-owned portlibs stay under
`/opt/proteus/portlibs/<platform>/<abi>` when installed machine-wide, separate
from vendor portlibs and read-only SDK sysroots.

## SDK ownership and permissions

`/opt` is normally administrator-owned. A system installation therefore needs
an explicit privileged install/update action, or must use a user-writable
override such as `~/.local/opt/proteus`. The Manager must show the destination
and exact command plan before an operation, and must not silently use `sudo`.

Vendor SDKs remain external, read-only inputs unless the user explicitly
chooses a Proteus-managed installation workflow. In particular, do not move or
overwrite an existing devkitPro tree: `/opt/devkitpro` is its conventional
location and includes its own package-manager layout. Proteus should discover
it there and store only its profile/reference metadata. NXDK and other SDKs may
use `/opt/proteus/sdks/<name>` when installed through a reviewed Proteus
workflow; exact SDK-specific installation requirements still take precedence.
No proprietary SDK payloads are redistributed.

## Android Project Manager and Editor

The Project Manager and Editor should eventually be buildable as Android apps
on Proteus Engine. The UI and project-document model should be shared; Android
does not include the SDK Manager, desktop SDK discovery, package installation,
or host process/build services. The Android app can browse and edit project
metadata/scenes and preview content. Target compilation remains a separately
designed workflow (for example, a desktop build host); it must not imply that
console toolchains can run on Android.

Before Android UI work, split the current project-library metadata and scene
editing model from `proteus-core` host services. That portable library should
depend only on the C++ standard library and Engine document types. Desktop-only
adapters then provide filesystem scanning, Git, process execution, SDK
discovery, and builds. Android gets a scoped document picker/project root and
the same portable model. Build the app with the Android NDK and an Android
application shell, validate an APK on an emulator/device, and keep the Android
manifest/storage permissions explicit. Do not link Workbench host libraries
into the target application.

## Migration stages

1. **Inventory and contract:** record current CMake install destinations,
   workspace paths, data lookup, toolchain lookup, SDK discovery, and prefix
   overrides. Preserve existing paths while adding tests for relocation.
2. **Path resolver:** introduce one documented resolver for install prefix,
   workspace, user state/cache, SDK roots, Engine packages, and portlib roots.
   Explicit CLI/UI values win; environment/config values follow; defaults are
   last. No path migration occurs during discovery.
3. **Relocatable install:** verify `cmake --install --prefix` for the Manager,
   Engine, templates, and toolchain; use relative resource lookup and CMake
   package exports. Add an isolated staged `/opt/proteus` install test under a
   build directory before considering a privileged machine install.
4. **Managed SDK and portlib roots:** add destination preview, ownership
   manifests, ABI/version isolation, collision checks, and explicit privilege
   handling. Keep vendor SDK and portlib directories read-only.
5. **User migration:** offer an opt-in migration/repair command with a dry run
   and rollback record. Never move or delete SDKs, projects, caches, or current
   prefixes automatically.
6. **Android frontend:** extract the portable project model, add Android
   application packaging, then implement the Project Manager and Editor
   surfaces without SDK Manager features.

Each stage needs tests and updated `docs/verification.md` evidence before its
status changes from planned to implemented.
