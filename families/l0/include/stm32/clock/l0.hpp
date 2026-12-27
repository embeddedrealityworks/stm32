#pragma once
// L0 (RM0367, RM0376, RM0377): SYSCLK up to 32 MHz from MSI 2.097 MHz at reset,
// in VOS range 2 (16 MHz) until raised. HSI16 can be divided by 4 (hsi_div 4).
#include <stm32/clock/kernel.hpp>
#include <stm32/clock/cfgr_mul.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line> struct l0 : cfgr_mul<true> {
  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    return std::array{
      kernel_mux{"usart1", "ccipr", "usart1sel", {source::pclk2, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart2", "ccipr", "usart2sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"lpuart1", "ccipr", "lpuart1sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"i2c1", "ccipr", "i2c1sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c3", "ccipr", "i2c3sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"lptim lptim1", "ccipr", "lptim1sel", {source::pclk1, source::lsi, source::hsi, source::lse}},
      kernel_mux{"usb rng", "ccipr", "hsi48msel", {source::pll1_q, source::hsi48}, needs::mhz48, source::hsi48},
    };
  }
};
} // namespace erworks::stm32::clock
