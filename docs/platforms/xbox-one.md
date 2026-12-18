# Xbox One feasibility

## Current decision

Xbox One is not the same target as the original Xbox `nxdk` profile or the
Xbox 360 `libxenon` profile. The existing Proteus `xbox` preset means original
Xbox/nxdk and must not be used for Xbox One.

There is no Xbox One CMake toolchain in this repository. The supported public
Microsoft workflows are Windows-based UWP Developer Mode and Microsoft GDK
development. Microsoft documents Visual Studio as the primary Xbox app
development environment and its GDK as the platform SDK; the published UWP
workflow pairs Visual Studio with a console in Developer Mode. Microsoft also
states that UWP-based games are no longer accepted in the Xbox Store. A Linux
cross compiler, open Xbox One SDK, or a direct Linux-to-Xbox-One Proteus build
has not been verified, so none is claimed here.

For a retail Xbox One used as a test device, the realistic first experiment is
a Windows-hosted UWP test app built with the matching Windows SDK, activated
Developer Mode, and side-loaded through Xbox Device Portal. That is a separate
Windows packaging/deployment adapter, not a native console toolchain; SDL2,
Proteus graphics, controller mapping, audio, and runtime limits would each
need independent validation. Commercial GDK work requires the appropriate
Microsoft developer program access and tooling. Do not add a public Xbox One
profile until the exact SDK access, package format, and permitted deployment
workflow are confirmed.

References:

- [Microsoft: UWP apps on Xbox FAQ](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/frequently-asked-questions)
- [Microsoft: Xbox app development options](https://learn.microsoft.com/en-us/windows/uwp/apps-for-xbox/development-options)
- [Microsoft: GDK overview](https://learn.microsoft.com/en-us/gaming/gdk/docs/gdk-dev/intro/introduction?view=gdk-2604)
- [Microsoft: Xbox One Developer Mode getting started](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/getting-started)
