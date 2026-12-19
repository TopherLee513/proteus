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

    auto resize_node = std::make_unique<proteus::Node3D>("ResizableBox");
    resize_node->add_component<proteus::physics::PhysicsBody3DComponent>(
        proteus::physics::PhysicsBody3DComponent::Shape::Box,
        proteus::Vector3{0.5f, 0.5f, 0.5f}, 0.0f);
    auto* resize_node_ptr = resize_node.get();
    proteus::SceneTree resize_scene(std::move(resize_node));
    proteus::physics::PhysicsScene3D resize_physics({0, 0, 0});
    proteus::physics::RaycastHit3D resize_hit{};
    require(resize_physics.step(resize_scene, 1.0f / 60.0f, error) &&
            resize_physics.world().raycast({1.5f, 0, 0}, {1.25f, 0, 0}, resize_hit) &&
            !resize_hit.hit,
            "initial scene collider bounds were incorrect");
    resize_node_ptr->transform.basis.rows[0] = {2, 0, 0};
    resize_node_ptr->transform.basis.rows[1] = {0, 2, 0};
    resize_node_ptr->transform.basis.rows[2] = {0, 0, 2};
    require(resize_physics.step(resize_scene, 1.0f / 60.0f, error) &&
            resize_physics.world().raycast({1.5f, 0, 0}, {0.5f, 0, 0}, resize_hit) &&
            resize_hit.hit,
            "Node3D scale edit did not resize the registered Bullet collider");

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

    auto joint_owner = std::make_unique<proteus::Node3D>("HingeOwner");
    joint_owner->editor_id = "00000000-0000-4000-8000-000000000101";
    joint_owner->add_component<proteus::physics::PhysicsBody3DComponent>(
        proteus::physics::PhysicsBody3DComponent::Shape::Box,
        proteus::Vector3{0.25f, 0.25f, 0.25f}, 0.0f);
    auto* joint_component = &joint_owner->add_component<
        proteus::physics::PhysicsHingeJoint3DComponent>(
            "00000000-0000-4000-8000-000000000102",
            proteus::Vector3{1, 0, 0}, proteus::Vector3{-1, 0, 0});
    auto joint_arm = std::make_unique<proteus::Node3D>("HingeArm");
    joint_arm->editor_id = "00000000-0000-4000-8000-000000000102";
    joint_arm->transform.origin = {2, 0, 0};
    joint_arm->add_component<proteus::physics::PhysicsBody3DComponent>(
        proteus::physics::PhysicsBody3DComponent::Shape::Box,
        proteus::Vector3{0.25f, 0.25f, 0.25f}, 1.0f);
    joint_owner->add_child(std::move(joint_arm));
    proteus::SceneTree joint_scene(std::move(joint_owner));
    proteus::physics::PhysicsScene3D joint_physics({0, 0, 0});
    require(joint_physics.step(joint_scene, 1.0f / 60.0f, error) &&
            joint_physics.body_count() == 2 &&
            joint_physics.world().joint_count() == 1,
            "scene hinge component did not resolve its UUID body reference");
    joint_component->enabled = false;
    require(joint_physics.step(joint_scene, 1.0f / 60.0f, error) &&
            joint_physics.world().joint_count() == 0,
            "disabled scene hinge component left a stale Bullet constraint");
    joint_component->enabled = true;
    require(joint_physics.step(joint_scene, 1.0f / 60.0f, error) &&
            joint_physics.world().joint_count() == 1,
            "re-enabled scene hinge component did not register again");
    auto removed_arm = joint_scene.root()->remove_child(
        joint_scene.root()->children().front().get());
    require(removed_arm && joint_physics.step(joint_scene, 1.0f / 60.0f, error) &&
            joint_physics.world().joint_count() == 0 &&
            joint_physics.body_count() == 1,
            "removing a joint target did not retire its constraint before the body");

    auto invalid_joint_owner = std::make_unique<proteus::Node3D>("MissingJointTarget");
    invalid_joint_owner->editor_id = "00000000-0000-4000-8000-000000000103";
    invalid_joint_owner->add_component<proteus::physics::PhysicsBody3DComponent>();
    invalid_joint_owner->add_component<proteus::physics::PhysicsHingeJoint3DComponent>(
        "00000000-0000-4000-8000-000000000199");
    proteus::SceneTree invalid_joint_scene(std::move(invalid_joint_owner));
    proteus::physics::PhysicsScene3D invalid_joint_physics;
    require(!invalid_joint_physics.step(invalid_joint_scene, 1.0f / 60.0f, error) &&
            error.find("target must be") != std::string::npos &&
            invalid_joint_physics.world().joint_count() == 0,
            "scene hinge accepted an unresolved target UUID");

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
    auto nonuniform_floor = std::make_unique<proteus::Node3D>("NonuniformFloor");
    nonuniform_floor->add_component<proteus::physics::PhysicsBody3DComponent>(
        proteus::physics::PhysicsBody3DComponent::Shape::Box,
        proteus::Vector3{0.5f, 0.5f, 0.5f}, 0.0f);
    nonuniform_root->add_child(std::move(nonuniform_floor));
    auto nonuniform_body = std::make_unique<proteus::Node3D>("NonuniformBody");
    nonuniform_body->transform.origin = {1.25f, 0.0f, 0.0f};
    nonuniform_body->transform.basis.rows[0] = {2.0f, 0.0f, 0.0f};
    nonuniform_body->add_component<proteus::physics::PhysicsBody3DComponent>(
        proteus::physics::PhysicsBody3DComponent::Shape::Box,
        proteus::Vector3{0.5f, 0.5f, 0.5f}, 1.0f);
    auto* nonuniform_body_ptr = static_cast<proteus::Node3D*>(
        nonuniform_root->add_child(std::move(nonuniform_body)));
    proteus::SceneTree nonuniform_scene(std::move(nonuniform_root));
    proteus::physics::PhysicsScene3D nonuniform_physics({0, 0, 0});
    require(nonuniform_physics.step(nonuniform_scene, 1.0f / 60.0f, error),
            "positive non-uniform box scale was rejected");
    require(nonuniform_physics.world().contact_count() > 0,
            "non-uniform scale was not applied to Box3D collider dimensions");
    require(std::fabs(proteus::dot(nonuniform_body_ptr->transform.basis.rows[0],
                                   nonuniform_body_ptr->transform.basis.rows[0]) - 4.0f) < 0.001f,
            "physics synchronization changed authored non-uniform scale");

    auto sheared_root = std::make_unique<proteus::Node3D>("ShearedRoot");
    auto sheared_body = std::make_unique<proteus::Node3D>("ShearedBody");
    sheared_body->transform.basis.rows[1] = {0.5f, 1.0f, 0.0f};
    sheared_body->add_component<proteus::physics::PhysicsBody3DComponent>();
    sheared_root->add_child(std::move(sheared_body));
    proteus::SceneTree sheared_scene(std::move(sheared_root));
    proteus::physics::PhysicsScene3D sheared_physics;
    require(!sheared_physics.step(sheared_scene, 1.0f / 60.0f, error) &&
            error.find("sheared") != std::string::npos &&
            sheared_physics.body_count() == 0,
            "sheared rigid body transform was silently accepted");

    auto ellipsoid_node = std::make_unique<proteus::Node3D>("ScaledSphere");
    ellipsoid_node->transform.basis.rows[0] = {2.0f, 0.0f, 0.0f};
    ellipsoid_node->add_component<proteus::physics::PhysicsBody3DComponent>(
        proteus::physics::PhysicsBody3DComponent::Shape::Sphere,
        proteus::Vector3{0.5f, 0.5f, 0.5f}, 1.0f);
    proteus::SceneTree ellipsoid_scene(std::move(ellipsoid_node));
    proteus::physics::PhysicsScene3D ellipsoid_physics;
    require(!ellipsoid_physics.step(ellipsoid_scene, 1.0f / 60.0f, error) &&
            error.find("sphere colliders require uniform scale") != std::string::npos &&
            ellipsoid_physics.body_count() == 0,
            "non-uniform sphere scaling was silently approximated");

    auto scaled_capsule_node = std::make_unique<proteus::Node3D>("ScaledCapsule");
    scaled_capsule_node->transform.basis.rows[1] = {0.0f, 2.0f, 0.0f};
    scaled_capsule_node->add_component<proteus::physics::PhysicsBody3DComponent>(
        proteus::physics::PhysicsBody3DComponent::Shape::Capsule,
        proteus::Vector3{0.5f, 1.0f, 0.0f}, 1.0f);
    auto* scaled_capsule_ptr = static_cast<proteus::Node3D*>(
        scaled_capsule_node.get());
    proteus::SceneTree scaled_capsule_scene(std::move(scaled_capsule_node));
    proteus::physics::PhysicsScene3D scaled_capsule_physics({0, 0, 0});
    require(scaled_capsule_physics.step(scaled_capsule_scene, 1.0f / 60.0f, error) &&
            scaled_capsule_physics.body_count() == 1 &&
            std::fabs(proteus::dot(scaled_capsule_ptr->transform.basis.rows[1],
                                   scaled_capsule_ptr->transform.basis.rows[1]) - 4.0f) < 0.001f,
            "Y-axis capsule rejected valid vertical non-uniform scale");

    auto scaled_parent = std::make_unique<proteus::Node3D>("NonuniformParent");
    scaled_parent->transform.basis.rows[0] = {2.0f, 0.0f, 0.0f};
    auto child_body = std::make_unique<proteus::Node3D>("ChildBody");
    child_body->transform.origin = {1.0f, 0.0f, 0.0f};
    child_body->add_component<proteus::physics::PhysicsBody3DComponent>(
        proteus::physics::PhysicsBody3DComponent::Shape::Box,
        proteus::Vector3{0.5f, 0.5f, 0.5f}, 0.0f);
    auto* scaled_child_ptr = child_body.get();
    scaled_parent->add_child(std::move(child_body));
    proteus::SceneTree scaled_parent_scene(std::move(scaled_parent));
    proteus::physics::PhysicsScene3D scaled_parent_physics;
    proteus::physics::RaycastHit3D ancestor_scale_hit{};
    require(scaled_parent_physics.step(scaled_parent_scene, 1.0f / 60.0f, error) &&
            scaled_parent_physics.body_count() == 1 &&
            std::fabs(scaled_child_ptr->transform.origin.x - 1.0f) < 0.001f &&
            scaled_parent_physics.world().raycast({4.0f, 0, 0}, {0.0f, 0, 0},
                                                   ancestor_scale_hit) &&
            ancestor_scale_hit.hit,
            "orthogonal non-uniform ancestor scale did not sync position and collider");

    auto sheared_parent = std::make_unique<proteus::Node3D>("ScaledRotatedParent");
    sheared_parent->transform.basis.rows[0] = {2.0f, 0.0f, 0.0f};
    auto rotated_child = std::make_unique<proteus::Node3D>("RotatedChild");
    constexpr float diagonal = 0.70710678f;
    rotated_child->transform.basis.rows[0] = {diagonal, diagonal, 0};
    rotated_child->transform.basis.rows[1] = {-diagonal, diagonal, 0};
    rotated_child->add_component<proteus::physics::PhysicsBody3DComponent>();
    sheared_parent->add_child(std::move(rotated_child));
    proteus::SceneTree sheared_ancestor_scene(std::move(sheared_parent));
    proteus::physics::PhysicsScene3D sheared_ancestor_physics;
    require(!sheared_ancestor_physics.step(sheared_ancestor_scene,
                1.0f / 60.0f, error) && error.find("sheared") != std::string::npos &&
            sheared_ancestor_physics.body_count() == 0,
            "non-uniform ancestor with a shearing child rotation was accepted");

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
