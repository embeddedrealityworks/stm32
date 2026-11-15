#pragma once
// L1 (RM0038): SYSCLK up to 32 MHz from MSI 2.097 MHz at reset, in VOS range 2
// (16 MHz) until raised; flash wait states need 64-bit access (ACC64).
#include <stm32/clock/cfgr_mul.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line> struct l1 : cfgr_mul<false> {};
} // namespace erworks::stm32::clock
