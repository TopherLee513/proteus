#include <proteus/scene_physics2d.hpp>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
}

int main() {
    auto root = std::make_unique<proteus::Node2D>("World");
    root->position = {10.0f, 0.0f};
    root->rotation = 1.57079632679f;
    auto body = std::make_unique<proteus::Node2D>("RotatedBox");
    body->position = {2.0f, 0.0f};
    body->rotation = 0.25f;
    body->add_component<proteus::physics::PhysicsBody2DComponent>(
        proteus::Vector2{0.5f, 0.5f}, true, 1.0f);
    auto* body_ptr = static_cast<proteus::Node2D*>(root->add_child(std::move(body)));
    proteus::SceneTree scene(std::move(root));
    proteus::physics::PhysicsScene2D physics;
    std::string error;
    const auto initial = body_ptr->global_transform();
    require(std::fabs(initial.origin.x - 10.0f) < 0.001f &&
            std::fabs(initial.origin.y - 2.0f) < 0.001f,
            "nested Node2D transform was not composed correctly");
    require(physics.step(scene, 1.0f / 60.0f, error),
            "rotated nested 2D body was rejected");
    require(physics.body_count() == 1, "2D scene body was not registered");
    for (int i = 0; i < 30; ++i)
        require(physics.step(scene, 1.0f / 60.0f, error),
                "Box2D scene step failed");
    const auto after = body_ptr->global_transform();
    require(after.origin.y < initial.origin.y - 0.1f &&
            std::fabs(body_ptr->rotation - 0.25f) < 0.01f,
            "Box2D pose was not synchronized to nested Node2D coordinates");

    auto removed = scene.root()->remove_child(body_ptr);
    require(removed && physics.step(scene, 1.0f / 60.0f, error) &&
            physics.body_count() == 0,
            "removed Node2D left a stale Box2D body");

    auto scaled_root = std::make_unique<proteus::Node2D>("ScaledWorld");
    scaled_root->scale = {2.0f, 1.0f};
    auto scaled_body = std::make_unique<proteus::Node2D>("UnsupportedScale");
    scaled_body->add_component<proteus::physics::PhysicsBody2DComponent>();
    scaled_root->add_child(std::move(scaled_body));
    proteus::SceneTree scaled_scene(std::move(scaled_root));
    proteus::physics::PhysicsScene2D scaled_physics;
    require(!scaled_physics.step(scaled_scene, 1.0f / 60.0f, error) &&
            error.find("unit-scale") != std::string::npos &&
            scaled_physics.body_count() == 0,
            "unsupported 2D scale was not reported before body creation");
    return 0;
}
