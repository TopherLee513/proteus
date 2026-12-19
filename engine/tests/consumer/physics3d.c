#include <proteus/physics3d.h>

int main(void) {
    ProteusPhysics3DWorld *world = 0;
    ProteusPhysics3DBody body = 0;
    ProteusPhysics3DBody sphere = 0;
    if (proteus_physics3d_world_create(0, -9.8f, 0, &world) != PROTEUS_PHYSICS3D_OK)
        return 1;
    if (proteus_physics3d_create_box(world, 0, 1, 0, .5f, .5f, .5f, 1, &body) !=
        PROTEUS_PHYSICS3D_OK) return 2;
    if (proteus_physics3d_create_sphere(world, 2, 1, 0, .5f, 1, &sphere) !=
        PROTEUS_PHYSICS3D_OK) return 3;
    if (proteus_physics3d_step(world, 1.0f / 60.0f, 1, 1.0f / 60.0f) !=
        PROTEUS_PHYSICS3D_OK) return 4;
    if (proteus_physics3d_body_count(world) != 2) return 5;
    proteus_physics3d_world_destroy(world);
    return 0;
}
