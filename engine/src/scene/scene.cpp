#include <proteus/scene.hpp>

#include <algorithm>
#include <cmath>

namespace proteus {

namespace {
Transform2D local_transform(const Node2D& node) {
    const real_t cosine = std::cos(node.rotation);
    const real_t sine = std::sin(node.rotation);
    return {{cosine * node.scale.x, sine * node.scale.x},
            {-sine * node.scale.y, cosine * node.scale.y}, node.position};
}
}

Transform2D Node2D::global_parent_transform() const {
    std::vector<const Node2D*> ancestry;
    for (const Node* current = parent(); current; current = current->parent())
        if (const auto* spatial = dynamic_cast<const Node2D*>(current))
            ancestry.push_back(spatial);
    Transform2D result;
    for (auto it = ancestry.rbegin(); it != ancestry.rend(); ++it)
        result = compose_transform(result, local_transform(**it));
    return result;
}

Transform2D Node2D::global_transform() const {
    return compose_transform(global_parent_transform(), local_transform(*this));
}

Transform3D Node3D::global_parent_transform() const {
    std::vector<const Node3D*> ancestry;
    for (const Node* current = parent(); current; current = current->parent())
        if (const auto* spatial = dynamic_cast<const Node3D*>(current))
            ancestry.push_back(spatial);

    Transform3D result;
    for (auto it = ancestry.rbegin(); it != ancestry.rend(); ++it)
        result = compose_transform(result, (*it)->transform);
    return result;
}

Transform3D Node3D::global_transform() const {
    return compose_transform(global_parent_transform(), transform);
}

Node* Node::add_child(std::unique_ptr<Node> child) {
    if (!child || child.get() == this || child->parent_) return nullptr;
    child->parent_ = this;
    Node* result = child.get();
    children_.push_back(std::move(child));
    return result;
}

std::unique_ptr<Node> Node::remove_child(Node* child) {
    if (processing_) return {};
    const auto found = std::find_if(children_.begin(), children_.end(),
        [child](const std::unique_ptr<Node>& candidate) { return candidate.get() == child; });
    if (found == children_.end()) return {};
    std::unique_ptr<Node> result = std::move(*found);
    children_.erase(found);
    result->parent_ = nullptr;
    return result;
}

Node* Node::find_by_editor_id(const std::string& id) {
    if (id.empty()) return nullptr;
    if (editor_id == id) return this;
    for (const auto& child : children_)
        if (Node* found = child->find_by_editor_id(id)) return found;
    return nullptr;
}

const Node* Node::find_by_editor_id(const std::string& id) const {
    if (id.empty()) return nullptr;
    if (editor_id == id) return this;
    for (const auto& child : children_)
        if (const Node* found = child->find_by_editor_id(id)) return found;
    return nullptr;
}

void Node::process(real_t delta_seconds) {
    if (processing_) return;
    struct ProcessingGuard {
        explicit ProcessingGuard(bool& processing) : processing(processing) { processing = true; }
        ~ProcessingGuard() { processing = false; }
        bool& processing;
    } guard(processing_);

    const std::size_t component_count = components_.size();
    for (std::size_t i = 0; i < component_count; ++i) {
        Component* component = components_[i].get();
        if (component->enabled) component->process(delta_seconds);
    }
    const std::size_t child_count = children_.size();
    for (std::size_t i = 0; i < child_count; ++i) {
        Node* child = children_[i].get();
        if (child->visible) child->process(delta_seconds);
    }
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
bool hit_button(Node& node, Vector2 point, Vector2 parent_position, Vector2 parent_size,
                SceneDisplayTarget display, bool in_gamepad = false, bool is_root = false) {
    if (!node.visible) return false;
    if (dynamic_cast<WiiUGamePadViewport*>(&node)) {
        if (display == SceneDisplayTarget::Primary || in_gamepad) return false;
        for (const auto& child : node.children())
            if (hit_button(*child, point, {}, parent_size, display, true, true)) return true;
        return false;
    }
    if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
        for (const auto& child : node.children())
            if (hit_button(*child, point, parent_position, parent_size, display, false)) return true;
        return false;
    }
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
        if (hit_button(**iterator, point, offset, child_size, display, in_gamepad)) return true;
    return false;
}

void collect_buttons(Node& node, SceneDisplayTarget display, std::vector<Button*>& buttons,
                    bool in_gamepad = false) {
    if (!node.visible) return;
    if (dynamic_cast<WiiUGamePadViewport*>(&node)) {
        if (display == SceneDisplayTarget::Primary || in_gamepad) return;
        for (const auto& child : node.children()) collect_buttons(*child, display, buttons, true);
        return;
    }
    if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
        for (const auto& child : node.children()) collect_buttons(*child, display, buttons, false);
        return;
    }
    if (auto* button = dynamic_cast<Button*>(&node); button && button->enabled)
        buttons.push_back(button);
    for (const auto& child : node.children()) collect_buttons(*child, display, buttons, in_gamepad);
}

} // namespace

SceneTree::SceneTree(std::unique_ptr<Node> root) : root_(std::move(root)) {
    if (!root_) return;
    auto find_first_button = [&](auto&& self, Node& node) -> Button* {
        if (!node.visible) return nullptr;
        if (dynamic_cast<WiiUGamePadViewport*>(&node)) return nullptr;
        if (auto* button = dynamic_cast<Button*>(&node); button && button->enabled) return button;
        for (const auto& child : node.children())
            if (auto* button = self(self, *child)) return button;
        return nullptr;
    };
    if (auto* first = find_first_button(find_first_button, *root_)) {
        first->focused = true;
        focused_button_index_[0] = 0;
    }
}

bool SceneTree::pointer_down(Vector2 position) {
    Vector2 size{};
    if (const auto* ui = root_ ? dynamic_cast<const NodeUI*>(root_.get()) : nullptr) size = ui->size;
    return pointer_down(position, size);
}

bool SceneTree::pointer_down(Vector2 position, Vector2 viewport_size) {
    return pointer_down(position, viewport_size, SceneDisplayTarget::Primary);
}

bool SceneTree::pointer_down(Vector2 position, Vector2 viewport_size, SceneDisplayTarget display) {
    if (display != SceneDisplayTarget::Primary && display != SceneDisplayTarget::WiiUGamePad)
        return false;
    return root_ && hit_button(*root_, position, {}, viewport_size, display, false, true);
}

bool SceneTree::dispatch_input(const ProteusInputEvent& event, Vector2 viewport_size) {
    return dispatch_input_for_display(event, viewport_size, SceneDisplayTarget::Primary);
}

bool SceneTree::dispatch_input_for_display(const ProteusInputEvent& event, Vector2 viewport_size,
                                           SceneDisplayTarget display) {
    if (!root_ || (display != SceneDisplayTarget::Primary &&
                   display != SceneDisplayTarget::WiiUGamePad)) return false;

    if (event.type == PROTEUS_INPUT_MOUSE_BUTTON_DOWN)
        return pointer_down({event.x, event.y}, viewport_size, display);
    if (event.type == PROTEUS_INPUT_TOUCH_DOWN)
        return pointer_down({event.x * viewport_size.x, event.y * viewport_size.y}, viewport_size, display);

    const bool action_event = event.type == PROTEUS_INPUT_KEY_DOWN ||
        event.type == PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN ||
        event.type == PROTEUS_INPUT_CONTROLLER_AXIS;
    if (!action_event) return false;

    std::vector<Button*> buttons;
    collect_buttons(*root_, display, buttons);
    const int display_index = display == SceneDisplayTarget::WiiUGamePad ? 1 : 0;
    if (buttons.empty()) {
        focused_button_index_[display_index] = -1;
        return false;
    }
    int& focused_index = focused_button_index_[display_index];
    if (focused_index < 0 || focused_index >= static_cast<int>(buttons.size()) ||
        !buttons[static_cast<size_t>(focused_index)]->focused) {
        focused_index = -1;
        for (size_t i = 0; i < buttons.size(); ++i) {
            if (buttons[i]->focused) {
                focused_index = static_cast<int>(i);
                break;
            }
        }
    }
    auto set_focus = [&](int index) {
        focused_index = (index + static_cast<int>(buttons.size())) % static_cast<int>(buttons.size());
        for (size_t i = 0; i < buttons.size(); ++i)
            buttons[i]->focused = static_cast<int>(i) == focused_index;
    };

    if (event.action == PROTEUS_ACTION_UP || event.action == PROTEUS_ACTION_LEFT) {
        set_focus(focused_index < 0 ? static_cast<int>(buttons.size()) - 1 : focused_index - 1);
        return true;
    }
    if (event.action == PROTEUS_ACTION_DOWN || event.action == PROTEUS_ACTION_RIGHT) {
        set_focus(focused_index < 0 ? 0 : focused_index + 1);
        return true;
    }
    if (event.action == PROTEUS_ACTION_ACCEPT) {
        if (focused_index < 0) set_focus(0);
        if (buttons[static_cast<size_t>(focused_index)]->pressed)
            buttons[static_cast<size_t>(focused_index)]->pressed();
        return true;
    }
    return false;
}

bool SceneTree::dispatch_input_mapped(const ProteusInputEvent& event, Vector2 viewport_size,
                                      const ProteusInputBinding* bindings,
                                      std::size_t binding_count) {
    return dispatch_input_mapped_for_display(event, viewport_size, bindings, binding_count,
                                             SceneDisplayTarget::Primary);
}

bool SceneTree::dispatch_input_mapped_for_display(const ProteusInputEvent& event, Vector2 viewport_size,
                                                   const ProteusInputBinding* bindings,
                                                   std::size_t binding_count,
                                                   SceneDisplayTarget display) {
    if (event.type == PROTEUS_INPUT_MOUSE_BUTTON_DOWN || event.type == PROTEUS_INPUT_TOUCH_DOWN)
        return dispatch_input_for_display(event, viewport_size, display);
    uint32_t action = 0;
    float value = 0.0f;
    if (proteus_input_action_map_evaluate(bindings, binding_count, &event, &action, &value) !=
            PROTEUS_INPUT_MAP_MATCH || action < PROTEUS_ACTION_UP || action > PROTEUS_ACTION_CANCEL)
        return false;
    (void)value;
    ProteusInputEvent mapped = event;
    mapped.action = action;
    return dispatch_input_for_display(mapped, viewport_size, display);
}

void SceneTree::update(real_t delta_seconds) {
    if (root_ && std::isfinite(delta_seconds) && delta_seconds >= 0)
        root_->process(delta_seconds);
}

} // namespace proteus
