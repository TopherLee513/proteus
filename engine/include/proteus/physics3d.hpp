#pragma once

#include <proteus/types.hpp>

#include <cstdint>
#include <memory>

namespace proteus::physics {

using Body3DHandle = uint64_t;
using Joint3DHandle = uint64_t;

/** One touching manifold point; normal points from body B toward body A.
 * Contacts are snapshots of the latest completed step and are invalidated
 * by the next step or by body creation/destruction.
 */
struct ContactPoint3D {
    Body3DHandle body_a = 0;
    Body3DHandle body_b = 0;
    Vector3 position{};
    Vector3 normal{};
    real_t distance = 0;
    real_t normal_impulse = 0;
};

/** Closest shape hit along a finite ray segment. */
struct RaycastHit3D {
    bool hit = false;
    Body3DHandle body = 0;
    Vector3 position{};
    Vector3 normal{};
    real_t fraction = 1.0f;
};

/** Optional Bullet-backed 3D rigid-body world.
 *
 * Available when the Engine is configured with
 * `PROTEUS_ENGINE_ENABLE_BULLET=ON`. Shapes include boxes, spheres, and capsules; body
 * handles are valid only for the world that created them. Bullet types are
 * intentionally absent from this public interface.
 */
class PhysicsWorld3D final {
public:
    explicit PhysicsWorld3D(Vector3 gravity = {0.0f, -9.8f, 0.0f});
    ~PhysicsWorld3D();
    PhysicsWorld3D(PhysicsWorld3D&&) noexcept;
    PhysicsWorld3D& operator=(PhysicsWorld3D&&) noexcept;
    PhysicsWorld3D(const PhysicsWorld3D&) = delete;
    PhysicsWorld3D& operator=(const PhysicsWorld3D&) = delete;

    bool is_valid() const;
    /** Create a box using positive half extents and mass (zero means static). */
    Body3DHandle create_box(Vector3 position, Vector3 half_extents,
                           real_t mass = 1.0f);
    /** Create a sphere using a positive radius and mass (zero means static). */
    Body3DHandle create_sphere(Vector3 position, real_t radius,
                              real_t mass = 1.0f);
    /** Create a Y-axis capsule with positive radius/height and mass. */
    Body3DHandle create_capsule(Vector3 position, real_t radius,
                                real_t cylinder_height, real_t mass = 1.0f);
    /** Resize a matching primitive in place, preserving body motion and joints. */
    bool resize_box(Body3DHandle body, Vector3 half_extents);
    bool resize_sphere(Body3DHandle body, real_t radius);
    bool resize_capsule(Body3DHandle body, real_t radius, real_t cylinder_height);
    bool destroy_body(Body3DHandle body);
    /** Join two distinct bodies with a free hinge. Pivots and axes are local to
     * each body; both axes must be finite and nonzero. At least one body must
     * be dynamic. The linked pair does not collide with itself.
     */
    Joint3DHandle create_hinge(Body3DHandle body_a, Body3DHandle body_b,
                               Vector3 pivot_a, Vector3 pivot_b,
                               Vector3 axis_a = {0, 0, 1},
                               Vector3 axis_b = {0, 0, 1});
    bool destroy_joint(Joint3DHandle joint);
    uint32_t joint_count() const;
    /** Set/get normalized quaternion orientation in x,y,z,w component order. */
    bool set_rotation(Body3DHandle body, Quaternion rotation);
    bool get_rotation(Body3DHandle body, Quaternion& rotation) const;
    bool set_linear_velocity(Body3DHandle body, Vector3 velocity);
    /** Set/get nonnegative surface friction; Bullet's default is 0.5. */
    bool set_friction(Body3DHandle body, real_t friction);
    bool get_friction(Body3DHandle body, real_t& friction) const;
    /** Set/get normalized bounce coefficient in [0, 1]. */
    bool set_restitution(Body3DHandle body, real_t restitution);
    bool get_restitution(Body3DHandle body, real_t& restitution) const;
    /** Set Bullet collision group and mask (16-bit bitfields); defaults are 1/all. */
    bool set_collision_filter(Body3DHandle body, uint16_t layer, uint16_t mask);
    bool get_angular_velocity(Body3DHandle body, Vector3& velocity) const;
    bool set_angular_velocity(Body3DHandle body, Vector3 velocity);
    /** Teleport a body while updating Bullet interpolation and broadphase state. */
    bool set_position(Body3DHandle body, Vector3 position);
    bool get_position(Body3DHandle body, Vector3& position) const;
    bool get_linear_velocity(Body3DHandle body, Vector3& velocity) const;
    /** Query current contacts from the most recently completed simulation step. */
    uint32_t contact_count() const;
    bool get_contact(uint32_t index, ContactPoint3D& contact) const;
    /** Cast a segment; returns false for invalid endpoints, true for hit or miss. */
    bool raycast(Vector3 start, Vector3 end, RaycastHit3D& result) const;
    /** Advance the simulation by a positive finite timestep. */
    bool step(real_t delta_seconds, uint32_t max_substeps = 1,
              real_t fixed_timestep = 1.0f / 60.0f);
    uint32_t body_count() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace proteus::physics
