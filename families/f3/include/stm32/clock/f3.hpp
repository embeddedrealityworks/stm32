#pragma once
// F3 (RM0316, RM0313, RM0364, RM0365, RM0366): SYSCLK up to 72 MHz.
#include <stm32/clock/cfgr_pll.hpp>
#include <stm32/clock/kernel.hpp>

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
struct f3 : cfgr_pll<f3_limits(static_cast<std::string_view>(Line))> {
  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    constexpr auto line = static_cast<std::string_view>(Line);
    // USART1's reset clock is PCLK1 on the small parts and PCLK2 on the others.
    // F302 and F303 are both, by flash size: SYSCLK there, the same on each.
    constexpr bool either = line == "f302" or line == "f303";
    constexpr bool small  = line == "f301" or line == "f318" or
                           line == "f328" or line == "f334";
    return std::array{
      kernel_mux{small ? "usart1" : "", "cfgr3", "usart1sw", {source::pclk1, source::sysclk, source::lse, source::hsi}},
      kernel_mux{either ? "usart1" : "", "cfgr3", "usart1sw", {source::none, source::sysclk, source::lse, source::hsi}, needs::any, source::sysclk},
      kernel_mux{"usart1", "cfgr3", "usart1sw", {source::pclk2, source::sysclk, source::lse, source::hsi}},
      kernel_mux{"usart2", "cfgr3", "usart2sw", {source::pclk1, source::sysclk, source::lse, source::hsi}},
      kernel_mux{"usart3", "cfgr3", "usart3sw", {source::pclk1, source::sysclk, source::lse, source::hsi}},
      kernel_mux{"uart4", "cfgr3", "uart4sw", {source::pclk1, source::sysclk, source::lse, source::hsi}},
      kernel_mux{"uart5", "cfgr3", "uart5sw", {source::pclk1, source::sysclk, source::lse, source::hsi}},
      kernel_mux{"i2c1", "cfgr3", "i2c1sw", {source::hsi, source::sysclk}},
      kernel_mux{"i2c2", "cfgr3", "i2c2sw", {source::hsi, source::sysclk}},
      kernel_mux{"i2c3", "cfgr3", "i2c3sw", {source::hsi, source::sysclk}},
      kernel_mux{"usb", "cfgr", "usbpre", {source::pll1_q, source::pll1_p}, needs::mhz48},
      kernel_mux{"usb", "cfgr", "usbpres", {source::pll1_q, source::pll1_p}, needs::mhz48},
    };
  }
};
} // namespace erworks::stm32::clock
