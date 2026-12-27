#pragma once
// G0 (RM0444, RM0454): SYSCLK up to 64 MHz, HSISYS = HSI16 / HSIDIV, one APB.
#include <stm32/clock/kernel.hpp>
#include <stm32/clock/pllr.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line>
struct g0 : pllr<pllr_limits{.reset_hz    = 16'000'000,
                             .sysclk_max  = 64'000'000,
                             .apb_max     = 64'000'000,
                             .two_apb     = false,
                             .msi         = false,
                             .hsi_div     = true,
                             .sw_hsi      = 0,
                             .sw_hse      = 1,
                             .sw_pll      = 2,
                             .n_min       = 8,
                             .n_max       = 86,
                             .vco_out_min = 64'000'000,
                             .flash       = {24'000'000, 48'000'000, 64'000'000}}> {
  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    // CCIPR 13:12 is I2C2SEL here (I2S2SEL in the SVD), I2S1SEL elsewhere.
    constexpr bool big = static_cast<std::string_view>(Line).starts_with("g0b") or
                         static_cast<std::string_view>(Line).starts_with("g0c");
    return std::array{
      kernel_mux{"usart1", "ccipr", "usart1sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart2", "ccipr", "usart2sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart3", "ccipr", "usart3sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"lpuart1", "ccipr", "lpuart1sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"lpuart2", "ccipr", "lpuart2sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"i2c1", "ccipr", "i2c1sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{big ? "i2c2" : "", "ccipr", "i2s2sel", {source::pclk1, source::sysclk, source::hsi}},
      // I2S1SEL, which the SVD calls I2S2SEL where CCIPR has it.
      kernel_mux{"i2s1", big ? "ccipr2" : "ccipr", big ? "i2s1sel" : "i2s2sel", {source::sysclk, source::pll1_p, source::hsi, source::pin}},
      kernel_mux{big ? "i2s2" : "", "ccipr2", "i2s2sel", {source::sysclk, source::pll1_p, source::hsi, source::pin}},
      kernel_mux{"lptim1", "ccipr", "lptim1sel", {source::pclk1, source::lsi, source::hsi, source::lse}},
      kernel_mux{"lptim2", "ccipr", "lptim2sel", {source::pclk1, source::lsi, source::hsi, source::lse}},
      // 1 is HSI / 8.
      kernel_mux{"rng", "ccipr", "rngsel", {source::none, source::hsi, source::sysclk, source::pll1_q}, needs::up_to_48},
      kernel_mux{"fdcan", "ccipr2", "fdcansel", {source::pclk1, source::pll1_q, source::hse}},
      kernel_mux{"usb", "ccipr2", "usbsel", {source::hsi48, source::hse, source::pll1_q}, needs::mhz48},
    };
  }
};
} // namespace erworks::stm32::clock
