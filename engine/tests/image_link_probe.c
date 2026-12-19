#include <proteus/image.h>

int main(void) {
    ProteusImage image = {0, 0, 0};
    proteus_image_free(&image);
    return proteus_image_error() == 0;
}
