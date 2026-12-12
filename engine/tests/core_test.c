#include <proteus/core.h>
#include <string.h>
int main(int argc, char **argv) {
    const int little_endian = proteus_is_little_endian();
    return argc != 2 || strcmp(proteus_version(), argv[1]) != 0 ||
        (little_endian != 0 && little_endian != 1);
}
