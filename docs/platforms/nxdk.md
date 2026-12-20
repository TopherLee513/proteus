# NXDK and Proteus SDK integration

## What the local tools do

The inspected local checkout is `/home/topher/bin/nxdk`, at commit
`a48ed10ae6e6e5affe090677b62d765a09cada9e` (2023-05-06). Its checkout is
outside the Proteus workspace and was left unchanged.

NXDK provides distinct build tools:

- `nxdk-cc` and `nxdk-cxx` are Clang wrappers configured for the original
  Xbox's freestanding i686 target and NXDK headers.
- `nxdk-link` invokes `lld -flavor link` with Xbox executable options. It is
  the executable linker, not a compiler.
- `nxdk-lib` invokes `llvm-lib` to create `.lib` archives. It is an archive
  librarian, not a linker.
- `nxdk-cmake` is a shell wrapper that invokes the host `cmake` command and
  injects `share/toolchain-nxdk.cmake`. It is not a separate CMake binary.

The SDK's vendor toolchain directly selects the compiler wrappers, uses the
NXDK tree as its system root, sets Xbox-specific standard libraries and link
commands, and uses `nxdk-pkg-config`. Proteus should keep its public
`Proteus.cmake` dispatcher as the project entry point; it can discover and
include the vendor toolchain by absolute path. Calling `nxdk-cmake` is not
needed for that flow and risks overriding the dispatcher unless the explicit
Proteus toolchain argument is passed after the wrapper's injected option.

The local NXDK tree has no `lld` executable. `nxdk-link` invokes the host
command by name, while `llvm-lib` is present at `/usr/bin/llvm-lib`. Proteus
Workbench now checks LLD on `PATH` and can locate it under Android NDK host
tool directories selected through common NDK environment variables. The
discovered directory is passed to configure/build subprocesses; standalone
CMake users still need LLD on their shell `PATH`. An independent NXDK C/C++
compile/link probe passed using a workspace SDK overlay containing the built
`libc++.lib`; the raw installed SDK root lacks that archive and its C++ link
fails. This does not establish that all parts of the local SDK or its samples
are current. Upstream NXDK currently
documents GNU Make, Clang, Bison, Flex, LLD, Git, and CMake as prerequisites,
and its documented checkout flow uses recursive submodules and `bin/activate`.
See the [NXDK README](https://github.com/XboxDev/nxdk#readme) and
[prerequisites](https://github.com/XboxDev/nxdk/wiki/Install-the-Prerequisites).

## Update and adoption policy

Do not update this shared SDK directory in place. Before adopting a newer
revision, clone it to a new user-selected SDK path or worktree, record the full
commit and submodule commits, install the host prerequisites separately, and
build the upstream sample/link probe. Then build a Proteus C and C++ consumer
with the public dispatcher. Compare compiler and linker fingerprints, SDK
headers/libraries, CMake behavior, licensing, and sample packaging. Keep the
old tree until the new tree passes these checks. A successful configure alone
is not a usable Xbox profile.

Proteus should initially integrate NXDK as an external SDK provider, not fork
it. Submit upstream fixes when they are useful generally; maintain a reviewed
patch series only when a Proteus-specific change cannot be accepted upstream.
The repository already has an NXDK source recipe, but its build steps have not
been approved or validated as an SDK installer. SDK source acquisition and
executing its build scripts must remain explicit actions with revision and
submodule provenance.

## Package ecosystem direction

Use a provider interface rather than making every console SDK look like
devkitPro. devkitPro has an existing pacman client, signed repositories,
package conventions, and maintained target groups. Keep using it for the
platforms and packages it owns. NXDK, PS3DEV/PSL1GHT, VitaSDK, LibXenon, and
OpenOrbis each have their own source/build, environment, license, and binary
distribution constraints.

The Proteus Manager should present one SDK inventory and consistent lifecycle
operations while delegating to provider-specific installers and update flows.
Keep third-party SDKs in separate SDK roots and Proteus-built portlibs in
Proteus-owned per-platform overlays. Do not install foreign toolchains into
`/opt/devkitpro` merely to make one package manager appear universal. A
Proteus-hosted package catalog can later distribute independently licensed,
reproducibly built portlibs, with signed metadata and clear provenance; it
must not imply permission to redistribute proprietary or restricted SDK
components. First prove the generic recipe, staging, signature, ownership, and
rollback services before building a parallel pacman-compatible ecosystem.

## Current status

| Check | Result |
| --- | --- |
| Local NXDK C/C++ compiler wrappers | C/C++ CMake `sdk-verify` compile/link passed using the local NXDK wrapper overlay and an NDK-discovered LLD |
| `nxdk-link` executable link | Minimal PE32 link passed with NDK LLD; raw SDK C++ link remains blocked by missing `libc++.lib` |
| `nxdk-lib` archive tool | Wrapper delegates to host `llvm-lib`; no independent archive probe recorded here |
| `nxdk-cmake` | Inspected; wrapper around host CMake plus NXDK toolchain argument |
| NXDK version freshness | Local checkout commit recorded above; newer isolated install not attempted |
| Proteus Xbox application | Not linked; no emulator or hardware result |

See [platform status](status.md), [SDK Manager guidance](sdk-management.md),
and the [verification log](../verification.md) for the broader platform
matrix.
