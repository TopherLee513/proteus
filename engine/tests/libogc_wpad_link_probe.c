#include "proteus/input_libogc.h"

int main(void) {
    ProteusWPADState states[4] = {{0}};
    (void)proteus_wpad_configure(0);
    (void)proteus_wpad_scan(states);
    (void)proteus_wpad_rumble(0, 0);
    return 0;
}
