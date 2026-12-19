#ifndef PROTEUS_PHYSICS2D_H
#define PROTEUS_PHYSICS2D_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProteusPhysics2DWorld ProteusPhysics2DWorld;
typedef uint64_t ProteusPhysics2DBody;

typedef enum ProteusPhysics2DResult {
    PROTEUS_PHYSICS2D_OK = 0,
    PROTEUS_PHYSICS2D_INVALID_ARGUMENT = 1,
    PROTEUS_PHYSICS2D_RESOURCE_ERROR = 2,
    PROTEUS_PHYSICS2D_UNKNOWN_BODY = 3
} ProteusPhysics2DResult;

/** @file physics2d.h
 * Optional Box2D-backed rigid-body simulation API. Available when the Engine
 * is configured with PROTEUS_ENGINE_ENABLE_BOX2D. The API uses opaque worlds
 * and stable Proteus body handles; Box2D headers are not required by callers.
 */

/** Return the version of this optional C ABI. */
uint32_t proteus_physics2d_api_version(void);
/** Create a world; on success, stores its handle in world_out. */
ProteusPhysics2DResult proteus_physics2d_world_create(
    float gravity_x, float gravity_y, ProteusPhysics2DWorld **world_out);
/** Destroy a world and all bodies it owns. NULL is accepted. */
void proteus_physics2d_world_destroy(ProteusPhysics2DWorld *world);
/** Create an axis-aligned box; half extents and density must be positive. */
ProteusPhysics2DResult proteus_physics2d_create_box(
    ProteusPhysics2DWorld *world, float position_x, float position_y,
    float half_width, float half_height, int dynamic_body, float density,
    ProteusPhysics2DBody *body_out);
/** Resize an existing box while preserving its body and linear velocity. */
ProteusPhysics2DResult proteus_physics2d_resize_box(
    ProteusPhysics2DWorld *world, ProteusPhysics2DBody body,
    float half_width, float half_height);
/** Destroy a body handle belonging to world. */
ProteusPhysics2DResult proteus_physics2d_destroy_body(
    ProteusPhysics2DWorld *world, ProteusPhysics2DBody body);
/** Set the body's linear velocity in world units per second. */
ProteusPhysics2DResult proteus_physics2d_set_linear_velocity(
    ProteusPhysics2DWorld *world, ProteusPhysics2DBody body,
    float velocity_x, float velocity_y);
/** Read the body's current world position. */
ProteusPhysics2DResult proteus_physics2d_get_position(
    const ProteusPhysics2DWorld *world, ProteusPhysics2DBody body,
    float *position_x_out, float *position_y_out);
/** Read the body's current linear velocity. */
ProteusPhysics2DResult proteus_physics2d_get_linear_velocity(
    const ProteusPhysics2DWorld *world, ProteusPhysics2DBody body,
    float *velocity_x_out, float *velocity_y_out);
/** Advance the simulation by a positive finite timestep. */
ProteusPhysics2DResult proteus_physics2d_step(
    ProteusPhysics2DWorld *world, float delta_seconds,
    uint32_t velocity_iterations, uint32_t position_iterations);
/** Return the number of live bodies, or zero for a NULL world. */
uint32_t proteus_physics2d_body_count(const ProteusPhysics2DWorld *world);

#ifdef __cplusplus
}
#endif

#endif
