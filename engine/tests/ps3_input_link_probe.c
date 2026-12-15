#include "proteus/input_ps3.h"

int main(void) {
    ProteusPS3InputState state = {0};
    (void)proteus_ps3_input_poll(0, &state);
    (void)proteus_ps3_input_set_pressure_mode(0, 0);
    (void)proteus_ps3_input_set_sensor_mode(0, 0);
    (void)proteus_ps3_input_set_rumble(0, 0, 0);
    return 0;
}
