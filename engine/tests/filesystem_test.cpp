#include <proteus/file.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {
void require(bool condition, const char *message) {
    if (!condition) {
        std::fprintf(stderr, "%s: %s\n", message, proteus_file_error());
        std::exit(1);
    }
}
}

int main() {
    const std::string path = "proteus-filesystem-test.bin";
    const std::array<uint8_t, 7> expected{{0x50, 0x00, 0x52, 0xff, 0x4f, 0x54, 0x53}};
    require(proteus_file_write_all(path.c_str(), expected.data(), expected.size()) ==
                PROTEUS_FILE_OK,
            "binary file write failed");
    require(proteus_file_exists(path.c_str()) == PROTEUS_FILE_OK,
            "written file was not found");
    uint64_t size = 0;
    require(proteus_file_size(path.c_str(), &size) == PROTEUS_FILE_OK &&
                size == expected.size(),
            "file size was not reported correctly");

    uint8_t *bytes = nullptr;
    size_t bytes_size = 0;
    require(proteus_file_read_all(path.c_str(), &bytes, &bytes_size) == PROTEUS_FILE_OK,
            "file read failed");
    require(bytes_size == expected.size() &&
                std::memcmp(bytes, expected.data(), expected.size()) == 0,
            "binary file contents changed");
    proteus_file_free(bytes);

    require(proteus_file_write_all(path.c_str(), nullptr, 0) == PROTEUS_FILE_OK,
            "empty file write failed");
    bytes = nullptr;
    bytes_size = 99;
    require(proteus_file_read_all(path.c_str(), &bytes, &bytes_size) == PROTEUS_FILE_OK &&
                bytes != nullptr && bytes_size == 0,
            "empty file read did not return an owned empty buffer");
    proteus_file_free(bytes);

    bytes = reinterpret_cast<uint8_t *>(1);
    bytes_size = 99;
    require(proteus_file_read_all("missing/proteus-file", &bytes, &bytes_size) ==
                PROTEUS_FILE_IO_ERROR && bytes == nullptr && bytes_size == 0,
            "failed read did not reset outputs");
    require(proteus_file_read_all(nullptr, &bytes, &bytes_size) ==
                PROTEUS_FILE_INVALID_ARGUMENT,
            "null path was not rejected");

    std::remove(path.c_str());
    require(proteus_file_exists(path.c_str()) == PROTEUS_FILE_IO_ERROR,
            "removed file still exists");
    return 0;
}
