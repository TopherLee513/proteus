#include <ode/ode.h>

extern "C" void proteus_ode_link_probe() {
    dInitODE2(0);
    const dWorldID world = dWorldCreate();
    dWorldSetGravity(world, 0.0, -9.8, 0.0);
    dWorldQuickStep(world, 1.0 / 60.0);
    dWorldDestroy(world);
    dCloseODE();
}
