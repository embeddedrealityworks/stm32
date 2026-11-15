#pragma once
// WL (RM0453, RM0461): SYSCLK up to 48 MHz from MSI 4 MHz at reset; HSE is the
// 32 MHz TCXO (hse_mode bypass powers it through HSEBYPPWR). WL3x has another
// RCC: see <stm32/clock/wb0.hpp>.
#include <stm32/clock/pllr.hpp>
#include <stm32/clock/wb0.hpp>

#include <string_view>

namespace erworks::stm32::clock {
inline constexpr pllr_limits wl_limits{
  .reset_hz    = 4'000'000,
  .sysclk_max  = 48'000'000,
  .apb_max     = 48'000'000,
  .hse_min     = 32'000'000,
  .hse_max     = 32'000'000,
  .n_min       = 6,
  .n_max       = 127,
  .vco_out_min = 96'000'000,
  .flash       = {18'000'000, 36'000'000, 48'000'000}};

template <stdx::ct_string Line>
struct wl : std::conditional_t<static_cast<std::string_view>(Line).starts_with("wl3"),
                               wb0, pllr<wl_limits>> {};
} // namespace erworks::stm32::clock
