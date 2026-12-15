#include "proteus/input_wiiu.h"

int main(void) {
    ProteusWiiUInputState state = {0};
    (void)proteus_wiiu_input_poll(&state);
    (void)proteus_wiiu_input_rumble(0);
    return 0;
}
