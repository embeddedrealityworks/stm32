#pragma once
// U5 (RM0456): SYSCLK up to 160 MHz from MSIS 4 MHz at reset, in range 4 (25
// MHz) until raised; above 55 MHz the PLL runs through the EPOD booster.
#include <stm32/clock/pll1.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line>
struct u5 : pll1<pll1_limits{
              .kind        = pll1_kind::u5,
              .reset_hz    = 4'000'000,
              .hsi_hz      = 16'000'000,
              .sysclk_max  = 160'000'000,
              .hse_min     = 4'000'000,
              .hse_max     = 50'000'000,
              .m_max       = 16,
              .vco_out_min = 128'000'000,
              .vco_out_max = 544'000'000,
              .vos_max     = {25'000'000, 55'000'000, 110'000'000, 160'000'000},
              .vos_bits    = {0b00, 0b01, 0b10, 0b11},
              .flash       = {{{12'000'000, 25'000'000},
                               {24'000'000, 48'000'000, 55'000'000},
                               {30'000'000, 60'000'000, 90'000'000, 110'000'000},
                               {32'000'000, 64'000'000, 96'000'000, 128'000'000,
                                160'000'000}}},
              .reset_vos   = 0,
              .sw_hsi      = 1,
              .sw_hse      = 2,
              .sw_pll      = 3,
              .src_hsi     = 2}> {};
} // namespace erworks::stm32::clock
