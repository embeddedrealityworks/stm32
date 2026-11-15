#pragma once
// F1 (RM0008, RM0041): SYSCLK up to 24 (F100), 36 (F101), 48 (F102) or 72 MHz.
#include <stm32/clock/cfgr_pll.hpp>

#include <string_view>

namespace erworks::stm32::clock {
consteval auto f1_limits(std::string_view line) -> cfgr_pll_limits {
  std::uint32_t const max = line == "f100"   ? 24'000'000
                            : line == "f101" ? 36'000'000
                            : line == "f102" ? 48'000'000
                                             : 72'000'000;
  bool const connectivity = line == "f105" or line == "f107";
  return {.sysclk_max  = max,
          .apb1_max    = line == "f100" ? 24'000'000u : 36'000'000u,
          .apb2_max    = max,
          .pll_in_min  = connectivity ? 3'000'000u : 1'000'000u,
          .pll_in_max  = connectivity ? 12'000'000u : 25'000'000u,
          .pll_out_min = 16'000'000,
          // shortcut: connectivity line PLLMUL 6.5 is not offered, add a
          // parameter if a board needs it.
          .mul_min = connectivity ? 4u : 2u,
          .mul_max = connectivity ? 9u : 16u,
          .per_ws  = line == "f100" ? 0u : 24'000'000u};
}

template <stdx::ct_string Line>
struct f1 : cfgr_pll<f1_limits(static_cast<std::string_view>(Line))> {};
} // namespace erworks::stm32::clock
