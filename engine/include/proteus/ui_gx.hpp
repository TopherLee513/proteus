#ifndef PROTEUS_UI_GX_HPP
#define PROTEUS_UI_GX_HPP

#include <proteus/gfx_gx.h>
#include <proteus/scene.hpp>

#include <string>

namespace proteus {

/** Native GameCube/Wii GX adapter for Panel backgrounds and borders.
 *
 * The application owns libogc/GX initialization, framebuffer dimensions,
 * frame lifecycle, and presentation. This adapter draws Panel nodes from the
 * scene tree using the current fixed-function GX frame. It changes GX state
 * through the geometry adapter and does not restore the caller's state.
 * Other controls are traversed as containers but are not rendered by this
 * initial GX NodeUI slice.
 */
class GxUiRenderer {
public:
    GxUiRenderer(uint32_t framebuffer_width, uint32_t framebuffer_height);

    /** Draw visible Panel nodes; return false with a diagnostic on invalid size
     * or a GX geometry submission failure.
     */
    bool draw(const Node& root, std::string& error) const;

private:
    uint32_t width_ = 0;
    uint32_t height_ = 0;
};

} // namespace proteus

#endif
