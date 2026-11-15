#pragma once
// L5 (RM0438): SYSCLK up to 110 MHz; VOS range 2 to 26 MHz, 1 to 80, 0 above.
#include <stm32/clock/pllr.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line>
struct l5 : pllr<pllr_limits{
              .reset_hz    = 4'000'000,
              .sysclk_max  = 110'000'000,
              .apb_max     = 110'000'000,
              .n_min       = 8,
              .n_max       = 127,
              .vco_out_min = 64'000'000,
              .flash       = {20'000'000, 40'000'000, 60'000'000, 80'000'000},
              .flash_high  = {20'000'000, 40'000'000, 60'000'000, 80'000'000,
                              100'000'000, 110'000'000},
              .flash_low   = {8'000'000, 16'000'000, 26'000'000},
              .power       = pllr_power::l5}> {};
} // namespace erworks::stm32::clock
