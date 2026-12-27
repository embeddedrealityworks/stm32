#pragma once
// F0 (RM0091): SYSCLK up to 48 MHz, one APB.
#include <stm32/clock/cfgr_pll.hpp>
#include <stm32/clock/kernel.hpp>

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
          .hsi48 = line == "f042" or line == "f048" or line == "f071" or line == "f072" or line == "f078" or
                   line == "f091" or line == "f098"};
}

template <stdx::ct_string Line>
struct f0 : cfgr_pll<f0_limits(static_cast<std::string_view>(Line))> {
  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    constexpr auto line = static_cast<std::string_view>(Line);
    // USART2SW: F07x and F09x only. shortcut: F091's USART3SW is not in its
    // SVD, so USART3 stays on PCLK.
    constexpr bool big    = line.starts_with("f07") or line.starts_with("f09");
    constexpr auto limits = f0_limits(line);
    return std::array{
      kernel_mux{"usart1", "cfgr3", "usart1sw", {source::pclk1, source::sysclk, source::lse, source::hsi}},
      kernel_mux{big ? "usart2" : "", "cfgr3", "usart2sw", {source::pclk1, source::sysclk, source::lse, source::hsi}},
      kernel_mux{"i2c1", "cfgr3", "i2c1sw", {source::hsi, source::sysclk}},
      kernel_mux{limits.hsi48 ? "usb" : "", "cfgr3", "usbsw", {source::hsi48, source::pll1_p}, needs::mhz48},
      kernel_mux{limits.hsi48 ? "" : "usb", "cfgr3", "usbsw", {source::none, source::pll1_p}, needs::mhz48},
    };
  }
};
} // namespace erworks::stm32::clock
