#pragma once

/// @defgroup clock_g4 Clock: G4
/// G4 (RM0440): SYSCLK up to 170 MHz, range 1 boost above 150 MHz.
#include <stm32/clock/pllr.hpp>

namespace erworks::stm32::clock {
/// @addtogroup clock_g4
/// @{
inline constexpr pllr_limits g4_limits{
  .reset_hz    = 16'000'000,
  .sysclk_max  = 170'000'000,
  .apb_max     = 170'000'000,
  .msi         = false,
  .n_min       = 8,
  .n_max       = 127,
  .vco_out_min = 96'000'000,
  .flash       = {30'000'000, 60'000'000,  90'000'000, 120'000'000, 150'000'000},
  .flash_high = {34'000'000, 68'000'000, 102'000'000, 136'000'000, 170'000'000},
  .power      = pllr_power::boost,
  .boost_above = 150'000'000
};

template <stdx::ct_string Line>
struct g4 : pllr<g4_limits> {};

/// @}
} // namespace erworks::stm32::clock
