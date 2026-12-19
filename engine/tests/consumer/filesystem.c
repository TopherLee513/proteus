#include <proteus/file.h>

#include <stdio.h>
#include <string.h>

int main(void) {
    const char *path = "proteus-installed-file-test.bin";
    const uint8_t expected[] = {0x50, 0x00, 0x52, 0xff};
    uint8_t *bytes = NULL;
    size_t size = 0;
    uint64_t file_size = 0;
    int result = 1;

    if (proteus_file_write_all(path, expected, sizeof(expected)) != PROTEUS_FILE_OK)
        goto cleanup;
    if (proteus_file_size(path, &file_size) != PROTEUS_FILE_OK ||
        file_size != sizeof(expected)) goto cleanup;
    if (proteus_file_read_all(path, &bytes, &size) != PROTEUS_FILE_OK ||
        size != sizeof(expected) || memcmp(bytes, expected, size) != 0)
        goto cleanup;
    result = 0;

cleanup:
    proteus_file_free(bytes);
    remove(path);
    return result;
}
