#include "../src/gfx/rsx_color.hpp"

#include <cassert>

int main() {
    using proteus::gfx::rsx::channel_to_byte;
    using proteus::gfx::rsx::pack_argb;
    assert(channel_to_byte(0.0f) == 0);
    assert(channel_to_byte(0.5f) == 128);
    assert(channel_to_byte(1.0f) == 255);
    assert(channel_to_byte(-1.0f) == 0);
    assert(channel_to_byte(2.0f) == 255);
    assert(pack_argb(1.0f, 0.5f, 0.0f, 1.0f) == 0xffff8000u);
    assert(pack_argb(0.0f, 0.0f, 1.0f, 0.25f) == 0x400000ffu);
}
