#pragma once

#include <proteus/types.hpp>

#include <cstdint>
#include <memory>

namespace proteus::physics {

using Body2DHandle = uint64_t;

/** Optional Box2D-backed 2D rigid-body world.
 *
 * This API is available when the Engine is configured with
 * `PROTEUS_ENGINE_ENABLE_BOX2D=ON`. Body handles belong to one world and are
 * invalid after destruction of that world. The public header does not expose
 * Box2D types.
 */
class PhysicsWorld2D final {
public:
    explicit PhysicsWorld2D(Vector2 gravity = {0.0f, -9.8f});
    ~PhysicsWorld2D();
    PhysicsWorld2D(PhysicsWorld2D&&) noexcept;
    PhysicsWorld2D& operator=(PhysicsWorld2D&&) noexcept;
    PhysicsWorld2D(const PhysicsWorld2D&) = delete;
    PhysicsWorld2D& operator=(const PhysicsWorld2D&) = delete;

    bool is_valid() const;
    /** Create a box. `half_extents` and density must be positive; rotation is radians.
     * Returns zero when arguments are invalid or the handle space is exhausted.
     */
    Body2DHandle create_box(Vector2 position, Vector2 half_extents,
                            bool dynamic_body = true, real_t density = 1.0f,
                            real_t rotation = 0.0f);
    /** Resize an existing box fixture without replacing its body or velocity. */
    bool resize_box(Body2DHandle body, Vector2 half_extents);
    bool destroy_body(Body2DHandle body);
    bool set_linear_velocity(Body2DHandle body, Vector2 velocity);
    bool get_position(Body2DHandle body, Vector2& position) const;
    bool get_rotation(Body2DHandle body, real_t& rotation) const;
    bool get_linear_velocity(Body2DHandle body, Vector2& velocity) const;

    /** Advance simulation by a positive finite timestep. */
    bool step(real_t delta_seconds, uint32_t velocity_iterations = 8,
              uint32_t position_iterations = 3);
    uint32_t body_count() const;
    /** Number of touching contacts from the most recently completed step. */
    uint32_t contact_count() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace proteus::physics
