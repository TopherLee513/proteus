#pragma once

#include <proteus/types.hpp>

#include <cstdint>
#include <memory>

namespace proteus::physics {

using Body3DHandle = uint64_t;

/** Optional Bullet-backed 3D rigid-body world.
 *
 * Available when the Engine is configured with
 * `PROTEUS_ENGINE_ENABLE_BULLET=ON`. Shapes include boxes and spheres; body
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
    bool destroy_body(Body3DHandle body);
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
    bool get_angular_velocity(Body3DHandle body, Vector3& velocity) const;
    bool set_angular_velocity(Body3DHandle body, Vector3 velocity);
    bool get_position(Body3DHandle body, Vector3& position) const;
    bool get_linear_velocity(Body3DHandle body, Vector3& velocity) const;
    /** Advance the simulation by a positive finite timestep. */
    bool step(real_t delta_seconds, uint32_t max_substeps = 1,
              real_t fixed_timestep = 1.0f / 60.0f);
    uint32_t body_count() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace proteus::physics
