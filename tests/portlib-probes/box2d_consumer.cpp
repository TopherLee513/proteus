#include <box2d/box2d.h>

extern "C" void proteus_box2d_link_probe() {
    b2World world(b2Vec2(0.0f, -9.8f));
    b2BodyDef body_definition;
    world.CreateBody(&body_definition);
    world.Step(1.0f / 60.0f, 8, 3);
}
