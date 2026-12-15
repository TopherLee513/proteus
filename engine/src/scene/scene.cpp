#include <proteus/scene.hpp>

#include <algorithm>
#include <cmath>

namespace proteus {

Node* Node::add_child(std::unique_ptr<Node> child) {
    if (!child || child.get() == this || child->parent_) return nullptr;
    child->parent_ = this;
    Node* result = child.get();
    children_.push_back(std::move(child));
    return result;
}

std::unique_ptr<Node> Node::remove_child(Node* child) {
    const auto found = std::find_if(children_.begin(), children_.end(),
        [child](const std::unique_ptr<Node>& candidate) { return candidate.get() == child; });
    if (found == children_.end()) return {};
    std::unique_ptr<Node> result = std::move(*found);
    children_.erase(found);
    result->parent_ = nullptr;
    return result;
}

void Node::process(real_t delta_seconds) {
    for (const auto& component : components_)
        if (component->enabled) component->process(delta_seconds);
    for (const auto& child : children_)
        if (child->visible) child->process(delta_seconds);
}

Rect2 resolve_control_rect(const NodeUI& control, Vector2 parent_position, Vector2 parent_size) {
    const auto& a = control.anchors;
    const auto& o = control.offsets;
    const bool anchored = a.x != 0 || a.y != 0 || a.z != 0 || a.w != 0 ||
        o.x != 0 || o.y != 0 || o.z != 0 || o.w != 0;
    Rect2 rectangle;
    if (anchored) {
        rectangle.position = {parent_position.x + a.x * parent_size.x + o.x,
                              parent_position.y + a.y * parent_size.y + o.y};
        rectangle.size = {a.z * parent_size.x + o.z - a.x * parent_size.x - o.x,
                          a.w * parent_size.y + o.w - a.y * parent_size.y - o.y};
    } else {
        rectangle.position = parent_position + control.position;
        rectangle.size = control.size;
    }
    rectangle.size.x = std::max(rectangle.size.x, control.custom_minimum_size.x);
    rectangle.size.y = std::max(rectangle.size.y, control.custom_minimum_size.y);
    return rectangle;
}

namespace {
bool hit_button(Node& node, Vector2 point, Vector2 parent_position, Vector2 parent_size, bool is_root = false) {
    if (!node.visible) return false;
    Vector2 offset = parent_position;
    Vector2 child_size = parent_size;
    if (auto* control = dynamic_cast<NodeUI*>(&node)) {
        const auto rectangle = resolve_control_rect(*control, parent_position, parent_size);
        offset = rectangle.position;
        child_size = rectangle.size;
        if (is_root && rectangle.size.x <= 0 && rectangle.size.y <= 0) child_size = parent_size;
        if (control->enabled) {
            if (auto* button = dynamic_cast<Button*>(control)) {
                const bool inside = point.x >= offset.x && point.y >= offset.y &&
                    point.x < offset.x + rectangle.size.x && point.y < offset.y + rectangle.size.y;
                if (inside) {
                    if (button->pressed) button->pressed();
                    return true;
                }
            }
        }
    } else if (auto* node2d = dynamic_cast<Node2D*>(&node)) {
        offset = offset + node2d->position;
    }
    for (auto iterator = node.children().rbegin(); iterator != node.children().rend(); ++iterator)
        if (hit_button(**iterator, point, offset, child_size)) return true;
    return false;
}

} // namespace

bool SceneTree::pointer_down(Vector2 position) {
    Vector2 size{};
    if (const auto* ui = root_ ? dynamic_cast<const NodeUI*>(root_.get()) : nullptr) size = ui->size;
    return pointer_down(position, size);
}

bool SceneTree::pointer_down(Vector2 position, Vector2 viewport_size) {
    return root_ && hit_button(*root_, position, {}, viewport_size, true);
}

void SceneTree::update(real_t delta_seconds) {
    if (root_ && std::isfinite(delta_seconds) && delta_seconds >= 0)
        root_->process(delta_seconds);
}

} // namespace proteus
