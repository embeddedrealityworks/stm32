#pragma once
// U0 (RM0503): SYSCLK up to 56 MHz from MSI 4 MHz at reset, one APB.
#include <stm32/clock/pllr.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line>
struct u0 : pllr<pllr_limits{.reset_hz    = 4'000'000,
                             .sysclk_max  = 56'000'000,
                             .apb_max     = 56'000'000,
                             .two_apb     = false,
                             .n_min       = 4,
                             .n_max       = 127,
                             .vco_out_min = 64'000'000,
                             .flash = {24'000'000, 48'000'000, 56'000'000}}> {};
} // namespace erworks::stm32::clock
