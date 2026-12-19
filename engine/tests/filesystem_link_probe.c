#include <proteus/file.h>

int main(void) {
    uint8_t *bytes = 0;
    size_t size = 0;
    uint64_t file_size = 0;
    ProteusFileResult (*read_file)(const char *, uint8_t **, size_t *) = proteus_file_read_all;
    ProteusFileResult (*write_file)(const char *, const void *, size_t) = proteus_file_write_all;
    ProteusFileResult (*query_size)(const char *, uint64_t *) = proteus_file_size;
    ProteusFileResult (*exists)(const char *) = proteus_file_exists;
    void (*release)(void *) = proteus_file_free;
    const char *(*error)(void) = proteus_file_error;
    (void)bytes;
    (void)size;
    (void)file_size;
    (void)read_file;
    (void)write_file;
    (void)query_size;
    (void)exists;
    (void)release;
    (void)error;
    return 0;
}
