#pragma once
// H7R/H7S (RM0477): SYSCLK from HSI 64 MHz (/HSIDIV) or HSE.
// shortcut: no PLL1 yet; it needs the PWR supply (CSR2) and VOS (CSR4)
// sequence, which waits for a board to verify it on. Up to 64 MHz the reset
// supply and VOS low cover the part; one wait state per 32 MHz is more than it
// needs.
#include <stm32/clock/tree.hpp>

namespace erworks::stm32::clock {
struct h7rs {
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
