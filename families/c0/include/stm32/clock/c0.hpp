#pragma once
// C0 (RM0490): no PLL. SYSCLK from HSISYS = HSI48 / HSIDIV (/4 at reset, 12
// MHz), HSE or (C071, C091, C092) HSIUSB48, up to 48 MHz; one APB.
#include <stm32/clock/tree.hpp>

#include <string_view>

namespace erworks::stm32::clock {

template <stdx::ct_string Line> struct c0 {
  static constexpr std::string_view line{static_cast<std::string_view>(Line)};
  static constexpr bool hsiusb48 =
    line == "c071" or line == "c091" or line == "c092";

  template <class S> static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return 12'000'000;
    } else if constexpr (is_hsi<S>) {
      return 48'000'000 / (S::div == 0 ? 4 : S::div);
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz >= 4'000'000 and S::hz <= 48'000'000,
                    "clock: HSE out of range");
      return S::hz;
    } else if constexpr (is_hsi48<S>) {
      static_assert(hsiusb48, "clock: this part has no HSIUSB48");
      return 48'000'000;
    } else {
      static_assert(false, "clock: C0 SYSCLK is HSI (HSISYS), HSE or HSI48");
    }
  }

  template <class T> static consteval auto check() -> bool {
    static_assert(T::sysclk_hz <= 48'000'000, "clock: SYSCLK too fast");
    static_assert(T::apb2_div == 1 and T::apb3_div == 1,
                  "clock: this family has one APB (apb1)");
    return true;
  }

  template <class T> static void apply(auto rcc, auto flash, auto) {
    using S = typename T::sysclk;
    constexpr std::uint8_t sw = is_hsi<S> ? 0 : is_hse<S> ? 1 : 2;
    set<"flash", "acr">(
      flash, value<"latency">{wait_states(T::hclk_hz, 24'000'000)});
    if constexpr (is_hsi<S>) {
      set<"rcc", "cr">(rcc, value<"hsidiv">{log2_bits(S::div == 0 ? 4 : S::div, 7)});
    }
    if constexpr (is_hse<S>) {
      start_hse<S>(rcc);
    }
    if constexpr (is_hsi48<S>) {
      set<"rcc", "cr">(rcc, value<"hsiusb48on">{1});
      wait_for<"rcc", "cr", "hsiusb48rdy">(rcc, 1);
    }
    set<"rcc", "cfgr">(rcc, value<"hpre">{hpre_bits(T::ahb_div)},
                       value<"ppre">{ppre_bits(T::apb1_div)});
    set<"rcc", "cfgr">(rcc, value<"sw">{sw});
    wait_for<"rcc", "cfgr", "sws">(rcc, sw);
  }
};

} // namespace erworks::stm32::clock
