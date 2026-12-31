# Branch and release policy

## Working branches

- `main` contains stable, versioned releases.
- `dev` is the integration branch for the next release.
- Create one temporary branch per feature or fix from the latest `dev`:
  `feature/<short-name>`, `fix/<short-name>`, or `docs/<short-name>`.
- Push the branch and open a pull request into `dev`. Keep unrelated changes in
  separate branches and commits.
- A branch is ready to merge after its required checks pass and the change has
  review. Merge it into `dev`, then delete the temporary local and remote branch.
- Promote a stable `dev` snapshot to `main` with a release pull request after
  the relevant acceptance gates pass. Prepare it on
  `release/<product>-vX.Y.Z`, branched from `dev`; merge it to `main` only after
  release checks pass. Release tags must point to commits already reachable
  from `main`; the component artifact workflow enforces that rule.
- Do not force-push shared branches or move release tags. If a release needs a
  correction, publish a new patch version.

## Independent SemVer streams

Proteus uses three independent `MAJOR.MINOR.PATCH` version streams. CMake
project versions omit the leading `v`; release tags include it.

| Product | Version source | Release tag | Current source version |
| --- | --- | --- | --- |
| Toolchain | `proteus-toolchain/CMakeLists.txt` | `toolchain-vX.Y.Z` | `0.1.0` |
| Engine | `engine/CMakeLists.txt` | `engine-vX.Y.Z` | `0.0.23` |
| Editor/GUI suite | root `CMakeLists.txt` | `editor-vX.Y.Z` | `0.0.23` |

Version streams are not required to match. A change that touches multiple
products may cause each affected product to receive its own version bump and
release. Toolchain/Engine/Editor tags are checked against their own CMake
version before packaging. Each release manifest records the product version,
source commit, target, dependencies, artifact digest, and separate build and
runtime evidence.

Before `1.0.0`, public APIs and package contracts are still unstable; increment
the minor version for feature work or breaking changes and the patch version
for fixes and compatible refinements. At `1.0.0` and later, follow SemVer:
major for incompatible API/package changes, minor for compatible features, and
patch for compatible fixes. Keep release notes scoped to the product being
versioned. Never imply that an artifact was emulator- or hardware-tested unless
the manifest records that evidence.

## Current automation

`.github/workflows/component-artifacts.yml` packages Toolchain, Engine, and
Editor/GUI artifacts on manual runs and publishes releases for the matching
version tags. The hosted workflow covers the independent Toolchain bundle and
Linux x86_64 Engine and Editor/GUI packages. Android and console builds remain
separate work. The workflow must pass before a package is treated as
publishable; source presence or local compilation alone is not a release.

The pull request workflow supplies pre-merge CI results. Repository branch
protection must require that check and review before merging; workflow files
cannot configure GitHub's branch protection settings on their own.
