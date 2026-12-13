#pragma once
// U3 (RM0487): no PLL; SYSCLK from MSIS (12 MHz at reset), HSI16 or HSE.
// shortcut: only HSI16 and HSE up to 24 MHz, which the reset voltage range
// covers, with one wait state per 16 MHz (more than the part needs); MSIS
// ranges and range 1 (up to 96 MHz) wait for a board to verify them on.
#include <stm32/clock/tree.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line> struct u3 {
  template <class S> static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return 12'000'000;
    } else if constexpr (is_hsi<S>) {
      static_assert(S::div == 0, "clock: this family has no HSI divider");
      return 16'000'000;
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz >= 4'000'000 and S::hz <= 24'000'000,
                    "clock: U3 HSE is supported up to 24 MHz");
      return S::hz;
    } else {
      static_assert(false, "clock: U3 SYSCLK is HSI or HSE (MSIS not done yet)");
    }
  }

  template <class T> static consteval auto check() -> bool { return true; }

  template <class T> static void apply(auto rcc, auto flash, auto) {
    using S = typename T::sysclk;
    constexpr std::uint8_t sw = is_hsi<S> ? 1 : 2;
    set<"flash", "acr">(flash, value<"latency">{wait_states(T::hclk_hz, 16'000'000)});
    if constexpr (is_hsi<S>) {
      start_hsi(rcc);
    } else {
      start_hse<S>(rcc);
    }
    set<"rcc", "cfgr2">(rcc, value<"hpre">{hpre_bits(T::ahb_div)},
                        value<"ppre1">{ppre_bits(T::apb1_div)},
                        value<"ppre2">{ppre_bits(T::apb2_div)});
    set<"rcc", "cfgr3">(rcc, value<"ppre3">{ppre_bits(T::apb3_div)});
    set<"rcc", "cfgr1">(rcc, value<"sw">{sw});
    wait_for<"rcc", "cfgr1", "sws">(rcc, sw);
  }
};
} // namespace erworks::stm32::clock
