#include <reactphysics3d/reactphysics3d.h>

int main() {
    rp3d::PhysicsCommon common;
    rp3d::PhysicsWorld *world = common.createPhysicsWorld();
    if (!world) return 1;
    common.destroyPhysicsWorld(world);
    return 0;
}
