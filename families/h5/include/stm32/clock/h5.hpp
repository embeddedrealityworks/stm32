#pragma once
// H5 (RM0481, RM0492): SYSCLK up to 250 MHz from HSI 64 MHz / 2 at reset, in
// VOS3 (100 MHz) until raised; SYSCLK from PLL1P (wide VCO, 192-836 MHz).
#include <stm32/clock/pll1.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line>
struct h5 : pll1<pll1_limits{
              .kind        = pll1_kind::h5,
              .reset_hz    = 32'000'000,
              .hsi_hz      = 64'000'000,
              .sysclk_max  = 250'000'000,
              .hse_min     = 4'000'000,
              .hse_max     = 50'000'000,
              .m_max       = 63,
              .vco_out_min = 192'000'000,
              .vco_out_max = 836'000'000,
              .vos_max     = {100'000'000, 150'000'000, 200'000'000, 250'000'000},
              .vos_bits    = {0b00, 0b01, 0b10, 0b11},
              .flash       = {{{20'000'000, 40'000'000, 60'000'000, 80'000'000,
                                100'000'000},
                               {30'000'000, 60'000'000, 90'000'000, 120'000'000,
                                150'000'000},
                               {34'000'000, 68'000'000, 102'000'000, 136'000'000,
                                170'000'000, 200'000'000},
                               {42'000'000, 84'000'000, 126'000'000, 168'000'000,
                                210'000'000, 250'000'000}}},
              .reset_vos   = 0,
              .sw_hsi      = 0,
              .sw_hse      = 2,
              .sw_pll      = 3,
              .src_hsi     = 1}> {};
} // namespace erworks::stm32::clock
