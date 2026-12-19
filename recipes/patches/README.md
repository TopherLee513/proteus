# Experimental port patch sets

## SDL2 2.32.10: OGC (GameCube/Wii)

`sdl2-2.32.10-ogc.patch` adds
the devkitPro OGC audio, video/GX, input, timer, threading, and filesystem
port to upstream SDL2 2.32.10. It was adapted from the Wii SDL2 2.28.5
community patch and adjusted for the newer SDL renderer callback ABI, joystick
GUID API, CMake platform selection, and current OGC bootstrap points.

The complete patch applies to the official `SDL2-2.32.10.tar.gz` source with
`patch -p1`. The archive SHA256 used for the compile/link probe was
`5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165`. The
source patch used as the port baseline had SHA256
`605c3065e6848a7f9754229ef675e10f9a5d9f99d8a1f46eea147c85d6e62d94`.

The OGC static libraries were built with devkitPPC GCC 16.2.0 for GameCube and
Wii. Separate CMake consumers using each installed package compiled and linked
`SDL_Init`, window/renderer creation, and `SDL_RenderGeometry`. No resulting
ELF was executed. Audio output, controller behavior, mouse behavior, GX pixels,
and hardware compatibility remain unverified. This patch is a source artifact,
but the Portlibs Manager does not yet have a safe staged source-build executor;
the existing SDK-installed SDL2 packages remain unchanged.

The patch contains upstream SDL and devkitPro-derived source with its existing
copyright and license notices. Keep those notices intact and review all
upstream terms before redistributing a built library or package.

Sources:

- [SDL2 2.32.10 release](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10)
- [devkitPro Wii SDL2 package recipe](https://github.com/devkitPro/pacman-packages/blob/master/wii/SDL2/PKGBUILD)
- [devkitPro pacman package repository](https://github.com/devkitPro/pacman-packages)
