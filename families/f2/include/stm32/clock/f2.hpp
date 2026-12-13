#pragma once
// F2 (RM0033): SYSCLK up to 120 MHz, VCO 192 to 432 MHz.
#include <stm32/clock/pllcfgr.hpp>

#include <string_view>

namespace erworks::stm32::clock {
consteval auto f2_limits(std::string_view) -> pllcfgr_limits {
  return {.sysclk_max  = 120'000'000,
          .apb1_max    = 30'000'000,
          .apb2_max    = 60'000'000,
          .vco_out_min = 192'000'000,
          .n_min       = 192};
}

template <stdx::ct_string Line>
struct f2 : pllcfgr<f2_limits(static_cast<std::string_view>(Line))> {};
} // namespace erworks::stm32::clock
