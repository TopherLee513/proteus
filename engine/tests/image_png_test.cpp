#include <proteus/image.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    ProteusImage image{};
    try {
        require(proteus_image_load(PROTEUS_TEST_PNG_PATH, &image) == 0,
                proteus_image_error());
        require(image.width > 0 && image.height > 0 && image.rgba,
                "PNG file decoder returned an empty image");
        const size_t bytes = static_cast<size_t>(image.width) * image.height * 4u;
        std::vector<unsigned char> encoded;
        {
            std::ifstream input(PROTEUS_TEST_PNG_PATH, std::ios::binary);
            require(input.good(), "could not open PNG test image");
            encoded.assign(std::istreambuf_iterator<char>(input), {});
        }
        ProteusImage memory_image{};
        require(proteus_image_load_memory(encoded.data(), encoded.size(), &memory_image) == 0,
                proteus_image_error());
        require(memory_image.width == image.width && memory_image.height == image.height,
                "PNG file and memory decoders disagree on dimensions");
        require(std::memcmp(memory_image.rgba, image.rgba, bytes) == 0,
                "PNG file and memory decoders disagree on RGBA pixels");
        proteus_image_free(&memory_image);

        const unsigned char invalid[] = {1, 2, 3, 4, 5, 6, 7, 8};
        require(proteus_image_load_memory(invalid, sizeof(invalid), &memory_image) != 0,
                "non-PNG input unexpectedly decoded");
        require(proteus_image_error()[0] != '\0', "invalid PNG has no diagnostic");
        require(proteus_image_load_memory(encoded.data(), 8, &memory_image) != 0,
                "truncated PNG unexpectedly decoded");
        require(proteus_image_error()[0] != '\0', "truncated PNG has no diagnostic");
        proteus_image_free(&image);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        proteus_image_free(&image);
        return 1;
    }
}
