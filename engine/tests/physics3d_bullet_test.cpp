#include <proteus/physics3d.hpp>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
void require(bool condition, const char* message) {
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
}

int main() {
    proteus::physics::PhysicsWorld3D world({0.0f, -9.8f, 0.0f});
    require(world.is_valid(), "finite gravity did not create world");
    const auto floor = world.create_box({0.0f, -0.5f, 0.0f}, {10.0f, 0.5f, 10.0f}, 0.0f);
    const auto body = world.create_box({0.0f, 4.0f, 0.0f}, {0.5f, 0.5f, 0.5f});
    require(floor != 0 && body != 0, "valid static and dynamic boxes were not created");
    require(world.create_box({}, {1.0f, 0.0f, 1.0f}) == 0,
            "zero half extent was accepted");
    require(world.body_count() == 2, "body count did not match created bodies");
    for (int i = 0; i < 120; ++i)
        require(world.step(1.0f / 60.0f), "fixed timestep was rejected");
    proteus::Vector3 position{};
    proteus::Vector3 velocity{};
    require(world.get_position(body, position), "body position lookup failed");
    require(world.get_linear_velocity(body, velocity), "body velocity lookup failed");
    require(position.y > 0.2f && position.y < 1.3f,
            "falling body did not settle above floor");
    require(std::fabs(velocity.y) < 0.3f, "settled body retained excessive speed");
    require(!world.step(std::numeric_limits<float>::infinity()),
            "non-finite timestep was accepted");
    require(world.destroy_body(body), "body destruction failed");
    require(!world.get_position(body, position), "destroyed handle still resolved");
    require(world.body_count() == 1, "destroyed body remains counted");
    return 0;
}
