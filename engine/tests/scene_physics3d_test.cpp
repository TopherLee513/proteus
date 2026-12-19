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
    nested_root->transform.origin = {10.0f, 0.0f, 0.0f};
    nested_root->transform.basis.rows[0] = {0.0f, 1.0f, 0.0f};
    nested_root->transform.basis.rows[1] = {-1.0f, 0.0f, 0.0f};
    auto nested_body = std::make_unique<proteus::Node3D>("NestedBody");
    nested_body->transform.origin = {2.0f, 0.0f, 0.0f};
    nested_body->add_component<proteus::physics::PhysicsBody3DComponent>();
    auto* nested_body_ptr = static_cast<proteus::Node3D*>(
        nested_root->add_child(std::move(nested_body)));
    proteus::SceneTree nested_scene(std::move(nested_root));
    const auto nested_world_before = nested_body_ptr->global_transform();
    require(std::fabs(nested_world_before.origin.x - 10.0f) < 0.001f &&
            std::fabs(nested_world_before.origin.y - 2.0f) < 0.001f,
            "nested body initial world position was not composed correctly");
    require(physics.step(nested_scene, 1.0f / 60.0f, error),
            "nested rigid body under a rigid transform was rejected");
    for (int i = 0; i < 30; ++i)
        require(physics.step(nested_scene, 1.0f / 60.0f, error),
                "nested rigid body physics step failed");
    const auto nested_world_after = nested_body_ptr->global_transform();
    require(std::fabs(nested_world_after.origin.x - 10.0f) < 0.001f &&
            nested_world_after.origin.y < nested_world_before.origin.y - 0.1f &&
            nested_body_ptr->transform.origin.x < 2.0f,
            "nested body world pose did not synchronize back into parent-local coordinates");

    auto scaled_root = std::make_unique<proteus::Node3D>("ScaledRoot");
    scaled_root->transform.basis.rows[0] = {2.0f, 0.0f, 0.0f};
    scaled_root->transform.basis.rows[1] = {0.0f, 2.0f, 0.0f};
    scaled_root->transform.basis.rows[2] = {0.0f, 0.0f, 2.0f};
    auto scaled_body = std::make_unique<proteus::Node3D>("ScaledBody");
    scaled_body->transform.basis.rows[0] = {3.0f, 0.0f, 0.0f};
    scaled_body->transform.basis.rows[1] = {0.0f, 3.0f, 0.0f};
    scaled_body->transform.basis.rows[2] = {0.0f, 0.0f, 3.0f};
    scaled_body->transform.origin = {0.0f, 0.4f, 0.0f};
    scaled_body->add_component<proteus::physics::PhysicsBody3DComponent>();
    auto* scaled_body_ptr = static_cast<proteus::Node3D*>(
        scaled_root->add_child(std::move(scaled_body)));
    auto scaled_floor = std::make_unique<proteus::Node3D>("ScaledFloor");
    scaled_floor->transform.origin = {0.0f, -1.5f, 0.0f};
    scaled_floor->add_component<proteus::physics::PhysicsBody3DComponent>(
        proteus::physics::PhysicsBody3DComponent::Shape::Box,
        proteus::Vector3{0.5f, 0.5f, 0.5f}, 0.0f);
    scaled_root->add_child(std::move(scaled_floor));
    proteus::SceneTree scaled_scene(std::move(scaled_root));
    proteus::physics::PhysicsScene3D scaled_physics({0, 0, 0});
    require(scaled_physics.step(scaled_scene, 1.0f / 60.0f, error),
            "uniformly scaled rigid body hierarchy was rejected");
    require(scaled_physics.body_count() == 2,
            "uniformly scaled bodies were not registered");
    require(std::fabs(std::sqrt(proteus::dot(scaled_body_ptr->transform.basis.rows[0],
                                             scaled_body_ptr->transform.basis.rows[0])) - 3.0f) < 0.001f,
            "uniform local scale was not preserved during synchronization");
    require(scaled_physics.world().contact_count() > 0,
            "cumulative uniform scale was not applied to collider geometry");

    auto nonuniform_root = std::make_unique<proteus::Node3D>("NonuniformRoot");
    nonuniform_root->transform.basis.rows[0] = {2.0f, 0.0f, 0.0f};
    auto nonuniform_body = std::make_unique<proteus::Node3D>("NonuniformBody");
    nonuniform_body->add_component<proteus::physics::PhysicsBody3DComponent>();
    nonuniform_root->add_child(std::move(nonuniform_body));
    proteus::SceneTree nonuniform_scene(std::move(nonuniform_root));
    proteus::physics::PhysicsScene3D nonuniform_physics;
    require(!nonuniform_physics.step(nonuniform_scene, 1.0f / 60.0f, error) &&
            error.find("uniform-scale") != std::string::npos &&
            nonuniform_physics.body_count() == 0,
            "non-uniform body scale was silently accepted");

    const auto filtered_contact_count = [&](uint16_t layer_a, uint16_t mask_a,
                                            uint16_t layer_b, uint16_t mask_b) {
        auto filter_root = std::make_unique<proteus::Node>("FilterRoot");
        auto static_node = std::make_unique<proteus::Node3D>("StaticBody");
        static_node->add_component<proteus::physics::PhysicsBody3DComponent>(
            proteus::physics::PhysicsBody3DComponent::Shape::Box,
            proteus::Vector3{1, 1, 1}, 0, 0.5f, 0.0f, layer_a, mask_a);
        filter_root->add_child(std::move(static_node));
        auto dynamic_node = std::make_unique<proteus::Node3D>("DynamicBody");
        dynamic_node->add_component<proteus::physics::PhysicsBody3DComponent>(
            proteus::physics::PhysicsBody3DComponent::Shape::Box,
            proteus::Vector3{0.5f, 0.5f, 0.5f}, 1, 0.5f, 0.0f, layer_b, mask_b);
        filter_root->add_child(std::move(dynamic_node));
        proteus::SceneTree filter_scene(std::move(filter_root));
        proteus::physics::PhysicsScene3D filter_physics({0, 0, 0});
        std::string filter_error;
        require(filter_physics.step(filter_scene, 1.0f / 60.0f, filter_error),
                "scene collision filter setup failed");
        return filter_physics.world().contact_count();
    };
    require(filtered_contact_count(0x0002, 0x0002, 0x0001, 0xffff) == 0,
            "scene bridge ignored a non-reciprocal collider filter");
    require(filtered_contact_count(0x0002, 0x0001, 0x0001, 0x0002) > 0,
            "scene bridge failed to apply reciprocal collider filters");
    return 0;
}
