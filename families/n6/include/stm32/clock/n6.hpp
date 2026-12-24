#pragma once
// N6 (RM0486): no internal flash. The CPU and the system bus both run from
// HSI 64 MHz (/HSIDIV), MSI (4 or 16 MHz) or HSE; HCLK = that / ahb; apb3
// sets APB4 and APB5.
// shortcut: no PLL1-4 and IC dividers yet (and so no VOS high); add them when
// a board needs more than the oscillators.
#include <stm32/clock/tree.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line> struct n6 {
  template <class S> static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return 64'000'000;
    } else if constexpr (is_hsi<S>) {
      constexpr unsigned div = S::div == 0 ? 1 : S::div;
      static_assert(div == 1 or div == 2 or div == 4 or div == 8,
                    "clock: HSIDIV is 1, 2, 4 or 8");
      return 64'000'000 / div;
    } else if constexpr (is_msi<S>) {
      static_assert(S::hz == 4'000'000 or S::hz == 16'000'000,
                    "clock: MSI is 4 or 16 MHz");
      return S::hz;
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz >= 16'000'000 and S::hz <= 48'000'000,
                    "clock: HSE out of range");
      return S::hz;
    } else {
      static_assert(false, "clock: N6 runs from HSI, MSI or HSE (PLLs not done yet)");
    }
  }

  template <class T> static consteval auto check() -> bool { return true; }

  template <class T> static void apply(auto rcc, auto, auto) {
    using S = typename T::sysclk;
    constexpr std::uint8_t sw = is_hsi<S> ? 0 : is_msi<S> ? 1 : 2;
    if constexpr (is_hsi<S>) {
      set<"rcc", "hsicfgr">(rcc, value<"hsidiv">{log2_bits(S::div == 0 ? 1 : S::div, 3)});
    }
    if constexpr (is_msi<S>) {
      set<"rcc", "msicfgr">(rcc, value<"msifreqsel">{S::hz == 16'000'000});
      set_reg<"rcc", "csr">(rcc, 1u << 2); // MSIONS: write-only, zeros do nothing
      wait_for<"rcc", "sr", "msirdy">(rcc, 1);
    }
    if constexpr (is_hse<S>) {
      set<"rcc", "hsecfgr">(rcc, value<"hsebyp">{S::bypass});
      set_reg<"rcc", "csr">(rcc, 1u << 4); // HSEONS
      wait_for<"rcc", "sr", "hserdy">(rcc, 1);
    }
    // HPRE and PPREx: /2^n.
    set<"rcc", "cfgr2">(rcc, value<"hpre">{log2_bits(T::ahb_div, 7)},
                        value<"ppre1">{log2_bits(T::apb1_div, 4)},
                        value<"ppre2">{log2_bits(T::apb2_div, 4)},
                        value<"ppre4">{log2_bits(T::apb3_div, 4)},
                        value<"ppre5">{log2_bits(T::apb3_div, 4)});
    set<"rcc", "cfgr1">(rcc, value<"cpusw">{sw}, value<"syssw">{sw});
    wait_for<"rcc", "cfgr1", "cpusws">(rcc, sw);
    wait_for<"rcc", "cfgr1", "syssws">(rcc, sw);
  }
};
} // namespace erworks::stm32::clock
