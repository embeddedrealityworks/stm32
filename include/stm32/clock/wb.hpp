#pragma once
// WB (RM0434, RM0473, RM0478): SYSCLK up to 64 MHz from MSI 4 MHz at reset;
// HSE is the 32 MHz radio crystal. WB0x (WB05/06/07/09) has another RCC: see
// <stm32/clock/wb0.hpp>.
#include <stm32/clock/pllr.hpp>
#include <stm32/clock/wb0.hpp>

#include <string_view>

namespace erworks::stm32::clock {
inline constexpr pllr_limits wb_limits{
  .reset_hz    = 4'000'000,
  .sysclk_max  = 64'000'000,
  .apb_max     = 64'000'000,
  .hse_min     = 32'000'000,
  .hse_max     = 32'000'000,
  .n_min       = 6,
  .n_max       = 127,
  .vco_out_min = 96'000'000,
  .flash       = {18'000'000, 36'000'000, 54'000'000, 64'000'000}};

template <stdx::ct_string Line>
struct wb : std::conditional_t<static_cast<std::string_view>(Line).starts_with("wb0"),
                               wb0, pllr<wb_limits>> {};
} // namespace erworks::stm32::clock
