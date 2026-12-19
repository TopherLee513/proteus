#ifndef PROTEUS_PS3_MEMORY_H
#define PROTEUS_PS3_MEMORY_H

/*
 * PS3Dev's PPU sysroot omits the legacy <memory.h> spelling used by Bullet
 * 2.88. The required declarations are provided by the standard <string.h>.
 * This header is added only to Bullet targets in the PS3 profile.
 */
#include <string.h>

#endif
