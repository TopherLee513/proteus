#include <proteus/physics3d.h>

int main(void) {
    ProteusPhysics3DWorld *world = 0;
    ProteusPhysics3DBody body = 0;
    ProteusPhysics3DBody sphere = 0;
    ProteusPhysics3DBody capsule = 0;
    float qx = 0, qy = 0, qz = 0, qw = 0;
    float px = 0, py = 0, pz = 0;
    float avx = 0, avy = 0, avz = 0;
    float friction = 0, restitution = 0;
    uint32_t contact_count = 0;
    ProteusPhysics3DContact contact;
    ProteusPhysics3DRaycastHit ray_hit;
    if (proteus_physics3d_world_create(0, -9.8f, 0, &world) != PROTEUS_PHYSICS3D_OK)
        return 1;
    if (proteus_physics3d_create_box(world, 0, 1, 0, .5f, .5f, .5f, 1, &body) !=
        PROTEUS_PHYSICS3D_OK) return 2;
    if (proteus_physics3d_create_sphere(world, 2, 1, 0, .5f, 1, &sphere) !=
        PROTEUS_PHYSICS3D_OK) return 3;
    if (proteus_physics3d_create_capsule(world, 4, 1, 0, .4f, 1.2f, 1,
                                         &capsule) != PROTEUS_PHYSICS3D_OK || !capsule)
        return 13;
    if (proteus_physics3d_set_position(world, body, 0, 1.5f, 0) !=
            PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_get_position(world, body, &px, &py, &pz) !=
            PROTEUS_PHYSICS3D_OK || py < 1.49f || py > 1.51f) return 15;
    if (proteus_physics3d_set_rotation(world, body, 0, 0, 0.70710678f,
                                       0.70710678f) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_get_rotation(world, body, &qx, &qy, &qz, &qw) !=
            PROTEUS_PHYSICS3D_OK) return 4;
    if (proteus_physics3d_set_angular_velocity(world, sphere, 0, 1, 0) !=
        PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_get_angular_velocity(world, sphere, &avx, &avy, &avz) !=
            PROTEUS_PHYSICS3D_OK || avy != 1) return 5;
    if (proteus_physics3d_set_friction(world, body, 0.6f) != PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_get_friction(world, body, &friction) !=
            PROTEUS_PHYSICS3D_OK || friction < 0.59f || friction > 0.61f) return 6;
    if (proteus_physics3d_set_restitution(world, body, 0.4f) !=
            PROTEUS_PHYSICS3D_OK ||
        proteus_physics3d_get_restitution(world, body, &restitution) !=
            PROTEUS_PHYSICS3D_OK || restitution < 0.39f || restitution > 0.41f)
        return 7;
    if (proteus_physics3d_step(world, 1.0f / 60.0f, 1, 1.0f / 60.0f) !=
        PROTEUS_PHYSICS3D_OK) return 8;
    if (proteus_physics3d_get_contact_count(world, &contact_count) !=
        PROTEUS_PHYSICS3D_OK) return 9;
    if (contact_count > 0 && proteus_physics3d_get_contact(world, 0, &contact) !=
        PROTEUS_PHYSICS3D_OK) return 10;
    if (contact_count == 0 && proteus_physics3d_get_contact(world, 0, &contact) !=
        PROTEUS_PHYSICS3D_INVALID_ARGUMENT) return 11;
    if (proteus_physics3d_raycast(world, 4, 5, 0, 4, -2, 0, &ray_hit) !=
            PROTEUS_PHYSICS3D_OK || !ray_hit.hit || ray_hit.body != capsule) return 14;
    if (proteus_physics3d_body_count(world) != 3) return 12;
    proteus_physics3d_world_destroy(world);
    return 0;
}
