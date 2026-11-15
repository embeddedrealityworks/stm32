#pragma once
// L4 (RM0351, RM0394, RM0392): SYSCLK up to 80 MHz from MSI 4 MHz at reset;
// L4+ (RM0432: L4R, L4S, L4P, L4Q) up to 120 MHz, range 1 boost above 80.
#include <stm32/clock/pllr.hpp>

#include <string_view>

namespace erworks::stm32::clock {
consteval auto l4_limits(std::string_view line) -> pllr_limits {
  bool const plus = line.starts_with("l4r") or line.starts_with("l4s") or
                    line.starts_with("l4p") or line.starts_with("l4q");
  if (plus) {
    return {.reset_hz    = 4'000'000,
            .sysclk_max  = 120'000'000,
            .apb_max     = 120'000'000,
            .n_min       = 8,
            .n_max       = 127,
            .vco_out_min = 64'000'000,
            .flash       = {20'000'000, 40'000'000, 60'000'000, 80'000'000},
            .flash_high  = {20'000'000, 40'000'000, 60'000'000, 80'000'000,
                            100'000'000, 120'000'000},
            .power       = pllr_power::boost,
            .boost_above = 80'000'000};
  }
  return {.reset_hz    = 4'000'000,
          .sysclk_max  = 80'000'000,
          .apb_max     = 80'000'000,
          .n_min       = 8,
          .n_max       = 86,
          .vco_in_min  = 4'000'000,
          .vco_out_min = 64'000'000,
          .flash = {16'000'000, 32'000'000, 48'000'000, 64'000'000, 80'000'000}};
}

template <stdx::ct_string Line>
struct l4 : pllr<l4_limits(static_cast<std::string_view>(Line))> {};
} // namespace erworks::stm32::clock
