#include <proteus/core.h>
#include <stdio.h>
int main(void) { printf("Proteus %s (%s endian)\n", proteus_version(), proteus_is_little_endian() ? "little" : "big"); return 0; }
