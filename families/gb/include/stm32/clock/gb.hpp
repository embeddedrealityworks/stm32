#pragma once
// GB: the G4 RCC, FLASH and PWR (same register layout), so the G4 limits.
#include <stm32/clock/g4.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line> struct gb : pllr<g4_limits> {};
} // namespace erworks::stm32::clock
