#include <proteus/scene_physics3d.hpp>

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
    auto root = std::make_unique<proteus::Node>("Root");
    auto body_node = std::make_unique<proteus::Node3D>("FallingBox");
    body_node->transform.origin = {0.0f, 2.0f, 0.0f};
    body_node->transform.basis.rows[0] = {0.0f, 1.0f, 0.0f};
    body_node->transform.basis.rows[1] = {-1.0f, 0.0f, 0.0f};
    body_node->add_component<proteus::physics::PhysicsBody3DComponent>(
        proteus::physics::PhysicsBody3DComponent::Shape::Box,
        proteus::Vector3{0.5f, 0.5f, 0.5f}, 1.0f);
    auto* body_ptr = static_cast<proteus::Node3D*>(root->add_child(std::move(body_node)));
    require(body_ptr != nullptr, "could not add Node3D body to scene");
    proteus::SceneTree scene(std::move(root));
    proteus::physics::PhysicsScene3D physics({0.0f, -9.8f, 0.0f});
    std::string error;
    require(physics.step(scene, 1.0f / 60.0f, error), "initial scene physics step failed");
    require(physics.body_count() == 1, "scene component did not create one physics body");
    require(std::fabs(body_ptr->transform.basis.rows[0].x) < 0.001f &&
            std::fabs(body_ptr->transform.basis.rows[0].y - 1.0f) < 0.001f,
            "initial Node3D rotation did not round-trip through the physics body");
    const float initial_y = body_ptr->transform.origin.y;
    for (int i = 0; i < 30; ++i)
        require(physics.step(scene, 1.0f / 60.0f, error), "scene physics step failed");
    require(body_ptr->transform.origin.y < initial_y - 0.1f,
            "simulated body position was not written to its Node3D");

    auto removed = scene.root()->remove_child(body_ptr);
    require(removed != nullptr, "could not remove physics node from scene");
    require(physics.step(scene, 1.0f / 60.0f, error), "step after removing body failed");
    require(physics.body_count() == 0, "removed scene component left a stale physics body");

    auto nested_root = std::make_unique<proteus::Node3D>("SpatialRoot");
    auto nested_body = std::make_unique<proteus::Node3D>("NestedBody");
    nested_body->add_component<proteus::physics::PhysicsBody3DComponent>();
    nested_root->add_child(std::move(nested_body));
    proteus::SceneTree nested_scene(std::move(nested_root));
    require(!physics.step(nested_scene, 1.0f / 60.0f, error),
            "hierarchical rigid body was accepted without local/world conversion");
    require(error.find("Node3D ancestors") != std::string::npos,
            "hierarchical body error did not explain the current limitation");
    require(physics.body_count() == 0, "rejected hierarchy created a physics body");
    return 0;
}
