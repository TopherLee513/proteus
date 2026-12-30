# Console export formats

The Project menu's **Export Project…** window separates Homebrew/launcher
folders from installable package output. It builds the selected CMake project
first, then stages the known executable targets `proteus_app` or
`proteus_game_testbed` under the Proteus workspace's `exports/` directory.

| Target | Homebrew export | Installable output | Launcher icon |
| --- | --- | --- | --- |
| Wii / GameCube | `elf2dol` creates `apps/<project>/boot.dol`, `meta.xml`, icon, assets, and scenes | WAD unavailable; no configured WAD adapter | Homebrew Launcher `icon.png` |
| Wii U | Homebrew Launcher folder contains `wiiu/apps/<project>/app.elf` or `.rpx`, metadata, icon, assets, and scenes; starter requests WUT RPX generation and WUHB packaging | WUP unavailable; title packaging tools are not configured. | Homebrew Launcher icon and WUHB icon when RPX packaging succeeds |
| PS3 | SELF export folder with project assets and icon | Homebrew PKG via PSL1GHT packager scripts if the selected PS3DEV has all required tools and Python 2 | PKG `ICON0.PNG` |

Wii and GameCube exports require `elf2dol`. All launcher icon exports require
`assets/icon.png` or the bundled `assets/images/mascot.png` and ImageMagick `convert`.
The PS3 PKG path also requires `make_self_npdrm`, `sfo.py`, `pkg.py`,
`sfo.xml`, and `package_finalize` under the selected SDK's `bin/` directory.
The app ID in `proteus.project` must be nine uppercase letters or digits.

Exports are built for homebrew SDK environments. They do not contain retail
signatures or proprietary SDK content. Producing a file does not prove it
installs or launches: emulator and hardware checks remain separate. Current
export supports the two starter target names above; arbitrary CMake executable
discovery, user-selected export artifacts, Wii WAD, Wii U WUP, and RPX
conversion for projects not using the WUT CMake helper remain future work.

PSL1GHT documents `.self` output and `make pkg` for samples that define package
metadata in their Makefiles. Proteus supplies the equivalent package inputs
for the generated CMake starter, including its project title, app ID, icon, and
assets; the packaging tools are still invoked from the selected local SDK.
See the [PSL1GHT application build notes](https://github.com/ps3dev/PSL1GHT#building-applications)
and [Wii DOL conversion rule](https://github.com/devkitPro/devkitppc-rules/blob/master/wii_rules).
The [devkitPro WUT CMake helpers](https://github.com/devkitPro/wut#usage) document `wut_create_rpx(target)` and its RPX output.
