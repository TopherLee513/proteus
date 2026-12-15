#include "proteus/input_libogc.h"

int main(void) {
    ProteusPADState states[4] = {{0}};
    (void)proteus_pad_scan(states);
    (void)proteus_pad_rumble(0, 0);
    return 0;
}
