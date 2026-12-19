#include <btBulletDynamicsCommon.h>

int main() {
    btDefaultCollisionConfiguration configuration;
    btCollisionDispatcher dispatcher(&configuration);
    btDbvtBroadphase broadphase;
    btSequentialImpulseConstraintSolver solver;
    btDiscreteDynamicsWorld world(&dispatcher, &broadphase, &solver, &configuration);
    world.setGravity(btVector3(0.0f, -9.8f, 0.0f));
    world.stepSimulation(1.0f / 60.0f);
    return 0;
}
