#include <Jolt/Jolt.h>
#include <Jolt/Math/Vec3.h>

int main() {
    const JPH::Vec3 position(1.0f, 2.0f, 3.0f);
    return position.GetX() == 1.0f && position.GetY() == 2.0f &&
        position.GetZ() == 3.0f ? 0 : 1;
}
