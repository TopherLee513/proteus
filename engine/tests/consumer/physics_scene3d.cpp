#include <proteus/scene_physics3d.hpp>

#include <memory>
#include <string>

int main() {
    auto root = std::make_unique<proteus::Node>("Root");
    auto spatial = std::make_unique<proteus::Node3D>("Body");
    spatial->add_component<proteus::physics::PhysicsBody3DComponent>();
    proteus::Node* body = root->add_child(std::move(spatial));
    proteus::SceneTree scene(std::move(root));
    proteus::physics::PhysicsScene3D physics({0.0f, -9.8f, 0.0f});
    std::string error;
    if (!body || !physics.step(scene, 1.0f / 60.0f, error) || physics.body_count() != 1)
        return 1;
    if (!scene.root()->remove_child(body)) return 2;
    if (!physics.step(scene, 1.0f / 60.0f, error) || physics.body_count() != 0)
        return 3;
    return 0;
}
