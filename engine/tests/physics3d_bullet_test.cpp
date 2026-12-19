#include <proteus/physics3d.hpp>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
void require(bool condition, const char* message) {
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
}

int main() {
    proteus::physics::PhysicsWorld3D world({0.0f, -9.8f, 0.0f});
    require(world.is_valid(), "finite gravity did not create world");
    const auto floor = world.create_box({0.0f, -0.5f, 0.0f}, {10.0f, 0.5f, 10.0f}, 0.0f);
    const auto body = world.create_box({0.0f, 4.0f, 0.0f}, {0.5f, 0.5f, 0.5f});
    const auto sphere = world.create_sphere({3.0f, 3.0f, 0.0f}, 0.5f);
    const auto capsule = world.create_capsule({10.0f, 3.0f, 0.0f}, 0.4f, 1.2f);
    require(floor != 0 && body != 0 && sphere != 0 && capsule != 0,
            "valid static box, dynamic box, sphere, or capsule was not created");
    require(world.create_box({}, {1.0f, 0.0f, 1.0f}) == 0,
            "zero half extent was accepted");
    require(world.create_sphere({}, 0.0f) == 0,
            "zero sphere radius was accepted");
    require(world.create_capsule({}, 0.0f, 1.0f) == 0 &&
            world.create_capsule({}, 0.5f, 0.0f) == 0,
            "invalid capsule dimensions were accepted");
    require(world.resize_box(body, {0.75f, 0.5f, 0.25f}) &&
            world.resize_sphere(sphere, 0.75f) &&
            world.resize_capsule(capsule, 0.5f, 1.5f),
            "matching collider resize was rejected");
    require(!world.resize_sphere(body, 1.0f) && !world.resize_box(sphere, {1, 1, 1}) &&
            !world.resize_capsule(capsule, -1.0f, 1.0f) &&
            !world.resize_box(99999, {1, 1, 1}),
            "wrong-shape, invalid, or stale collider resize was accepted");
    proteus::physics::PhysicsWorld3D resize_probe({0, 0, 0});
    const auto resize_probe_body = resize_probe.create_sphere({}, 0.25f, 0.0f);
    proteus::physics::RaycastHit3D resize_hit{};
    require(resize_probe_body &&
            resize_probe.raycast({0, 2.0f, 0}, {0, 0.5f, 0}, resize_hit) &&
            !resize_hit.hit && resize_probe.resize_sphere(resize_probe_body, 1.0f) &&
            resize_probe.raycast({0, 2.0f, 0}, {0, 0.5f, 0}, resize_hit) &&
            resize_hit.hit && resize_hit.body == resize_probe_body,
            "resized collider did not refresh broadphase query bounds");
    require(world.body_count() == 4, "body count did not match created bodies");
    require(world.set_position(body, {0.0f, 4.5f, 0.0f}),
            "finite position update was rejected");
    proteus::Vector3 teleported_position{};
    require(world.get_position(body, teleported_position) &&
            std::fabs(teleported_position.y - 4.5f) < 0.0001f,
            "body position update was not retained");
    require(!world.set_position(body,
            {0.0f, std::numeric_limits<float>::infinity(), 0.0f}),
            "non-finite position was accepted");
    proteus::physics::RaycastHit3D ray_hit{};
    require(world.raycast({10.0f, 5.0f, 0.0f}, {10.0f, 0.0f, 0.0f}, ray_hit),
            "valid capsule ray query was rejected");
    require(ray_hit.hit && ray_hit.body == capsule && ray_hit.normal.y > 0.9f &&
            ray_hit.fraction > 0.0f && ray_hit.fraction < 1.0f,
            "ray query did not report the closest capsule hit");
    require(world.raycast({100.0f, 5.0f, 0.0f}, {100.0f, 0.0f, 0.0f}, ray_hit) &&
            !ray_hit.hit && ray_hit.body == 0,
            "valid ray miss was not reported separately from invalid input");
    require(!world.raycast({1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, ray_hit) &&
            !world.raycast({0.0f, 0.0f, 0.0f},
                {std::numeric_limits<float>::infinity(), 0.0f, 0.0f}, ray_hit),
            "zero-length or non-finite ray was accepted");
    require(world.set_rotation(body, {0.0f, 0.0f, 2.0f, 2.0f}),
            "valid non-normalized quaternion was rejected");
    proteus::Quaternion rotation{};
    require(world.get_rotation(body, rotation), "body rotation lookup failed");
    require(std::fabs(rotation.z - 0.70710678f) < 0.0001f &&
            std::fabs(rotation.w - 0.70710678f) < 0.0001f,
            "body rotation was not normalized");
    require(!world.set_rotation(body, {0.0f, 0.0f, 0.0f, 0.0f}),
            "zero quaternion was accepted");
    require(!world.set_rotation(body,
            {0.0f, 0.0f, std::numeric_limits<float>::infinity(), 1.0f}),
            "non-finite quaternion was accepted");
    proteus::Vector3 velocity{};
    require(world.set_angular_velocity(sphere, {0.0f, 2.0f, 0.0f}),
            "finite angular velocity was rejected");
    require(world.get_angular_velocity(sphere, velocity),
            "angular velocity lookup failed");
    require(std::fabs(velocity.y - 2.0f) < 0.0001f,
            "angular velocity was not retained");
    require(!world.set_angular_velocity(sphere,
            {0.0f, std::numeric_limits<float>::infinity(), 0.0f}),
            "non-finite angular velocity was accepted");
    proteus::real_t material_value = 0;
    require(world.set_friction(body, 0.8f) && world.get_friction(body, material_value) &&
            std::fabs(material_value - 0.8f) < 0.0001f,
            "friction set/get failed");
    require(!world.set_friction(body, -0.1f) &&
            !world.set_friction(body, std::numeric_limits<float>::infinity()),
            "invalid friction was accepted");
    require(world.set_restitution(body, 0.75f) &&
            world.get_restitution(body, material_value) &&
            std::fabs(material_value - 0.75f) < 0.0001f,
            "restitution set/get failed");
    require(!world.set_restitution(body, -0.1f) && !world.set_restitution(body, 1.1f),
            "out-of-range restitution was accepted");
    proteus::Quaternion sphere_rotation{};
    require(world.get_rotation(sphere, sphere_rotation), "sphere rotation lookup failed");
    require(world.step(1.0f / 60.0f), "angular simulation step was rejected");
    require(world.get_rotation(sphere, sphere_rotation), "sphere rotation lookup failed after step");
    require(std::fabs(sphere_rotation.y) > 0.001f,
            "angular velocity did not update body orientation");
    for (int i = 1; i < 120; ++i)
        require(world.step(1.0f / 60.0f), "fixed timestep was rejected");
    proteus::Vector3 position{};
    require(world.get_position(body, position), "body position lookup failed");
    require(world.get_linear_velocity(body, velocity), "body velocity lookup failed");
    require(position.y > 0.2f && position.y < 1.3f,
            "falling body did not settle above floor");
    require(std::fabs(velocity.y) < 0.3f, "settled body retained excessive speed");
    const uint32_t contact_total = world.contact_count();
    require(contact_total > 0, "settled bodies did not report contact points");
    proteus::physics::ContactPoint3D contact{};
    require(world.get_contact(0, contact), "first contact query failed");
    require((contact.body_a == floor || contact.body_a == body || contact.body_a == sphere) &&
            (contact.body_b == floor || contact.body_b == body || contact.body_b == sphere) &&
            contact.body_a != contact.body_b && contact.distance <= 0.0f,
            "contact record has invalid body handles or penetration distance");
    require(!world.get_contact(contact_total, contact),
            "out-of-range contact index was accepted");
    require(world.get_position(sphere, position), "sphere position lookup failed");
    require(position.y > 0.2f && position.y < 1.3f,
            "sphere did not settle above floor");
    require(!world.step(std::numeric_limits<float>::infinity()),
            "non-finite timestep was accepted");
    require(world.destroy_body(body), "body destruction failed");
    require(!world.get_position(body, position), "destroyed handle still resolved");
    require(!world.get_rotation(body, rotation), "destroyed rotation handle still resolved");
    require(!world.get_angular_velocity(body, velocity),
            "destroyed angular velocity handle still resolved");
    require(!world.set_position(body, {}), "destroyed body accepted a position update");
    require(!world.get_friction(body, material_value) &&
            !world.get_restitution(body, material_value),
            "destroyed material handle still resolved");
    require(world.body_count() == 3, "destroyed body remains counted");
    require(world.destroy_body(sphere), "sphere destruction failed");
    require(world.body_count() == 2, "destroyed sphere remains counted");
    require(world.destroy_body(capsule), "capsule destruction failed");
    require(world.body_count() == 1, "destroyed capsule remains counted");

    proteus::physics::PhysicsWorld3D bounce_world({0.0f, -9.8f, 0.0f});
    const auto bounce_floor = bounce_world.create_box(
        {0.0f, -0.5f, 0.0f}, {5.0f, 0.5f, 5.0f}, 0.0f);
    const auto bouncing_sphere = bounce_world.create_sphere({0.0f, 2.0f, 0.0f}, 0.5f);
    require(bounce_floor != 0 && bouncing_sphere != 0,
            "bounce test bodies were not created");
    require(bounce_world.set_restitution(bounce_floor, 1.0f) &&
            bounce_world.set_restitution(bouncing_sphere, 1.0f),
            "elastic material setup failed");
    for (int i = 0; i < 36; ++i)
        require(bounce_world.step(1.0f / 60.0f), "bounce simulation step failed");
    require(bounce_world.get_linear_velocity(bouncing_sphere, velocity),
            "bounce velocity lookup failed");
    require(velocity.y > 0.1f,
            "restitution did not produce upward velocity after floor contact");

    const auto slide_velocity = [](float friction) {
        proteus::physics::PhysicsWorld3D slide_world({0.0f, -9.8f, 0.0f});
        const auto floor = slide_world.create_box(
            {0.0f, -0.5f, 0.0f}, {5.0f, 0.5f, 5.0f}, 0.0f);
        const auto slider = slide_world.create_box(
            {0.0f, 0.5f, 0.0f}, {0.5f, 0.5f, 0.5f});
        if (!floor || !slider || !slide_world.set_friction(floor, friction) ||
            !slide_world.set_friction(slider, friction) ||
            !slide_world.set_linear_velocity(slider, {4.0f, 0.0f, 0.0f})) return -1.0f;
        for (int i = 0; i < 120; ++i)
            if (!slide_world.step(1.0f / 60.0f)) return -1.0f;
        proteus::Vector3 slide_speed{};
        if (!slide_world.get_linear_velocity(slider, slide_speed)) return -1.0f;
        return std::fabs(slide_speed.x);
    };
    const float slick_speed = slide_velocity(0.0f);
    const float rough_speed = slide_velocity(1.0f);
    require(slick_speed > 3.5f && rough_speed < slick_speed * 0.5f,
            "surface friction did not reduce sliding speed");

    proteus::physics::PhysicsWorld3D filter_world({0.0f, 0.0f, 0.0f});
    const auto filter_floor = filter_world.create_box({0.0f, 0.0f, 0.0f},
        {1.0f, 1.0f, 1.0f}, 0.0f);
    const auto filter_body = filter_world.create_box({0.0f, 0.0f, 0.0f},
        {0.5f, 0.5f, 0.5f}, 1.0f);
    require(filter_floor && filter_body &&
            filter_world.set_collision_filter(filter_floor, 0x0002, 0x0002) &&
            filter_world.set_collision_filter(filter_body, 0x0001, 0xffff),
            "collision filter setup failed");
    require(filter_world.step(1.0f / 60.0f) && filter_world.contact_count() == 0,
            "non-matching collision layers still generated contacts");
    require(filter_world.set_collision_filter(filter_floor, 0x0002, 0x0001) &&
            filter_world.set_collision_filter(filter_body, 0x0001, 0x0002) &&
            filter_world.step(1.0f / 60.0f) && filter_world.contact_count() > 0,
            "reciprocal collision masks did not restore contacts");
    require(!filter_world.set_collision_filter(filter_body, 0, 0xffff),
            "zero collision layer was accepted");

    proteus::physics::PhysicsWorld3D hinge_world({0, 0, 0});
    const auto hinge_anchor = hinge_world.create_box({0, 0, 0}, {0.25f, 0.25f, 0.25f}, 0);
    const auto hinge_arm = hinge_world.create_box({2, 0, 0}, {0.25f, 0.25f, 0.25f}, 1);
    require(hinge_anchor && hinge_arm, "hinge test bodies were not created");
    const auto hinge = hinge_world.create_hinge(hinge_anchor, hinge_arm,
        {1, 0, 0}, {-1, 0, 0});
    require(hinge && hinge_world.joint_count() == 1,
            "valid hinge constraint was not registered");
    require(hinge_world.set_linear_velocity(hinge_arm, {0, -1.5f, 0}) &&
            hinge_world.resize_box(hinge_arm, {0.5f, 0.25f, 0.25f}) &&
            hinge_world.get_linear_velocity(hinge_arm, velocity) &&
            std::fabs(velocity.y + 1.5f) < 0.0001f &&
            hinge_world.joint_count() == 1,
            "resizing changed body velocity or destroyed its hinge registration");
    require(!hinge_world.create_hinge(hinge_anchor, hinge_arm,
                {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 1}) &&
            !hinge_world.create_hinge(hinge_anchor, hinge_anchor,
                {}, {}, {0, 0, 1}, {0, 0, 1}) &&
            !hinge_world.create_hinge(99999, hinge_arm,
                {}, {}, {0, 0, 1}, {0, 0, 1}),
            "invalid hinge axes or body references were accepted");
    require(hinge_world.set_linear_velocity(hinge_arm, {0, -1.5f, 0}),
            "hinge arm velocity setup failed");
    for (int i = 0; i < 30; ++i)
        require(hinge_world.step(1.0f / 60.0f), "hinge simulation step failed");
    proteus::Vector3 hinge_position{};
    require(hinge_world.get_position(hinge_arm, hinge_position) &&
            std::fabs(std::sqrt((hinge_position.x - 1.0f) *
                                (hinge_position.x - 1.0f) +
                                hinge_position.y * hinge_position.y) - 1.0f) < 0.03f,
            "hinge did not preserve the arm's pivot distance");
    require(hinge_world.destroy_body(hinge_anchor) &&
            hinge_world.joint_count() == 0 &&
            !hinge_world.destroy_joint(hinge),
            "destroying a body did not retire its attached hinge");

    const auto free_anchor = hinge_world.create_box({0, 0, 0}, {1, 1, 1}, 0);
    const auto free_arm = hinge_world.create_box({2, 0, 0}, {1, 1, 1}, 1);
    const auto removable_hinge = hinge_world.create_hinge(free_anchor, free_arm,
        {1, 0, 0}, {-1, 0, 0});
    require(removable_hinge && hinge_world.destroy_joint(removable_hinge) &&
            hinge_world.joint_count() == 0 &&
            !hinge_world.destroy_joint(removable_hinge),
            "explicit hinge destruction or stale-handle rejection failed");
    return 0;
}
