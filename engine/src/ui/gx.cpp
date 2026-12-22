#include <proteus/ui_gx.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace proteus {
namespace {

uint8_t channel(real_t value) {
    return static_cast<uint8_t>(std::max(0.0f, std::min(1.0f, value)) * 255.0f + 0.5f);
}

const Theme* inherited_theme(const Node& node) {
    for (const Node* owner = &node; owner; owner = owner->parent())
        if (const auto* control = node_cast<NodeUI>(owner); control && control->theme)
            return control->theme.get();
    return nullptr;
}

ProteusGfxGxResult draw_rect(uint32_t width, uint32_t height, const Rect2& rectangle,
                             const Color& color) {
    if (rectangle.size.x <= 0 || rectangle.size.y <= 0) return PROTEUS_GFX_GX_OK;
    ProteusGfxVertex2D vertices[4]{};
    const uint8_t rgba[4]{channel(color.r), channel(color.g), channel(color.b), channel(color.a)};
    const float left = rectangle.position.x;
    const float top = rectangle.position.y;
    const float right = left + rectangle.size.x;
    const float bottom = top + rectangle.size.y;
    const float positions[4][2]{{left, top}, {right, top}, {right, bottom}, {left, bottom}};
    for (std::size_t index = 0; index < 4; ++index) {
        vertices[index].x = positions[index][0];
        vertices[index].y = positions[index][1];
        std::copy(rgba, rgba + 4, vertices[index].rgba);
    }
    constexpr uint32_t indices[6]{0, 1, 2, 0, 2, 3};
    return proteus_gfx_gx_draw_triangles_2d(width, height, vertices, 4, indices, 6);
}

const char* gx_error(ProteusGfxGxResult result) {
    switch (result) {
        case PROTEUS_GFX_GX_OK: return "success";
        case PROTEUS_GFX_GX_INVALID_ARGUMENT: return "invalid GX Panel geometry";
        case PROTEUS_GFX_GX_RESOURCE_ERROR: return "GX Panel geometry submission failed";
    }
    return "unknown GX Panel error";
}

} // namespace

GxUiRenderer::GxUiRenderer(uint32_t framebuffer_width, uint32_t framebuffer_height)
    : width_(framebuffer_width), height_(framebuffer_height) {}

bool GxUiRenderer::draw(const Node& root, std::string& error) const {
    if (!width_ || width_ > UINT16_MAX || !height_ || height_ > UINT16_MAX) {
        error = "GX NodeUI requires framebuffer dimensions from 1 to 65535";
        return false;
    }

    bool ok = true;
    auto visit = [&](auto&& self, const Node& node, Vector2 parent_position,
                     Vector2 parent_size, bool is_root) -> void {
        if (!ok || !node.visible) return;
        Vector2 position = parent_position;
        Vector2 child_size = parent_size;
        if (const auto* ui = node_cast<NodeUI>(&node)) {
            const Rect2 rectangle = resolve_control_rect(*ui, parent_position, parent_size);
            position = rectangle.position;
            child_size = rectangle.size;
            if (is_root && rectangle.size.x <= 0 && rectangle.size.y <= 0)
                child_size = parent_size;

            if (ui->enabled) {
                if (const auto* panel = node_cast<Panel>(&node)) {
                    const Theme* theme = inherited_theme(node);
                    const Color background = theme ? theme->panel_background : panel->background_color;
                    const Color border = theme ? theme->panel_border : panel->border_color;
                    const float border_width = std::max(0.0f,
                        theme ? theme->border_width : panel->border_width);
                    auto result = draw_rect(width_, height_, Rect2{position, child_size}, background);
                    if (result != PROTEUS_GFX_GX_OK) {
                        error = gx_error(result);
                        ok = false;
                        return;
                    }
                    const float horizontal = std::min(border_width, child_size.y * 0.5f);
                    const float vertical = std::min(border_width, child_size.x * 0.5f);
                    const Rect2 edges[] = {
                        {position, {child_size.x, horizontal}},
                        {{position.x, position.y + child_size.y - horizontal}, {child_size.x, horizontal}},
                        {position, {vertical, child_size.y}},
                        {{position.x + child_size.x - vertical, position.y}, {vertical, child_size.y}}
                    };
                    for (const Rect2& edge : edges) {
                        result = draw_rect(width_, height_, edge, border);
                        if (result != PROTEUS_GFX_GX_OK) {
                            error = gx_error(result);
                            ok = false;
                            return;
                        }
                    }
                }
            }
        } else if (const auto* node2d = node_cast<Node2D>(&node)) {
            position = position + node2d->position;
        }

        for (const auto& child : node.children())
            self(self, *child, position, child_size, false);
    };

    visit(visit, root, {}, Vector2{static_cast<real_t>(width_), static_cast<real_t>(height_)}, true);
    if (ok) error.clear();
    return ok;
}

} // namespace proteus
