#pragma once

/// @defgroup clock_g4 Clock: G4
/// G4 (RM0440): SYSCLK up to 170 MHz, range 1 boost above 150 MHz.
#include <stm32/clock/kernel.hpp>
#include <stm32/clock/pllr.hpp>

namespace erworks::stm32::clock {
/// @addtogroup clock_g4
/// @{
inline constexpr pllr_limits g4_limits{
  .reset_hz    = 16'000'000,
  .sysclk_max  = 170'000'000,
  .apb_max     = 170'000'000,
  .msi         = false,
  .n_min       = 8,
  .n_max       = 127,
  .vco_out_min = 96'000'000,
  .flash       = {30'000'000, 60'000'000,  90'000'000, 120'000'000, 150'000'000},
  .flash_high = {34'000'000, 68'000'000, 102'000'000, 136'000'000, 170'000'000},
  .power      = pllr_power::boost,
  .boost_above = 150'000'000
};

template <stdx::ct_string Line>
struct g4 : pllr<g4_limits> {
  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    return std::array{
      kernel_mux{"usart1",
                 "ccipr", "usart1sel",
                 {source::pclk2, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart2",
                 "ccipr", "usart2sel",
                 {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart3",
                 "ccipr", "usart3sel",
                 {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart4",
                 "ccipr", "uart4sel",
                 {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart5",
                 "ccipr", "uart5sel",
                 {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"lpuart1",
                 "ccipr", "lpuart1sel",
                 {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"i2c1",
                 "ccipr", "i2c1sel",
                 {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c2",
                 "ccipr", "i2c2sel",
                 {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c3",
                 "ccipr", "i2c3sel",
                 {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c4",
                 "ccipr2", "i2c4sel",
                 {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"lptim1",
                 "ccipr", "lptim1sel",
                 {source::pclk1, source::lsi, source::hsi, source::lse}},
      kernel_mux{"i2s2 i2s3",
                 "ccipr", "i2s23sel",
                 {source::sysclk, source::pll1_q, source::pin, source::hsi}},
      kernel_mux{"sai sai1",
                 "ccipr", "sai1sel",
                 {source::sysclk, source::pll1_q, source::pin, source::hsi},
                 needs::setting},
      kernel_mux{"fdcan",
                 "ccipr", "fdcansel",
                 {source::hse, source::pll1_q, source::pclk1},
                 needs::any,
                 source::pclk1},
      kernel_mux{"usb rng",
                 "ccipr", "clk48sel",
                 {source::hsi48, source::none, source::pll1_q},
                 needs::mhz48},
      kernel_mux{"quadspi",
                 "ccipr2", "qspisel",
                 {source::sysclk, source::hsi, source::pll1_q}},
    };
  }
};

/// @}
} // namespace erworks::stm32::clock
