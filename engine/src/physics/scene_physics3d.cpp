#include <proteus/scene_physics3d.hpp>

#include <cmath>
#include <unordered_set>
#include <utility>
#include <vector>

namespace proteus::physics {

std::atomic<uint64_t> PhysicsBody3DComponent::next_id_{1};
std::atomic<uint64_t> PhysicsHingeJoint3DComponent::next_id_{1};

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

PhysicsHingeJoint3DComponent::PhysicsHingeJoint3DComponent(
    std::string body_b_editor_id, Vector3 pivot_a, Vector3 pivot_b,
    Vector3 axis_a, Vector3 axis_b)
    : id_(next_id_.fetch_add(1, std::memory_order_relaxed)),
      body_b_editor_id_(std::move(body_b_editor_id)), pivot_a_(pivot_a),
      pivot_b_(pivot_b), axis_a_(axis_a), axis_b_(axis_b) {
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

struct JointNode {
    Node3D* owner;
    PhysicsBody3DComponent* body_a;
    PhysicsHingeJoint3DComponent* component;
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

void collect_joint_nodes(Node& node, std::vector<JointNode>& output) {
    if (auto* spatial = dynamic_cast<Node3D*>(&node)) {
        auto* joint = node.get_component<PhysicsHingeJoint3DComponent>();
        if (joint && joint->enabled)
            output.push_back({spatial, node.get_component<PhysicsBody3DComponent>(), joint});
    }
    for (const auto& child : node.children()) collect_joint_nodes(*child, output);
}

bool extract_uniform_basis(const Basis& basis, Basis& rotation, real_t& scale) {
    const real_t sx = std::sqrt(dot(basis.rows[0], basis.rows[0]));
    const real_t sy = std::sqrt(dot(basis.rows[1], basis.rows[1]));
    const real_t sz = std::sqrt(dot(basis.rows[2], basis.rows[2]));
    constexpr real_t tolerance = 1.0e-3f;
    if (!std::isfinite(sx) || !std::isfinite(sy) || !std::isfinite(sz) ||
        sx <= tolerance || sy <= tolerance || sz <= tolerance) return false;
    scale = (sx + sy + sz) / 3.0f;
    if (std::fabs(sx - scale) > tolerance * scale ||
        std::fabs(sy - scale) > tolerance * scale ||
        std::fabs(sz - scale) > tolerance * scale) return false;
    rotation.rows[0] = basis.rows[0] * (1.0f / sx);
    rotation.rows[1] = basis.rows[1] * (1.0f / sy);
    rotation.rows[2] = basis.rows[2] * (1.0f / sz);
    return std::fabs(dot(rotation.rows[0], rotation.rows[1])) <= tolerance &&
        std::fabs(dot(rotation.rows[0], rotation.rows[2])) <= tolerance &&
        std::fabs(dot(rotation.rows[1], rotation.rows[2])) <= tolerance &&
        std::fabs(dot(rotation.rows[0], cross(rotation.rows[1], rotation.rows[2])) - 1.0f) <= tolerance;
}

bool extract_orthogonal_basis(const Basis& basis, Basis& rotation, Vector3& scale) {
    constexpr real_t tolerance = 1.0e-3f;
    const real_t sx = std::sqrt(dot(basis.rows[0], basis.rows[0]));
    const real_t sy = std::sqrt(dot(basis.rows[1], basis.rows[1]));
    const real_t sz = std::sqrt(dot(basis.rows[2], basis.rows[2]));
    if (!std::isfinite(sx) || !std::isfinite(sy) || !std::isfinite(sz) ||
        sx <= tolerance || sy <= tolerance || sz <= tolerance) return false;
    scale = {sx, sy, sz};
    rotation.rows[0] = basis.rows[0] * (1.0f / sx);
    rotation.rows[1] = basis.rows[1] * (1.0f / sy);
    rotation.rows[2] = basis.rows[2] * (1.0f / sz);
    return std::fabs(dot(rotation.rows[0], rotation.rows[1])) <= tolerance &&
        std::fabs(dot(rotation.rows[0], rotation.rows[2])) <= tolerance &&
        std::fabs(dot(rotation.rows[1], rotation.rows[2])) <= tolerance &&
        std::fabs(dot(rotation.rows[0], cross(rotation.rows[1], rotation.rows[2])) - 1.0f) <= tolerance;
}

Vector3 inverse_rigid_vector(const Basis& basis, Vector3 vector) {
    return {dot(basis.rows[0], vector), dot(basis.rows[1], vector),
            dot(basis.rows[2], vector)};
}

Vector3 local_position_from_world(const Basis& parent_rotation, real_t parent_scale,
                                  Vector3 parent_origin, Vector3 world_position) {
    return inverse_rigid_vector(parent_rotation, world_position - parent_origin) *
           (1.0f / parent_scale);
}

Basis local_basis_from_world(const Basis& parent_rotation, const Basis& world_rotation,
                             Vector3 local_scale) {
    Basis local;
    for (std::size_t axis = 0; axis < 3; ++axis)
        local.rows[axis] = inverse_rigid_vector(parent_rotation,
                                                world_rotation.rows[axis]) *
            (axis == 0 ? local_scale.x : (axis == 1 ? local_scale.y : local_scale.z));
    return local;
}

} // namespace

struct PhysicsScene3D::Impl {
    struct Registration {
        Body3DHandle body = 0;
        PhysicsBody3DComponent::Shape shape = PhysicsBody3DComponent::Shape::Box;
        Vector3 dimensions{};
    };
    struct JointRegistration {
        Joint3DHandle joint = 0;
        uint64_t body_a = 0;
        uint64_t body_b = 0;
    };
    explicit Impl(Vector3 gravity) : physics_world(gravity) {}
    PhysicsWorld3D physics_world;
    std::unordered_map<uint64_t, Registration> registrations;
    std::unordered_map<uint64_t, JointRegistration> joint_registrations;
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
        Basis parent_rotation, local_rotation;
        real_t parent_scale = 1.0f;
        Vector3 local_scale;
        if (!extract_uniform_basis(parent_transform.basis, parent_rotation, parent_scale) ||
            !extract_orthogonal_basis(entry.node->transform.basis, local_rotation, local_scale)) {
            error = "Bullet rigid bodies require a uniformly scaled parent and a positive, non-sheared local Node3D transform: " + entry.node->name;
            return false;
        }
        if (!seen.insert(component.id()).second) {
            error = "duplicate PhysicsBody3DComponent identity";
            return false;
        }
        const Transform3D pose = entry.node->global_transform();
        Basis world_rotation;
        Vector3 world_scale;
        if (!extract_orthogonal_basis(pose.basis, world_rotation, world_scale)) {
            error = "Bullet rigid body world transform is degenerate or sheared: " + entry.node->name;
            return false;
        }
        Vector3 collider_dimensions{};
        switch (component.shape()) {
            case PhysicsBody3DComponent::Shape::Box:
                collider_dimensions = {component.dimensions().x * world_scale.x,
                    component.dimensions().y * world_scale.y,
                    component.dimensions().z * world_scale.z};
                break;
            case PhysicsBody3DComponent::Shape::Sphere:
                if (std::fabs(world_scale.x - world_scale.y) > 1.0e-3f ||
                    std::fabs(world_scale.x - world_scale.z) > 1.0e-3f) {
                    error = "Bullet sphere colliders require uniform scale: " + entry.node->name;
                    return false;
                }
                collider_dimensions = {component.dimensions().x * world_scale.x, 0, 0};
                break;
            case PhysicsBody3DComponent::Shape::Capsule:
                if (std::fabs(world_scale.x - world_scale.z) > 1.0e-3f) {
                    error = "Bullet capsule colliders require equal radial scale: " + entry.node->name;
                    return false;
                }
                collider_dimensions = {component.dimensions().x * world_scale.x,
                    component.dimensions().y * world_scale.y, 0};
                break;
        }
        auto found = impl_->registrations.find(component.id());
        if (found == impl_->registrations.end()) {
            const Vector3 position = pose.origin;
            Body3DHandle handle = 0;
            switch (component.shape()) {
                case PhysicsBody3DComponent::Shape::Box:
                    handle = impl_->physics_world.create_box(position,
                        collider_dimensions, component.mass()); break;
                case PhysicsBody3DComponent::Shape::Sphere:
                    handle = impl_->physics_world.create_sphere(position,
                        collider_dimensions.x, component.mass()); break;
                case PhysicsBody3DComponent::Shape::Capsule:
                    handle = impl_->physics_world.create_capsule(position,
                        collider_dimensions.x, collider_dimensions.y, component.mass()); break;
            }
            if (!handle) { error = "invalid collider dimensions or mass for node: " + entry.node->name; return false; }
            PendingBody pending{impl_->physics_world, handle};
            if (!impl_->physics_world.set_rotation(handle, quaternion_from_basis(world_rotation))) {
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
                component.id(), Impl::Registration{handle, component.shape(),
                    collider_dimensions}).first;
            pending.handle = 0;
        } else if (found->second.dimensions.x != collider_dimensions.x ||
                   found->second.dimensions.y != collider_dimensions.y ||
                   found->second.dimensions.z != collider_dimensions.z) {
            bool resized = false;
            switch (found->second.shape) {
                case PhysicsBody3DComponent::Shape::Box:
                    resized = impl_->physics_world.resize_box(found->second.body,
                                                               collider_dimensions); break;
                case PhysicsBody3DComponent::Shape::Sphere:
                    resized = impl_->physics_world.resize_sphere(found->second.body,
                                                                  collider_dimensions.x); break;
                case PhysicsBody3DComponent::Shape::Capsule:
                    resized = impl_->physics_world.resize_capsule(found->second.body,
                        collider_dimensions.x, collider_dimensions.y); break;
            }
            if (!resized) {
                error = "failed to resize collider for node: " + entry.node->name;
                return false;
            }
            found->second.dimensions = collider_dimensions;
        }
    }

    std::vector<JointNode> active_joints;
    collect_joint_nodes(*scene.root(), active_joints);
    std::unordered_set<uint64_t> seen_joints;
    seen_joints.reserve(active_joints.size());
    std::unordered_map<uint64_t, Body3DHandle> body_handles;
    body_handles.reserve(seen.size());
    for (const auto& entry : active) {
        const auto registration = impl_->registrations.find(entry.component->id());
        if (registration != impl_->registrations.end())
            body_handles.emplace(entry.component->id(), registration->second.body);
    }

    for (const auto& entry : active_joints) {
        if (!entry.body_a) {
            error = "hinge joint owner requires an enabled PhysicsBody3DComponent: " +
                    entry.owner->name;
            return false;
        }
        // A disabled owner or target is a normal scene-editing operation. Do
        // not mark this joint seen; the stale registration is retired below.
        if (!entry.body_a->enabled) {
            if (impl_->joint_registrations.find(entry.component->id()) ==
                impl_->joint_registrations.end()) continue;
            continue;
        }
        const Node* target = scene.root()->find_by_editor_id(
            entry.component->body_b_editor_id());
        const auto* target_body = target
            ? target->get_component<PhysicsBody3DComponent>() : nullptr;
        if (!target || !target_body) {
            if (impl_->joint_registrations.find(entry.component->id()) !=
                impl_->joint_registrations.end()) continue;
            error = "hinge joint target must be an enabled Node3D physics body: " +
                    entry.component->body_b_editor_id();
            return false;
        }
        if (!target_body->enabled) continue;
        if (target_body->id() == entry.body_a->id()) {
            error = "hinge joint target must be a different enabled Node3D physics body: " +
                    entry.component->body_b_editor_id();
            return false;
        }
        const auto body_a_handle = body_handles.find(entry.body_a->id());
        const auto body_b_handle = body_handles.find(target_body->id());
        if (body_a_handle == body_handles.end() || body_b_handle == body_handles.end()) {
            error = "hinge joint references a body that was not registered";
            return false;
        }
        if (!seen_joints.insert(entry.component->id()).second) {
            error = "duplicate PhysicsHingeJoint3DComponent identity";
            return false;
        }
        auto found = impl_->joint_registrations.find(entry.component->id());
        if (found != impl_->joint_registrations.end()) continue;
        const auto& component = *entry.component;
        const Joint3DHandle handle = impl_->physics_world.create_hinge(
            body_a_handle->second, body_b_handle->second,
            component.pivot_a(), component.pivot_b(),
            component.axis_a(), component.axis_b());
        if (!handle) {
            error = "invalid hinge anchors or axes on node: " + entry.owner->name;
            return false;
        }
        impl_->joint_registrations.emplace(component.id(),
            Impl::JointRegistration{handle, entry.body_a->id(), target_body->id()});
    }

    for (auto it = impl_->joint_registrations.begin();
         it != impl_->joint_registrations.end();) {
        if (seen_joints.find(it->first) != seen_joints.end()) { ++it; continue; }
        impl_->physics_world.destroy_joint(it->second.joint);
        it = impl_->joint_registrations.erase(it);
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
        Basis parent_rotation, local_rotation;
        real_t parent_scale = 1.0f;
        Vector3 local_scale;
        if (!extract_uniform_basis(parent_transform.basis, parent_rotation, parent_scale) ||
            !extract_orthogonal_basis(entry.node->transform.basis, local_rotation, local_scale)) {
            error = "Bullet rigid body transform changed to an unsupported parent scale or shear: " + entry.node->name;
            return false;
        }
        entry.node->transform.origin = local_position_from_world(
            parent_rotation, parent_scale, parent_transform.origin, position);
        const Basis world_rotation = basis_from_quaternion(rotation);
        entry.node->transform.basis = local_basis_from_world(
            parent_rotation, world_rotation, local_scale);
    }

    for (auto it = impl_->registrations.begin(); it != impl_->registrations.end();) {
        if (seen.find(it->first) != seen.end()) { ++it; continue; }
        for (auto joint = impl_->joint_registrations.begin();
             joint != impl_->joint_registrations.end();) {
            if (joint->second.body_a != it->first && joint->second.body_b != it->first) {
                ++joint;
                continue;
            }
            impl_->physics_world.destroy_joint(joint->second.joint);
            joint = impl_->joint_registrations.erase(joint);
        }
        impl_->physics_world.destroy_body(it->second.body);
        it = impl_->registrations.erase(it);
    }
    return true;
}

} // namespace proteus::physics
