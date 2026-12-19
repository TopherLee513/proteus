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
        real_t mass = 0;
        int shape_type = -1;
        int collision_group = 1;
        int collision_mask = -1;
    };

    struct Joint {
        std::unique_ptr<btTypedConstraint> constraint;
        Body3DHandle body_a = 0;
        Body3DHandle body_b = 0;
    };

    Impl(Vector3 gravity)
        : dispatcher(&configuration), world(&dispatcher, &broadphase, &solver, &configuration) {
        world.setGravity(btVector3(gravity.x, gravity.y, gravity.z));
    }

    ~Impl() {
        for (auto& entry : joints) world.removeConstraint(entry.second.constraint.get());
        for (auto& entry : bodies) world.removeRigidBody(entry.second.rigid.get());
    }

    Body3DHandle add_body(Vector3 position, std::unique_ptr<btCollisionShape> shape,
                          real_t mass) {
        if (next_handle == 0 || !shape) return 0;
        Body body;
        body.shape_type = shape->getShapeType();
        body.shape = std::move(shape);
        body.mass = mass;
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
        try {
            const auto mapped = body_handles.emplace(inserted.first->second.rigid.get(), handle);
            if (!mapped.second) {
                bodies.erase(inserted.first);
                return 0;
            }
        } catch (...) {
            bodies.erase(inserted.first);
            throw;
        }
        world.addRigidBody(inserted.first->second.rigid.get());
        return handle;
    }

    bool replace_shape(Body3DHandle handle, int shape_type,
                       std::unique_ptr<btCollisionShape> shape) {
        const auto found = bodies.find(handle);
        if (found == bodies.end() || !shape || found->second.shape_type != shape_type)
            return false;
        auto& body = found->second;
        auto& rigid = *body.rigid;
        btBroadphaseProxy* proxy = rigid.getBroadphaseHandle();
        if (proxy)
            broadphase.getOverlappingPairCache()->cleanProxyFromPairs(proxy, &dispatcher);
        rigid.setCollisionShape(shape.get());
        body.shape = std::move(shape);
        btVector3 inertia(0, 0, 0);
        if (body.mass > 0) body.shape->calculateLocalInertia(body.mass, inertia);
        rigid.setMassProps(body.mass, inertia);
        rigid.updateInertiaTensor();
        world.updateSingleAabb(&rigid);
        rigid.activate(true);
        return true;
    }

    btDefaultCollisionConfiguration configuration;
    btCollisionDispatcher dispatcher;
    btDbvtBroadphase broadphase;
    btSequentialImpulseConstraintSolver solver;
    btDiscreteDynamicsWorld world;
    std::unordered_map<Body3DHandle, Body> bodies;
    std::unordered_map<const btCollisionObject*, Body3DHandle> body_handles;
    std::unordered_map<Joint3DHandle, Joint> joints;
    Body3DHandle next_handle = 1;
    Joint3DHandle next_joint_handle = 1;

    Body3DHandle handle_for(const btCollisionObject* object) const {
        const auto found = body_handles.find(object);
        return found == body_handles.end() ? 0 : found->second;
    }

    bool contact_at(uint32_t index, ContactPoint3D& output) const {
        uint32_t current = 0;
        const int manifold_count = dispatcher.getNumManifolds();
        for (int i = 0; i < manifold_count; ++i) {
            const btPersistentManifold* manifold = dispatcher.getManifoldByIndexInternal(i);
            const Body3DHandle body_a = handle_for(manifold->getBody0());
            const Body3DHandle body_b = handle_for(manifold->getBody1());
            if (!body_a || !body_b) continue;
            for (int j = 0; j < manifold->getNumContacts(); ++j) {
                const btManifoldPoint& point = manifold->getContactPoint(j);
                if (point.getDistance() > 0) continue;
                if (current++ != index) continue;
                const btVector3 position = point.getPositionWorldOnB();
                const btVector3 normal = point.m_normalWorldOnB;
                output.body_a = body_a;
                output.body_b = body_b;
                output.position = {position.x(), position.y(), position.z()};
                output.normal = {normal.x(), normal.y(), normal.z()};
                output.distance = point.getDistance();
                output.normal_impulse = point.getAppliedImpulse();
                return true;
            }
        }
        return false;
    }

    uint32_t contacts() const {
        uint32_t count = 0;
        const int manifold_count = dispatcher.getNumManifolds();
        for (int i = 0; i < manifold_count; ++i) {
            const btPersistentManifold* manifold = dispatcher.getManifoldByIndexInternal(i);
            if (!handle_for(manifold->getBody0()) || !handle_for(manifold->getBody1())) continue;
            for (int j = 0; j < manifold->getNumContacts(); ++j)
                if (manifold->getContactPoint(j).getDistance() <= 0 && count < UINT32_MAX)
                    ++count;
        }
        return count;
    }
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

Body3DHandle PhysicsWorld3D::create_capsule(Vector3 position, real_t radius,
                                            real_t cylinder_height, real_t mass) {
    if (!impl_ || !finite(position) || !std::isfinite(radius) ||
        !std::isfinite(cylinder_height) || !std::isfinite(mass) || radius <= 0 ||
        cylinder_height <= 0 || mass < 0 || impl_->next_handle == 0) return 0;
    return impl_->add_body(position,
        std::make_unique<btCapsuleShape>(radius, cylinder_height), mass);
}

bool PhysicsWorld3D::resize_box(Body3DHandle handle, Vector3 half_extents) {
    if (!impl_ || !finite(half_extents) || half_extents.x <= 0 ||
        half_extents.y <= 0 || half_extents.z <= 0) return false;
    return impl_->replace_shape(handle, BOX_SHAPE_PROXYTYPE,
        std::make_unique<btBoxShape>(btVector3(half_extents.x, half_extents.y,
                                               half_extents.z)));
}

bool PhysicsWorld3D::resize_sphere(Body3DHandle handle, real_t radius) {
    if (!impl_ || !std::isfinite(radius) || radius <= 0) return false;
    return impl_->replace_shape(handle, SPHERE_SHAPE_PROXYTYPE,
        std::make_unique<btSphereShape>(radius));
}

bool PhysicsWorld3D::resize_capsule(Body3DHandle handle, real_t radius,
                                    real_t cylinder_height) {
    if (!impl_ || !std::isfinite(radius) || !std::isfinite(cylinder_height) ||
        radius <= 0 || cylinder_height <= 0) return false;
    return impl_->replace_shape(handle, CAPSULE_SHAPE_PROXYTYPE,
        std::make_unique<btCapsuleShape>(radius, cylinder_height));
}

bool PhysicsWorld3D::destroy_body(Body3DHandle handle) {
    if (!impl_) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    for (auto joint = impl_->joints.begin(); joint != impl_->joints.end();) {
        if (joint->second.body_a != handle && joint->second.body_b != handle) {
            ++joint;
            continue;
        }
        impl_->world.removeConstraint(joint->second.constraint.get());
        joint = impl_->joints.erase(joint);
    }
    impl_->world.removeRigidBody(found->second.rigid.get());
    impl_->body_handles.erase(found->second.rigid.get());
    impl_->bodies.erase(found);
    return true;
}

Joint3DHandle PhysicsWorld3D::create_hinge(Body3DHandle body_a, Body3DHandle body_b,
                                           Vector3 pivot_a, Vector3 pivot_b,
                                           Vector3 axis_a, Vector3 axis_b) {
    if (!impl_ || !body_a || !body_b || body_a == body_b || !finite(pivot_a) ||
        !finite(pivot_b) || !finite(axis_a) || !finite(axis_b) ||
        impl_->next_joint_handle == 0) return 0;
    const auto a = impl_->bodies.find(body_a);
    const auto b = impl_->bodies.find(body_b);
    if (a == impl_->bodies.end() || b == impl_->bodies.end() ||
        (a->second.mass <= 0 && b->second.mass <= 0)) return 0;
    const auto normalized_axis = [](Vector3 axis, btVector3& output) {
        const double length = std::sqrt(static_cast<double>(axis.x) * axis.x +
                                        static_cast<double>(axis.y) * axis.y +
                                        static_cast<double>(axis.z) * axis.z);
        if (!std::isfinite(length) || length <= 1.0e-8) return false;
        output.setValue(static_cast<btScalar>(axis.x / length),
                        static_cast<btScalar>(axis.y / length),
                        static_cast<btScalar>(axis.z / length));
        return true;
    };
    btVector3 normalized_a, normalized_b;
    if (!normalized_axis(axis_a, normalized_a) ||
        !normalized_axis(axis_b, normalized_b)) return 0;

    Impl::Joint joint;
    joint.body_a = body_a;
    joint.body_b = body_b;
    joint.constraint = std::make_unique<btHingeConstraint>(
        *a->second.rigid, *b->second.rigid,
        btVector3(pivot_a.x, pivot_a.y, pivot_a.z),
        btVector3(pivot_b.x, pivot_b.y, pivot_b.z),
        normalized_a, normalized_b, true);
    const Joint3DHandle handle = impl_->next_joint_handle++;
    auto inserted = impl_->joints.emplace(handle, std::move(joint));
    if (!inserted.second) return 0;
    impl_->world.addConstraint(inserted.first->second.constraint.get(), true);
    return handle;
}

bool PhysicsWorld3D::destroy_joint(Joint3DHandle handle) {
    if (!impl_) return false;
    const auto found = impl_->joints.find(handle);
    if (found == impl_->joints.end()) return false;
    impl_->world.removeConstraint(found->second.constraint.get());
    impl_->joints.erase(found);
    return true;
}

uint32_t PhysicsWorld3D::joint_count() const {
    if (!impl_) return 0;
    return static_cast<uint32_t>(impl_->joints.size());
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

bool PhysicsWorld3D::set_collision_filter(Body3DHandle handle, uint16_t layer,
                                         uint16_t mask) {
    if (!impl_ || layer == 0) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    auto& body = found->second;
    impl_->world.removeRigidBody(body.rigid.get());
    body.collision_group = static_cast<int>(layer);
    body.collision_mask = static_cast<int>(mask);
    impl_->world.addRigidBody(body.rigid.get(), body.collision_group,
                             body.collision_mask);
    body.rigid->activate(true);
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

bool PhysicsWorld3D::set_position(Body3DHandle handle, Vector3 position) {
    if (!impl_ || !finite(position)) return false;
    const auto found = impl_->bodies.find(handle);
    if (found == impl_->bodies.end()) return false;
    auto& rigid = *found->second.rigid;
    btTransform transform = rigid.getWorldTransform();
    transform.setOrigin(btVector3(position.x, position.y, position.z));
    rigid.setWorldTransform(transform);
    rigid.setInterpolationWorldTransform(transform);
    if (found->second.motion) found->second.motion->setWorldTransform(transform);
    impl_->world.updateSingleAabb(&rigid);
    rigid.activate(true);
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

uint32_t PhysicsWorld3D::contact_count() const {
    return impl_ ? impl_->contacts() : 0;
}

bool PhysicsWorld3D::get_contact(uint32_t index, ContactPoint3D& contact) const {
    return impl_ && impl_->contact_at(index, contact);
}

bool PhysicsWorld3D::raycast(Vector3 start, Vector3 end, RaycastHit3D& result) const {
    result = {};
    if (!impl_ || !finite(start) || !finite(end)) return false;
    const btVector3 from(start.x, start.y, start.z);
    const btVector3 to(end.x, end.y, end.z);
    if ((to - from).length2() <= SIMD_EPSILON * SIMD_EPSILON) return false;
    btCollisionWorld::ClosestRayResultCallback callback(from, to);
    impl_->world.rayTest(from, to, callback);
    if (!callback.hasHit()) return true;
    const auto* object = callback.m_collisionObject;
    const Body3DHandle handle = impl_->handle_for(object);
    if (!handle) return true;
    result.hit = true;
    result.body = handle;
    result.position = {callback.m_hitPointWorld.x(), callback.m_hitPointWorld.y(),
                       callback.m_hitPointWorld.z()};
    result.normal = {callback.m_hitNormalWorld.x(), callback.m_hitNormalWorld.y(),
                     callback.m_hitNormalWorld.z()};
    result.fraction = callback.m_closestHitFraction;
    return true;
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

extern "C" ProteusPhysics3DResult proteus_physics3d_create_capsule(
    ProteusPhysics3DWorld *world, float x, float y, float z,
    float radius, float cylinder_height, float mass,
    ProteusPhysics3DBody *body_out) try {
    if (body_out) *body_out = 0;
    if (!world || !body_out || !std::isfinite(x) || !std::isfinite(y) ||
        !std::isfinite(z) || !std::isfinite(radius) || radius <= 0 ||
        !std::isfinite(cylinder_height) || cylinder_height <= 0 ||
        !std::isfinite(mass) || mass < 0)
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    const ProteusPhysics3DBody body = world->world.create_capsule(
        {x, y, z}, radius, cylinder_height, mass);
    if (!body) return PROTEUS_PHYSICS3D_RESOURCE_ERROR;
    *body_out = body;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_resize_box(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float hx, float hy, float hz) try {
    if (!world || !body || !std::isfinite(hx) || !std::isfinite(hy) ||
        !std::isfinite(hz) || hx <= 0 || hy <= 0 || hz <= 0)
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::Vector3 position;
    if (!world->world.get_position(body, position)) return PROTEUS_PHYSICS3D_UNKNOWN_BODY;
    return world->world.resize_box(body, {hx, hy, hz}) ? PROTEUS_PHYSICS3D_OK :
                                                     PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_resize_sphere(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float radius) try {
    if (!world || !body || !std::isfinite(radius) || radius <= 0)
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::Vector3 position;
    if (!world->world.get_position(body, position)) return PROTEUS_PHYSICS3D_UNKNOWN_BODY;
    return world->world.resize_sphere(body, radius) ? PROTEUS_PHYSICS3D_OK :
                                                     PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_resize_capsule(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float radius, float cylinder_height) try {
    if (!world || !body || !std::isfinite(radius) || radius <= 0 ||
        !std::isfinite(cylinder_height) || cylinder_height <= 0)
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::Vector3 position;
    if (!world->world.get_position(body, position)) return PROTEUS_PHYSICS3D_UNKNOWN_BODY;
    return world->world.resize_capsule(body, radius, cylinder_height) ?
           PROTEUS_PHYSICS3D_OK : PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_destroy_body(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body) try {
    if (!world || !body) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    return world->world.destroy_body(body) ? PROTEUS_PHYSICS3D_OK : PROTEUS_PHYSICS3D_UNKNOWN_BODY;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_create_hinge(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body_a,
    ProteusPhysics3DBody body_b, float pax, float pay, float paz,
    float pbx, float pby, float pbz, float aax, float aay, float aaz,
    float abx, float aby, float abz, ProteusPhysics3DJoint *joint_out) try {
    if (joint_out) *joint_out = 0;
    if (!world || !joint_out || !body_a || !body_b || body_a == body_b ||
        !std::isfinite(pax) || !std::isfinite(pay) || !std::isfinite(paz) ||
        !std::isfinite(pbx) || !std::isfinite(pby) || !std::isfinite(pbz) ||
        !std::isfinite(aax) || !std::isfinite(aay) || !std::isfinite(aaz) ||
        !std::isfinite(abx) || !std::isfinite(aby) || !std::isfinite(abz) ||
        (aax == 0 && aay == 0 && aaz == 0) ||
        (abx == 0 && aby == 0 && abz == 0))
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    const auto joint = world->world.create_hinge(
        body_a, body_b, {pax, pay, paz}, {pbx, pby, pbz},
        {aax, aay, aaz}, {abx, aby, abz});
    if (!joint) return PROTEUS_PHYSICS3D_RESOURCE_ERROR;
    *joint_out = joint;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_destroy_joint(
    ProteusPhysics3DWorld *world, ProteusPhysics3DJoint joint) try {
    if (!world || !joint) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    return world->world.destroy_joint(joint) ? PROTEUS_PHYSICS3D_OK :
        PROTEUS_PHYSICS3D_UNKNOWN_JOINT;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" uint32_t proteus_physics3d_joint_count(
    const ProteusPhysics3DWorld *world) {
    return world ? world->world.joint_count() : 0;
}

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

extern "C" ProteusPhysics3DResult proteus_physics3d_set_position(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float x, float y, float z) try {
    if (!world || !body || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    return world->world.set_position(body, {x, y, z}) ? PROTEUS_PHYSICS3D_OK :
        PROTEUS_PHYSICS3D_UNKNOWN_BODY;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_get_contact_count(
    const ProteusPhysics3DWorld *world, uint32_t *count_out) try {
    if (!world || !count_out) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    *count_out = world->world.contact_count();
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_get_contact(
    const ProteusPhysics3DWorld *world, uint32_t index,
    ProteusPhysics3DContact *contact_out) try {
    if (!world || !contact_out) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::physics::ContactPoint3D contact{};
    if (!world->world.get_contact(index, contact)) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    contact_out->body_a = contact.body_a;
    contact_out->body_b = contact.body_b;
    contact_out->position_x = contact.position.x;
    contact_out->position_y = contact.position.y;
    contact_out->position_z = contact.position.z;
    contact_out->normal_x = contact.normal.x;
    contact_out->normal_y = contact.normal.y;
    contact_out->normal_z = contact.normal.z;
    contact_out->distance = contact.distance;
    contact_out->normal_impulse = contact.normal_impulse;
    return PROTEUS_PHYSICS3D_OK;
} catch (...) { return PROTEUS_PHYSICS3D_RESOURCE_ERROR; }

extern "C" ProteusPhysics3DResult proteus_physics3d_raycast(
    const ProteusPhysics3DWorld *world,
    float sx, float sy, float sz, float ex, float ey, float ez,
    ProteusPhysics3DRaycastHit *hit_out) try {
    if (!world || !hit_out) return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    proteus::physics::RaycastHit3D hit{};
    if (!world->world.raycast({sx, sy, sz}, {ex, ey, ez}, hit))
        return PROTEUS_PHYSICS3D_INVALID_ARGUMENT;
    hit_out->hit = hit.hit ? 1u : 0u;
    hit_out->body = hit.body;
    hit_out->position_x = hit.position.x;
    hit_out->position_y = hit.position.y;
    hit_out->position_z = hit.position.z;
    hit_out->normal_x = hit.normal.x;
    hit_out->normal_y = hit.normal.y;
    hit_out->normal_z = hit.normal.z;
    hit_out->fraction = hit.fraction;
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
