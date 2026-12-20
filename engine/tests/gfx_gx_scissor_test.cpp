#include "../src/gfx/gx_scissor.hpp"

int main() {
    using proteus::gfx::gx::ScissorBox;
    using proteus::gfx::gx::clip_scissor;

    ScissorBox box{};
    if (!clip_scissor(640, 480, 8, 12, 100, 50, box) ||
        box.x != 8 || box.y != 12 || box.width != 100 || box.height != 50)
        return 1;

    if (!clip_scissor(640, 480, -10, -20, 30, 40, box) ||
        box.x != 0 || box.y != 0 || box.width != 20 || box.height != 20)
        return 2;

    if (!clip_scissor(640, 480, 630, 470, 40, 40, box) ||
        box.x != 630 || box.y != 470 || box.width != 10 || box.height != 10)
        return 3;

    if (!clip_scissor(640, 480, 700, 500, 40, 40, box) ||
        box.x != 0 || box.y != 0 || box.width != 0 || box.height != 0)
        return 4;

    if (!clip_scissor(640, 480, 0, 0, 0, 20, box) ||
        box.width != 0 || box.height != 0)
        return 5;

    if (clip_scissor(2048, 480, 0, 0, 1, 1, box) ||
        clip_scissor(640, 0, 0, 0, 1, 1, box))
        return 6;

    if (!clip_scissor(2047, 2047, 2046, 2046, UINT32_MAX, UINT32_MAX, box) ||
        box.x != 2046 || box.y != 2046 || box.width != 1 || box.height != 1)
        return 7;
    return 0;
}
