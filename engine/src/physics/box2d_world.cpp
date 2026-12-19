#include <proteus/physics2d.hpp>
#include <proteus/physics2d.h>

#include <box2d/box2d.h>

#include <cmath>
#include <limits>
#include <unordered_map>
#include <utility>

namespace proteus::physics {

struct PhysicsWorld2D::Impl {
    explicit Impl(Vector2 gravity) : world(b2Vec2(gravity.x, gravity.y)) {}

    struct Body { b2Body* value = nullptr; };
    b2World world;
    std::unordered_map<Body2DHandle, Body> bodies;
    Body2DHandle next_handle = 1;
};

namespace {
bool finite(Vector2 value) {
    return std::isfinite(value.x) && std::isfinite(value.y);
}
}

PhysicsWorld2D::PhysicsWorld2D(Vector2 gravity) {
    if (finite(gravity)) impl_ = std::make_unique<Impl>(gravity);
}

PhysicsWorld2D::~PhysicsWorld2D() = default;
PhysicsWorld2D::PhysicsWorld2D(PhysicsWorld2D&&) noexcept = default;
PhysicsWorld2D& PhysicsWorld2D::operator=(PhysicsWorld2D&&) noexcept = default;

bool PhysicsWorld2D::is_valid() const { return static_cast<bool>(impl_); }

Body2DHandle PhysicsWorld2D::create_box(Vector2 position, Vector2 half_extents,
                                       bool dynamic_body, real_t density,
                                       real_t rotation) {
    if (!impl_ || !finite(position) || !finite(half_extents) ||
        !std::isfinite(density) || !std::isfinite(rotation) ||
        half_extents.x <= 0 || half_extents.y <= 0 ||
        density <= 0 || impl_->next_handle == 0)
        return 0;

    b2BodyDef body_definition;
    body_definition.type = dynamic_body ? b2_dynamicBody : b2_staticBody;
    body_definition.position.Set(position.x, position.y);
    body_definition.angle = rotation;
    b2Body* body = impl_->world.CreateBody(&body_definition);
    if (!body) return 0;

    b2PolygonShape shape;
    shape.SetAsBox(half_extents.x, half_extents.y);
    b2FixtureDef fixture;
    fixture.shape = &shape;
    fixture.density = dynamic_body ? density : 0.0f;
    if (!body->CreateFixture(&fixture)) {
        impl_->world.DestroyBody(body);
        return 0;
    }

    const Body2DHandle handle = impl_->next_handle++;
    try {
        impl_->bodies.emplace(handle, Impl::Body{body});
    } catch (...) {
        impl_->world.DestroyBody(body);
        throw;
    }
    return handle;
}

bool PhysicsWorld2D::resize_box(Body2DHandle handle, Vector2 half_extents) {
    if (!impl_ || !finite(half_extents) || half_extents.x <= 0 || half_extents.y <= 0)
        return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end() || !found->second.value) return false;
    b2Body* body = found->second.value;
    b2Fixture* previous = body->GetFixtureList();
    if (!previous || previous->GetNext()) return false;

    b2PolygonShape shape;
    shape.SetAsBox(half_extents.x, half_extents.y);
    b2FixtureDef definition;
    definition.shape = &shape;
    definition.density = previous->GetDensity();
    definition.friction = previous->GetFriction();
    definition.restitution = previous->GetRestitution();
    definition.isSensor = previous->IsSensor();
    definition.filter = previous->GetFilterData();
    b2Fixture* replacement = body->CreateFixture(&definition);
    if (!replacement) return false;
    body->DestroyFixture(previous);
    body->SetAwake(true);
    return true;
}

bool PhysicsWorld2D::destroy_body(Body2DHandle handle) {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    impl_->world.DestroyBody(found->second.value);
    impl_->bodies.erase(found);
    return true;
}

bool PhysicsWorld2D::set_linear_velocity(Body2DHandle handle, Vector2 velocity) {
    if (!impl_ || !finite(velocity)) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    found->second.value->SetLinearVelocity(b2Vec2(velocity.x, velocity.y));
    return true;
}

bool PhysicsWorld2D::get_position(Body2DHandle handle, Vector2& position) const {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    const b2Vec2 value = found->second.value->GetPosition();
    position = {value.x, value.y};
    return true;
}

bool PhysicsWorld2D::get_rotation(Body2DHandle handle, real_t& rotation) const {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    rotation = found->second.value->GetAngle();
    return true;
}

bool PhysicsWorld2D::get_linear_velocity(Body2DHandle handle, Vector2& velocity) const {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    const b2Vec2 value = found->second.value->GetLinearVelocity();
    velocity = {value.x, value.y};
    return true;
}

bool PhysicsWorld2D::step(real_t delta_seconds, uint32_t velocity_iterations,
                          uint32_t position_iterations) {
    if (!impl_ || !std::isfinite(delta_seconds) || delta_seconds <= 0 ||
        velocity_iterations == 0 || position_iterations == 0)
        return false;
    impl_->world.Step(delta_seconds, static_cast<int32>(velocity_iterations),
                      static_cast<int32>(position_iterations));
    return true;
}

uint32_t PhysicsWorld2D::body_count() const {
    if (!impl_) return 0;
    return static_cast<uint32_t>(impl_->bodies.size());
}

uint32_t PhysicsWorld2D::contact_count() const {
    if (!impl_) return 0;
    uint32_t contacts = 0;
    for (const b2Contact* contact = impl_->world.GetContactList(); contact;
         contact = contact->GetNext()) {
        if (contact->IsTouching()) ++contacts;
    }
    return contacts;
}

} // namespace proteus::physics

struct ProteusPhysics2DWorld {
    explicit ProteusPhysics2DWorld(proteus::Vector2 gravity) : world(gravity) {}
    proteus::physics::PhysicsWorld2D world;
};

extern "C" uint32_t proteus_physics2d_api_version(void) { return 1; }

extern "C" ProteusPhysics2DResult proteus_physics2d_world_create(
    float gravity_x, float gravity_y, ProteusPhysics2DWorld **world_out) try {
    if (world_out) *world_out = nullptr;
    if (!world_out || !std::isfinite(gravity_x) || !std::isfinite(gravity_y))
        return PROTEUS_PHYSICS2D_INVALID_ARGUMENT;
    auto *world = new ProteusPhysics2DWorld({gravity_x, gravity_y});
    if (!world->world.is_valid()) {
        delete world;
        return PROTEUS_PHYSICS2D_RESOURCE_ERROR;
    }
    *world_out = world;
    return PROTEUS_PHYSICS2D_OK;
} catch (...) { return PROTEUS_PHYSICS2D_RESOURCE_ERROR; }

extern "C" void proteus_physics2d_world_destroy(ProteusPhysics2DWorld *world) {
    delete world;
}

extern "C" ProteusPhysics2DResult proteus_physics2d_create_box(
    ProteusPhysics2DWorld *world, float position_x, float position_y,
    float half_width, float half_height, int dynamic_body, float density,
    ProteusPhysics2DBody *body_out) try {
    if (body_out) *body_out = 0;
    if (!world || !body_out || (dynamic_body != 0 && dynamic_body != 1) ||
        !std::isfinite(position_x) || !std::isfinite(position_y) ||
        !std::isfinite(half_width) || !std::isfinite(half_height) ||
        !std::isfinite(density) || half_width <= 0 || half_height <= 0 || density <= 0)
        return PROTEUS_PHYSICS2D_INVALID_ARGUMENT;
    const auto handle = world->world.create_box(
        {position_x, position_y}, {half_width, half_height}, dynamic_body != 0, density);
    if (handle == 0) return PROTEUS_PHYSICS2D_RESOURCE_ERROR;
    *body_out = handle;
    return PROTEUS_PHYSICS2D_OK;
} catch (...) { return PROTEUS_PHYSICS2D_RESOURCE_ERROR; }

extern "C" ProteusPhysics2DResult proteus_physics2d_resize_box(
    ProteusPhysics2DWorld *world, ProteusPhysics2DBody body,
    float half_width, float half_height) try {
    if (!world || !body || !std::isfinite(half_width) ||
        !std::isfinite(half_height) || half_width <= 0 || half_height <= 0)
        return PROTEUS_PHYSICS2D_INVALID_ARGUMENT;
    proteus::Vector2 position;
    if (!world->world.get_position(body, position)) return PROTEUS_PHYSICS2D_UNKNOWN_BODY;
    return world->world.resize_box(body, {half_width, half_height}) ?
        PROTEUS_PHYSICS2D_OK : PROTEUS_PHYSICS2D_INVALID_ARGUMENT;
} catch (...) { return PROTEUS_PHYSICS2D_RESOURCE_ERROR; }

extern "C" ProteusPhysics2DResult proteus_physics2d_destroy_body(
    ProteusPhysics2DWorld *world, ProteusPhysics2DBody body) try {
    if (!world || body == 0) return PROTEUS_PHYSICS2D_INVALID_ARGUMENT;
    return world->world.destroy_body(body) ? PROTEUS_PHYSICS2D_OK :
        PROTEUS_PHYSICS2D_UNKNOWN_BODY;
} catch (...) { return PROTEUS_PHYSICS2D_RESOURCE_ERROR; }

extern "C" ProteusPhysics2DResult proteus_physics2d_set_linear_velocity(
    ProteusPhysics2DWorld *world, ProteusPhysics2DBody body,
    float velocity_x, float velocity_y) try {
    if (!world || body == 0 || !std::isfinite(velocity_x) || !std::isfinite(velocity_y))
        return PROTEUS_PHYSICS2D_INVALID_ARGUMENT;
    return world->world.set_linear_velocity(body, {velocity_x, velocity_y}) ?
        PROTEUS_PHYSICS2D_OK : PROTEUS_PHYSICS2D_UNKNOWN_BODY;
} catch (...) { return PROTEUS_PHYSICS2D_RESOURCE_ERROR; }

extern "C" ProteusPhysics2DResult proteus_physics2d_get_position(
    const ProteusPhysics2DWorld *world, ProteusPhysics2DBody body,
    float *position_x_out, float *position_y_out) try {
    if (!world || body == 0 || !position_x_out || !position_y_out)
        return PROTEUS_PHYSICS2D_INVALID_ARGUMENT;
    proteus::Vector2 position{};
    if (!world->world.get_position(body, position)) return PROTEUS_PHYSICS2D_UNKNOWN_BODY;
    *position_x_out = position.x;
    *position_y_out = position.y;
    return PROTEUS_PHYSICS2D_OK;
} catch (...) { return PROTEUS_PHYSICS2D_RESOURCE_ERROR; }

extern "C" ProteusPhysics2DResult proteus_physics2d_get_linear_velocity(
    const ProteusPhysics2DWorld *world, ProteusPhysics2DBody body,
    float *velocity_x_out, float *velocity_y_out) try {
    if (!world || body == 0 || !velocity_x_out || !velocity_y_out)
        return PROTEUS_PHYSICS2D_INVALID_ARGUMENT;
    proteus::Vector2 velocity{};
    if (!world->world.get_linear_velocity(body, velocity)) return PROTEUS_PHYSICS2D_UNKNOWN_BODY;
    *velocity_x_out = velocity.x;
    *velocity_y_out = velocity.y;
    return PROTEUS_PHYSICS2D_OK;
} catch (...) { return PROTEUS_PHYSICS2D_RESOURCE_ERROR; }

extern "C" ProteusPhysics2DResult proteus_physics2d_step(
    ProteusPhysics2DWorld *world, float delta_seconds,
    uint32_t velocity_iterations, uint32_t position_iterations) try {
    if (!world) return PROTEUS_PHYSICS2D_INVALID_ARGUMENT;
    return world->world.step(delta_seconds, velocity_iterations, position_iterations) ?
        PROTEUS_PHYSICS2D_OK : PROTEUS_PHYSICS2D_INVALID_ARGUMENT;
} catch (...) { return PROTEUS_PHYSICS2D_RESOURCE_ERROR; }

extern "C" uint32_t proteus_physics2d_body_count(const ProteusPhysics2DWorld *world) {
    return world ? world->world.body_count() : 0;
}
