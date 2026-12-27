#pragma once
// L5 (RM0438): SYSCLK up to 110 MHz; VOS range 2 to 26 MHz, 1 to 80, 0 above.
#include <stm32/clock/kernel.hpp>
#include <stm32/clock/pllr.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line>
struct l5 : pllr<pllr_limits{
              .reset_hz    = 4'000'000,
              .sysclk_max  = 110'000'000,
              .apb_max     = 110'000'000,
              .n_min       = 8,
              .n_max       = 127,
              .vco_out_min = 64'000'000,
              .flash       = {20'000'000, 40'000'000, 60'000'000, 80'000'000},
              .flash_high  = {20'000'000, 40'000'000, 60'000'000, 80'000'000,
                              100'000'000, 110'000'000},
              .flash_low   = {8'000'000, 16'000'000, 26'000'000},
              .power       = pllr_power::l5,
              .p           = pllr_p::pdiv}> {
  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    return std::array{
      kernel_mux{"usart1", "ccipr1", "usart1sel", {source::pclk2, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart2", "ccipr1", "usart2sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart3", "ccipr1", "usart3sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart4", "ccipr1", "uart4sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart5", "ccipr1", "uart5sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"lpuart1", "ccipr1", "lpuart1sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"i2c1", "ccipr1", "i2c1sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c2", "ccipr1", "i2c2sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c3", "ccipr1", "i2c3sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c4", "ccipr2", "i2c4sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"lptim1", "ccipr1", "lptim1sel", {source::pclk1, source::lsi, source::hsi, source::lse}},
      kernel_mux{"lptim2", "ccipr1", "lptim2sel", {source::pclk1, source::lsi, source::hsi, source::lse}},
      kernel_mux{"lptim3", "ccipr1", "lptim3sel", {source::pclk1, source::lsi, source::hsi, source::lse}},
      kernel_mux{"sai1", "ccipr2", "sai1sel", {source::pll2_p, source::pll3_p, source::pll1_p, source::pin, source::hsi}, needs::setting},
      kernel_mux{"sai2", "ccipr2", "sai2sel", {source::pll2_p, source::pll3_p, source::pll1_p, source::pin, source::hsi}, needs::setting},
      kernel_mux{"fdcan", "ccipr1", "fdcansel", {source::hse, source::pll1_q, source::pll2_p}},
      kernel_mux{"usb rng sdmmc1", "ccipr1", "clk48msel", {source::hsi48, source::pll2_q, source::pll1_q, source::msi}, needs::mhz48},
      kernel_mux{"octospi1", "ccipr2", "ospisel", {source::sysclk, source::msi, source::pll1_q}},
    };
  }
};
} // namespace erworks::stm32::clock
