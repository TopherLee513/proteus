#pragma once

#include <proteus/types.hpp>
#include <proteus/input.h>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace proteus {

/**
 * Small typed scene signal. Emission snapshots the current callbacks so a
 * callback may disconnect or destroy its source node without invalidating the
 * dispatch loop. Connections are explicit and can be disconnected by ID.
 */
template<class... Args>
class Signal {
public:
    using Connection = std::size_t;
    using Callback = std::function<void(Args...)>;

    Connection connect(Callback callback) {
        if (!callback) return 0;
        const auto connection = next_connection_++;
        callbacks_.emplace_back(connection, std::move(callback));
        return connection;
    }
    bool disconnect(Connection connection) {
        const auto found = std::find_if(callbacks_.begin(), callbacks_.end(),
            [connection](const auto& entry) { return entry.first == connection; });
        if (found == callbacks_.end()) return false;
        callbacks_.erase(found);
        return true;
    }
    void clear() { callbacks_.clear(); }
    void emit(Args... args) const {
        const auto callbacks = callbacks_;
        for (const auto& entry : callbacks) entry.second(args...);
    }
    Signal& operator=(Callback callback) {
        clear();
        if (callback) connect(std::move(callback));
        return *this;
    }
    explicit operator bool() const noexcept { return !callbacks_.empty(); }
    void operator()(Args... args) const { emit(args...); }

private:
    Connection next_connection_ = 1;
    std::vector<std::pair<Connection, Callback>> callbacks_;
};

namespace detail {
template<class T>
const void* component_type_token() noexcept {
    static const unsigned char token = 0;
    return &token;
}
} // namespace detail

/** Base for reusable data/behavior attached to scene nodes. */
class Component {
public:
    virtual ~Component() = default;
    bool enabled = true;
    virtual void process(real_t delta_seconds) { (void)delta_seconds; }

private:
    friend class Node;
    const void* registered_type_ = nullptr;
};

/** Runtime node ancestry tags used by console compilers without RTTI. */
enum class NodeType : uint8_t {
    Node, Node2D, Node3D, MeshInstance3D, Camera3D, DirectionalLight3D,
    NodeUI, Control, Panel, BoxContainer, HBoxContainer, VBoxContainer, TabContainer, ScrollBox, ItemList, WiiUGamePadViewport, TextureRect, Button, CheckBox, Label, LineEdit,
    AudioStreamPlayer, VideoStreamPlayer, ColorRect
};

enum class BoxMainAlignment : uint8_t { Begin, Center, End, SpaceBetween };
enum class BoxCrossAlignment : uint8_t { Fill, Begin, Center, End };

/** Scene-authored typed signal edge. Paths resolve from the scene root. */
struct SceneSignalConnection {
    NodePath source_path;
    std::string signal;
    NodePath target_path;
    std::string method;
};

/** Godot-inspired parent/child scene node with opt-in component composition. */
class Node {
public:
    explicit Node(std::string name = "Node") : name(std::move(name)) {}
    virtual ~Node() = default;
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    Node* add_child(std::unique_ptr<Node> child);
    std::unique_ptr<Node> remove_child(Node* child);
    /** Find this node or a descendant by its serialized scene UUID. Empty IDs
     * are never matched. Returns nullptr for runtime-created or removed IDs.
     */
    Node* find_by_editor_id(const std::string& id);
    const Node* find_by_editor_id(const std::string& id) const;
    /** Resolve `.`/`..`, direct child names, or an absolute root path. */
    Node* get_node(const NodePath& path);
    const Node* get_node(const NodePath& path) const;
    Node* parent() const { return parent_; }
    const std::vector<std::unique_ptr<Node>>& children() const { return children_; }
    /** Read-only view of owned components for engine subsystems that traverse scenes. */
    const std::vector<std::unique_ptr<Component>>& components() const { return components_; }
    virtual const char* class_name() const { return "Node"; }
    virtual bool is_a(NodeType type) const { return type == NodeType::Node; }
    /** Process enabled components and visible children. Items added while this
     * node is processing start on the next update. `remove_child` returns an
     * empty pointer while the parent is processing.
     */
    virtual void process(real_t delta_seconds);

    /** Attach an owned component. The returned reference remains valid until
     * the Node is destroyed; a newly attached component starts next update.
     */
    template<class T, class... Args>
    T& add_component(Args&&... args) {
        static_assert(std::is_base_of<Component, T>::value, "T must derive from Component");
        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        T& reference = *component;
        component->registered_type_ = detail::component_type_token<T>();
        components_.push_back(std::move(component));
        return reference;
    }
    /** Find the first attached component registered as the concrete type T.
     * This exact-type lookup works on targets compiled without C++ RTTI.
     */
    template<class T> T* get_component() {
        static_assert(std::is_base_of<Component, T>::value, "T must derive from Component");
        if constexpr (std::is_same<T, Component>::value) {
            return components_.empty() ? nullptr : components_.front().get();
        }
        for (auto& component : components_)
            if (component->registered_type_ == detail::component_type_token<T>())
                return static_cast<T*>(component.get());
        return nullptr;
    }
    /** Find the first attached component registered as the concrete type T. */
    template<class T> const T* get_component() const {
        static_assert(std::is_base_of<Component, T>::value, "T must derive from Component");
        if constexpr (std::is_same<T, Component>::value) {
            return components_.empty() ? nullptr : components_.front().get();
        }
        for (const auto& component : components_)
            if (component->registered_type_ == detail::component_type_token<T>())
                return static_cast<const T*>(component.get());
        return nullptr;
    }

    std::string name;
    /** Stable UUID from an Editor scene document; empty for legacy/runtime-created nodes. */
    std::string editor_id;
    bool visible = true;
    /** String properties preserved from scene documents for tools and extensions. */
    std::map<std::string, std::string> properties;
    /** Connections belong on the scene root and are loaded from schema-v1 JSON. */
    std::vector<SceneSignalConnection> signal_connections;

private:
    Node* parent_ = nullptr;
    std::vector<std::unique_ptr<Node>> children_;
    std::vector<std::unique_ptr<Component>> components_;
    bool processing_ = false;
};

class Node2D : public Node {
public:
    using Node::Node;
    const char* class_name() const override { return "Node2D"; }
    bool is_a(NodeType type) const override { return type == NodeType::Node2D || Node::is_a(type); }
    Vector2 position{};
    Vector2 scale{1, 1};
    real_t rotation = 0;
    /** Compose this node's local 2D transform with Node2D ancestors. */
    Transform2D global_transform() const;
    /** Compose Node2D ancestors, excluding this node. */
    Transform2D global_parent_transform() const;
};

class Node3D : public Node {
public:
    using Node::Node;
    const char* class_name() const override { return "Node3D"; }
    bool is_a(NodeType type) const override { return type == NodeType::Node3D || Node::is_a(type); }
    Transform3D transform;
    /** Compose transforms from Node3D ancestors, excluding this node. */
    Transform3D global_parent_transform() const;
    /** Compose this local transform with every Node3D ancestor. */
    Transform3D global_transform() const;
};

/** Scene node reserved for mesh resource instances and local TRS data. */
class MeshInstance3D : public Node3D {
public:
    using Node3D::Node3D;
    const char* class_name() const override { return "MeshInstance3D"; }
    bool is_a(NodeType type) const override { return type == NodeType::MeshInstance3D || Node3D::is_a(type); }
    std::string mesh_path;
};

/** Scene camera node; projection is authored independently from its transform. */
enum class Camera3DProjection { Perspective, Orthographic };
class Camera3D : public Node3D {
public:
    using Node3D::Node3D;
    const char* class_name() const override { return "Camera3D"; }
    bool is_a(NodeType type) const override { return type == NodeType::Camera3D || Node3D::is_a(type); }
    Camera3DProjection projection = Camera3DProjection::Perspective;
    real_t field_of_view_degrees = 75;
    real_t orthographic_size = 10;
    real_t near_plane = 0.05f;
    real_t far_plane = 4000;
};

/** Directional light node with a portable color and intensity description. */
class DirectionalLight3D : public Node3D {
public:
    using Node3D::Node3D;
    const char* class_name() const override { return "DirectionalLight3D"; }
    bool is_a(NodeType type) const override { return type == NodeType::DirectionalLight3D || Node3D::is_a(type); }
    Color color{};
    real_t energy = 1;
};

/** Shared, backend-neutral colors and spacing for the native Control tree. */
struct Theme {
    Color panel_background{0.105f, 0.108f, 0.116f, 1.0f};
    Color panel_border{0.28f, 0.29f, 0.31f, 1.0f};
    Color button_normal{0.17f, 0.175f, 0.185f, 1.0f};
    Color button_hover{0.25f, 0.255f, 0.27f, 1.0f};
    Color text{0.95f, 0.95f, 0.94f, 1.0f};
    Color focus{0.55f, 0.085f, 0.12f, 1.0f};
    real_t border_width = 1.0f;
    real_t padding = 8.0f;
    real_t button_padding = 12.0f;
};

/** UI node data. Coordinates and sizes are in logical pixels. */
class NodeUI : public Node {
public:
    using Node::Node;
    const char* class_name() const override { return "NodeUI"; }
    bool is_a(NodeType type) const override { return type == NodeType::NodeUI || Node::is_a(type); }
    Vector2 position{};
    Vector2 size{};
    // Normalized Godot-style anchors and pixel offsets, ordered left, top, right, bottom.
    Vector4 anchors{0, 0, 0, 0};
    Vector4 offsets{0, 0, 0, 0};
    Vector2 custom_minimum_size{};
    bool expand_horizontal = false;
    bool expand_vertical = false;
    bool enabled = true;
    /** Optional shared style resource; descendants inherit the nearest Theme. */
    std::shared_ptr<const Theme> theme;
};

class Control : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "Control"; }
    bool is_a(NodeType type) const override { return type == NodeType::Control || NodeUI::is_a(type); }
};

/** Themed rectangular background and outline for grouping child Controls. */
class Panel : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "Panel"; }
    bool is_a(NodeType type) const override { return type == NodeType::Panel || NodeUI::is_a(type); }
    Color background_color{0.105f, 0.108f, 0.116f, 1.0f};
    Color border_color{0.28f, 0.29f, 0.31f, 1.0f};
    real_t border_width = 1.0f;
};

/** Solid-color rectangular UI control with no border or inherited theme fill. */
class ColorRect : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "ColorRect"; }
    bool is_a(NodeType type) const override { return type == NodeType::ColorRect || NodeUI::is_a(type); }
    Color color{1.0f, 1.0f, 1.0f, 1.0f};
};

/** Base layout container. Children use their explicit main-axis size and are
 * positioned in scene order; optional cross-axis fill uses the content width
 * or height. Layout never rewrites the authored child properties.
 */
class BoxContainer : public Control {
public:
    using Control::Control;
    const char* class_name() const override { return "BoxContainer"; }
    bool is_a(NodeType type) const override {
        return type == NodeType::BoxContainer || Control::is_a(type);
    }
    real_t separation = 8.0f;
    real_t padding = 8.0f;
    BoxMainAlignment main_alignment = BoxMainAlignment::Begin;
    BoxCrossAlignment cross_alignment = BoxCrossAlignment::Fill;
    /** Legacy scene property; false maps Fill cross alignment to Begin. */
    bool fill_cross_axis = true;
    virtual bool vertical() const noexcept = 0;
};

/** Lay out direct Control children from left to right. */
class HBoxContainer final : public BoxContainer {
public:
    using BoxContainer::BoxContainer;
    const char* class_name() const override { return "HBoxContainer"; }
    bool is_a(NodeType type) const override {
        return type == NodeType::HBoxContainer || BoxContainer::is_a(type);
    }
    bool vertical() const noexcept override { return false; }
};

/** Lay out direct Control children from top to bottom. */
class VBoxContainer final : public BoxContainer {
public:
    using BoxContainer::BoxContainer;
    const char* class_name() const override { return "VBoxContainer"; }
    bool is_a(NodeType type) const override {
        return type == NodeType::VBoxContainer || BoxContainer::is_a(type);
    }
    bool vertical() const noexcept override { return true; }
};

/** Tabbed Control container. Each direct child is one page, named for its tab. */
class TabContainer : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "TabContainer"; }
    bool is_a(NodeType type) const override { return type == NodeType::TabContainer || NodeUI::is_a(type); }
    std::size_t current_tab = 0;
    real_t tab_bar_height = 28.0f;
    /** Runtime navigation focus; not serialized as scene content. */
    bool focused = false;
    Signal<std::size_t> tab_changed;
    /** Select a direct child page. Returns false when index is out of range. */
    bool set_current_tab(std::size_t index);
};

/** Clipped NodeUI viewport with an automatic scrollbar for overflowing children. */
class ScrollBox : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "ScrollBox"; }
    bool is_a(NodeType type) const override { return type == NodeType::ScrollBox || NodeUI::is_a(type); }
    bool vertical_scrolling = true;
    bool horizontal_scrolling = false;
    bool show_scrollbar = true;
    real_t wheel_step = 42.0f;
    Vector2 scroll_offset{};
    Signal<const Vector2&> scrolled;
    Vector2 content_size() const;
    Vector2 max_scroll_offset() const;
    bool set_scroll_offset(Vector2 offset);
    bool scroll_by(Vector2 amount);
};

/** Selectable, vertically arranged text items for menus and project browsers. */
class ItemList : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "ItemList"; }
    bool is_a(NodeType type) const override { return type == NodeType::ItemList || NodeUI::is_a(type); }
    /** Display strings in visual row order. */
    std::vector<std::string> items;
    /** Selected row index, or -1 when no item is selected. */
    int selected = -1;
    /** Height of each row in logical pixels. */
    real_t row_height = 32.0f;
    /** True while this list owns pointer or keyboard/controller focus. */
    bool focused = false;
    /** Emits the index when a valid selection changes. */
    Signal<std::size_t> item_selected;
    /** Select a row and emit `item_selected` when the selection changes. */
    bool select(std::size_t index);
    /** Clear selection without emitting `item_selected`. */
    void clear_selection() { selected = -1; }
};

/** True when a child participates in the current scene traversal. TabContainer
 * exposes only its selected direct child; all ordinary nodes expose all children.
 */
bool scene_child_is_active(const Node& parent, std::size_t child_index);

/** Wii U-only secondary display root. Its Control children are laid out in
 * the GamePad viewport and are excluded from the primary display/input tree.
 * Other targets keep the type for editor/scene tooling; export may strip it.
 */
class WiiUGamePadViewport : public Control {
public:
    using Control::Control;
    const char* class_name() const override { return "WiiUGamePadViewport"; }
    bool is_a(NodeType type) const override { return type == NodeType::WiiUGamePadViewport || Control::is_a(type); }
};

enum class SceneDisplayTarget : uint8_t { Primary, WiiUGamePad };

/** Image displayed in a rectangular UI control. */
class TextureRect : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "TextureRect"; }
    bool is_a(NodeType type) const override { return type == NodeType::TextureRect || NodeUI::is_a(type); }
    std::string texture_path;
    TextureFilter filter = TextureFilter::Linear;
    enum class AspectMode : uint8_t { Ignore, Keep, KeepCentered, Cover };
    AspectMode aspect_mode = AspectMode::Ignore;
};

/** Focusable/clickable menu control. Input may come from mouse, touch, or pad. */
class Button : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "Button"; }
    bool is_a(NodeType type) const override { return type == NodeType::Button || NodeUI::is_a(type); }
    std::string text;
    Color normal_color{0.17f, 0.175f, 0.185f, 1};
    Color hover_color{0.25f, 0.255f, 0.27f, 1};
    bool hovered = false;
    bool focused = false;
    Signal<> pressed;
    virtual void activate() { pressed(); }
};

/** Checkable button with a boolean `toggled` signal. */
class CheckBox : public Button {
public:
    using Button::Button;
    const char* class_name() const override { return "CheckBox"; }
    bool is_a(NodeType type) const override {
        return type == NodeType::CheckBox || Button::is_a(type);
    }
    bool checked = false;
    Signal<bool> toggled;
    void activate() override {
        set_checked(!checked);
        Button::activate();
    }
    void set_checked(bool value) {
        if (checked == value) return;
        checked = value;
        toggled(checked);
    }
};

/** Text-only UI control rendered with the font selected by the UI backend. */
class Label : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "Label"; }
    bool is_a(NodeType type) const override { return type == NodeType::Label || NodeUI::is_a(type); }
    std::string text;
    /** Wrap rendered text to the control width when the selected font backend supports it. */
    bool autowrap = false;
};

/** Single-line editable text field. Text input is UTF-8 and routed by SceneTree. */
class LineEdit : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "LineEdit"; }
    bool is_a(NodeType type) const override { return type == NodeType::LineEdit || NodeUI::is_a(type); }
    std::string text;
    std::string placeholder;
    std::size_t max_length = 0; // Zero means no explicit character limit.
    /** Caret and selection anchor are UTF-8 code-point offsets, not byte offsets. */
    std::size_t cursor_position = 0;
    std::size_t selection_anchor = 0;
    bool selection_active = false;
    bool cursor_initialized = false;
    bool editable = true;
    bool focused = false;
    Signal<const std::string&> text_changed;
    Signal<const std::string&> text_submitted;
};

class AudioStreamPlayer : public Node {
public:
    using Node::Node;
    const char* class_name() const override { return "AudioStreamPlayer"; }
    bool is_a(NodeType type) const override { return type == NodeType::AudioStreamPlayer || Node::is_a(type); }
    AudioStream stream;
    AudioOutputRoute output_route{};
    bool autoplay = false;
    bool looping = false;
    bool play(std::string& error) const;
};

struct VideoStream {
    std::string path;
};

class VideoStreamPlayer : public Node {
public:
    using Node::Node;
    const char* class_name() const override { return "VideoStreamPlayer"; }
    bool is_a(NodeType type) const override { return type == NodeType::VideoStreamPlayer || Node::is_a(type); }
    VideoStream stream;
    bool autoplay = false;
    bool play_to_completion(void* sdl_renderer, std::string& error) const;
};

template<class T> T* node_cast(Node* node);
template<class T> const T* node_cast(const Node* node);
#define PROTEUS_NODE_CAST(Type, Tag) \
    template<> inline Type* node_cast<Type>(Node* node) { \
        return node && node->is_a(NodeType::Tag) ? static_cast<Type*>(node) : nullptr; \
    } \
    template<> inline const Type* node_cast<Type>(const Node* node) { \
        return node && node->is_a(NodeType::Tag) ? static_cast<const Type*>(node) : nullptr; \
    }
PROTEUS_NODE_CAST(Node, Node)
PROTEUS_NODE_CAST(Node2D, Node2D)
PROTEUS_NODE_CAST(Node3D, Node3D)
PROTEUS_NODE_CAST(MeshInstance3D, MeshInstance3D)
PROTEUS_NODE_CAST(Camera3D, Camera3D)
PROTEUS_NODE_CAST(DirectionalLight3D, DirectionalLight3D)
PROTEUS_NODE_CAST(NodeUI, NodeUI)
PROTEUS_NODE_CAST(Control, Control)
PROTEUS_NODE_CAST(Panel, Panel)
PROTEUS_NODE_CAST(ColorRect, ColorRect)
PROTEUS_NODE_CAST(BoxContainer, BoxContainer)
PROTEUS_NODE_CAST(HBoxContainer, HBoxContainer)
PROTEUS_NODE_CAST(VBoxContainer, VBoxContainer)
PROTEUS_NODE_CAST(TabContainer, TabContainer)
PROTEUS_NODE_CAST(ScrollBox, ScrollBox)
PROTEUS_NODE_CAST(ItemList, ItemList)
PROTEUS_NODE_CAST(WiiUGamePadViewport, WiiUGamePadViewport)
PROTEUS_NODE_CAST(TextureRect, TextureRect)
PROTEUS_NODE_CAST(Button, Button)
PROTEUS_NODE_CAST(CheckBox, CheckBox)
PROTEUS_NODE_CAST(Label, Label)
PROTEUS_NODE_CAST(LineEdit, LineEdit)
PROTEUS_NODE_CAST(AudioStreamPlayer, AudioStreamPlayer)
PROTEUS_NODE_CAST(VideoStreamPlayer, VideoStreamPlayer)
#undef PROTEUS_NODE_CAST

/** Resolve a UI control's rectangle against its parent's logical rectangle. */
Rect2 resolve_control_rect(const NodeUI& control, Vector2 parent_position, Vector2 parent_size);

/** Dispatches semantic navigation/accept actions and pointer input to UI buttons. */
class SceneTree {
public:
    explicit SceneTree(std::unique_ptr<Node> root);
    Node* root() const { return root_.get(); }
    bool pointer_down(Vector2 position);
    bool pointer_down(Vector2 position, Vector2 viewport_size);
    bool pointer_down(Vector2 position, Vector2 viewport_size, SceneDisplayTarget display);
    /** Update an active pointer drag, including ScrollBox scrollbar thumbs. */
    bool pointer_move(Vector2 position);
    /** End pointer capture after mouse or touch release. */
    bool pointer_up();
    bool scroll_at(Vector2 position, real_t wheel_x, real_t wheel_y,
                   Vector2 viewport_size, SceneDisplayTarget display = SceneDisplayTarget::Primary);
    bool dispatch_input(const ProteusInputEvent& event, Vector2 viewport_size);
    bool dispatch_input_for_display(const ProteusInputEvent& event, Vector2 viewport_size,
                                    SceneDisplayTarget display);
    /** Resolve a user binding before dispatching UI navigation/accept actions. */
    bool dispatch_input_mapped(const ProteusInputEvent& event, Vector2 viewport_size,
                               const ProteusInputBinding* bindings, std::size_t binding_count);
    bool dispatch_input_mapped_for_display(const ProteusInputEvent& event, Vector2 viewport_size,
                                           const ProteusInputBinding* bindings,
                                           std::size_t binding_count,
                                           SceneDisplayTarget display);
    /** Append UTF-8 text to the focused LineEdit, enforcing its character limit. */
    bool text_input(const char* utf8_text);
    /** Move text focus through visible, enabled LineEdit nodes in scene order.
     * Traversal wraps at either end and is scoped to one display tree.
     */
    bool focus_next_text_control(SceneDisplayTarget display = SceneDisplayTarget::Primary,
                                 bool backwards = false);
    /** Move keyboard/controller focus through enabled Buttons and LineEdits in
     * scene order. Traversal wraps and remains within the selected display.
     */
    bool focus_next_control(SceneDisplayTarget display = SceneDisplayTarget::Primary,
                            bool backwards = false);
    /** Apply editing keys to the focused LineEdit. */
    bool text_backspace();
    /** Remove the selected text, or the preceding UTF-8 code point. */
    bool text_delete_forward();
    /** Move the caret by code points; extend_selection preserves its anchor. */
    bool text_move_cursor(int codepoint_delta, bool extend_selection = false);
    /** Move to the start/end of the line, optionally extending the selection. */
    bool text_move_cursor_to_boundary(bool end, bool extend_selection = false);
    /** Select all text in the focused LineEdit. */
    bool text_select_all();
    bool text_submit();
    bool has_text_focus() const;
    /** Resolve a node path from the scene root. */
    Node* get_node(const NodePath& path) { return root_ ? root_->get_node(path) : nullptr; }
    const Node* get_node(const NodePath& path) const { return root_ ? root_->get_node(path) : nullptr; }
    /** Register a named target callback. Bind before `connect_scene_signals`. */
    bool bind_method(const NodePath& target, const std::string& method,
                     std::function<void()> callback);
    bool bind_method(const NodePath& target, const std::string& method,
                     std::function<void(const std::string&)> callback);
    bool bind_method(const NodePath& target, const std::string& method,
                     std::function<void(bool)> callback);
    /** Connect all validated signal edges stored on the scene root. */
    bool connect_scene_signals(std::string& error);
    void update(real_t delta_seconds);

private:
    void invoke_bound_method(const NodePath& target, const std::string& method,
                             const std::string* text_value, const bool* boolean_value = nullptr);
    std::unique_ptr<Node> root_;
    int focused_button_index_[2] = {-1, -1};
    LineEdit* focused_line_edit_ = nullptr;
    TabContainer* focused_tab_container_ = nullptr;
    SceneDisplayTarget focused_tab_display_ = SceneDisplayTarget::Primary;
    ItemList* focused_item_list_ = nullptr;
    SceneDisplayTarget focused_item_list_display_ = SceneDisplayTarget::Primary;
    SceneDisplayTarget focused_line_edit_display_ = SceneDisplayTarget::Primary;
    ScrollBox* dragged_scroll_box_ = nullptr;
    ScrollBox* focused_scroll_box_[2] = {nullptr, nullptr};
    SceneDisplayTarget focused_scroll_display_[2] = {
        SceneDisplayTarget::Primary, SceneDisplayTarget::WiiUGamePad};
    bool dragging_scroll_vertical_ = false;
    real_t scroll_drag_grab_offset_ = 0;
    Vector2 scroll_drag_viewport_position_{};
    Vector2 scroll_drag_viewport_size_{};
    std::map<std::pair<std::string, std::string>,
             std::function<void(const std::string*, const bool*)>> bound_methods_;
    std::vector<SceneSignalConnection> connected_scene_signals_;
};

} // namespace proteus
