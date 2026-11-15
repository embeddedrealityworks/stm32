#pragma once
// WBA (RM0493, RM0515): SYSCLK up to 100 MHz from HSI16 at reset, in range 2
// (16 MHz) until raised; HSE is the 32 MHz radio crystal; AHB5 at most 32 MHz.
#include <stm32/clock/pll1.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line>
struct wba : pll1<pll1_limits{
               .kind        = pll1_kind::wba,
               .reset_hz    = 16'000'000,
               .hsi_hz      = 16'000'000,
               .sysclk_max  = 100'000'000,
               .hse_min     = 32'000'000,
               .hse_max     = 32'000'000,
               .m_max       = 8,
               .vco_out_min = 128'000'000,
               .vco_out_max = 544'000'000,
               .vos_max     = {16'000'000, 100'000'000, 0, 0},
               .vos_bits    = {0, 1, 0, 0},
               .flash       = {{{8'000'000, 16'000'000},
                                {32'000'000, 64'000'000, 96'000'000, 100'000'000}}},
               .reset_vos   = 0,
               .sw_hsi      = 0,
               .sw_hse      = 2,
               .sw_pll      = 3,
               .src_hsi     = 2}> {};
} // namespace erworks::stm32::clock
