#pragma once

#include <proteus/types.hpp>
#include <proteus/input.h>

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace proteus {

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
    NodeUI, Control, WiiUGamePadViewport, TextureRect, Button, Label,
    AudioStreamPlayer, VideoStreamPlayer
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
    bool enabled = true;
};

class Control : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "Control"; }
    bool is_a(NodeType type) const override { return type == NodeType::Control || NodeUI::is_a(type); }
};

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
    Color normal_color{0.24f, 0.08f, 0.10f, 1};
    Color hover_color{0.48f, 0.12f, 0.14f, 1};
    bool hovered = false;
    bool focused = false;
    std::function<void()> pressed;
};

/** Text-only UI control rendered with the font selected by the UI backend. */
class Label : public NodeUI {
public:
    using NodeUI::NodeUI;
    const char* class_name() const override { return "Label"; }
    bool is_a(NodeType type) const override { return type == NodeType::Label || NodeUI::is_a(type); }
    std::string text;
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
PROTEUS_NODE_CAST(WiiUGamePadViewport, WiiUGamePadViewport)
PROTEUS_NODE_CAST(TextureRect, TextureRect)
PROTEUS_NODE_CAST(Button, Button)
PROTEUS_NODE_CAST(Label, Label)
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
    void update(real_t delta_seconds);

private:
    std::unique_ptr<Node> root_;
    int focused_button_index_[2] = {-1, -1};
};

} // namespace proteus
