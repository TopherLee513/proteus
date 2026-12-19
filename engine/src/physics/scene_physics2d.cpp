#include <proteus/scene_physics2d.hpp>

#include <cmath>
#include <unordered_set>
#include <utility>
#include <vector>

namespace proteus::physics {

std::atomic<uint64_t> PhysicsBody2DComponent::next_id_{1};

PhysicsBody2DComponent::PhysicsBody2DComponent(Vector2 half_extents,
                                             bool dynamic_body, real_t density)
    : id_(next_id_.fetch_add(1, std::memory_order_relaxed)),
      half_extents_(half_extents), dynamic_body_(dynamic_body), density_(density) {
    if (id_ == 0) id_ = next_id_.fetch_add(1, std::memory_order_relaxed);
}

namespace {

struct BodyNode { Node2D* node; PhysicsBody2DComponent* component; };

struct PendingBody {
    PhysicsWorld2D& world;
    Body2DHandle handle;
    ~PendingBody() { if (handle) world.destroy_body(handle); }
};

void collect_body_nodes(Node& node, std::vector<BodyNode>& output) {
    if (auto* spatial = dynamic_cast<Node2D*>(&node)) {
        for (const auto& component : node.components()) {
            auto* body = dynamic_cast<PhysicsBody2DComponent*>(component.get());
            if (body && body->enabled) output.push_back({spatial, body});
        }
    }
    for (const auto& child : node.children()) collect_body_nodes(*child, output);
}

bool extract_orthogonal_basis(const Transform2D& transform, Vector2& x_axis,
                              Vector2& y_axis, Vector2& scale) {
    constexpr real_t tolerance = 1.0e-3f;
    const real_t x2 = transform.x.x * transform.x.x + transform.x.y * transform.x.y;
    const real_t y2 = transform.y.x * transform.y.x + transform.y.y * transform.y.y;
    if (!std::isfinite(x2) || !std::isfinite(y2) ||
        x2 <= tolerance * tolerance || y2 <= tolerance * tolerance ||
        !std::isfinite(std::sqrt(x2)) || !std::isfinite(std::sqrt(y2))) return false;
    scale = {std::sqrt(x2), std::sqrt(y2)};
    x_axis = transform.x * (1.0f / scale.x);
    y_axis = transform.y * (1.0f / scale.y);
    const real_t orthogonal = x_axis.x * y_axis.x + x_axis.y * y_axis.y;
    const real_t determinant = x_axis.x * y_axis.y - x_axis.y * y_axis.x;
    return std::fabs(orthogonal) <= tolerance && determinant > 1.0f - tolerance;
}

Vector2 local_position(const Transform2D& parent, Vector2 world_position) {
    const Vector2 offset = world_position - parent.origin;
    const real_t x2 = parent.x.x * parent.x.x + parent.x.y * parent.x.y;
    const real_t y2 = parent.y.x * parent.y.x + parent.y.y * parent.y.y;
    return {(offset.x * parent.x.x + offset.y * parent.x.y) / x2,
            (offset.x * parent.y.x + offset.y * parent.y.y) / y2};
}

} // namespace

struct PhysicsScene2D::Impl {
    struct Registration { Body2DHandle body = 0; Vector2 half_extents{}; };
    explicit Impl(Vector2 gravity) : physics_world(gravity) {}
    PhysicsWorld2D physics_world;
    std::unordered_map<uint64_t, Registration> registrations;
};

PhysicsScene2D::PhysicsScene2D(Vector2 gravity)
    : impl_(std::make_unique<Impl>(gravity)) {}
PhysicsScene2D::~PhysicsScene2D() = default;
PhysicsScene2D::PhysicsScene2D(PhysicsScene2D&&) noexcept = default;
PhysicsScene2D& PhysicsScene2D::operator=(PhysicsScene2D&&) noexcept = default;

PhysicsWorld2D& PhysicsScene2D::world() { return impl_->physics_world; }
const PhysicsWorld2D& PhysicsScene2D::world() const { return impl_->physics_world; }
uint32_t PhysicsScene2D::body_count() const { return impl_->physics_world.body_count(); }

bool PhysicsScene2D::step(SceneTree& scene, real_t delta_seconds, std::string& error,
                          uint32_t velocity_iterations, uint32_t position_iterations) {
    error.clear();
    if (!impl_ || !scene.root()) { error = "physics scene or SceneTree is empty"; return false; }
    std::vector<BodyNode> active;
    collect_body_nodes(*scene.root(), active);
    std::unordered_set<uint64_t> seen;
    seen.reserve(active.size());
    for (const auto& entry : active) {
        const Transform2D parent = entry.node->global_parent_transform();
        const Transform2D local = entry.node->global_transform();
        Vector2 parent_x, parent_y, parent_scale, world_x, world_y, world_scale;
        if (!extract_orthogonal_basis(parent, parent_x, parent_y, parent_scale) ||
            !extract_orthogonal_basis(local, world_x, world_y, world_scale)) {
            error = "Box2D scene bodies require non-degenerate orthogonal Node2D transforms: " +
                    entry.node->name;
            return false;
        }
        const auto& component = *entry.component;
        if (!seen.insert(component.id()).second) {
            error = "duplicate PhysicsBody2DComponent identity";
            return false;
        }
        const Vector2 collider_half_extents{
            component.half_extents().x * world_scale.x,
            component.half_extents().y * world_scale.y};
        auto found = impl_->registrations.find(component.id());
        if (found == impl_->registrations.end()) {
            const real_t world_rotation = std::atan2(local.x.y, local.x.x);
            const auto handle = impl_->physics_world.create_box(
                local.origin, collider_half_extents, component.dynamic_body(),
                component.density(), world_rotation);
            if (!handle) {
                error = "invalid Box2D collider dimensions or density for node: " + entry.node->name;
                return false;
            }
            PendingBody pending{impl_->physics_world, handle};
            found = impl_->registrations.emplace(component.id(),
                Impl::Registration{handle, collider_half_extents}).first;
            pending.handle = 0;
        } else if (found->second.half_extents.x != collider_half_extents.x ||
                   found->second.half_extents.y != collider_half_extents.y) {
            if (!impl_->physics_world.resize_box(found->second.body,
                                                  collider_half_extents)) {
                error = "failed to resize Box2D collider for node: " + entry.node->name;
                return false;
            }
            found->second.half_extents = collider_half_extents;
        }
    }

    if (!impl_->physics_world.step(delta_seconds, velocity_iterations, position_iterations)) {
        error = "Box2D timestep or world state is invalid";
        return false;
    }
    for (const auto& entry : active) {
        const auto found = impl_->registrations.find(entry.component->id());
        if (found == impl_->registrations.end()) continue;
        Vector2 position;
        real_t rotation = 0;
        if (!impl_->physics_world.get_position(found->second.body, position) ||
            !impl_->physics_world.get_rotation(found->second.body, rotation)) {
            error = "registered Box2D body became invalid";
            return false;
        }
        const Transform2D parent = entry.node->global_parent_transform();
        entry.node->position = local_position(parent, position);
        const real_t parent_rotation = std::atan2(parent.x.y, parent.x.x);
        entry.node->rotation = rotation - parent_rotation;
    }

    for (auto it = impl_->registrations.begin(); it != impl_->registrations.end();) {
        if (seen.find(it->first) != seen.end()) { ++it; continue; }
        impl_->physics_world.destroy_body(it->second.body);
        it = impl_->registrations.erase(it);
    }
    return true;
}

} // namespace proteus::physics
