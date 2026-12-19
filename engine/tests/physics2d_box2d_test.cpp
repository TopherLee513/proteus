#include <proteus/physics2d.hpp>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}
}

int main() {
    proteus::physics::PhysicsWorld2D world({0.0f, -9.8f});
    require(world.is_valid(), "valid gravity did not create a world");

    const auto floor = world.create_box({0.0f, -0.5f}, {10.0f, 0.5f}, false);
    const auto body = world.create_box({0.0f, 4.0f}, {0.5f, 0.5f});
    require(floor != 0 && body != 0, "valid static/dynamic boxes were not created");
    require(world.create_box({0.0f, 0.0f}, {0.0f, 1.0f}) == 0,
            "zero half extent was accepted");
    require(world.body_count() == 2, "body count did not match created bodies");

    for (int i = 0; i < 120; ++i)
        require(world.step(1.0f / 60.0f), "fixed step was rejected");

    proteus::Vector2 position{};
    proteus::Vector2 velocity{};
    require(world.get_position(body, position), "body position lookup failed");
    require(world.get_linear_velocity(body, velocity), "body velocity lookup failed");
    require(position.y > 0.25f && position.y < 1.25f,
            "falling body did not settle above the floor");
    require(std::fabs(velocity.y) < 0.2f, "settled body retained excessive vertical speed");
    require(!world.step(std::numeric_limits<float>::quiet_NaN()),
            "non-finite timestep was accepted");
    require(world.destroy_body(body), "body destruction failed");
    require(!world.get_position(body, position), "destroyed handle still resolved");
    require(world.body_count() == 1, "destroyed body remains counted");

    proteus::physics::PhysicsWorld2D invalid_gravity(
        {std::numeric_limits<float>::infinity(), 0.0f});
    require(!invalid_gravity.is_valid(), "non-finite gravity created a valid world");
    return 0;
}
