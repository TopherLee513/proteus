#include <proteus/ui_sdl2.hpp>

int main() {
    proteus::Sdl2UiRenderer renderer(nullptr);
    return renderer.available() ? 1 : 0;
}
