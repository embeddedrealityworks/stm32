#pragma once
// L0 (RM0367, RM0376, RM0377): SYSCLK up to 32 MHz from MSI 2.097 MHz at reset,
// in VOS range 2 (16 MHz) until raised. HSI16 can be divided by 4 (hsi_div 4).
#include <stm32/clock/cfgr_mul.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line> struct l0 : cfgr_mul<true> {};
} // namespace erworks::stm32::clock
