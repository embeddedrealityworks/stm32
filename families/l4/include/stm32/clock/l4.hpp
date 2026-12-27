#pragma once
// L4 (RM0351, RM0394, RM0392): SYSCLK up to 80 MHz from MSI 4 MHz at reset;
// L4+ (RM0432: L4R, L4S, L4P, L4Q) up to 120 MHz, range 1 boost above 80.
#include <stm32/clock/kernel.hpp>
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
            .boost_above = 80'000'000,
            .p           = pllr_p::pdiv};
  }
  return {.reset_hz    = 4'000'000,
          .sysclk_max  = 80'000'000,
          .apb_max     = 80'000'000,
          .n_min       = 8,
          .n_max       = 86,
          .vco_in_min  = 4'000'000,
          .vco_out_min = 64'000'000,
          .flash = {16'000'000, 32'000'000, 48'000'000, 64'000'000, 80'000'000},
          .p     = line.starts_with("l47") or line.starts_with("l48")
                     ? pllr_p::div7_17
                     : pllr_p::pdiv};
}

template <stdx::ct_string Line>
struct l4 : pllr<l4_limits(static_cast<std::string_view>(Line))> {
  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    return std::array{
      kernel_mux{"usart1", "ccipr", "usart1sel", {source::pclk2, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart2", "ccipr", "usart2sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart3", "ccipr", "usart3sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart4", "ccipr", "uart4sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart5", "ccipr", "uart5sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"lpuart1", "ccipr", "lpuart1sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart4", "ccipr", "usart4sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"i2c1", "ccipr", "i2c1sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c2", "ccipr", "i2c2sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c3", "ccipr", "i2c3sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c4", "ccipr2", "i2c4sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c4", "ccipr2", "i2c4sel_", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"lptim1", "ccipr", "lptim1sel", {source::pclk1, source::lsi, source::hsi, source::lse}},
      kernel_mux{"lptim2", "ccipr", "lptim2sel", {source::pclk1, source::lsi, source::hsi, source::lse}},
      kernel_mux{"sai1", "ccipr2", "sai1sel", {source::pll2_p, source::pll3_p, source::pll1_p, source::pin, source::hsi}, needs::setting},
      kernel_mux{"sai2", "ccipr2", "sai2sel", {source::pll2_p, source::pll3_p, source::pll1_p, source::pin, source::hsi}, needs::setting},
      kernel_mux{"sai1", "ccipr", "sai1sel", {source::pll2_p, source::pll3_p, source::pll1_p, source::pin}, needs::setting},
      kernel_mux{"sai2", "ccipr", "sai2sel", {source::pll2_p, source::pll3_p, source::pll1_p, source::pin}, needs::setting},
      kernel_mux{"usb rng sdmmc sdmmc1 sdmmc2", "ccipr", "clk48sel", {source::hsi48, source::pll2_q, source::pll1_q, source::msi}, needs::mhz48},
      kernel_mux{"swpmi1", "ccipr", "swpmi1sel", {source::pclk1, source::hsi}},
      kernel_mux{"octospi1 octospi2", "ccipr2", "ospisel", {source::sysclk, source::msi, source::pll1_q}},
    };
  }
};
} // namespace erworks::stm32::clock
