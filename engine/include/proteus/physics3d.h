#ifndef PROTEUS_PHYSICS3D_H
#define PROTEUS_PHYSICS3D_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProteusPhysics3DWorld ProteusPhysics3DWorld;
typedef uint64_t ProteusPhysics3DBody;
typedef uint64_t ProteusPhysics3DJoint;

/** One touching contact point; normal points from body_b toward body_a.
 * Contact data is a snapshot and should be requeried after each simulation step.
 */
typedef struct ProteusPhysics3DContact {
    ProteusPhysics3DBody body_a;
    ProteusPhysics3DBody body_b;
    float position_x, position_y, position_z;
    float normal_x, normal_y, normal_z;
    float distance;
    float normal_impulse;
} ProteusPhysics3DContact;

/** Closest shape hit along a finite ray segment; hit is 0 or 1. */
typedef struct ProteusPhysics3DRaycastHit {
    uint32_t hit;
    ProteusPhysics3DBody body;
    float position_x, position_y, position_z;
    float normal_x, normal_y, normal_z;
    float fraction;
} ProteusPhysics3DRaycastHit;

typedef enum ProteusPhysics3DResult {
    PROTEUS_PHYSICS3D_OK = 0,
    PROTEUS_PHYSICS3D_INVALID_ARGUMENT = 1,
    PROTEUS_PHYSICS3D_UNKNOWN_BODY = 2,
    PROTEUS_PHYSICS3D_RESOURCE_ERROR = 3,
    PROTEUS_PHYSICS3D_UNKNOWN_JOINT = 4
} ProteusPhysics3DResult;

/** Optional Bullet adapter C ABI. See physics3d.hpp for behavior details. */
uint32_t proteus_physics3d_api_version(void);
ProteusPhysics3DResult proteus_physics3d_world_create(
    float gravity_x, float gravity_y, float gravity_z,
    ProteusPhysics3DWorld **world_out);
void proteus_physics3d_world_destroy(ProteusPhysics3DWorld *world);
ProteusPhysics3DResult proteus_physics3d_create_box(
    ProteusPhysics3DWorld *world, float position_x, float position_y,
    float position_z, float half_x, float half_y, float half_z,
    float mass, ProteusPhysics3DBody *body_out);
/** Create a sphere with positive radius; zero mass creates a static body. */
ProteusPhysics3DResult proteus_physics3d_create_sphere(
    ProteusPhysics3DWorld *world, float position_x, float position_y,
    float position_z, float radius, float mass, ProteusPhysics3DBody *body_out);
/** Create a Y-axis capsule with positive radius/height; zero mass is static. */
ProteusPhysics3DResult proteus_physics3d_create_capsule(
    ProteusPhysics3DWorld *world, float position_x, float position_y,
    float position_z, float radius, float cylinder_height, float mass,
    ProteusPhysics3DBody *body_out);
/** Resize the matching primitive while preserving body state and constraints. */
ProteusPhysics3DResult proteus_physics3d_resize_box(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float half_x, float half_y, float half_z);
ProteusPhysics3DResult proteus_physics3d_resize_sphere(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float radius);
ProteusPhysics3DResult proteus_physics3d_resize_capsule(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float radius, float cylinder_height);
ProteusPhysics3DResult proteus_physics3d_destroy_body(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body);
/** Create a free hinge with local pivots and local axes for each body. */
ProteusPhysics3DResult proteus_physics3d_create_hinge(
    ProteusPhysics3DWorld *world,
    ProteusPhysics3DBody body_a, ProteusPhysics3DBody body_b,
    float pivot_ax, float pivot_ay, float pivot_az,
    float pivot_bx, float pivot_by, float pivot_bz,
    float axis_ax, float axis_ay, float axis_az,
    float axis_bx, float axis_by, float axis_bz,
    ProteusPhysics3DJoint *joint_out);
ProteusPhysics3DResult proteus_physics3d_destroy_joint(
    ProteusPhysics3DWorld *world, ProteusPhysics3DJoint joint);
uint32_t proteus_physics3d_joint_count(const ProteusPhysics3DWorld *world);
/** Set/get body orientation; quaternion order is x,y,z,w and is normalized. */
ProteusPhysics3DResult proteus_physics3d_set_rotation(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float x, float y, float z, float w);
ProteusPhysics3DResult proteus_physics3d_get_rotation(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float *x_out, float *y_out, float *z_out, float *w_out);
ProteusPhysics3DResult proteus_physics3d_set_linear_velocity(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float velocity_x, float velocity_y, float velocity_z);
ProteusPhysics3DResult proteus_physics3d_get_linear_velocity(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float *velocity_x_out, float *velocity_y_out, float *velocity_z_out);
/** Set/get nonnegative surface friction; Bullet's default is 0.5. */
ProteusPhysics3DResult proteus_physics3d_set_friction(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float friction);
ProteusPhysics3DResult proteus_physics3d_get_friction(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float *friction_out);
/** Set/get normalized bounce coefficient in [0, 1]. */
ProteusPhysics3DResult proteus_physics3d_set_restitution(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float restitution);
ProteusPhysics3DResult proteus_physics3d_get_restitution(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body, float *restitution_out);
ProteusPhysics3DResult proteus_physics3d_set_angular_velocity(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float velocity_x, float velocity_y, float velocity_z);
ProteusPhysics3DResult proteus_physics3d_get_angular_velocity(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float *velocity_x_out, float *velocity_y_out, float *velocity_z_out);
ProteusPhysics3DResult proteus_physics3d_get_position(
    const ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float *x_out, float *y_out, float *z_out);
/** Teleport a body while refreshing its collision broadphase state. */
ProteusPhysics3DResult proteus_physics3d_set_position(
    ProteusPhysics3DWorld *world, ProteusPhysics3DBody body,
    float position_x, float position_y, float position_z);
/** Query contacts from the most recently completed simulation step. */
ProteusPhysics3DResult proteus_physics3d_get_contact_count(
    const ProteusPhysics3DWorld *world, uint32_t *count_out);
ProteusPhysics3DResult proteus_physics3d_get_contact(
    const ProteusPhysics3DWorld *world, uint32_t index,
    ProteusPhysics3DContact *contact_out);
/** Cast a finite segment; valid misses return OK with hit=0. */
ProteusPhysics3DResult proteus_physics3d_raycast(
    const ProteusPhysics3DWorld *world,
    float start_x, float start_y, float start_z,
    float end_x, float end_y, float end_z,
    ProteusPhysics3DRaycastHit *hit_out);
ProteusPhysics3DResult proteus_physics3d_step(
    ProteusPhysics3DWorld *world, float delta_seconds,
    uint32_t max_substeps, float fixed_timestep);
uint32_t proteus_physics3d_body_count(const ProteusPhysics3DWorld *world);

#ifdef __cplusplus
}
#endif
#endif
