#include <proteus/physics2d.h>

int main(void) {
    ProteusPhysics2DWorld *world = NULL;
    ProteusPhysics2DBody body = 0;
    if (proteus_physics2d_world_create(0.0f, -9.8f, &world) != PROTEUS_PHYSICS2D_OK)
        return 1;
    if (proteus_physics2d_create_box(world, 0.0f, 2.0f, 0.5f, 0.5f, 1, 1.0f, &body) !=
        PROTEUS_PHYSICS2D_OK) {
        proteus_physics2d_world_destroy(world);
        return 2;
    }
    proteus_physics2d_world_destroy(world);
    return body != 0 ? 0 : 3;
}
