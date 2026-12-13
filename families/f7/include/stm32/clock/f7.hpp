#pragma once
// F7 (RM0385, RM0410, RM0431): SYSCLK up to 216 MHz, over-drive above 180.
#include <stm32/clock/pllcfgr.hpp>

#include <string_view>

namespace erworks::stm32::clock {
consteval auto f7_limits(std::string_view line) -> pllcfgr_limits {
  return {.sysclk_max      = 216'000'000,
          .apb1_max        = 54'000'000,
          .apb2_max        = 108'000'000,
          .has_r           = line.starts_with("f76") or line.starts_with("f77"),
          .power           = f4_power::overdrive,
          .overdrive_above = 180'000'000,
          .caches          = false};
}

template <stdx::ct_string Line>
struct f7 : pllcfgr<f7_limits(static_cast<std::string_view>(Line))> {};
} // namespace erworks::stm32::clock
