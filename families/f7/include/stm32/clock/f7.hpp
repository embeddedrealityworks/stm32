#pragma once
// F7 (RM0385, RM0410, RM0431): SYSCLK up to 216 MHz, over-drive above 180.
#include <stm32/clock/kernel.hpp>
#include <stm32/clock/pllcfgr.hpp>

#include <string_view>

namespace erworks::stm32::clock {
consteval auto f7_limits(std::string_view line) -> pllcfgr_limits {
  return {.sysclk_max      = 216'000'000,
          .apb1_max        = 54'000'000,
          .apb2_max        = 108'000'000,
          .has_r           = line.starts_with("f76") or line.starts_with("f77"),
          .power           = f4_power::overdrive,
          .overdrive_above = 180'000'000,
          .caches          = false,
          .plli2s_p        = not line.starts_with("f72") and not line.starts_with("f73")};
}

template <stdx::ct_string Line>
struct f7 : pllcfgr<f7_limits(static_cast<std::string_view>(Line))> {
  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    return std::array{
      kernel_mux{"usart1", "dkcfgr2", "usart1sel", {source::pclk2, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart2", "dkcfgr2", "usart2sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart3", "dkcfgr2", "usart3sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart6", "dkcfgr2", "usart6sel", {source::pclk2, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart4", "dkcfgr2", "uart4sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart5", "dkcfgr2", "uart5sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart7", "dkcfgr2", "uart7sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart8", "dkcfgr2", "uart8sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"i2c1", "dkcfgr2", "i2c1sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c2", "dkcfgr2", "i2c2sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c3", "dkcfgr2", "i2c3sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c4", "dkcfgr2", "i2c4sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"lptim1", "dkcfgr2", "lptim1sel", {source::pclk1, source::lsi, source::hsi, source::lse}},
      kernel_mux{"usart1", "dckcfgr2", "uart1sel", {source::pclk2, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart2", "dckcfgr2", "uart2sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart3", "dckcfgr2", "uart3sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"usart6", "dckcfgr2", "uart6sel", {source::pclk2, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart4", "dckcfgr2", "uart4sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart5", "dckcfgr2", "uart5sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart7", "dckcfgr2", "uart7sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"uart8", "dckcfgr2", "uart8sel", {source::pclk1, source::sysclk, source::hsi, source::lse}},
      kernel_mux{"i2c1", "dckcfgr2", "i2c1sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c2", "dckcfgr2", "i2c2sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2c3", "dckcfgr2", "i2c3sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"lptim1", "dckcfgr2", "lptim1sel", {source::pclk1, source::lsi, source::hsi, source::lse}},
      kernel_mux{"usb rng sdmmc sdmmc1 sdmmc2", "dkcfgr2", "ck48msel", {source::pll1_q, source::pll3_p}, needs::mhz48},
      kernel_mux{"sai1", "dkcfgr1", "sai1sel", {source::pll3_q, source::pll2_q, source::pin}, needs::setting},
      kernel_mux{"sai2", "dkcfgr1", "sai2sel", {source::pll3_q, source::pll2_q, source::pin}, needs::setting},
      kernel_mux{"usb rng sdmmc sdmmc1 sdmmc2", "dckcfgr2", "ck48msel", {source::pll1_q, source::pll3_p}, needs::mhz48},
      kernel_mux{"sai1", "dckcfgr1", "sai1sel", {source::pll3_q, source::pll2_q, source::pin}, needs::setting},
      kernel_mux{"sai2", "dckcfgr1", "sai2sel", {source::pll3_q, source::pll2_q, source::pin}, needs::setting},
    };
  }
};
} // namespace erworks::stm32::clock
