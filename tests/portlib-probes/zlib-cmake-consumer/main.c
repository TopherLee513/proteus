#include <stdio.h>
#include <string.h>
#include <zlib.h>

int main(void) {
    static const unsigned char input[] =
        "Proteus zlib portlib consumer: compress then restore this payload.";
    unsigned char compressed[256];
    unsigned char restored[sizeof(input)];
    uLongf compressed_size = (uLongf)sizeof(compressed);
    uLongf restored_size = (uLongf)sizeof(restored);

    if (compress2(compressed, &compressed_size, input, (uLong)sizeof(input), Z_BEST_COMPRESSION) != Z_OK) {
        fputs("zlib compression failed\n", stderr);
        return 1;
    }
    if (uncompress(restored, &restored_size, compressed, compressed_size) != Z_OK ||
        restored_size != sizeof(input) || memcmp(restored, input, sizeof(input)) != 0) {
        fputs("zlib decompression or payload comparison failed\n", stderr);
        return 2;
    }
    return 0;
}
