#include <proteus/scene.hpp>

#include <algorithm>
#include <cmath>

namespace proteus {

namespace {
template<class N, class F>
void for_each_active_child(N& node, F&& callback, bool reverse = false) {
    const auto& children = node.children();
    if (reverse) {
        for (std::size_t i = children.size(); i > 0; --i)
            if (scene_child_is_active(node, i - 1)) callback(*children[i - 1]);
    } else {
        for (std::size_t i = 0; i < children.size(); ++i)
            if (scene_child_is_active(node, i)) callback(*children[i]);
    }
}

std::size_t utf8_length(const std::string& text) {
    std::size_t length = 0;
    for (const unsigned char byte : text)
        if ((byte & 0xc0u) != 0x80u) ++length;
    return length;
}

std::size_t utf8_byte_offset(const std::string& text, std::size_t character_offset) {
    std::size_t characters = 0;
    for (std::size_t byte_offset = 0; byte_offset < text.size(); ++byte_offset) {
        const auto byte = static_cast<unsigned char>(text[byte_offset]);
        if ((byte & 0xc0u) == 0x80u) continue;
        if (characters == character_offset) return byte_offset;
        ++characters;
    }
    return text.size();
}

std::size_t utf8_previous_offset(const std::string& text, std::size_t byte_offset) {
    if (byte_offset == 0) return 0;
    --byte_offset;
    while (byte_offset > 0 &&
           (static_cast<unsigned char>(text[byte_offset]) & 0xc0u) == 0x80u) --byte_offset;
    return byte_offset;
}

std::size_t utf8_next_offset(const std::string& text, std::size_t byte_offset) {
    if (byte_offset >= text.size()) return text.size();
    ++byte_offset;
    while (byte_offset < text.size() &&
           (static_cast<unsigned char>(text[byte_offset]) & 0xc0u) == 0x80u) ++byte_offset;
    return byte_offset;
}

void initialize_line_edit_caret(LineEdit& edit) {
    const auto length = utf8_length(edit.text);
    if (!edit.cursor_initialized) {
        edit.cursor_position = length;
        edit.selection_anchor = length;
        edit.cursor_initialized = true;
    } else {
        edit.cursor_position = std::min(edit.cursor_position, length);
        edit.selection_anchor = std::min(edit.selection_anchor, length);
    }
}

void clear_button_focus(Node& node) {
    if (auto* button = node_cast<Button>(&node)) button->focused = false;
    for (const auto& child : node.children()) clear_button_focus(*child);
}

bool contains_node(const Node& root, const Node* target) {
    if (&root == target) return true;
    for (const auto& child : root.children())
        if (contains_node(*child, target)) return true;
    return false;
}

TabContainer* hit_tab_header(Node& node, Vector2 point, Vector2 parent_position,
                             Vector2 parent_size, bool is_root = false) {
    if (!node.visible) return nullptr;
    Vector2 position = parent_position;
    Vector2 size = parent_size;
    if (auto* ui = node_cast<NodeUI>(&node)) {
        if (!ui->enabled) return nullptr;
        const auto rectangle = resolve_control_rect(*ui, parent_position, parent_size);
        position = rectangle.position;
        size = rectangle.size;
        if (is_root && rectangle.size.x <= 0 && rectangle.size.y <= 0) size = parent_size;
    } else if (auto* node2d = node_cast<Node2D>(&node)) position = position + node2d->position;

    if (auto* tabs = node_cast<TabContainer>(&node); tabs && !tabs->children().empty()) {
        const real_t header_height = std::max<real_t>(0, std::min(tabs->tab_bar_height, size.y));
        if (point.x >= position.x && point.x < position.x + size.x &&
            point.y >= position.y && point.y < position.y + header_height) {
            const auto count = tabs->children().size();
            const auto index = static_cast<std::size_t>((point.x - position.x) / std::max<real_t>(1, size.x) * count);
            if (tabs->set_current_tab(std::min(index, count - 1))) return tabs;
        }
    }
    const auto& children = node.children();
    for (std::size_t i = children.size(); i > 0; --i)
        if (scene_child_is_active(node, i - 1))
            if (auto* hit = hit_tab_header(*children[i - 1], point, position, size)) return hit;
    return nullptr;
}

ItemList* hit_item_list(Node& node, Vector2 point, Vector2 parent_position,
                       Vector2 parent_size, std::size_t& item_index,
                       SceneDisplayTarget display, bool in_gamepad = false,
                       bool is_root = false) {
    if (!node.visible) return nullptr;
    if (node_cast<WiiUGamePadViewport>(&node)) {
        if (display == SceneDisplayTarget::Primary || in_gamepad) return nullptr;
        for (std::size_t i = node.children().size(); i > 0; --i)
            if (auto* hit = hit_item_list(*node.children()[i - 1], point, {}, parent_size,
                    item_index, display, true, false)) return hit;
        return nullptr;
    }
    if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
        const auto& children = node.children();
        for (std::size_t i = children.size(); i > 0; --i)
            if (scene_child_is_active(node, i - 1))
                if (auto* hit = hit_item_list(*children[i - 1], point, parent_position,
                        parent_size, item_index, display, false, false)) return hit;
        return nullptr;
    }
    Vector2 position = parent_position;
    Vector2 size = parent_size;
    if (auto* ui = node_cast<NodeUI>(&node)) {
        if (!ui->enabled) return nullptr;
        const auto rectangle = resolve_control_rect(*ui, parent_position, parent_size);
        position = rectangle.position;
        size = rectangle.size;
        if (is_root && rectangle.size.x <= 0 && rectangle.size.y <= 0) size = parent_size;
    } else if (auto* node2d = node_cast<Node2D>(&node)) {
        position = position + node2d->position;
    }
    if (auto* list = node_cast<ItemList>(&node); list && list->row_height > 0 &&
        point.x >= position.x && point.x < position.x + size.x &&
        point.y >= position.y && point.y < position.y + size.y) {
        const auto index = static_cast<std::size_t>((point.y - position.y) / list->row_height);
        if (index < list->items.size()) {
            item_index = index;
            return list;
        }
    }
    Vector2 child_position = position;
    Vector2 child_size = size;
    if (auto* scroll = node_cast<ScrollBox>(&node)) {
        if (point.x < position.x || point.y < position.y ||
            point.x >= position.x + size.x || point.y >= position.y + size.y) return nullptr;
        child_position = position - scroll->scroll_offset;
        child_size = scroll->content_size();
    }
    const auto& children = node.children();
    for (std::size_t i = children.size(); i > 0; --i) {
        if (scene_child_is_active(node, i - 1))
            if (auto* hit = hit_item_list(*children[i - 1], point, child_position, child_size,
                    item_index, display, in_gamepad, false)) return hit;
    }
    return nullptr;
}

LineEdit* hit_line_edit(Node& node, Vector2 point, Vector2 parent_position,
                        Vector2 parent_size, SceneDisplayTarget display,
                        bool in_gamepad = false, bool is_root = false,
                        bool ancestors_enabled = true) {
    if (!node.visible || !ancestors_enabled) return nullptr;
    if (node_cast<WiiUGamePadViewport>(&node)) {
        if (display == SceneDisplayTarget::Primary || in_gamepad) return nullptr;
        auto* control = node_cast<NodeUI>(&node);
        if (control && !control->enabled) return nullptr;
        LineEdit* hit = nullptr;
        for_each_active_child(node, [&](Node& child) {
            if (!hit) hit = hit_line_edit(child, point, {}, parent_size, display, true, true,
                                          ancestors_enabled);
        }, true);
        if (hit) return hit;
        return nullptr;
    }
    if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
        LineEdit* hit = nullptr;
        for_each_active_child(node, [&](Node& child) {
            if (!hit) hit = hit_line_edit(child, point, parent_position, parent_size,
                                          display, false, false, ancestors_enabled);
        }, true);
        if (hit) return hit;
        return nullptr;
    }
    Vector2 position = parent_position;
    Vector2 child_size = parent_size;
    bool enabled = ancestors_enabled;
    if (auto* control = node_cast<NodeUI>(&node)) {
        enabled = enabled && control->enabled;
        if (!enabled) return nullptr;
        const auto rectangle = resolve_control_rect(*control, parent_position, parent_size);
        position = rectangle.position;
        child_size = rectangle.size;
        if (is_root && rectangle.size.x <= 0 && rectangle.size.y <= 0) child_size = parent_size;
        if (auto* scroll = node_cast<ScrollBox>(control)) {
            if (point.x < rectangle.position.x || point.y < rectangle.position.y ||
                point.x >= rectangle.position.x + rectangle.size.x ||
                point.y >= rectangle.position.y + rectangle.size.y) return nullptr;
            position = rectangle.position - scroll->scroll_offset;
            child_size = scroll->content_size();
        }
    } else if (auto* node2d = node_cast<Node2D>(&node)) {
        position = position + node2d->position;
    }
    LineEdit* hit = nullptr;
    for_each_active_child(node, [&](Node& child) {
        if (!hit) hit = hit_line_edit(child, point, position, child_size, display,
                                      in_gamepad, false, enabled);
    }, true);
    if (hit) return hit;
    if (auto* line_edit = node_cast<LineEdit>(&node); line_edit && line_edit->enabled && line_edit->editable &&
        point.x >= position.x && point.y >= position.y &&
        point.x < position.x + child_size.x && point.y < position.y + child_size.y)
        return line_edit;
    return nullptr;
}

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
        if (const auto* spatial = node_cast<Node2D>(current))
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
        if (const auto* spatial = node_cast<Node3D>(current))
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

Node* Node::get_node(const NodePath& path) {
    if (path.empty()) return nullptr;
    Node* current = this;
    const bool absolute = path.front() == '/';
    if (absolute) while (current->parent_) current = current->parent_;
    std::size_t offset = absolute ? 1u : 0u;
    bool first_segment = true;
    while (offset <= path.size()) {
        const auto separator = path.find('/', offset);
        const auto end = separator == std::string::npos ? path.size() : separator;
        const auto segment = path.substr(offset, end - offset);
        offset = end + 1;
        if (segment.empty() || segment == ".") {
            if (separator == std::string::npos) break;
            continue;
        }
        if (absolute && first_segment && segment == "root") {
            if (separator == std::string::npos) break;
            continue;
        }
        if (absolute && first_segment && segment == current->name) {
            first_segment = false;
            if (separator == std::string::npos) break;
            continue;
        }
        first_segment = false;
        if (segment == "..") {
            current = current->parent_;
            if (!current) return nullptr;
        } else {
            const auto found = std::find_if(current->children_.begin(), current->children_.end(),
                [&segment](const std::unique_ptr<Node>& child) { return child->name == segment; });
            if (found == current->children_.end()) return nullptr;
            current = found->get();
        }
        if (separator == std::string::npos) break;
    }
    return current;
}

const Node* Node::get_node(const NodePath& path) const {
    return const_cast<Node*>(this)->get_node(path);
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
        if (child->visible && scene_child_is_active(*this, i)) child->process(delta_seconds);
    }
}

bool TabContainer::set_current_tab(std::size_t index) {
    if (index >= children().size()) return false;
    if (current_tab == index) return true;
    current_tab = index;
    tab_changed(current_tab);
    return true;
}

bool scene_child_is_active(const Node& parent, std::size_t child_index) {
    if (child_index >= parent.children().size()) return false;
    const auto* tabs = node_cast<TabContainer>(&parent);
    return !tabs || tabs->current_tab == child_index;
}

namespace {
Vector2 control_minimum_size(const NodeUI& control) {
    Vector2 minimum{std::max<real_t>(0, std::max(control.size.x, control.custom_minimum_size.x)),
                    std::max<real_t>(0, std::max(control.size.y, control.custom_minimum_size.y))};
    const auto* box = node_cast<BoxContainer>(&control);
    if (!box) return minimum;

    const real_t padding = std::max<real_t>(0, box->padding);
    const real_t separation = std::max<real_t>(0, box->separation);
    real_t main = 0;
    real_t cross = 0;
    std::size_t count = 0;
    for (const auto& child_node : control.children()) {
        if (!child_node->visible) continue;
        const auto* child = node_cast<NodeUI>(child_node.get());
        if (!child) continue;
        const Vector2 child_minimum = control_minimum_size(*child);
        main += box->vertical() ? child_minimum.y : child_minimum.x;
        cross = std::max(cross, box->vertical() ? child_minimum.x : child_minimum.y);
        ++count;
    }
    if (count > 1) main += separation * static_cast<real_t>(count - 1);
    main += padding * 2;
    cross += padding * 2;
    if (box->vertical()) {
        minimum.x = std::max(minimum.x, cross);
        minimum.y = std::max(minimum.y, main);
    } else {
        minimum.x = std::max(minimum.x, main);
        minimum.y = std::max(minimum.y, cross);
    }
    return minimum;
}

struct BoxChildMetric {
    const NodeUI* control = nullptr;
    Vector2 minimum{};
};

Rect2 resolve_box_child_rect(const BoxContainer& box, const NodeUI& target,
                             Vector2 parent_position, Vector2 parent_size) {
    const real_t padding = std::max<real_t>(0, box.padding);
    const real_t separation = std::max<real_t>(0, box.separation);
    std::vector<BoxChildMetric> children;
    std::size_t target_index = 0;
    bool target_found = false;
    for (const auto& child_node : box.children()) {
        if (!child_node->visible) continue;
        const auto* child = node_cast<NodeUI>(child_node.get());
        if (!child) continue;
        if (child == &target) {
            target_index = children.size();
            target_found = true;
        }
        children.push_back({child, control_minimum_size(*child)});
    }
    if (!target_found) return {parent_position + target.position, target.size};

    const bool vertical = box.vertical();
    const real_t available_main = std::max<real_t>(0,
        (vertical ? parent_size.y : parent_size.x) - padding * 2);
    const real_t available_cross = std::max<real_t>(0,
        (vertical ? parent_size.x : parent_size.y) - padding * 2);
    real_t minimum_main = 0;
    std::size_t expand_count = 0;
    for (const auto& child : children) {
        minimum_main += vertical ? child.minimum.y : child.minimum.x;
        if (vertical ? child.control->expand_vertical : child.control->expand_horizontal)
            ++expand_count;
    }
    const real_t base_gaps = children.size() > 1
        ? separation * static_cast<real_t>(children.size() - 1) : 0;
    const real_t free_space = std::max<real_t>(0, available_main - minimum_main - base_gaps);
    const real_t expand_share = expand_count > 0 ? free_space / static_cast<real_t>(expand_count) : 0;
    real_t cursor = padding;
    real_t actual_separation = separation;
    if (expand_count == 0) {
        const real_t unused = std::max<real_t>(0, available_main - minimum_main - base_gaps);
        switch (box.main_alignment) {
            case BoxMainAlignment::Center: cursor += unused * 0.5f; break;
            case BoxMainAlignment::End: cursor += unused; break;
            case BoxMainAlignment::SpaceBetween:
                if (children.size() > 1)
                    actual_separation += unused / static_cast<real_t>(children.size() - 1);
                break;
            case BoxMainAlignment::Begin: break;
        }
    }

    BoxCrossAlignment cross_alignment = box.cross_alignment;
    if (!box.fill_cross_axis && cross_alignment == BoxCrossAlignment::Fill)
        cross_alignment = BoxCrossAlignment::Begin;
    for (std::size_t index = 0; index < children.size(); ++index) {
        const auto& metric = children[index];
        const bool expands = vertical ? metric.control->expand_vertical : metric.control->expand_horizontal;
        const real_t child_main = (vertical ? metric.minimum.y : metric.minimum.x) +
            (expands ? expand_share : 0);
        const real_t minimum_cross = vertical ? metric.minimum.x : metric.minimum.y;
        const real_t child_cross = cross_alignment == BoxCrossAlignment::Fill
            ? std::max(minimum_cross, available_cross) : minimum_cross;
        real_t cross_offset = 0;
        const real_t cross_free = std::max<real_t>(0, available_cross - child_cross);
        if (cross_alignment == BoxCrossAlignment::Center) cross_offset = cross_free * 0.5f;
        else if (cross_alignment == BoxCrossAlignment::End) cross_offset = cross_free;

        if (index == target_index) {
            if (vertical)
                return {{parent_position.x + padding + cross_offset, parent_position.y + cursor},
                        {child_cross, child_main}};
            return {{parent_position.x + cursor, parent_position.y + padding + cross_offset},
                    {child_main, child_cross}};
        }
        cursor += child_main + actual_separation;
    }
    return {};
}
} // namespace

Rect2 resolve_control_rect(const NodeUI& control, Vector2 parent_position, Vector2 parent_size) {
    if (const auto* parent = node_cast<BoxContainer>(control.parent())) {
        const auto rectangle = resolve_box_child_rect(*parent, control, parent_position, parent_size);
        return rectangle;
    }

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
    if (const auto* box = node_cast<BoxContainer>(&control)) {
        const auto minimum = control_minimum_size(*box);
        rectangle.size.x = std::max(rectangle.size.x, minimum.x);
        rectangle.size.y = std::max(rectangle.size.y, minimum.y);
    }
    return rectangle;
}

Vector2 ScrollBox::content_size() const {
    Vector2 result{};
    for (const auto& child : children()) {
        if (!child->visible) continue;
        if (const auto* control = node_cast<NodeUI>(child.get())) {
            const auto rect = resolve_control_rect(*control, {}, size);
            result.x = std::max(result.x, rect.position.x + rect.size.x);
            result.y = std::max(result.y, rect.position.y + rect.size.y);
        } else if (const auto* node2d = node_cast<Node2D>(child.get())) {
            result.x = std::max(result.x, node2d->position.x);
            result.y = std::max(result.y, node2d->position.y);
        }
    }
    return {std::max(size.x, result.x), std::max(size.y, result.y)};
}

Vector2 ScrollBox::max_scroll_offset() const {
    const auto content = content_size();
    return {horizontal_scrolling ? std::max<real_t>(0, content.x - size.x) : 0,
            vertical_scrolling ? std::max<real_t>(0, content.y - size.y) : 0};
}

bool ScrollBox::set_scroll_offset(Vector2 offset) {
    if (!std::isfinite(offset.x) || !std::isfinite(offset.y)) return false;
    const auto maximum = max_scroll_offset();
    const Vector2 next{std::max<real_t>(0, std::min(maximum.x, offset.x)),
                       std::max<real_t>(0, std::min(maximum.y, offset.y))};
    if (next.x == scroll_offset.x && next.y == scroll_offset.y) return true;
    scroll_offset = next;
    scrolled(scroll_offset);
    return true;
}

bool ScrollBox::scroll_by(Vector2 amount) {
    return set_scroll_offset({scroll_offset.x + amount.x, scroll_offset.y + amount.y});
}

bool ItemList::select(std::size_t index) {
    if (index >= items.size() || index > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        return false;
    if (selected == static_cast<int>(index)) return true;
    selected = static_cast<int>(index);
    item_selected(index);
    return true;
}

namespace {
Button* hit_button(Node& node, Vector2 point, Vector2 parent_position, Vector2 parent_size,
                   SceneDisplayTarget display, bool in_gamepad = false, bool is_root = false,
                   bool ancestors_enabled = true) {
    if (!node.visible || !ancestors_enabled) return nullptr;
    if (node_cast<WiiUGamePadViewport>(&node)) {
        if (display == SceneDisplayTarget::Primary || in_gamepad) return nullptr;
        auto* control = node_cast<NodeUI>(&node);
        if (control && !control->enabled) return nullptr;
        Button* hit = nullptr;
        for_each_active_child(node, [&](Node& child) {
            if (!hit) hit = hit_button(child, point, {}, parent_size, display, true, true,
                                       ancestors_enabled);
        }, true);
        if (hit) return hit;
        return nullptr;
    }
    if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
        Button* hit = nullptr;
        for_each_active_child(node, [&](Node& child) {
            if (!hit) hit = hit_button(child, point, parent_position, parent_size,
                                       display, false, false, ancestors_enabled);
        }, true);
        if (hit) return hit;
        return nullptr;
    }
    Vector2 offset = parent_position;
    Vector2 child_size = parent_size;
    bool enabled = ancestors_enabled;
    if (auto* control = node_cast<NodeUI>(&node)) {
        enabled = enabled && control->enabled;
        if (!enabled) return nullptr;
        const auto rectangle = resolve_control_rect(*control, parent_position, parent_size);
        offset = rectangle.position;
        child_size = rectangle.size;
        if (is_root && rectangle.size.x <= 0 && rectangle.size.y <= 0) child_size = parent_size;
        if (auto* scroll = node_cast<ScrollBox>(control)) {
            if (point.x < rectangle.position.x || point.y < rectangle.position.y ||
                point.x >= rectangle.position.x + rectangle.size.x ||
                point.y >= rectangle.position.y + rectangle.size.y) return nullptr;
            offset = rectangle.position - scroll->scroll_offset;
            child_size = scroll->content_size();
        }
        if (auto* button = node_cast<Button>(control); button && button->enabled) {
            const bool inside = point.x >= offset.x && point.y >= offset.y &&
                point.x < offset.x + rectangle.size.x && point.y < offset.y + rectangle.size.y;
            if (inside) return button;
        }
    } else if (auto* node2d = node_cast<Node2D>(&node)) {
        offset = offset + node2d->position;
    }
    Button* hit = nullptr;
    for_each_active_child(node, [&](Node& child) {
        if (!hit) hit = hit_button(child, point, offset, child_size, display,
                                   in_gamepad, false, enabled);
    }, true);
    if (hit) return hit;
    return nullptr;
}

void collect_buttons(Node& node, SceneDisplayTarget display, std::vector<Button*>& buttons,
                    bool in_gamepad = false, bool ancestors_enabled = true) {
    if (!node.visible || !ancestors_enabled) return;
    if (node_cast<WiiUGamePadViewport>(&node)) {
        if (display == SceneDisplayTarget::Primary || in_gamepad) return;
        if (auto* control = node_cast<NodeUI>(&node); control && !control->enabled) return;
        for_each_active_child(node, [&](Node& child) { collect_buttons(child, display, buttons, true, ancestors_enabled); });
        return;
    }
    if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
        for_each_active_child(node, [&](Node& child) { collect_buttons(child, display, buttons, false, ancestors_enabled); });
        return;
    }
    bool enabled = ancestors_enabled;
    if (auto* control = node_cast<NodeUI>(&node)) enabled = enabled && control->enabled;
    if (!enabled) return;
    if (auto* button = node_cast<Button>(&node); button && button->enabled)
        buttons.push_back(button);
    for_each_active_child(node, [&](Node& child) { collect_buttons(child, display, buttons, in_gamepad, enabled); });
}

void collect_line_edits(Node& node, SceneDisplayTarget display, std::vector<LineEdit*>& edits,
                        bool in_gamepad = false, bool ancestors_enabled = true) {
    if (!node.visible) return;
    if (node_cast<WiiUGamePadViewport>(&node)) {
        if (display == SceneDisplayTarget::Primary || in_gamepad) return;
        if (auto* control = node_cast<NodeUI>(&node); control && !control->enabled) return;
        for_each_active_child(node, [&](Node& child) { collect_line_edits(child, display, edits, true, ancestors_enabled); });
        return;
    }
    if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
        for_each_active_child(node, [&](Node& child) { collect_line_edits(child, display, edits, false, ancestors_enabled); });
        return;
    }

    bool enabled = ancestors_enabled;
    if (auto* control = node_cast<NodeUI>(&node)) enabled = enabled && control->enabled;
    if (!enabled) return;
    if (auto* edit = node_cast<LineEdit>(&node); edit && edit->enabled && edit->editable)
        edits.push_back(edit);
    for_each_active_child(node, [&](Node& child) { collect_line_edits(child, display, edits, in_gamepad, enabled); });
}

struct FocusTarget {
    Button* button = nullptr;
    LineEdit* line_edit = nullptr;
    Node* node() const { return button ? static_cast<Node*>(button) : static_cast<Node*>(line_edit); }
};

void collect_focus_targets(Node& node, SceneDisplayTarget display,
                           std::vector<FocusTarget>& targets, bool in_gamepad = false,
                           bool ancestors_enabled = true) {
    if (!node.visible) return;
    if (node_cast<WiiUGamePadViewport>(&node)) {
        if (display == SceneDisplayTarget::Primary || in_gamepad) return;
        if (auto* control = node_cast<NodeUI>(&node); control && !control->enabled) return;
        for_each_active_child(node, [&](Node& child) { collect_focus_targets(child, display, targets, true, ancestors_enabled); });
        return;
    }
    if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
        for_each_active_child(node, [&](Node& child) { collect_focus_targets(child, display, targets, false, ancestors_enabled); });
        return;
    }

    bool enabled = ancestors_enabled;
    if (auto* control = node_cast<NodeUI>(&node)) enabled = enabled && control->enabled;
    if (!enabled) return;
    if (auto* button = node_cast<Button>(&node); button && button->enabled)
        targets.push_back({button, nullptr});
    else if (auto* edit = node_cast<LineEdit>(&node); edit && edit->enabled && edit->editable)
        targets.push_back({nullptr, edit});
    for_each_active_child(node, [&](Node& child) { collect_focus_targets(child, display, targets, in_gamepad, enabled); });
}

} // namespace

SceneTree::SceneTree(std::unique_ptr<Node> root) : root_(std::move(root)) {
    if (!root_) return;
    auto find_first_button = [&](auto&& self, Node& node) -> Button* {
        if (!node.visible) return nullptr;
        if (node_cast<WiiUGamePadViewport>(&node)) return nullptr;
        if (auto* control = node_cast<NodeUI>(&node); control && !control->enabled) return nullptr;
        if (auto* button = node_cast<Button>(&node); button && button->enabled) return button;
        Button* result = nullptr;
        for_each_active_child(node, [&](Node& child) {
            if (!result) result = self(self, child);
        });
        if (result) return result;
        return nullptr;
    };
    if (auto* first = find_first_button(find_first_button, *root_)) {
        first->focused = true;
        focused_button_index_[0] = 0;
    }
}

bool SceneTree::bind_method(const NodePath& target, const std::string& method,
                           std::function<void()> callback) {
    if (!root_ || !root_->get_node(target) || method.empty() || !callback) return false;
    for (std::size_t i = 0; i < method.size(); ++i) {
        const auto value = static_cast<unsigned char>(method[i]);
        const bool valid = (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') ||
            value == '_' || (i > 0 && value >= '0' && value <= '9');
        if (!valid) return false;
    }
    bound_methods_[{target, method}] = [callback = std::move(callback)](const std::string*, const bool*) { callback(); };
    return true;
}

bool SceneTree::bind_method(const NodePath& target, const std::string& method,
                           std::function<void(const std::string&)> callback) {
    if (!root_ || !root_->get_node(target) || method.empty() || !callback) return false;
    for (std::size_t i = 0; i < method.size(); ++i) {
        const auto value = static_cast<unsigned char>(method[i]);
        const bool valid = (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') ||
            value == '_' || (i > 0 && value >= '0' && value <= '9');
        if (!valid) return false;
    }
    bound_methods_[{target, method}] = [callback = std::move(callback)](const std::string* value, const bool*) {
        if (value) callback(*value);
    };
    return true;
}

bool SceneTree::bind_method(const NodePath& target, const std::string& method,
                           std::function<void(bool)> callback) {
    if (!root_ || !root_->get_node(target) || method.empty() || !callback) return false;
    for (std::size_t i = 0; i < method.size(); ++i) {
        const auto value = static_cast<unsigned char>(method[i]);
        const bool valid = (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') ||
            value == '_' || (i > 0 && value >= '0' && value <= '9');
        if (!valid) return false;
    }
    bound_methods_[{target, method}] = [callback = std::move(callback)](const std::string*, const bool* value) {
        if (value) callback(*value);
    };
    return true;
}

void SceneTree::invoke_bound_method(const NodePath& target, const std::string& method,
                                    const std::string* text_value, const bool* boolean_value) {
    if (!root_ || !root_->get_node(target)) return;
    const auto found = bound_methods_.find({target, method});
    if (found == bound_methods_.end()) return;
    const auto callback = found->second;
    callback(text_value, boolean_value);
}

bool SceneTree::connect_scene_signals(std::string& error) {
    if (!root_) { error = "Cannot connect signals without a scene root"; return false; }
    for (const auto& connection : root_->signal_connections) {
        Node* source = root_->get_node(connection.source_path);
        Node* target = root_->get_node(connection.target_path);
        if (!source || !target || connection.method.empty()) {
            error = "Scene signal connection has an unresolved source, target, or method";
            return false;
        }
        const auto duplicate = std::find_if(connected_scene_signals_.begin(),
            connected_scene_signals_.end(), [&connection](const SceneSignalConnection& existing) {
                return existing.source_path == connection.source_path &&
                    existing.signal == connection.signal && existing.target_path == connection.target_path &&
                    existing.method == connection.method;
            });
        if (duplicate != connected_scene_signals_.end()) continue;
        if (auto* check_box = node_cast<CheckBox>(source); check_box && connection.signal == "toggled") {
            const auto target_path = connection.target_path;
            const auto method = connection.method;
            check_box->toggled.connect([this, target_path, method](bool value) {
                invoke_bound_method(target_path, method, nullptr, &value);
            });
        } else if (auto* button = node_cast<Button>(source); button && connection.signal == "pressed") {
            const auto target_path = connection.target_path;
            const auto method = connection.method;
            button->pressed.connect([this, target_path, method]() {
                invoke_bound_method(target_path, method, nullptr);
            });
        } else if (auto* edit = node_cast<LineEdit>(source);
                   edit && (connection.signal == "text_changed" || connection.signal == "text_submitted")) {
            const auto target_path = connection.target_path;
            const auto method = connection.method;
            auto callback = [this, target_path, method](const std::string& value) {
                invoke_bound_method(target_path, method, &value);
            };
            if (connection.signal == "text_changed") edit->text_changed.connect(callback);
            else edit->text_submitted.connect(callback);
        } else if (auto* tabs = node_cast<TabContainer>(source);
                   tabs && connection.signal == "tab_changed") {
            const auto target_path = connection.target_path;
            const auto method = connection.method;
            tabs->tab_changed.connect([this, target_path, method](std::size_t) {
                invoke_bound_method(target_path, method, nullptr);
            });
        } else if (auto* scroll = node_cast<ScrollBox>(source);
                   scroll && connection.signal == "scrolled") {
            const auto target_path = connection.target_path;
            const auto method = connection.method;
            scroll->scrolled.connect([this, target_path, method](const Vector2&) {
                invoke_bound_method(target_path, method, nullptr);
            });
        } else if (auto* list = node_cast<ItemList>(source);
                   list && connection.signal == "item_selected") {
            const auto target_path = connection.target_path;
            const auto method = connection.method;
            list->item_selected.connect([this, target_path, method](std::size_t) {
                invoke_bound_method(target_path, method, nullptr);
            });
        } else {
            error = "Scene signal '" + connection.signal + "' is not supported by source node '" +
                source->name + "'";
            return false;
        }
        connected_scene_signals_.push_back(connection);
    }
    error.clear();
    return true;
}

bool SceneTree::pointer_down(Vector2 position) {
    Vector2 size{};
    if (const auto* ui = root_ ? node_cast<NodeUI>(root_.get()) : nullptr) size = ui->size;
    return pointer_down(position, size);
}

bool SceneTree::pointer_down(Vector2 position, Vector2 viewport_size) {
    return pointer_down(position, viewport_size, SceneDisplayTarget::Primary);
}

bool SceneTree::pointer_down(Vector2 position, Vector2 viewport_size, SceneDisplayTarget display) {
    if (display != SceneDisplayTarget::Primary && display != SceneDisplayTarget::WiiUGamePad)
        return false;
    if (root_ && focused_tab_container_ && contains_node(*root_, focused_tab_container_))
        focused_tab_container_->focused = false;
    focused_tab_container_ = nullptr;
    dragged_scroll_box_ = nullptr;
    if (root_) {
        struct ScrollHit { ScrollBox* box; Rect2 rect; };
        std::function<ScrollHit(Node&, Vector2, Vector2, bool)> find_scrollbar;
        find_scrollbar = [&](Node& node, Vector2 parent_position, Vector2 parent_size,
                             bool in_gamepad) -> ScrollHit {
            if (!node.visible) return {nullptr, {}};
            if (node_cast<WiiUGamePadViewport>(&node)) {
                if (display == SceneDisplayTarget::Primary || in_gamepad) return {nullptr, {}};
                for (std::size_t i = node.children().size(); i > 0; --i) {
                    auto hit = find_scrollbar(*node.children()[i - 1], {}, viewport_size, true);
                    if (hit.box) return hit;
                }
                return {nullptr, {}};
            }
            if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
                for (std::size_t i = node.children().size(); i > 0; --i) {
                    auto hit = find_scrollbar(*node.children()[i - 1], parent_position, parent_size, false);
                    if (hit.box) return hit;
                }
                return {nullptr, {}};
            }
            Vector2 child_position = parent_position;
            Vector2 child_size = parent_size;
            Rect2 scroll_viewport{};
            bool is_scroll = false;
            if (auto* control = node_cast<NodeUI>(&node)) {
                if (!control->enabled) return {nullptr, {}};
                const auto rect = resolve_control_rect(*control, parent_position, parent_size);
                child_position = rect.position;
                child_size = rect.size;
                if (auto* scroll = node_cast<ScrollBox>(control)) {
                    if (position.x < rect.position.x || position.y < rect.position.y ||
                        position.x >= rect.position.x + rect.size.x ||
                        position.y >= rect.position.y + rect.size.y) return {nullptr, {}};
                    scroll_viewport = rect;
                    is_scroll = true;
                    child_position = rect.position - scroll->scroll_offset;
                    child_size = scroll->content_size();
                }
            } else if (auto* node2d = node_cast<Node2D>(&node)) {
                child_position = child_position + node2d->position;
            }
            for (std::size_t i = node.children().size(); i > 0; --i) {
                auto hit = find_scrollbar(*node.children()[i - 1], child_position, child_size, in_gamepad);
                if (hit.box) return hit;
            }
            auto* scroll = node_cast<ScrollBox>(&node);
            if (!scroll || !scroll->show_scrollbar) return {nullptr, {}};
            const auto content = scroll->content_size();
            const auto maximum = scroll->max_scroll_offset();
            if (!is_scroll) return {nullptr, {}};
            const auto viewport = scroll_viewport;
            const bool vertical = maximum.y > 0 && content.y > viewport.size.y && viewport.size.y > 0 &&
                position.x >= viewport.position.x + viewport.size.x - 10 &&
                position.x < viewport.position.x + viewport.size.x &&
                position.y >= viewport.position.y && position.y < viewport.position.y + viewport.size.y;
            const bool horizontal = maximum.x > 0 && content.x > viewport.size.x && viewport.size.x > 0 &&
                position.y >= viewport.position.y + viewport.size.y - 10 &&
                position.y < viewport.position.y + viewport.size.y &&
                position.x >= viewport.position.x && position.x < viewport.position.x + viewport.size.x;
            if (vertical || horizontal) return {scroll, viewport};
            return {nullptr, {}};
        };
        const auto hit = find_scrollbar(*root_, {}, viewport_size, false);
        if (hit.box) {
            auto* scroll = hit.box;
            const auto content = scroll->content_size();
            const auto maximum = scroll->max_scroll_offset();
            const bool vertical = maximum.y > 0 && content.y > hit.rect.size.y && hit.rect.size.y > 0 &&
                position.x >= hit.rect.position.x + hit.rect.size.x - 10 &&
                position.y < hit.rect.position.y + hit.rect.size.y;
            dragged_scroll_box_ = scroll;
            const auto scroll_display_index = display == SceneDisplayTarget::WiiUGamePad ? 1 : 0;
            focused_scroll_box_[scroll_display_index] = scroll;
            focused_scroll_display_[scroll_display_index] = display;
            dragging_scroll_vertical_ = vertical;
            scroll_drag_viewport_position_ = hit.rect.position;
            scroll_drag_viewport_size_ = hit.rect.size;
            if (vertical) {
                const real_t thumb = std::max<real_t>(18, hit.rect.size.y * hit.rect.size.y / content.y);
                const real_t travel = std::max<real_t>(0, hit.rect.size.y - thumb);
                const real_t thumb_pos = hit.rect.position.y +
                    (maximum.y > 0 ? travel * scroll->scroll_offset.y / maximum.y : 0);
                scroll_drag_grab_offset_ = position.y >= thumb_pos && position.y <= thumb_pos + thumb
                    ? position.y - thumb_pos : thumb / 2;
            } else {
                const real_t thumb = std::max<real_t>(18, hit.rect.size.x * hit.rect.size.x / content.x);
                const real_t travel = std::max<real_t>(0, hit.rect.size.x - thumb);
                const real_t thumb_pos = hit.rect.position.x +
                    (maximum.x > 0 ? travel * scroll->scroll_offset.x / maximum.x : 0);
                scroll_drag_grab_offset_ = position.x >= thumb_pos && position.x <= thumb_pos + thumb
                    ? position.x - thumb_pos : thumb / 2;
            }
            (void)pointer_move(position);
            return true;
        }
    }
    focused_scroll_box_[display == SceneDisplayTarget::WiiUGamePad ? 1 : 0] = nullptr;
    if (root_) {
        if (auto* tabs = hit_tab_header(*root_, position, {}, viewport_size, true)) {
            if (focused_line_edit_ && contains_node(*root_, focused_line_edit_))
                focused_line_edit_->focused = false;
            focused_line_edit_ = nullptr;
            if (focused_item_list_) focused_item_list_->focused = false;
            focused_item_list_ = nullptr;
            focused_tab_container_ = tabs;
            focused_tab_display_ = display;
            tabs->focused = true;
            clear_button_focus(*root_);
            focused_button_index_[display == SceneDisplayTarget::WiiUGamePad ? 1 : 0] = -1;
            (void)tabs;
            return true;
        }
        if (focused_line_edit_ && !contains_node(*root_, focused_line_edit_))
            focused_line_edit_ = nullptr;
        auto* clicked_line_edit = hit_line_edit(*root_, position, {}, viewport_size, display, false, true);
        if (focused_line_edit_) focused_line_edit_->focused = false;
        focused_line_edit_ = clicked_line_edit;
        if (focused_line_edit_) {
            if (focused_item_list_) focused_item_list_->focused = false;
            focused_item_list_ = nullptr;
            focused_line_edit_display_ = display;
            initialize_line_edit_caret(*focused_line_edit_);
            focused_line_edit_->focused = true;
            const int display_index = display == SceneDisplayTarget::WiiUGamePad ? 1 : 0;
            std::vector<Button*> buttons;
            collect_buttons(*root_, display, buttons);
            for (Button* button : buttons) button->focused = false;
            focused_button_index_[display_index] = -1;
            return true;
        }
        std::size_t selected_index = 0;
        if (auto* clicked_list = hit_item_list(*root_, position, {}, viewport_size,
                                               selected_index, display, false, true)) {
            if (focused_line_edit_ && contains_node(*root_, focused_line_edit_))
                focused_line_edit_->focused = false;
            focused_line_edit_ = nullptr;
            if (focused_item_list_) focused_item_list_->focused = false;
            focused_item_list_ = clicked_list;
            focused_item_list_display_ = display;
            clicked_list->focused = true;
            clear_button_focus(*root_);
            focused_button_index_[display == SceneDisplayTarget::WiiUGamePad ? 1 : 0] = -1;
            clicked_list->select(selected_index);
            return true;
        }
        if (focused_item_list_) focused_item_list_->focused = false;
        focused_item_list_ = nullptr;
    }
    if (!root_) return false;
    Button* clicked_button = hit_button(*root_, position, {}, viewport_size, display, false, true);
    if (!clicked_button) return false;
    if (focused_line_edit_ && contains_node(*root_, focused_line_edit_))
        focused_line_edit_->focused = false;
    focused_line_edit_ = nullptr;
    std::vector<Button*> buttons;
    collect_buttons(*root_, display, buttons);
    for (Button* button : buttons) button->focused = button == clicked_button;
    const int display_index = display == SceneDisplayTarget::WiiUGamePad ? 1 : 0;
    const auto focused = std::find(buttons.begin(), buttons.end(), clicked_button);
    focused_button_index_[display_index] = focused == buttons.end()
        ? -1 : static_cast<int>(focused - buttons.begin());
    clicked_button->activate();
    return true;
}

bool SceneTree::pointer_move(Vector2 position) {
    if (!dragged_scroll_box_) return false;
    if (!contains_node(*root_, dragged_scroll_box_)) {
        dragged_scroll_box_ = nullptr;
        return false;
    }
    const auto content = dragged_scroll_box_->content_size();
    const auto maximum = dragged_scroll_box_->max_scroll_offset();
    if (dragging_scroll_vertical_) {
        if (content.y <= 0 || scroll_drag_viewport_size_.y <= 0) return false;
        const real_t thumb = std::max<real_t>(18, scroll_drag_viewport_size_.y *
            scroll_drag_viewport_size_.y / content.y);
        const real_t travel = std::max<real_t>(0, scroll_drag_viewport_size_.y - thumb);
        const real_t start = scroll_drag_viewport_position_.y;
        const real_t top = std::max(start, std::min(start + travel, position.y - scroll_drag_grab_offset_));
        return dragged_scroll_box_->set_scroll_offset({dragged_scroll_box_->scroll_offset.x,
            travel > 0 ? (top - start) * maximum.y / travel : 0});
    }
    if (content.x <= 0 || scroll_drag_viewport_size_.x <= 0) return false;
    const real_t thumb = std::max<real_t>(18, scroll_drag_viewport_size_.x *
        scroll_drag_viewport_size_.x / content.x);
    const real_t travel = std::max<real_t>(0, scroll_drag_viewport_size_.x - thumb);
    const real_t start = scroll_drag_viewport_position_.x;
    const real_t left = std::max(start, std::min(start + travel, position.x - scroll_drag_grab_offset_));
    return dragged_scroll_box_->set_scroll_offset({
        travel > 0 ? (left - start) * maximum.x / travel : 0, dragged_scroll_box_->scroll_offset.y});
}

bool SceneTree::pointer_up() {
    const bool was_dragging = dragged_scroll_box_ != nullptr;
    dragged_scroll_box_ = nullptr;
    return was_dragging;
}

bool SceneTree::scroll_at(Vector2 position, real_t wheel_x, real_t wheel_y,
                          Vector2 viewport_size, SceneDisplayTarget display) {
    if (!root_ || (display != SceneDisplayTarget::Primary &&
                   display != SceneDisplayTarget::WiiUGamePad)) return false;
    std::function<ScrollBox*(Node&, Vector2, Vector2, bool)> find_scroll;
    find_scroll = [&](Node& node, Vector2 parent_position, Vector2 parent_size,
                      bool in_gamepad) -> ScrollBox* {
        if (!node.visible) return nullptr;
        if (node_cast<WiiUGamePadViewport>(&node)) {
            if (display == SceneDisplayTarget::Primary || in_gamepad) return nullptr;
            for (std::size_t i = node.children().size(); i > 0; --i)
                if (auto* found = find_scroll(*node.children()[i - 1], {}, viewport_size, true)) return found;
            return nullptr;
        }
        if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
            for (std::size_t i = node.children().size(); i > 0; --i)
                if (auto* found = find_scroll(*node.children()[i - 1], parent_position, parent_size, false)) return found;
            return nullptr;
        }
        Vector2 position_in_tree = parent_position;
        Vector2 child_size = parent_size;
        bool enabled = true;
        if (auto* control = node_cast<NodeUI>(&node)) {
            enabled = control->enabled;
            if (!enabled) return nullptr;
            const auto rectangle = resolve_control_rect(*control, parent_position, parent_size);
            position_in_tree = rectangle.position;
            child_size = rectangle.size;
            if (auto* scroll = node_cast<ScrollBox>(control)) {
                const bool inside = position.x >= rectangle.position.x && position.y >= rectangle.position.y &&
                    position.x < rectangle.position.x + rectangle.size.x &&
                    position.y < rectangle.position.y + rectangle.size.y;
                if (!inside) return nullptr;
                position_in_tree = rectangle.position - scroll->scroll_offset;
                child_size = scroll->content_size();
            }
        } else if (auto* node2d = node_cast<Node2D>(&node)) {
            position_in_tree = position_in_tree + node2d->position;
        }
        for (std::size_t i = node.children().size(); i > 0; --i)
            if (auto* found = find_scroll(*node.children()[i - 1], position_in_tree, child_size, in_gamepad))
                return found;
        auto* scroll = node_cast<ScrollBox>(&node);
        if (!scroll) return nullptr;
        const auto maximum = scroll->max_scroll_offset();
        if (maximum.x <= 0 && maximum.y <= 0) return nullptr;
        return scroll;
    };
    auto* target = find_scroll(*root_, {}, viewport_size, false);
    if (!target) return false;
    const auto scroll_display_index = display == SceneDisplayTarget::WiiUGamePad ? 1 : 0;
    focused_scroll_box_[scroll_display_index] = target;
    focused_scroll_display_[scroll_display_index] = display;
    return target->scroll_by({-wheel_x * target->wheel_step, -wheel_y * target->wheel_step});
}

bool SceneTree::focus_next_text_control(SceneDisplayTarget display, bool backwards) {
    if (!root_ || (display != SceneDisplayTarget::Primary &&
                   display != SceneDisplayTarget::WiiUGamePad)) return false;
    if (focused_tab_container_ && focused_tab_display_ == display) {
        if (contains_node(*root_, focused_tab_container_)) focused_tab_container_->focused = false;
        focused_tab_container_ = nullptr;
    }
    std::vector<LineEdit*> edits;
    collect_line_edits(*root_, display, edits);
    if (edits.empty()) {
        if (display == focused_line_edit_display_ && focused_line_edit_ &&
            contains_node(*root_, focused_line_edit_)) {
            focused_line_edit_->focused = false;
            focused_line_edit_ = nullptr;
        }
        return false;
    }

    int current = -1;
    if (display == focused_line_edit_display_ && focused_line_edit_ &&
        contains_node(*root_, focused_line_edit_)) {
        const auto found = std::find(edits.begin(), edits.end(), focused_line_edit_);
        if (found != edits.end()) current = static_cast<int>(found - edits.begin());
    }
    const int count = static_cast<int>(edits.size());
    const int next = current < 0 ? (backwards ? count - 1 : 0)
        : (current + (backwards ? count - 1 : 1)) % count;

    if (focused_line_edit_ && contains_node(*root_, focused_line_edit_))
        focused_line_edit_->focused = false;
    focused_line_edit_ = edits[static_cast<size_t>(next)];
    focused_line_edit_display_ = display;
    initialize_line_edit_caret(*focused_line_edit_);
    focused_line_edit_->focused = true;

    const int display_index = display == SceneDisplayTarget::WiiUGamePad ? 1 : 0;
    std::vector<Button*> buttons;
    collect_buttons(*root_, display, buttons);
    for (Button* button : buttons) button->focused = false;
    focused_button_index_[display_index] = -1;
    return true;
}

bool SceneTree::focus_next_control(SceneDisplayTarget display, bool backwards) {
    if (!root_ || (display != SceneDisplayTarget::Primary &&
                   display != SceneDisplayTarget::WiiUGamePad)) return false;
    if (focused_tab_container_ && focused_tab_display_ == display) {
        if (contains_node(*root_, focused_tab_container_)) focused_tab_container_->focused = false;
        focused_tab_container_ = nullptr;
    }
    std::vector<FocusTarget> targets;
    collect_focus_targets(*root_, display, targets);
    const int display_index = display == SceneDisplayTarget::WiiUGamePad ? 1 : 0;
    std::vector<Button*> buttons;
    collect_buttons(*root_, display, buttons);

    if (targets.empty()) {
        for (Button* button : buttons) button->focused = false;
        focused_button_index_[display_index] = -1;
        if (focused_line_edit_display_ == display && focused_line_edit_ &&
            contains_node(*root_, focused_line_edit_)) {
            focused_line_edit_->focused = false;
            focused_line_edit_ = nullptr;
        }
        return false;
    }

    int current = -1;
    if (focused_line_edit_ && focused_line_edit_display_ == display &&
        contains_node(*root_, focused_line_edit_)) {
        for (size_t i = 0; i < targets.size(); ++i)
            if (targets[i].line_edit == focused_line_edit_) {
                current = static_cast<int>(i);
                break;
            }
    } else {
        for (size_t i = 0; i < targets.size(); ++i)
            if (targets[i].button && targets[i].button->focused) {
                current = static_cast<int>(i);
                break;
            }
    }
    const int count = static_cast<int>(targets.size());
    const int next = current < 0 ? (backwards ? count - 1 : 0)
        : (current + (backwards ? count - 1 : 1)) % count;

    for (Button* button : buttons) button->focused = false;
    focused_button_index_[display_index] = -1;
    if (focused_line_edit_ && contains_node(*root_, focused_line_edit_))
        focused_line_edit_->focused = false;
    focused_line_edit_ = nullptr;

    const auto& target = targets[static_cast<size_t>(next)];
    if (target.button) {
        target.button->focused = true;
        const auto found = std::find(buttons.begin(), buttons.end(), target.button);
        if (found != buttons.end())
            focused_button_index_[display_index] = static_cast<int>(found - buttons.begin());
    } else {
        focused_line_edit_ = target.line_edit;
        focused_line_edit_display_ = display;
        initialize_line_edit_caret(*focused_line_edit_);
        focused_line_edit_->focused = true;
    }
    return true;
}

bool SceneTree::dispatch_input(const ProteusInputEvent& event, Vector2 viewport_size) {
    return dispatch_input_for_display(event, viewport_size, SceneDisplayTarget::Primary);
}

bool SceneTree::dispatch_input_for_display(const ProteusInputEvent& event, Vector2 viewport_size,
                                           SceneDisplayTarget display) {
    if (!root_ || (display != SceneDisplayTarget::Primary &&
                   display != SceneDisplayTarget::WiiUGamePad)) return false;

    if (focused_line_edit_ && !contains_node(*root_, focused_line_edit_))
        focused_line_edit_ = nullptr;
    if (focused_line_edit_ && focused_line_edit_display_ == display &&
        (event.type == PROTEUS_INPUT_KEY_DOWN ||
        event.type == PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN ||
        event.type == PROTEUS_INPUT_CONTROLLER_AXIS)) {
        if (event.action == PROTEUS_ACTION_ACCEPT) return text_submit();
        if (event.action == PROTEUS_ACTION_CANCEL) {
            focused_line_edit_->focused = false;
            focused_line_edit_ = nullptr;
            return true;
        }
    }

    if (event.type == PROTEUS_INPUT_MOUSE_BUTTON_DOWN)
        return pointer_down({event.x, event.y}, viewport_size, display);
    if (event.type == PROTEUS_INPUT_MOUSE_MOVE)
        return pointer_move({event.x, event.y});
    if (event.type == PROTEUS_INPUT_MOUSE_BUTTON_UP || event.type == PROTEUS_INPUT_TOUCH_UP)
        return pointer_up();
    if (event.type == PROTEUS_INPUT_TOUCH_DOWN)
        return pointer_down({event.x * viewport_size.x, event.y * viewport_size.y}, viewport_size, display);
    if (event.type == PROTEUS_INPUT_TOUCH_MOVE)
        return pointer_move({event.x * viewport_size.x, event.y * viewport_size.y});

    const bool action_event = event.type == PROTEUS_INPUT_KEY_DOWN ||
        event.type == PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN ||
        event.type == PROTEUS_INPUT_CONTROLLER_AXIS;
    if (!action_event) return false;
    if (focused_tab_container_ && contains_node(*root_, focused_tab_container_) &&
        focused_tab_display_ == display && !focused_tab_container_->children().empty()) {
        const std::size_t count = focused_tab_container_->children().size();
        if (event.action == PROTEUS_ACTION_LEFT) {
            const std::size_t previous = focused_tab_container_->current_tab == 0
                ? count - 1 : focused_tab_container_->current_tab - 1;
            return focused_tab_container_->set_current_tab(previous);
        }
        if (event.action == PROTEUS_ACTION_RIGHT)
            return focused_tab_container_->set_current_tab(
                (focused_tab_container_->current_tab + 1) % count);
    }
    if (focused_item_list_ && contains_node(*root_, focused_item_list_) &&
        focused_item_list_display_ == display) {
        if (event.action == PROTEUS_ACTION_UP && focused_item_list_->selected > 0)
            return focused_item_list_->select(static_cast<std::size_t>(focused_item_list_->selected - 1));
        if (event.action == PROTEUS_ACTION_DOWN &&
            focused_item_list_->selected + 1 < static_cast<int>(focused_item_list_->items.size()))
            return focused_item_list_->select(static_cast<std::size_t>(focused_item_list_->selected + 1));
    }
    const int display_index = display == SceneDisplayTarget::WiiUGamePad ? 1 : 0;
    auto* focused_scroll = focused_scroll_box_[display_index];
    if (focused_scroll && !contains_node(*root_, focused_scroll)) {
        focused_scroll_box_[display_index] = nullptr;
        focused_scroll = nullptr;
    }
    if (focused_scroll && focused_scroll_display_[display_index] == display) {
        const auto maximum = focused_scroll->max_scroll_offset();
        Vector2 amount{};
        if (event.action == PROTEUS_ACTION_UP && maximum.y > 0) amount.y = -focused_scroll->wheel_step;
        if (event.action == PROTEUS_ACTION_DOWN && maximum.y > 0) amount.y = focused_scroll->wheel_step;
        if (event.action == PROTEUS_ACTION_LEFT && maximum.x > 0) amount.x = -focused_scroll->wheel_step;
        if (event.action == PROTEUS_ACTION_RIGHT && maximum.x > 0) amount.x = focused_scroll->wheel_step;
        if (amount.x != 0 || amount.y != 0) return focused_scroll->scroll_by(amount);
    }
    if (event.action == PROTEUS_ACTION_UP || event.action == PROTEUS_ACTION_LEFT)
        return focus_next_control(display, true);
    if (event.action == PROTEUS_ACTION_DOWN || event.action == PROTEUS_ACTION_RIGHT)
        return focus_next_control(display, false);

    std::vector<Button*> buttons;
    collect_buttons(*root_, display, buttons);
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

    if (event.action == PROTEUS_ACTION_ACCEPT) {
        if (focused_index < 0) set_focus(0);
        buttons[static_cast<size_t>(focused_index)]->activate();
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

bool SceneTree::text_input(const char* utf8_text) {
    if (!root_ || !focused_line_edit_ || !contains_node(*root_, focused_line_edit_) ||
        !focused_line_edit_->editable || !utf8_text || !*utf8_text) return false;
    std::string addition(utf8_text);
    if (addition.find('\0') != std::string::npos) return false;
    auto& edit = *focused_line_edit_;
    initialize_line_edit_caret(edit);
    const auto selection_begin = std::min(edit.cursor_position, edit.selection_anchor);
    const auto selection_end = std::max(edit.cursor_position, edit.selection_anchor);
    const auto selected_count = edit.selection_active ? selection_end - selection_begin : 0;
    if (edit.max_length != 0) {
        const auto current = utf8_length(edit.text) - selected_count;
        const auto capacity = current >= edit.max_length ? 0 : edit.max_length - current;
        if (capacity == 0) return true;
        std::size_t count = 0;
        std::size_t end = 0;
        for (; end < addition.size(); ++end) {
            const auto byte = static_cast<unsigned char>(addition[end]);
            if ((byte & 0xc0u) != 0x80u && count == capacity) break;
            if ((byte & 0xc0u) != 0x80u) ++count;
        }
        addition.resize(end);
    }
    if (addition.empty()) return true;
    const auto insert_at = utf8_byte_offset(edit.text, selection_begin);
    const auto erase_to = utf8_byte_offset(edit.text, selection_end);
    edit.text.replace(insert_at, erase_to - insert_at, addition);
    edit.cursor_position = selection_begin + utf8_length(addition);
    edit.selection_anchor = edit.cursor_position;
    edit.selection_active = false;
    const auto callback = edit.text_changed;
    const auto value = edit.text;
    if (callback) callback(value);
    return true;
}

bool SceneTree::text_backspace() {
    if (!root_ || !focused_line_edit_ || !contains_node(*root_, focused_line_edit_) ||
        !focused_line_edit_->editable) return false;
    auto& edit = *focused_line_edit_;
    initialize_line_edit_caret(edit);
    const auto length = utf8_length(edit.text);
    edit.cursor_position = std::min(edit.cursor_position, length);
    auto begin_character = edit.cursor_position;
    auto end_character = edit.cursor_position;
    if (edit.selection_active) {
        begin_character = std::min(edit.cursor_position, edit.selection_anchor);
        end_character = std::max(edit.cursor_position, edit.selection_anchor);
    } else if (begin_character > 0) {
        --begin_character;
    } else {
        return false;
    }
    const auto begin_byte = utf8_byte_offset(edit.text, begin_character);
    const auto end_byte = utf8_byte_offset(edit.text, end_character);
    edit.text.erase(begin_byte, end_byte - begin_byte);
    edit.cursor_position = begin_character;
    edit.selection_anchor = begin_character;
    edit.selection_active = false;
    const auto callback = edit.text_changed;
    const auto value = edit.text;
    if (callback) callback(value);
    return true;
}

bool SceneTree::text_delete_forward() {
    if (!root_ || !focused_line_edit_ || !contains_node(*root_, focused_line_edit_) ||
        !focused_line_edit_->editable) return false;
    auto& edit = *focused_line_edit_;
    initialize_line_edit_caret(edit);
    const auto length = utf8_length(edit.text);
    edit.cursor_position = std::min(edit.cursor_position, length);
    auto begin_character = edit.cursor_position;
    auto end_character = edit.cursor_position;
    if (edit.selection_active) {
        begin_character = std::min(edit.cursor_position, edit.selection_anchor);
        end_character = std::max(edit.cursor_position, edit.selection_anchor);
    } else if (end_character < length) {
        ++end_character;
    } else {
        return false;
    }
    const auto begin_byte = utf8_byte_offset(edit.text, begin_character);
    const auto end_byte = utf8_byte_offset(edit.text, end_character);
    edit.text.erase(begin_byte, end_byte - begin_byte);
    edit.cursor_position = begin_character;
    edit.selection_anchor = begin_character;
    edit.selection_active = false;
    const auto callback = edit.text_changed;
    const auto value = edit.text;
    if (callback) callback(value);
    return true;
}

bool SceneTree::text_move_cursor(int codepoint_delta, bool extend_selection) {
    if (!root_ || !focused_line_edit_ || !contains_node(*root_, focused_line_edit_) ||
        !focused_line_edit_->editable) return false;
    auto& edit = *focused_line_edit_;
    initialize_line_edit_caret(edit);
    const auto length = utf8_length(edit.text);
    const auto position = std::min(edit.cursor_position, length);
    const auto next = codepoint_delta < 0
        ? position - std::min(position, static_cast<std::size_t>(-static_cast<long long>(codepoint_delta)))
        : std::min(length, position + static_cast<std::size_t>(codepoint_delta));
    if (!extend_selection) edit.selection_anchor = next;
    else if (!edit.selection_active) edit.selection_anchor = position;
    edit.cursor_position = next;
    edit.selection_active = edit.selection_anchor != edit.cursor_position;
    return true;
}

bool SceneTree::text_move_cursor_to_boundary(bool end, bool extend_selection) {
    if (!root_ || !focused_line_edit_ || !contains_node(*root_, focused_line_edit_) ||
        !focused_line_edit_->editable) return false;
    auto& edit = *focused_line_edit_;
    initialize_line_edit_caret(edit);
    const auto position = end ? utf8_length(edit.text) : 0;
    if (!extend_selection) edit.selection_anchor = position;
    else if (!edit.selection_active) edit.selection_anchor = edit.cursor_position;
    edit.cursor_position = position;
    edit.selection_active = edit.selection_anchor != edit.cursor_position;
    return true;
}

bool SceneTree::text_select_all() {
    if (!root_ || !focused_line_edit_ || !contains_node(*root_, focused_line_edit_) ||
        !focused_line_edit_->editable) return false;
    auto& edit = *focused_line_edit_;
    edit.selection_anchor = 0;
    edit.cursor_position = utf8_length(edit.text);
    edit.cursor_initialized = true;
    edit.selection_active = edit.cursor_position != 0;
    return true;
}

bool SceneTree::text_submit() {
    if (!root_ || !focused_line_edit_ || !contains_node(*root_, focused_line_edit_) ||
        !focused_line_edit_->editable) return false;
    const auto callback = focused_line_edit_->text_submitted;
    const auto value = focused_line_edit_->text;
    if (callback) callback(value);
    return true;
}

bool SceneTree::has_text_focus() const {
    return root_ && focused_line_edit_ && contains_node(*root_, focused_line_edit_);
}

void SceneTree::update(real_t delta_seconds) {
    if (root_ && std::isfinite(delta_seconds) && delta_seconds >= 0)
        root_->process(delta_seconds);
}

} // namespace proteus
