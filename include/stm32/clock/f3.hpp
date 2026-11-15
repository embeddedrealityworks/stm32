#pragma once
// F3 (RM0316, RM0313, RM0364, RM0365, RM0366): SYSCLK up to 72 MHz.
#include <stm32/clock/cfgr_pll.hpp>

#include <string_view>

namespace erworks::stm32::clock {
consteval auto f3_limits(std::string_view) -> cfgr_pll_limits {
  return {.sysclk_max  = 72'000'000,
          .apb1_max    = 36'000'000,
          .apb2_max    = 72'000'000,
          .pll_in_min  = 1'000'000,
          .pll_in_max  = 24'000'000,
          .pll_out_min = 16'000'000,
          .per_ws      = 24'000'000};
}

template <stdx::ct_string Line>
struct f3 : cfgr_pll<f3_limits(static_cast<std::string_view>(Line))> {};
} // namespace erworks::stm32::clock
