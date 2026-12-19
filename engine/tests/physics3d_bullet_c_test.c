#include <proteus/physics3d.h>

#include <math.h>
#include <stdio.h>

int main(void) {
    ProteusPhysics3DWorld *world = 0;
    ProteusPhysics3DBody body = 0;
    ProteusPhysics3DBody sphere = 0;
    ProteusPhysics3DBody capsule = 0;
    ProteusPhysics3DBody hinge_anchor = 0;
    ProteusPhysics3DBody hinge_arm = 0;
    ProteusPhysics3DJoint hinge = 0;
    ProteusPhysics3DBody invalid_body = 0;
    float x = 0, y = 0, z = 0;
    float vx = 0, vy = 0, vz = 0;
    float avx = 0, avy = 0, avz = 0;
    float friction = 0, restitution = 0;
    uint32_t contact_count = 99;
    ProteusPhysics3DContact contact;
    ProteusPhysics3DRaycastHit ray_hit;
    float qx = 0, qy = 0, qz = 0, qw = 0;
    if (proteus_physics3d_api_version() != 1) return 1;
    if (proteus_physics3d_world_create(0, -9.8f, 0, &world) != PROTEUS_PHYSICS3D_OK)
        return 2;
    if (proteus_physics3d_create_box(world, 0, 2, 0, 0.5f, 0.5f, 0.5f,
                                     1, &body) != PROTEUS_PHYSICS3D_OK || !body) return 3;
    if (proteus_physics3d_set_position(world, body, 0, 2.5f, 0) !=
            PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_set_position(world, body, 0, INFINITY, 0) !=
            PROTEUS_PHYSICS3D_INVALID_ARGUMENT) return 30;
    if (proteus_physics3d_create_sphere(world, 2, 2, 0, 0.5f, 1, &sphere) !=
        PROTEUS_PHYSICS3D_OK || !sphere) return 11;
    if (proteus_physics3d_create_capsule(world, 4, 2, 0, 0.4f, 1.2f, 1,
                                          &capsule) != PROTEUS_PHYSICS3D_OK || !capsule)
        return 25;
    if (proteus_physics3d_resize_box(world, body, 0.75f, 0.5f, 0.25f) !=
            PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_resize_sphere(world, sphere, 0.75f) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_resize_capsule(world, capsule, 0.5f, 1.5f) !=
            PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_resize_sphere(world, body, 1.0f) !=
            PROTEUS_PHYSICS3D_INVALID_ARGUMENT ||
        proteus_physics3d_resize_box(world, 999999, 1, 1, 1) !=
            PROTEUS_PHYSICS3D_UNKNOWN_BODY ||
        proteus_physics3d_resize_capsule(world, capsule, 0, 1) !=
            PROTEUS_PHYSICS3D_INVALID_ARGUMENT) return 31;
    if (proteus_physics3d_create_capsule(world, 4, 2, 0, 0.4f, 0, 1,
                                          &invalid_body) != PROTEUS_PHYSICS3D_INVALID_ARGUMENT ||
        invalid_body != 0) return 26;
    if (proteus_physics3d_raycast(world, 4, 5, 0, 4, 0, 0, &ray_hit) !=
            PROTEUS_PHYSICS3D_OK || !ray_hit.hit || ray_hit.body != capsule ||
        proteus_physics3d_raycast(world, 10, 5, 0, 10, 0, 0, &ray_hit) !=
            PROTEUS_PHYSICS3D_OK || ray_hit.hit || ray_hit.body != 0) return 28;
    if (proteus_physics3d_raycast(world, 0, 0, 0, 0, 0, 0, &ray_hit) !=
        PROTEUS_PHYSICS3D_INVALID_ARGUMENT) return 29;
    if (proteus_physics3d_create_sphere(world, 0, 0, 0, 0, 1, &invalid_body) !=
        PROTEUS_PHYSICS3D_INVALID_ARGUMENT || invalid_body != 0) return 12;
    if (proteus_physics3d_set_rotation(world, sphere, 0, 0, 2, 2) !=
        PROTEUS_PHYSICS3D_OK) return 14;
    if (proteus_physics3d_get_rotation(world, sphere, &qx, &qy, &qz, &qw) !=
        PROTEUS_PHYSICS3D_OK || fabsf(qz - 0.70710678f) > 0.0001f ||
        fabsf(qw - 0.70710678f) > 0.0001f) return 15;
    if (proteus_physics3d_set_rotation(world, sphere, 0, 0, 0, 0) !=
        PROTEUS_PHYSICS3D_INVALID_ARGUMENT) return 16;
    if (proteus_physics3d_set_rotation(world, sphere, 0, 0, INFINITY, 1) !=
        PROTEUS_PHYSICS3D_INVALID_ARGUMENT) return 17;
    if (proteus_physics3d_set_angular_velocity(world, sphere, 0, 2, 0) !=
        PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_get_angular_velocity(world, sphere, &avx, &avy, &avz) !=
            PROTEUS_PHYSICS3D_OK || avx != 0 || avy != 2 || avz != 0) return 18;
    if (proteus_physics3d_set_angular_velocity(world, sphere, 0, INFINITY, 0) !=
        PROTEUS_PHYSICS3D_INVALID_ARGUMENT) return 19;
    if (proteus_physics3d_set_friction(world, body, 0.8f) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_get_friction(world, body, &friction) != PROTEUS_PHYSICS3D_OK ||
        fabsf(friction - 0.8f) > 0.0001f) return 20;
    if (proteus_physics3d_set_friction(world, body, -1.0f) !=
        PROTEUS_PHYSICS3D_INVALID_ARGUMENT) return 21;
    if (proteus_physics3d_set_restitution(world, body, 0.75f) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_get_restitution(world, body, &restitution) !=
            PROTEUS_PHYSICS3D_OK || fabsf(restitution - 0.75f) > 0.0001f) return 22;
    if (proteus_physics3d_set_restitution(world, body, 1.1f) !=
        PROTEUS_PHYSICS3D_INVALID_ARGUMENT) return 23;
    if (proteus_physics3d_create_box(world, 0, 0, 0, 1, 0, 1,
                                     1, &invalid_body) != PROTEUS_PHYSICS3D_INVALID_ARGUMENT ||
        invalid_body != 0) return 4;
    if (proteus_physics3d_set_linear_velocity(world, body, 0, -1, 0) !=
        PROTEUS_PHYSICS3D_OK) return 9;
    if (proteus_physics3d_get_linear_velocity(world, body, &vx, &vy, &vz) !=
        PROTEUS_PHYSICS3D_OK || vx != 0 || vy != -1 || vz != 0) return 10;
    if (proteus_physics3d_step(world, 1.0f / 30.0f, 1, 1.0f / 60.0f) !=
        PROTEUS_PHYSICS3D_OK) return 5;
    if (proteus_physics3d_get_contact_count(world, &contact_count) !=
            PROTEUS_PHYSICS3D_OK || contact_count != 0 ||
        proteus_physics3d_get_contact(world, 0, &contact) !=
            PROTEUS_PHYSICS3D_INVALID_ARGUMENT) return 24;
    ProteusPhysics3DResult position_result =
        proteus_physics3d_get_position(world, body, &x, &y, &z);
    if (position_result != PROTEUS_PHYSICS3D_OK ||
        !isfinite(x) || !isfinite(y) || !isfinite(z) || y >= 2.5f) {
        fprintf(stderr, "position result=%d xyz=%f,%f,%f body=%llu\n",
                (int)position_result, x, y, z, (unsigned long long)body);
        return 6;
    }
    if (proteus_physics3d_destroy_body(world, body) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_get_position(world, body, &x, &y, &z) !=
            PROTEUS_PHYSICS3D_UNKNOWN_BODY ||
        proteus_physics3d_set_position(world, body, 0, 1, 0) !=
            PROTEUS_PHYSICS3D_UNKNOWN_BODY ||
        proteus_physics3d_get_linear_velocity(world, body, &vx, &vy, &vz) !=
            PROTEUS_PHYSICS3D_UNKNOWN_BODY ||
        proteus_physics3d_get_rotation(world, body, &qx, &qy, &qz, &qw) !=
            PROTEUS_PHYSICS3D_UNKNOWN_BODY ||
        proteus_physics3d_get_angular_velocity(world, body, &avx, &avy, &avz) !=
            PROTEUS_PHYSICS3D_UNKNOWN_BODY ||
        proteus_physics3d_get_friction(world, body, &friction) !=
            PROTEUS_PHYSICS3D_UNKNOWN_BODY ||
        proteus_physics3d_get_restitution(world, body, &restitution) !=
            PROTEUS_PHYSICS3D_UNKNOWN_BODY) return 7;
    if (proteus_physics3d_body_count(world) != 2) return 8;
    if (proteus_physics3d_destroy_body(world, sphere) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_body_count(world) != 1) return 13;
    if (proteus_physics3d_destroy_body(world, capsule) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_body_count(world) != 0) return 27;
    if (proteus_physics3d_create_box(world, 0, 0, 0, 0.25f, 0.25f, 0.25f,
                                     0, &hinge_anchor) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_create_box(world, 2, 0, 0, 0.25f, 0.25f, 0.25f,
                                     1, &hinge_arm) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_create_hinge(world, hinge_anchor, hinge_arm,
            1, 0, 0, -1, 0, 0, 0, 0, 1, 0, 0, 1, &hinge) !=
                PROTEUS_PHYSICS3D_OK || !hinge ||
        proteus_physics3d_joint_count(world) != 1) return 31;
    ProteusPhysics3DJoint invalid_joint = 0;
    if (proteus_physics3d_create_hinge(world, hinge_anchor, hinge_arm,
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, &invalid_joint) !=
                PROTEUS_PHYSICS3D_INVALID_ARGUMENT || invalid_joint != 0) return 32;
    if (proteus_physics3d_destroy_body(world, hinge_anchor) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_joint_count(world) != 0 ||
        proteus_physics3d_destroy_joint(world, hinge) !=
            PROTEUS_PHYSICS3D_UNKNOWN_JOINT) return 33;
    if (proteus_physics3d_destroy_body(world, hinge_arm) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_joint_count(world) != 0) return 34;
    proteus_physics3d_world_destroy(world);
    return 0;
}
