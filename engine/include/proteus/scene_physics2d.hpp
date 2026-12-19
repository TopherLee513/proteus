#pragma once

#include <proteus/physics2d.hpp>
#include <proteus/scene.hpp>

#include <atomic>
#include <memory>
#include <string>
#include <unordered_map>

namespace proteus::physics {

/** Box2D box collider attached to a Node2D. The component stores configuration
 * only; PhysicsScene2D owns the Box2D body and maps it by stable component ID.
 */
class PhysicsBody2DComponent final : public Component {
public:
    explicit PhysicsBody2DComponent(Vector2 half_extents = {0.5f, 0.5f},
                                    bool dynamic_body = true,
                                    real_t density = 1.0f);
    PhysicsBody2DComponent(const PhysicsBody2DComponent&) = delete;
    PhysicsBody2DComponent& operator=(const PhysicsBody2DComponent&) = delete;

    uint64_t id() const { return id_; }
    Vector2 half_extents() const { return half_extents_; }
    bool dynamic_body() const { return dynamic_body_; }
    real_t density() const { return density_; }

private:
    static std::atomic<uint64_t> next_id_;
    uint64_t id_;
    Vector2 half_extents_;
    bool dynamic_body_;
    real_t density_;
};

/** Synchronizes Box2D boxes with Node2D positions and rotations. Positive
 * non-uniform scale is supported when the composed axes remain orthogonal;
 * scale edits resize fixtures on the next step. Degenerate, mirrored, and
 * sheared transforms make step return false. Removed or disabled components
 * are retired on the next successful step.
 */
class PhysicsScene2D final {
public:
    explicit PhysicsScene2D(Vector2 gravity = {0.0f, -9.8f});
    ~PhysicsScene2D();
    PhysicsScene2D(PhysicsScene2D&&) noexcept;
    PhysicsScene2D& operator=(PhysicsScene2D&&) noexcept;
    PhysicsScene2D(const PhysicsScene2D&) = delete;
    PhysicsScene2D& operator=(const PhysicsScene2D&) = delete;

    bool step(SceneTree& scene, real_t delta_seconds, std::string& error,
              uint32_t velocity_iterations = 8, uint32_t position_iterations = 3);
    PhysicsWorld2D& world();
    const PhysicsWorld2D& world() const;
    uint32_t body_count() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace proteus::physics
