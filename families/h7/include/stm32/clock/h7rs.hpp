#pragma once
// H7R/H7S (RM0477): SYSCLK from HSI 64 MHz (/HSIDIV) or HSE.
// shortcut: no PLL1 yet; it needs the PWR supply (CSR2) and VOS (CSR4)
// sequence, which waits for a board to verify it on. Up to 64 MHz the reset
// supply and VOS low cover the part; one wait state per 32 MHz is more than it
// needs.
#include <stm32/clock/kernel.hpp>
#include <stm32/clock/tree.hpp>

namespace erworks::stm32::clock {
struct h7rs {
  /// For the kernel clocks (<stm32/clock/kernel.hpp>).
  static constexpr bool sysclk_from_p = true, hsi_div_for_kernels = true,
                        starts_on_msi = false;

  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    return std::array{
      kernel_mux{"usart1", "ccipr3", "usart1sel", {source::pclk2, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"usart2 usart3 uart4 uart5 uart7 uart8", "ccipr2", "uart234578sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"lpuart1", "ccipr4", "lpuart1sel", {source::pclk3, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"i2c1 i3c1", "ccipr2", "i2c1_i3c1sel", {source::pclk1, source::pll3_r, source::hsi, source::csi}},
      kernel_mux{"i2c2 i2c3", "ccipr2", "i2c23sel", {source::pclk1, source::pll3_r, source::hsi, source::csi}},
      kernel_mux{"spi1", "ccipr3", "spi1sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}},
      kernel_mux{"spi2 spi3", "ccipr2", "spi23sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}},
      kernel_mux{"spi4 spi5", "ccipr3", "spi45sel", {source::pclk2, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::hse}},
      kernel_mux{"spi6", "ccipr4", "spi6sel", {source::pclk3, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::hse}},
      kernel_mux{"lptim1", "ccipr2", "lptim1sel", {source::pclk1, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim2 lptim3", "ccipr4", "lptim23sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim4 lptim5", "ccipr4", "lptim45sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"fdcan", "ccipr2", "fdcansel", {source::hse, source::pll1_q, source::pll2_q}},
      kernel_mux{"usb", "ccipr1", "otgfssel", {source::hsi48, source::pll3_q, source::hse}, needs::mhz48},
      kernel_mux{"sai1", "ccipr3", "sai1sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}, needs::setting},
      kernel_mux{"sai2", "ccipr3", "sai2sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}, needs::setting},
    };
  }

  template <class S> static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return 64'000'000;
    } else if constexpr (is_hsi<S>) {
      return 64'000'000 / (S::div == 0 ? 1 : S::div);
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz >= 4'000'000 and S::hz <= 50'000'000,
                    "clock: HSE out of range");
      return S::hz;
    } else {
      static_assert(false, "clock: H7R/H7S SYSCLK is HSI or HSE (PLL1 not done yet)");
    }
  }

  template <class T> static consteval auto check() -> bool { return true; }

  template <class T> static void apply(auto rcc, auto flash, auto) {
    using S = typename T::sysclk;
    constexpr std::uint8_t sw = is_hsi<S> ? 0 : 2;
    set<"flash", "acr">(flash, value<"latency">{wait_states(T::hclk_hz, 32'000'000)});
    if constexpr (is_hsi<S> and hsi_div_of<S> > 1) {
      set<"rcc", "cr">(rcc, value<"hsidiv">{log2_bits(hsi_div_of<S>, 3)});
      wait_for<"rcc", "cr", "hsidivf">(rcc, 1);
    }
    if constexpr (is_hse<S>) {
      start_hse<S>(rcc);
    }
    set<"rcc", "bmcfgr">(rcc, value<"bmpre">{hpre_bits(T::ahb_div)});
    set<"rcc", "apbcfgr">(rcc, value<"ppre1">{ppre_bits(T::apb1_div)},
                          value<"ppre2">{ppre_bits(T::apb2_div)},
                          value<"ppre4">{ppre_bits(T::apb3_div)},
                          value<"ppre5">{ppre_bits(T::apb3_div)});
    set<"rcc", "cfgr">(rcc, value<"sw">{sw});
    wait_for<"rcc", "cfgr", "sws">(rcc, sw);
  }
};
} // namespace erworks::stm32::clock
