#pragma once

#include <proteus/physics3d.hpp>
#include <proteus/scene.hpp>

#include <atomic>
#include <memory>
#include <string>
#include <unordered_map>

namespace proteus::physics {

/** Physics collider configuration attached to a Node3D. Bodies are created by
 * PhysicsScene3D on its next step; no Bullet types or node pointers are stored
 * in the component. Box dimensions are half extents, sphere uses dimensions.x
 * as radius, and capsule uses x as radius and y as cylinder height.
 */
class PhysicsBody3DComponent final : public Component {
public:
    enum class Shape { Box, Sphere, Capsule };

    explicit PhysicsBody3DComponent(Shape shape = Shape::Box,
                                    Vector3 dimensions = {0.5f, 0.5f, 0.5f},
                                    real_t mass = 1.0f, real_t friction = 0.5f,
                                    real_t restitution = 0.0f,
                                    uint16_t collision_layer = 1,
                                    uint16_t collision_mask = 0xffff);
    PhysicsBody3DComponent(const PhysicsBody3DComponent&) = delete;
    PhysicsBody3DComponent& operator=(const PhysicsBody3DComponent&) = delete;

    /** Stable process-local identity used by PhysicsScene3D registrations. */
    uint64_t id() const { return id_; }
    /** Collider primitive selected at construction. */
    Shape shape() const { return shape_; }
    /** Shape dimensions using the documented per-shape convention. */
    Vector3 dimensions() const { return dimensions_; }
    /** Rigid body mass; zero means static. */
    real_t mass() const { return mass_; }
    real_t friction() const { return friction_; }
    real_t restitution() const { return restitution_; }
    uint16_t collision_layer() const { return collision_layer_; }
    uint16_t collision_mask() const { return collision_mask_; }

private:
    static std::atomic<uint64_t> next_id_;
    uint64_t id_;
    Shape shape_;
    Vector3 dimensions_;
    real_t mass_;
    real_t friction_;
    real_t restitution_;
    uint16_t collision_layer_;
    uint16_t collision_mask_;
};

/** Hinge constraint attached to body A and linked to body B by stable scene
 * UUID. Pivots and axes are expressed in each body's local space. The runtime
 * resolves the references when PhysicsScene3D first steps the scene.
 */
class PhysicsHingeJoint3DComponent final : public Component {
public:
    explicit PhysicsHingeJoint3DComponent(std::string body_b_editor_id,
        Vector3 pivot_a = {}, Vector3 pivot_b = {},
        Vector3 axis_a = {0, 0, 1}, Vector3 axis_b = {0, 0, 1});
    PhysicsHingeJoint3DComponent(const PhysicsHingeJoint3DComponent&) = delete;
    PhysicsHingeJoint3DComponent& operator=(const PhysicsHingeJoint3DComponent&) = delete;

    uint64_t id() const { return id_; }
    const std::string& body_b_editor_id() const { return body_b_editor_id_; }
    Vector3 pivot_a() const { return pivot_a_; }
    Vector3 pivot_b() const { return pivot_b_; }
    Vector3 axis_a() const { return axis_a_; }
    Vector3 axis_b() const { return axis_b_; }

private:
    static std::atomic<uint64_t> next_id_;
    uint64_t id_;
    std::string body_b_editor_id_;
    Vector3 pivot_a_;
    Vector3 pivot_b_;
    Vector3 axis_a_;
    Vector3 axis_b_;
};

/** Drives Bullet bodies and UUID-referenced hinge components in a SceneTree,
 * then writes simulated world poses back to Node3D nodes. Positive orthogonal
 * non-uniform ancestor scale is supported when the composed body basis remains
 * orthogonal; transforms that introduce shear are rejected. Body-local box
 * scale may be non-uniform under the same rule. Call step after game logic each
 * frame. Removed or disabled bodies/joints are retired on the next successful
 * step.
 */
class PhysicsScene3D final {
public:
    /** Create a Bullet-backed scene physics driver with world gravity. */
    explicit PhysicsScene3D(Vector3 gravity = {0.0f, -9.8f, 0.0f});
    ~PhysicsScene3D();
    PhysicsScene3D(PhysicsScene3D&&) noexcept;
    PhysicsScene3D& operator=(PhysicsScene3D&&) noexcept;
    PhysicsScene3D(const PhysicsScene3D&) = delete;
    PhysicsScene3D& operator=(const PhysicsScene3D&) = delete;

    /** Discover components, step the world, synchronize Node3D poses. */
    /** Discover, simulate, and synchronize active bodies; reports validation
     * failures in `error` and returns false without claiming a successful step.
     */
    bool step(SceneTree& scene, real_t delta_seconds,
              std::string& error, uint32_t max_substeps = 1,
              real_t fixed_timestep = 1.0f / 60.0f);
    /** Access the underlying world for velocity, raycast, and contact queries. */
    PhysicsWorld3D& world();
    const PhysicsWorld3D& world() const;
    uint32_t body_count() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace proteus::physics
