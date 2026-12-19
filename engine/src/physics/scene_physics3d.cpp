#include <proteus/scene_physics3d.hpp>

#include <cmath>
#include <unordered_set>
#include <utility>
#include <vector>

namespace proteus::physics {

std::atomic<uint64_t> PhysicsBody3DComponent::next_id_{1};

PhysicsBody3DComponent::PhysicsBody3DComponent(Shape shape, Vector3 dimensions,
                                             real_t mass, real_t friction,
                                             real_t restitution,
                                             uint16_t collision_layer,
                                             uint16_t collision_mask)
    : id_(next_id_.fetch_add(1, std::memory_order_relaxed)),
      shape_(shape), dimensions_(dimensions), mass_(mass), friction_(friction),
      restitution_(restitution), collision_layer_(collision_layer),
      collision_mask_(collision_mask) {
    if (id_ == 0) id_ = next_id_.fetch_add(1, std::memory_order_relaxed);
}

namespace {

Quaternion quaternion_from_basis(const Basis& basis) {
    // Basis stores the transformed local axes, so transpose them to the usual
    // row-major rotation matrix before applying the stable matrix conversion.
    const real_t m00 = basis.rows[0].x, m01 = basis.rows[1].x, m02 = basis.rows[2].x;
    const real_t m10 = basis.rows[0].y, m11 = basis.rows[1].y, m12 = basis.rows[2].y;
    const real_t m20 = basis.rows[0].z, m21 = basis.rows[1].z, m22 = basis.rows[2].z;
    Quaternion q;
    const real_t trace = m00 + m11 + m22;
    if (trace > 0) {
        const real_t s = std::sqrt(trace + 1.0f) * 2.0f;
        q = {(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, 0.25f * s};
    } else if (m00 > m11 && m00 > m22) {
        const real_t s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
        q = {0.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s};
    } else if (m11 > m22) {
        const real_t s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
        q = {(m01 + m10) / s, 0.25f * s, (m12 + m21) / s, (m02 - m20) / s};
    } else {
        const real_t s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
        q = {(m02 + m20) / s, (m12 + m21) / s, 0.25f * s, (m10 - m01) / s};
    }
    return q;
}

Basis basis_from_quaternion(Quaternion q) {
    const real_t xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
    const real_t xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
    const real_t wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
    Basis result;
    result.rows[0] = {1 - 2 * (yy + zz), 2 * (xy + wz), 2 * (xz - wy)};
    result.rows[1] = {2 * (xy - wz), 1 - 2 * (xx + zz), 2 * (yz + wx)};
    result.rows[2] = {2 * (xz + wy), 2 * (yz - wx), 1 - 2 * (xx + yy)};
    return result;
}

struct BodyNode {
    Node3D* node;
    PhysicsBody3DComponent* component;
};

struct PendingBody {
    PhysicsWorld3D& world;
    Body3DHandle handle;
    ~PendingBody() { if (handle) world.destroy_body(handle); }
};

void collect_body_nodes(Node& node, std::vector<BodyNode>& output) {
    if (auto* spatial = dynamic_cast<Node3D*>(&node)) {
        for (const auto& component : node.components()) {
            auto* body = dynamic_cast<PhysicsBody3DComponent*>(component.get());
            if (body && body->enabled) output.push_back({spatial, body});
        }
    }
    for (const auto& child : node.children()) collect_body_nodes(*child, output);
}

bool is_unit_rotation(const Basis& basis) {
    const Vector3 x = basis.rows[0], y = basis.rows[1], z = basis.rows[2];
    constexpr real_t tolerance = 1.0e-3f;
    return std::isfinite(x.x) && std::isfinite(x.y) && std::isfinite(x.z) &&
        std::isfinite(y.x) && std::isfinite(y.y) && std::isfinite(y.z) &&
        std::isfinite(z.x) && std::isfinite(z.y) && std::isfinite(z.z) &&
        std::fabs(dot(x, x) - 1.0f) <= tolerance &&
        std::fabs(dot(y, y) - 1.0f) <= tolerance &&
        std::fabs(dot(z, z) - 1.0f) <= tolerance &&
        std::fabs(dot(x, y)) <= tolerance && std::fabs(dot(x, z)) <= tolerance &&
        std::fabs(dot(y, z)) <= tolerance &&
        std::fabs(dot(x, cross(y, z)) - 1.0f) <= tolerance;
}

Vector3 inverse_rigid_vector(const Basis& basis, Vector3 vector) {
    return {dot(basis.rows[0], vector), dot(basis.rows[1], vector),
            dot(basis.rows[2], vector)};
}

Vector3 local_position_from_world(const Transform3D& parent, Vector3 world_position) {
    return inverse_rigid_vector(parent.basis, world_position - parent.origin);
}

Basis local_basis_from_world(const Transform3D& parent, const Basis& world_basis) {
    Basis local;
    for (std::size_t axis = 0; axis < 3; ++axis)
        local.rows[axis] = inverse_rigid_vector(parent.basis, world_basis.rows[axis]);
    return local;
}

} // namespace

struct PhysicsScene3D::Impl {
    struct Registration { Body3DHandle body = 0; };
    explicit Impl(Vector3 gravity) : physics_world(gravity) {}
    PhysicsWorld3D physics_world;
    std::unordered_map<uint64_t, Registration> registrations;
};

PhysicsScene3D::PhysicsScene3D(Vector3 gravity) : impl_(std::make_unique<Impl>(gravity)) {}
PhysicsScene3D::~PhysicsScene3D() = default;
PhysicsScene3D::PhysicsScene3D(PhysicsScene3D&&) noexcept = default;
PhysicsScene3D& PhysicsScene3D::operator=(PhysicsScene3D&&) noexcept = default;

PhysicsWorld3D& PhysicsScene3D::world() { return impl_->physics_world; }
const PhysicsWorld3D& PhysicsScene3D::world() const { return impl_->physics_world; }
uint32_t PhysicsScene3D::body_count() const { return impl_->physics_world.body_count(); }

bool PhysicsScene3D::step(SceneTree& scene, real_t delta_seconds, std::string& error,
                          uint32_t max_substeps, real_t fixed_timestep) {
    error.clear();
    if (!impl_ || !scene.root()) { error = "physics scene or SceneTree is empty"; return false; }
    std::vector<BodyNode> active;
    collect_body_nodes(*scene.root(), active);
    std::unordered_set<uint64_t> seen;
    seen.reserve(active.size());
    for (const auto& entry : active) {
        const auto& component = *entry.component;
        const Transform3D parent_transform = entry.node->global_parent_transform();
        if (!is_unit_rotation(parent_transform.basis) ||
            !is_unit_rotation(entry.node->transform.basis)) {
            error = "Bullet rigid bodies require unit-scale, non-sheared Node3D transforms: " + entry.node->name;
            return false;
        }
        if (!seen.insert(component.id()).second) {
            error = "duplicate PhysicsBody3DComponent identity";
            return false;
        }
        auto found = impl_->registrations.find(component.id());
        if (found == impl_->registrations.end()) {
            const Transform3D pose = entry.node->global_transform();
            const Vector3 position = pose.origin;
            Body3DHandle handle = 0;
            switch (component.shape()) {
                case PhysicsBody3DComponent::Shape::Box:
                    handle = impl_->physics_world.create_box(position, component.dimensions(), component.mass()); break;
                case PhysicsBody3DComponent::Shape::Sphere:
                    handle = impl_->physics_world.create_sphere(position, component.dimensions().x, component.mass()); break;
                case PhysicsBody3DComponent::Shape::Capsule:
                    handle = impl_->physics_world.create_capsule(position, component.dimensions().x,
                                                                  component.dimensions().y, component.mass()); break;
            }
            if (!handle) { error = "invalid collider dimensions or mass for node: " + entry.node->name; return false; }
            PendingBody pending{impl_->physics_world, handle};
            if (!impl_->physics_world.set_rotation(handle, quaternion_from_basis(pose.basis))) {
                error = "invalid initial rotation for node: " + entry.node->name;
                return false;
            }
            if (!impl_->physics_world.set_friction(handle, component.friction()) ||
                !impl_->physics_world.set_restitution(handle, component.restitution()) ||
                !impl_->physics_world.set_collision_filter(
                    handle, component.collision_layer(), component.collision_mask())) {
                error = "invalid physics material or collision filter for node: " + entry.node->name;
                return false;
            }
            found = impl_->registrations.emplace(
                component.id(), Impl::Registration{handle}).first;
            pending.handle = 0;
        }
    }

    if (!impl_->physics_world.step(delta_seconds, max_substeps, fixed_timestep)) {
        error = "physics timestep or world state is invalid";
        return false;
    }
    for (const auto& entry : active) {
        const auto found = impl_->registrations.find(entry.component->id());
        if (found == impl_->registrations.end()) continue;
        Vector3 position;
        Quaternion rotation;
        if (!impl_->physics_world.get_position(found->second.body, position) ||
            !impl_->physics_world.get_rotation(found->second.body, rotation)) {
            error = "registered physics body became invalid";
            return false;
        }
        const Transform3D parent_transform = entry.node->global_parent_transform();
        entry.node->transform.origin = local_position_from_world(parent_transform, position);
        entry.node->transform.basis = local_basis_from_world(
            parent_transform, basis_from_quaternion(rotation));
    }

    for (auto it = impl_->registrations.begin(); it != impl_->registrations.end();) {
        if (seen.find(it->first) != seen.end()) { ++it; continue; }
        impl_->physics_world.destroy_body(it->second.body);
        it = impl_->registrations.erase(it);
    }
    return true;
}

} // namespace proteus::physics
