#include "../src/gfx/rsx_matrix.hpp"

#include <cassert>
#include <limits>

int main() {
    float identity[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };
    assert(proteus::gfx::rsx::valid_column_major_mvp(identity));
    assert(!proteus::gfx::rsx::valid_column_major_mvp(nullptr));
    identity[7] = std::numeric_limits<float>::quiet_NaN();
    assert(!proteus::gfx::rsx::valid_column_major_mvp(identity));
    identity[7] = std::numeric_limits<float>::infinity();
    assert(!proteus::gfx::rsx::valid_column_major_mvp(identity));
}
