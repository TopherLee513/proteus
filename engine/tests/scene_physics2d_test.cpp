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

    auto resize_root = std::make_unique<proteus::Node2D>("ResizeWorld");
    auto resize_floor = std::make_unique<proteus::Node2D>("ResizeFloor");
    resize_floor->position = {0, -1.0f};
    resize_floor->add_component<proteus::physics::PhysicsBody2DComponent>(
        proteus::Vector2{5, 0.5f}, false);
    resize_root->add_child(std::move(resize_floor));
    auto resize_body = std::make_unique<proteus::Node2D>("ResizeBody");
    resize_body->add_component<proteus::physics::PhysicsBody2DComponent>(
        proteus::Vector2{0.25f, 0.25f}, true);
    auto* resize_body_ptr = resize_body.get();
    resize_root->add_child(std::move(resize_body));
    proteus::SceneTree resize_scene(std::move(resize_root));
    proteus::physics::PhysicsScene2D resize_physics;
    require(resize_physics.step(resize_scene, 1.0f / 60.0f, error) &&
            resize_physics.world().contact_count() == 0,
            "initial 2D scene collider unexpectedly overlapped the floor");
    resize_body_ptr->scale = {1, 3};
    require(resize_physics.step(resize_scene, 1.0f / 60.0f, error) &&
            resize_physics.world().contact_count() > 0,
            "Node2D scale edit did not resize the registered Box2D fixture");

    auto scaled_root = std::make_unique<proteus::Node2D>("ScaledWorld");
    scaled_root->scale = {2.0f, 1.0f};
    auto floor = std::make_unique<proteus::Node2D>("Floor");
    floor->position = {0.0f, -0.5f};
    floor->add_component<proteus::physics::PhysicsBody2DComponent>(
        proteus::Vector2{5.0f, 0.5f}, false);
    scaled_root->add_child(std::move(floor));
    auto scaled_body = std::make_unique<proteus::Node2D>("ScaledBox");
    scaled_body->position = {5.625f, 0.25f};
    scaled_body->scale = {1.5f, 2.0f};
    scaled_body->add_component<proteus::physics::PhysicsBody2DComponent>(
        proteus::Vector2{0.5f, 0.5f}, true);
    auto* scaled_body_ptr = static_cast<proteus::Node2D*>(
        scaled_root->add_child(std::move(scaled_body)));
    proteus::SceneTree scaled_scene(std::move(scaled_root));
    proteus::physics::PhysicsScene2D scaled_physics;
    require(scaled_physics.step(scaled_scene, 1.0f / 60.0f, error),
            "positive nonuniform 2D scale was rejected");
    require(scaled_physics.body_count() == 2 &&
            scaled_physics.world().contact_count() > 0,
            "scaled Box2D collider did not contact the floor");
    require(std::fabs(scaled_body_ptr->scale.x - 1.5f) < 0.001f &&
            std::fabs(scaled_body_ptr->scale.y - 2.0f) < 0.001f,
            "physics synchronization changed authored Node2D scale");

    auto shear_root = std::make_unique<proteus::Node2D>("ShearWorld");
    shear_root->scale = {2.0f, 1.0f};
    auto sheared_body = std::make_unique<proteus::Node2D>("ShearedBox");
    sheared_body->rotation = 0.5f;
    sheared_body->add_component<proteus::physics::PhysicsBody2DComponent>();
    shear_root->add_child(std::move(sheared_body));
    proteus::SceneTree shear_scene(std::move(shear_root));
    proteus::physics::PhysicsScene2D shear_physics;
    require(!shear_physics.step(shear_scene, 1.0f / 60.0f, error) &&
            error.find("orthogonal") != std::string::npos &&
            shear_physics.body_count() == 0,
            "sheared 2D transform was not rejected before body creation");
    return 0;
}
