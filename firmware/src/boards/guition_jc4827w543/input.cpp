#include "../../hal/input_hal.h"

namespace CLAWD_BOARD {

// BOOT is the only key and power.cpp owns it as the PWR button.
void input_hal_init(void) {}
bool input_hal_is_held(InputButton btn) { (void)btn; return false; }

}  // namespace CLAWD_BOARD
