#pragma once

/// @defgroup clock_cfgr_pll Clock: F0, F1, F3
/// F0, F1, F3: PLL in RCC_CFGR. PLL input HSI/2, HSE/PREDIV or (F0)
/// HSI48/PREDIV; m is PREDIV (F1 without CFGR2: 1 or 2, PLLXTPRE), n is PLLMUL.
#include <stm32/clock/tree.hpp>

namespace erworks::stm32::clock {
/// @addtogroup clock_cfgr_pll
/// @{

struct cfgr_pll_limits {
  std::uint32_t hsi_hz = 8'000'000;
  std::uint32_t sysclk_max;
  std::uint32_t apb1_max;
  std::uint32_t apb2_max; ///< 0: one APB (F0)
  std::uint32_t pll_in_min;
  std::uint32_t pll_in_max;
  std::uint32_t pll_out_min;
  unsigned      mul_min = 2;
  unsigned      mul_max = 16;
  std::uint32_t per_ws; ///< SYSCLK per flash wait state; 0: no LATENCY (F100)
  bool          hsi48 = false;
};

template <cfgr_pll_limits L>
struct cfgr_pll {
  static constexpr auto limits              = L;
  /// For the kernel clocks (<stm32/clock/kernel.hpp>): P is the PLL, Q the PLL
  /// / 1.5 (F3's USB).
  static constexpr bool sysclk_from_p       = true;
  static constexpr bool hsi_div_for_kernels = false;
  static constexpr bool starts_on_msi       = false;

  template <class T>
  static consteval auto pll1_output(source s) -> std::uint32_t {
    return s == source::pll1_p   ? T::sysclk_hz
           : s == source::pll1_q ? T::sysclk_hz / 3 * 2
                                 : 0;
  }

  template <class S>
  static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return L.hsi_hz;
    } else if constexpr (is_hsi<S>) {
      static_assert(S::div == 0, "clock: this family has no HSI divider");
      return L.hsi_hz;
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz >= 1'000'000 and S::hz <= 32'000'000,
                    "clock: HSE out of range");
      return S::hz;
    } else if constexpr (is_hsi48<S>) {
      static_assert(L.hsi48, "clock: this part has no HSI48");
      return 48'000'000;
    } else if constexpr (is_pll<S>) {
      using P   = pll_traits<S>;
      using src = typename S::source;
      static_assert(P::template only<m, n>,
                    "clock: this family's PLL takes m (PREDIV) and n (PLLMUL)");
      static_assert(not is_msi<src> and not is_pll<src>,
                    "clock: PLL input is HSI, HSE or HSI48");
      static_assert(not is_hsi<src> or P::template get<m, 0> == 0,
                    "clock: HSI enters the PLL as HSI/2, without m");
      constexpr unsigned      mul = P::template get<n, 2>;
      constexpr std::uint32_t in =
        is_hsi<src> ? hz<src>() / 2 : hz<src>() / P::template get<m, 1>;
      static_assert(P::template get<m, 1> <= 16, "clock: PREDIV is 1 to 16");
      static_assert(in >= L.pll_in_min and in <= L.pll_in_max,
                    "clock: PLL input out of range");
      static_assert(mul >= L.mul_min and mul <= L.mul_max,
                    "clock: PLLMUL out of range");
      static_assert(in * mul >= L.pll_out_min and in * mul <= L.sysclk_max,
                    "clock: PLL output out of range");
      return in * mul;
    } else {
      static_assert(false, "clock: unsupported SYSCLK source on this family");
    }
  }

  template <class T>
  static consteval auto check() -> bool {
    static_assert(T::sysclk_hz <= L.sysclk_max, "clock: SYSCLK too fast");
    static_assert(T::pclk1_hz <= L.apb1_max, "clock: APB1 too fast");
    static_assert(L.apb2_max != 0 or T::apb2_div == 1,
                  "clock: this family has one APB (apb1)");
    static_assert(L.apb2_max == 0 or T::pclk2_hz <= L.apb2_max,
                  "clock: APB2 too fast");
    static_assert(T::apb3_div == 1, "clock: this family has no APB3");
    return true;
  }

  template <class T>
  static void apply(auto rcc, auto flash, auto) {
    using S                   = typename T::sysclk;
    using R                   = root_t<S>;
    using G                   = decltype(rcc);
    constexpr std::uint8_t sw = is_hsi<S>   ? 0
                                : is_hse<S> ? 1
                                : is_pll<S> ? 2
                                            : 3; // HSI48

    // From reset: 0 wait states and the slowest clock, so raising first is
    // always safe. Flash timing follows SYSCLK on these parts.
    if constexpr (L.per_ws != 0) {
      set<"flash", "acr">(
        flash, value<"latency">{wait_states(T::sysclk_hz, L.per_ws)});
    }
    if constexpr (is_hse<R>) {
      // HSEBYP is writable only while HSE is off.
      set<"rcc", "cr">(rcc, value<"hsebyp">{R::bypass});
      set<"rcc", "cr">(rcc, value<"hseon">{1});
      wait_for<"rcc", "cr", "hserdy">(rcc, 1);
    }
    if constexpr (is_hsi48<R>) {
      set<"rcc", "cr2">(rcc, value<"hsi48on">{1});
      wait_for<"rcc", "cr2", "hsi48rdy">(rcc, 1);
    }
    if constexpr (is_pll<S>) {
      using P                   = pll_traits<S>;
      constexpr unsigned prediv = P::template get<m, 1>;
      constexpr bool     two_bits =
        bit_masks<G, "rcc", "cfgr", "pllsrc">.second == 2;
      constexpr unsigned src = is_hsi<R>   ? 0
                               : is_hse<R> ? (two_bits ? 0b10 : 1)
                                           : 0b11; // HSI48
      if constexpr (has_field<G, "rcc", "cfgr2", "prediv">) {
        set<"rcc", "cfgr2">(rcc, value<"prediv">{prediv - 1});
      } else if constexpr (has_field<G, "rcc", "cfgr2", "prediv1">) {
        set<"rcc", "cfgr2">(rcc, value<"prediv1">{prediv - 1});
      } else {
        static_assert(prediv <= 2, "clock: this part divides HSE by 1 or 2");
      }
      constexpr unsigned mul = P::template get<n, 2> - 2;
      if constexpr (has_field<G, "rcc", "cfgr2", "prediv"> or
                    has_field<G, "rcc", "cfgr2", "prediv1">) {
        // PLLXTPRE mirrors PREDIV bit 0 here: leave it alone.
        set<"rcc", "cfgr">(rcc, value<"pllsrc">{src}, value<"pllmul">{mul});
      } else {
        set<"rcc", "cfgr">(rcc, value<"pllsrc">{src},
                           value<"pllxtpre">{prediv == 2},
                           value<"pllmul">{mul});
      }
      set<"rcc", "cr">(rcc, value<"pllon">{1});
      wait_for<"rcc", "cr", "pllrdy">(rcc, 1);
    }
    if constexpr (L.apb2_max != 0) {
      set<"rcc", "cfgr">(rcc, value<"hpre">{hpre_bits(T::ahb_div)},
                         value<"ppre1">{ppre_bits(T::apb1_div)},
                         value<"ppre2">{ppre_bits(T::apb2_div)});
    } else {
      set<"rcc", "cfgr">(rcc, value<"hpre">{hpre_bits(T::ahb_div)},
                         value<"ppre">{ppre_bits(T::apb1_div)});
    }
    set<"rcc", "cfgr">(rcc, value<"sw">{sw});
    wait_for<"rcc", "cfgr", "sws">(rcc, sw);
  }
};

/// @}
} // namespace erworks::stm32::clock
