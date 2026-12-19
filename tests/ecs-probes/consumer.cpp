#if defined(PROTEUS_ECS_FLECS)
#include <flecs.h>

struct Position { float x; float y; };

int main() {
    flecs::world world;
    auto parent = world.entity("root");
    auto child = world.entity("child").child_of(parent.id());
    child.set<Position>(Position{2.0f, 3.0f});
    const auto &position = child.get<Position>();
    return position.x == 2.0f && position.y == 3.0f ? 0 : 1;
}
#elif defined(PROTEUS_ECS_ENTT)
#include <entt/entt.hpp>

struct Position { float x; float y; };
struct Parent { entt::entity value; };

int main() {
    entt::registry registry;
    const entt::entity root = registry.create();
    const entt::entity child = registry.create();
    registry.emplace<Position>(child, Position{2.0f, 3.0f});
    registry.emplace<Parent>(child, Parent{root});
    const auto &position = registry.get<Position>(child);
    return position.x == 2.0f && position.y == 3.0f &&
        registry.get<Parent>(child).value == root ? 0 : 1;
}
#else
#error "Select one ECS probe with a PROTEUS_ECS_* definition"
#endif
