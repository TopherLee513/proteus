#pragma once

#include <cmath>

namespace proteus::gfx::rsx {

inline bool valid_column_major_mvp(const float *matrix) {
    if (!matrix) return false;
    for (unsigned i = 0; i < 16; ++i)
        if (!std::isfinite(matrix[i])) return false;
    return true;
}

} // namespace proteus::gfx::rsx
