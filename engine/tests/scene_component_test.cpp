#include <proteus/scene.hpp>

#include <cstdlib>
#include <iostream>
#include <memory>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

struct CounterComponent final : proteus::Component {
    explicit CounterComponent(int& count) : count(count) {}
    void process(proteus::real_t) override { ++count; }
    int& count;
};

struct ComponentSpawner final : proteus::Component {
    ComponentSpawner(proteus::Node& owner, int& spawned_count)
        : owner(owner), spawned_count(spawned_count) {}
    void process(proteus::real_t) override {
        if (!spawned) {
            spawned = true;
            owner.add_component<CounterComponent>(spawned_count);
        }
    }
    proteus::Node& owner;
    int& spawned_count;
    bool spawned = false;
};

struct MissingComponent final : proteus::Component {};

struct ChildSpawner final : proteus::Node {
    ChildSpawner(std::string name, int& child_count, bool& removal_blocked)
        : Node(std::move(name)), child_count(child_count), removal_blocked(removal_blocked) {}
    void process(proteus::real_t delta_seconds) override {
        Node::process(delta_seconds);
        if (!removal_checked) {
            removal_checked = true;
            removal_blocked = !parent()->remove_child(this);
        }
        if (!spawned) {
            spawned = true;
            auto child = std::make_unique<proteus::Node>("late child");
            child->add_component<CounterComponent>(child_count);
            parent()->add_child(std::move(child));
        }
    }
    int& child_count;
    bool& removal_blocked;
    bool removal_checked = false;
    bool spawned = false;
};
}

int main() {
    using namespace proteus;

    int owner_count = 0;
    int spawned_component_count = 0;
    int child_count = 0;
    bool removal_blocked = false;
    auto root = std::make_unique<Node>("root");
    root->add_component<CounterComponent>(owner_count);
    root->add_component<ComponentSpawner>(*root, spawned_component_count);
    auto spawner = std::make_unique<ChildSpawner>("spawner", child_count, removal_blocked);
    root->add_child(std::move(spawner));

    root->process(1.0f / 60.0f);
    require(owner_count == 1, "existing component did not process on first update");
    require(spawned_component_count == 0,
            "component attached during update ran before the next frame");
    require(child_count == 0, "child attached during update ran before the next frame");
    require(removal_blocked, "parent allowed child removal during its traversal");
    require(root->children().size() == 2, "child attachment during update was lost");
    require(root->get_component<ComponentSpawner>() != nullptr,
            "typed component lookup failed");
    require(root->get_component<Component>() != nullptr,
            "base Component lookup failed");
    require(root->get_component<MissingComponent>() == nullptr,
            "missing component lookup should return null");

    root->process(1.0f / 60.0f);
    require(owner_count == 2, "existing component did not process on second update");
    require(spawned_component_count == 1,
            "component attached in prior update did not begin on next frame");
    require(child_count == 1, "child attached in prior update did not begin on next frame");

    auto& disabled = root->add_component<CounterComponent>(spawned_component_count);
    disabled.enabled = false;
    root->process(1.0f / 60.0f);
    require(spawned_component_count == 2, "disabled component should not process");
    return EXIT_SUCCESS;
}
