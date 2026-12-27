#pragma once

/// @defgroup clock_cfgr_mul Clock: L0, L1
/// L0, L1: PLL in RCC_CFGR. PLL = in * n / r with n PLLMUL (3, 4, 6, 8, 12, 16,
/// 24, 32, 48) and r PLLDIV (2, 3, 4); in is HSI16 or HSE.
#include <stm32/clock/tree.hpp>

namespace erworks::stm32::clock {
/// @addtogroup clock_cfgr_mul
/// @{

/// MSIRANGE 0 to 6.
inline constexpr std::array<std::uint32_t, 7> msi_ranges_l0{
  65536, 131'072, 262'144, 524'288, 1'048'000, 2'097'000, 4'194'000};

consteval auto pllmul_bits(unsigned mul) -> std::uint8_t {
  constexpr std::array<unsigned, 9> muls{3, 4, 6, 8, 12, 16, 24, 32, 48};
  for (std::size_t i = 0; i < muls.size(); ++i) {
    if (muls[i] == mul) {
      return static_cast<std::uint8_t>(i);
    }
  }
  invalid_clock_setting(); // PLLMUL is 3, 4, 6, 8, 12, 16, 24, 32 or 48
  return 0;
}

template <bool L0>
struct cfgr_mul {
  /// For the kernel clocks (<stm32/clock/kernel.hpp>): Q is the 48 MHz of USB,
  /// VCO / 2.
  static constexpr bool sysclk_from_p       = false;
  static constexpr bool hsi_div_for_kernels = true;
  static constexpr bool starts_on_msi       = true;

  template <class T>
  static consteval auto pll1_output(source s) -> std::uint32_t {
    return s == source::pll1_q   ? vco_hz<typename T::sysclk>() / 2
           : s == source::pll1_r ? T::sysclk_hz
                                 : 0;
  }

  static constexpr std::uint32_t hsi_hz = 16'000'000;

  template <class S>
  static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return msi_ranges_l0[5];
    } else if constexpr (is_hsi<S>) {
      static_assert(S::div == 0 or S::div == 1 or (L0 and S::div == 4),
                    "clock: HSI16 divides by 4 on L0 only");
      return hsi_hz / (S::div == 0 ? 1 : S::div);
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz >= 1'000'000 and S::hz <= 24'000'000,
                    "clock: HSE out of range");
      return S::hz;
    } else if constexpr (is_msi<S>) {
      return msi_ranges_l0[msi_range(S::hz, msi_ranges_l0)];
    } else if constexpr (is_pll<S>) {
      using P   = pll_traits<S>;
      using src = typename S::source;
      static_assert(is_hsi<src> or is_hse<src>,
                    "clock: PLL input is HSI16 or HSE");
      static_assert(hsi_div_of<src> == 0,
                    "clock: the PLL takes HSI16 undivided");
      static_assert(P::template only<n, r>,
                    "clock: this family's PLL takes n (PLLMUL) and r (PLLDIV)");
      constexpr auto in  = hz<src>();
      constexpr auto vco = in * P::template get<n, 3>;
      constexpr auto rv  = P::template get<r, 2>;
      (void) pllmul_bits(P::template get<n, 3>);
      static_assert(in >= 2'000'000 and in <= 24'000'000,
                    "clock: PLL input out of range");
      static_assert(rv >= 2 and rv <= 4, "clock: PLLDIV is 2, 3 or 4");
      static_assert(vco <= 96'000'000, "clock: PLL VCO (in * n) above 96 MHz");
      return vco / rv;
    } else {
      static_assert(false, "clock: unsupported SYSCLK source on this family");
    }
  }

  template <class S>
  static consteval auto vco_hz() -> std::uint32_t {
    if constexpr (is_pll<S>) {
      return hz<typename S::source>() * pll_traits<S>::template get<n, 3>;
    } else {
      return 0;
    }
  }

  /// Range 1 (1.8 V) above 16 MHz or a VCO above 48 MHz; the reset range 2
  /// otherwise.
  template <class T>
  static constexpr bool range1 = T::sysclk_hz > 16'000'000 or
                                 vco_hz<typename T::sysclk>() > 48'000'000;

  template <class T>
  static consteval auto check() -> bool {
    static_assert(T::sysclk_hz <= 32'000'000, "clock: SYSCLK too fast");
    static_assert(T::apb3_div == 1, "clock: this family has no APB3");
    return true;
  }

  template <class T>
  static void apply(auto rcc, auto flash, auto pwr) {
    using S                   = typename T::sysclk;
    using R                   = root_t<S>;
    constexpr std::uint8_t sw = is_msi<S>   ? 0
                                : is_hsi<S> ? 1
                                : is_hse<S> ? 2
                                            : 3;
    // Wait states: 1 above 16 MHz in range 1, above 8 MHz in range 2.
    constexpr std::uint8_t ws =
      T::hclk_hz > (range1<T> ? 16'000'000u : 8'000'000u) ? 1 : 0;

    if constexpr (range1<T>) {
      set<"rcc", "apb1enr">(rcc, value<"pwren">{1});
      wait_for<"pwr", "csr", "vosf">(pwr, 0);
      set<"pwr", "cr">(pwr, value<"vos">{0b01});
      wait_for<"pwr", "csr", "vosf">(pwr, 0);
    }
    if constexpr (ws != 0) {
      if constexpr (not L0) {
        // L1: 64-bit access before the wait state.
        set<"flash", "acr">(flash, value<"acc64">{1});
        wait_for<"flash", "acr", "acc64">(flash, 1);
      }
      set<"flash", "acr">(flash, value<"latency">{ws});
      wait_for<"flash", "acr", "latency">(flash, ws);
    }
    if constexpr (is_msi<R> and msi_hz_of<R> != msi_ranges_l0[5]) {
      set<"rcc", "icscr">(rcc,
                          value<"msirange">{msi_range(R::hz, msi_ranges_l0)});
    }
    if constexpr (is_hsi<R>) {
      if constexpr (L0) {
        set<"rcc", "cr">(rcc, value<"hsi16diven">{R::div == 4},
                         value<"hsi16on">{1});
        wait_for<"rcc", "cr", "hsi16rdyf">(rcc, 1);
      } else {
        start_hsi(rcc);
      }
    }
    if constexpr (is_hse<R>) {
      start_hse<R>(rcc);
    }
    if constexpr (is_pll<S>) {
      using P = pll_traits<S>;
      set<"rcc", "cfgr">(rcc, value<"pllsrc">{is_hse<R>},
                         value<"pllmul">{pllmul_bits(P::template get<n, 3>)},
                         value<"plldiv">{P::template get<r, 2> - 1});
      set<"rcc", "cr">(rcc, value<"pllon">{1});
      wait_for<"rcc", "cr", "pllrdy">(rcc, 1);
    }
    set<"rcc", "cfgr">(rcc, value<"hpre">{hpre_bits(T::ahb_div)},
                       value<"ppre1">{ppre_bits(T::apb1_div)},
                       value<"ppre2">{ppre_bits(T::apb2_div)});
    set<"rcc", "cfgr">(rcc, value<"sw">{sw});
    wait_for<"rcc", "cfgr", "sws">(rcc, sw);
  }
};

/// @}
} // namespace erworks::stm32::clock
