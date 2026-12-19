#include <proteus/physics3d.hpp>
#include <proteus/physics3d.h>

#include <btBulletDynamicsCommon.h>

#include <cmath>
#include <limits>
#include <unordered_map>
#include <utility>

namespace proteus::physics {

struct PhysicsWorld3D::Impl {
    struct Body {
        std::unique_ptr<btCollisionShape> shape;
        std::unique_ptr<btDefaultMotionState> motion;
        std::unique_ptr<btRigidBody> rigid;
    };

    Impl(Vector3 gravity)
        : dispatcher(&configuration), world(&dispatcher, &broadphase, &solver, &configuration) {
        world.setGravity(btVector3(gravity.x, gravity.y, gravity.z));
    }

    ~Impl() {
        for (auto& entry : bodies) world.removeRigidBody(entry.second.rigid.get());
    }

    Body3DHandle add_body(Vector3 position, std::unique_ptr<btCollisionShape> shape,
                          real_t mass) {
        if (next_handle == 0 || !shape) return 0;
        Body body;
        body.shape = std::move(shape);
        btTransform transform;
        transform.setIdentity();
        transform.setOrigin(btVector3(position.x, position.y, position.z));
        body.motion = std::make_unique<btDefaultMotionState>(transform);
        btVector3 inertia(0, 0, 0);
        if (mass > 0) body.shape->calculateLocalInertia(mass, inertia);
        btRigidBody::btRigidBodyConstructionInfo info(mass, body.motion.get(),
                                                       body.shape.get(), inertia);
        body.rigid = std::make_unique<btRigidBody>(info);
        const Body3DHandle handle = next_handle++;
        auto inserted = bodies.emplace(handle, std::move(body));
        if (!inserted.second) return 0;
        world.addRigidBody(inserted.first->second.rigid.get());
        return handle;
    }

    btDefaultCollisionConfiguration configuration;
    btCollisionDispatcher dispatcher;
    btDbvtBroadphase broadphase;
    btSequentialImpulseConstraintSolver solver;
    btDiscreteDynamicsWorld world;
    std::unordered_map<Body3DHandle, Body> bodies;
    Body3DHandle next_handle = 1;
};

namespace {
bool finite(Vector3 value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
bool finite(Quaternion value) {
    return std::isfinite(value.x) && std::isfinite(value.y) &&
           std::isfinite(value.z) && std::isfinite(value.w);
}
}

PhysicsWorld3D::PhysicsWorld3D(Vector3 gravity) {
    if (finite(gravity)) impl_ = std::make_unique<Impl>(gravity);
}
PhysicsWorld3D::~PhysicsWorld3D() = default;
PhysicsWorld3D::PhysicsWorld3D(PhysicsWorld3D&&) noexcept = default;
PhysicsWorld3D& PhysicsWorld3D::operator=(PhysicsWorld3D&&) noexcept = default;

bool PhysicsWorld3D::is_valid() const { return static_cast<bool>(impl_); }

Body3DHandle PhysicsWorld3D::create_box(Vector3 position, Vector3 half_extents,
                                        real_t mass) {
    if (!impl_ || !finite(position) || !finite(half_extents) || !std::isfinite(mass) ||
        half_extents.x <= 0 || half_extents.y <= 0 || half_extents.z <= 0 || mass < 0 ||
        impl_->next_handle == 0) return 0;
    return impl_->add_body(position,
        std::make_unique<btBoxShape>(btVector3(half_extents.x, half_extents.y,
                                               half_extents.z)), mass);
}

Body3DHandle PhysicsWorld3D::create_sphere(Vector3 position, real_t radius,
                                           real_t mass) {
    if (!impl_ || !finite(position) || !std::isfinite(radius) || !std::isfinite(mass) ||
        radius <= 0 || mass < 0 || impl_->next_handle == 0) return 0;
    return impl_->add_body(position, std::make_unique<btSphereShape>(radius), mass);
}

bool PhysicsWorld3D::destroy_body(Body3DHandle handle) {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    impl_->world.removeRigidBody(found->second.rigid.get());
    impl_->bodies.erase(found);
    return true;
}

bool PhysicsWorld3D::set_rotation(Body3DHandle handle, Quaternion rotation) {
    if (!impl_ || !finite(rotation)) return false;
    const double norm = std::sqrt(static_cast<double>(rotation.x) * rotation.x +
                                  static_cast<double>(rotation.y) * rotation.y +
                                  static_cast<double>(rotation.z) * rotation.z +
                                  static_cast<double>(rotation.w) * rotation.w);
    if (!std::isfinite(norm) || norm <= 0.0) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;

    const btQuaternion normalized(
        static_cast<btScalar>(rotation.x / norm),
        static_cast<btScalar>(rotation.y / norm),
        static_cast<btScalar>(rotation.z / norm),
        static_cast<btScalar>(rotation.w / norm));
    auto& rigid = *found->second.rigid;
    btTransform transform = rigid.getWorldTransform();
    transform.setRotation(normalized);
    rigid.setWorldTransform(transform);
    rigid.setInterpolationWorldTransform(transform);
    if (found->second.motion) found->second.motion->setWorldTransform(transform);
    impl_->world.updateSingleAabb(&rigid);
    rigid.activate(true);
    return true;
}

bool PhysicsWorld3D::get_rotation(Body3DHandle handle, Quaternion& rotation) const {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    const btQuaternion value = found->second.rigid->getWorldTransform().getRotation();
    rotation = {value.x(), value.y(), value.z(), value.w()};
    return true;
}

bool PhysicsWorld3D::set_linear_velocity(Body3DHandle handle, Vector3 velocity) {
    if (!impl_ || !finite(velocity)) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    found->second.rigid->setLinearVelocity(btVector3(velocity.x, velocity.y, velocity.z));
    return true;
}

bool PhysicsWorld3D::set_friction(Body3DHandle handle, real_t friction) {
    if (!impl_ || !std::isfinite(friction) || friction < 0) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    found->second.rigid->setFriction(friction);
    found->second.rigid->activate(true);
    return true;
}

bool PhysicsWorld3D::get_friction(Body3DHandle handle, real_t& friction) const {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    friction = found->second.rigid->getFriction();
    return true;
}

bool PhysicsWorld3D::set_restitution(Body3DHandle handle, real_t restitution) {
    if (!impl_ || !std::isfinite(restitution) || restitution < 0 || restitution > 1)
        return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    found->second.rigid->setRestitution(restitution);
    found->second.rigid->activate(true);
    return true;
}

bool PhysicsWorld3D::get_restitution(Body3DHandle handle, real_t& restitution) const {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    restitution = found->second.rigid->getRestitution();
    return true;
}

bool PhysicsWorld3D::get_position(Body3DHandle handle, Vector3& position) const {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    const btTransform& transform = found->second.rigid->getWorldTransform();
    const btVector3 value = transform.getOrigin();
    position = {value.x(), value.y(), value.z()};
    return true;
}

bool PhysicsWorld3D::get_linear_velocity(Body3DHandle handle, Vector3& velocity) const {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    const btVector3 value = found->second.rigid->getLinearVelocity();
    velocity = {value.x(), value.y(), value.z()};
    return true;
}

bool PhysicsWorld3D::set_angular_velocity(Body3DHandle handle, Vector3 velocity) {
    if (!impl_ || !finite(velocity)) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    found->second.rigid->setAngularVelocity(btVector3(velocity.x, velocity.y, velocity.z));
    found->second.rigid->activate(true);
    return true;
}

bool PhysicsWorld3D::get_angular_velocity(Body3DHandle handle, Vector3& velocity) const {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    const btVector3 value = found->second.rigid->getAngularVelocity();
    velocity = {value.x(), value.y(), value.z()};
    return true;
}

bool PhysicsWorld3D::step(real_t delta_seconds, uint32_t max_substeps,
                          real_t fixed_timestep) {
    if (!impl_ || !std::isfinite(delta_seconds) || delta_seconds <= 0 ||
        max_substeps == 0 || !std::isfinite(fixed_timestep) || fixed_timestep <= 0 ||
        max_substeps > static_cast<uint32_t>(std::numeric_limits<int>::max())) return false;
    impl_->world.stepSimulation(delta_seconds, static_cast<int>(max_substeps), fixed_timestep);
    return true;
}

uint32_t PhysicsWorld3D::body_count() const {
    return impl_ ? static_cast<uint32_t>(impl_->bodies.size()) : 0;
}

} // namespace proteus::physics

struct ProteusPhysics3DWorld {
    explicit ProteusPhysics3DWorld(proteus::Vector3 gravity) : world(gravity) {}
    proteus::physics::PhysicsWorld3D world;
};

extern "C" uint32_t proteus_physics3d_api_version(void) { return 1; }
extern "C" ProteusPhysics3DResult proteus_physics3d_world_create(
    float gx, float gy, float gz, ProteusPhysics3DWorld **out) try {
    if (out) *out = nullptr;
    if (!out || !std::isfinite(gx) || !std::isfinite(gy) || !std::isfinite(gz))
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    auto *world = new ProteusPhysics3DWorld({gx, gy, gz});
    if (!world->world.is_valid()) { delete world; return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }
    *out = world;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" void proteus_physics3d_world_destroy(ProteusPhysics3DWorld *world) { delete world; }

extern "C" ProteusPhysics3DResult proteus_physics3d_create_box(
    ProteusPhysics3DWorld *world, float px, float py, float pz, float hx, float hy,
    float hz, float mass, ProteusPhysics3DBody *out) try {
    if (out) *out = 0;
    if (!world || !out || !std::isfinite(px) || !std::isfinite(py) || !std::isfinite(pz) ||
        !std::isfinite(hx) || !std::isfinite(hy) || !std::isfinite(hz) || !std::isfinite(mass) ||
        hx <= 0 || hy <= 0 || hz <= 0 || mass < 0) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    const auto body = world->world.create_box({px, py, pz}, {hx, hy, hz}, mass);
    if (!body) return PROTEUS_PHYSICS3D_RESOURCE_ERROR;
    *out = body;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_create_sphere(
    ProteusPhysics3DWorld *world, float px, float py, float pz, float radius,
    float mass, ProteusPhysics3DBody *out) try {
    if (out) *out = 0;
    if (!world || !out || !std::isfinite(px) || !std::isfinite(py) || !std::isfinite(pz) ||
        !std::isfinite(radius) || !std::isfinite(mass) || radius <= 0 || mass < 0)
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    const auto body = world->world.create_sphere({px, py, pz}, radius, mass);
    if (!body) return PROTEUS_PHYSICS3D_RESOURCE_ERROR;
    *out = body;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_destroy_body(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body) try {
    if (!world || !body) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    return world->world.destroy_body(body) ? PROTEUS_PHYSICS3D_OK : PROTEUS_PHYSICS3D_UNKNOWN_BODY;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_set_rotation(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float x, float y, float z, float w) try {
    if (!world || !body || !std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(z) || !std::isfinite(w) ||
        (x == 0 && y == 0 && z == 0 && w == 0))
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    return world->world.set_rotation(body, {x, y, z, w}) ? PROTEUS_PHYSICS3D_OK :
        PROTEUS_PHYSICS3D_UNKNOWN_BODY;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_get_rotation(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float *x, float *y, float *z, float *w) try {
    if (!world || !body || !x || !y || !z || !w) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::Quaternion rotation{};
    if (!world->world.get_rotation(body, rotation)) return PROTEUS_PHYSICS3D_UNKNOWN_BODY;
    *x = rotation.x; *y = rotation.y; *z = rotation.z; *w = rotation.w;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_set_linear_velocity(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float vx, float vy, float vz) try {
    if (!world || !body || !std::isfinite(vx) || !std::isfinite(vy) || !std::isfinite(vz))
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    return world->world.set_linear_velocity(body, {vx, vy, vz}) ? PROTEUS_PHYSICS3D_OK :
        PROTEUS_PHYSICS3D_UNKNOWN_BODY;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_get_linear_velocity(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float *vx, float *vy, float *vz) try {
    if (!world || !body || !vx || !vy || !vz) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::Vector3 velocity{};
    if (!world->world.get_linear_velocity(body, velocity)) return PROTEUS_PHYSICS3D_UNKNOWN_BODY;
    *vx = velocity.x; *vy = velocity.y; *vz = velocity.z;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_set_friction(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float friction) try {
    if (!world || !body || !std::isfinite(friction) || friction < 0)
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    return world->world.set_friction(body, friction) ? PROTEUS_PHYSICS3D_OK :
        PROTEUS_PHYSICS3D_UNKNOWN_BODY;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_get_friction(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float *friction_out) try {
    if (!world || !body || !friction_out) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::real_t friction = 0;
    if (!world->world.get_friction(body, friction)) return PROTEUS_PHYSICS3D_UNKNOWN_BODY;
    *friction_out = friction;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_set_restitution(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float restitution) try {
    if (!world || !body || !std::isfinite(restitution) || restitution < 0 || restitution > 1)
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    return world->world.set_restitution(body, restitution) ? PROTEUS_PHYSICS3D_OK :
        PROTEUS_PHYSICS3D_UNKNOWN_BODY;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_get_restitution(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float *restitution_out) try {
    if (!world || !body || !restitution_out) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::real_t restitution = 0;
    if (!world->world.get_restitution(body, restitution)) return PROTEUS_PHYSICS3D_UNKNOWN_BODY;
    *restitution_out = restitution;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_set_angular_velocity(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float vx, float vy, float vz) try {
    if (!world || !body || !std::isfinite(vx) || !std::isfinite(vy) || !std::isfinite(vz))
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    return world->world.set_angular_velocity(body, {vx, vy, vz}) ? PROTEUS_PHYSICS3D_OK :
        PROTEUS_PHYSICS3D_UNKNOWN_BODY;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_get_angular_velocity(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float *vx, float *vy, float *vz) try {
    if (!world || !body || !vx || !vy || !vz) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::Vector3 velocity{};
    if (!world->world.get_angular_velocity(body, velocity)) return PROTEUS_PHYSICS3D_UNKNOWN_BODY;
    *vx = velocity.x; *vy = velocity.y; *vz = velocity.z;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_get_position(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float *x, float *y, float *z) try {
    if (!world || !body || !x || !y || !z) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::Vector3 position{};
    if (!world->world.get_position(body, position)) return PROTEUS_PHYSICS3D_UNKNOWN_BODY;
    *x = position.x; *y = position.y; *z = position.z;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_step(
    ProteusPhysics3DWorld *world, float delta, uint32_t substeps, float fixed_step) try {
    if (!world) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    return world->world.step(delta, substeps, fixed_step) ? PROTEUS_PHYSICS3D_OK :
        PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" uint32_t proteus_physics3d_body_count(const ProteusPhysics3DWorld *world) {
    return world ? world->world.body_count() : 0;
}
