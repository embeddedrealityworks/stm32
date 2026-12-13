#pragma once
// G0 (RM0444, RM0454): SYSCLK up to 64 MHz, HSISYS = HSI16 / HSIDIV, one APB.
#include <stm32/clock/pllr.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line>
struct g0 : pllr<pllr_limits{.reset_hz    = 16'000'000,
                             .sysclk_max  = 64'000'000,
                             .apb_max     = 64'000'000,
                             .two_apb     = false,
                             .msi         = false,
                             .hsi_div     = true,
                             .sw_hsi      = 0,
                             .sw_hse      = 1,
                             .sw_pll      = 2,
                             .n_min       = 8,
                             .n_max       = 86,
                             .vco_out_min = 64'000'000,
                             .flash       = {24'000'000, 48'000'000, 64'000'000}}> {};
} // namespace erworks::stm32::clock
