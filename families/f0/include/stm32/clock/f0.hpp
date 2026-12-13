#pragma once
// F0 (RM0091): SYSCLK up to 48 MHz, one APB.
#include <stm32/clock/cfgr_pll.hpp>

#include <string_view>

namespace erworks::stm32::clock {
consteval auto f0_limits(std::string_view line) -> cfgr_pll_limits {
  return {.sysclk_max  = 48'000'000,
          .apb1_max    = 48'000'000,
          .apb2_max    = 0,
          .pll_in_min  = 1'000'000,
          .pll_in_max  = 24'000'000,
          .pll_out_min = 16'000'000,
          .per_ws      = 24'000'000,
          // F04x, F07x, F09x
          .hsi48 = line == "f042" or line == "f048" or line == "f070" or
                   line == "f071" or line == "f072" or line == "f078" or
                   line == "f091" or line == "f098"};
}

template <stdx::ct_string Line>
struct f0 : cfgr_pll<f0_limits(static_cast<std::string_view>(Line))> {};
} // namespace erworks::stm32::clock
