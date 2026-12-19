#include <proteus/physics2d.h>

#include <math.h>
#include <stdlib.h>

int main(void) {
    ProteusPhysics2DWorld *world = NULL;
    ProteusPhysics2DBody body = 0;
    ProteusPhysics2DBody invalid_body = 0;
    float x = 0.0f;
    float y = 0.0f;
    if (proteus_physics2d_api_version() != 1) return 1;
    if (proteus_physics2d_world_create(0.0f, -9.8f, &world) != PROTEUS_PHYSICS2D_OK)
        return 2;
    if (proteus_physics2d_create_box(world, 0.0f, 2.0f, 0.5f, 0.5f, 1, 1.0f, &body) !=
        PROTEUS_PHYSICS2D_OK || body == 0) return 3;
    if (proteus_physics2d_resize_box(world, body, 0.75f, 0.25f) !=
            PROTEUS_PHYSICS2D_OK ||
        proteus_physics2d_resize_box(world, body, 0.0f, 1.0f) !=
            PROTEUS_PHYSICS2D_INVALID_ARGUMENT ||
        proteus_physics2d_resize_box(world, 999999, 1.0f, 1.0f) !=
            PROTEUS_PHYSICS2D_UNKNOWN_BODY) return 9;
    if (proteus_physics2d_create_box(world, 0.0f, 0.0f, 0.0f, 1.0f, 1, 1.0f, &invalid_body) !=
        PROTEUS_PHYSICS2D_INVALID_ARGUMENT) return 4;
    if (proteus_physics2d_step(world, 1.0f / 60.0f, 8, 3) != PROTEUS_PHYSICS2D_OK)
        return 5;
    if (proteus_physics2d_get_position(world, body, &x, &y) != PROTEUS_PHYSICS2D_OK ||
        !isfinite(x) || !isfinite(y) || y >= 2.0f) return 6;
    if (proteus_physics2d_destroy_body(world, body) != PROTEUS_PHYSICS2D_OK ||
        proteus_physics2d_get_position(world, body, &x, &y) != PROTEUS_PHYSICS2D_UNKNOWN_BODY)
        return 7;
    if (proteus_physics2d_body_count(world) != 0) return 8;
    proteus_physics2d_world_destroy(world);
    return 0;
}
