# Proteus releases and update checks

The Workbench can download the Proteus source repository into
`<workspace>/sources/proteus` after an explicit confirmation. This action only
clones source and reports the resolved commit. It does not execute CMake,
install SDKs, or modify the checkout if the destination already exists. The
Toolchain install action then copies from that checkout when present; Engine
builds use its `engine/` source tree. Without a downloaded checkout, the
Workbench uses the sources bundled with its installation.

The SDK Manager's **Check GitHub Releases** action queries the public Proteus
repository and reports newer releases by channel. The initial tag convention is
`editor-vMAJOR.MINOR.PATCH`, `toolchain-vMAJOR.MINOR.PATCH`, and
`engine-vMAJOR.MINOR.PATCH`. The check is read-only and does not install an
update.

## Planned release artifacts

- **Editor / SDK Manager:** host-specific binaries and required runtime files,
  with supported host OS/architecture, checksums, and install instructions.
- **Proteus Toolchain:** source archive and CMake toolchain modules; SDKs and
  console vendor files remain separately installed and are not redistributed.
- **Proteus Engine:** source archive, CMake package instructions, dependency
  pins, and sample project. Target SDK libraries are not bundled.

Before enabling release downloads, each channel needs a versioned artifact
manifest, SHA256 validation, platform/architecture filtering, staging and
rollback behavior, and a review/confirmation step. Until then, the UI only
checks release metadata and downloads the monorepo source checkout.
