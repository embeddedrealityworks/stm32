#pragma once

/// @defgroup clock_pllcfgr Clock: F2, F4, F7
/// F2, F4, F7: PLL in RCC_PLLCFGR, SYSCLK from P. VCO = in / m * n, P = VCO /
/// p.
#include <stm32/clock/tree.hpp>

namespace erworks::stm32::clock {
/// @addtogroup clock_pllcfgr
/// @{

enum class f4_power {
  none,      ///< the reset voltage scale covers every SYSCLK
  scale1_84, ///< F410/F411/F412/F413/F423: VOS scale 1 above 84 MHz
  overdrive, ///< F42x/F43x/F446/F469/F479 above 168 MHz, F7 above 180 MHz
};

struct pllcfgr_limits {
  std::uint32_t sysclk_max;
  std::uint32_t apb1_max;
  std::uint32_t apb2_max;
  std::uint32_t vco_out_min     = 100'000'000;
  unsigned      n_min           = 50;
  bool          has_r           = false;
  f4_power      power           = f4_power::none;
  std::uint32_t overdrive_above = 168'000'000;
  bool          caches = true; ///< F2/F4 ACR: prefetch, I and D cache on
};

template <pllcfgr_limits L>
struct pllcfgr {
  static constexpr auto          limits              = L;
  /// For the kernel clocks (<stm32/clock/kernel.hpp>).
  static constexpr bool          sysclk_from_p       = true;
  static constexpr bool          hsi_div_for_kernels = false;
  static constexpr bool          starts_on_msi       = false;
  static constexpr std::uint32_t hsi_hz              = 16'000'000;

  template <class S>
  static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return hsi_hz;
    } else if constexpr (is_hsi<S>) {
      static_assert(S::div == 0, "clock: this family has no HSI divider");
      return hsi_hz;
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz >= 1'000'000 and S::hz <= 50'000'000,
                    "clock: HSE out of range");
      return S::hz;
    } else if constexpr (is_pll<S>) {
      using P   = pll_traits<S>;
      using src = typename S::source;
      static_assert(is_hsi<src> or is_hse<src>,
                    "clock: PLL input is HSI or HSE");
      static_assert(P::template only<m, n, p, q, r>,
                    "clock: PLL takes m, n, p, q, r");
      static_assert(L.has_r or not has_r<P>(), "clock: this part has no PLLR");
      constexpr auto vco_in  = hz<src>() / P::template get<m, 16>;
      constexpr auto vco_out = vco_in * P::template get<n, 192>;
      constexpr auto pdiv    = P::template get<p, 2>;
      static_assert(P::template get<m, 16> >= 2 and
                      P::template get<m, 16> <= 63,
                    "clock: PLLM is 2 to 63");
      static_assert(P::template get<n, 192> >= L.n_min and
                      P::template get<n, 192> <= 432,
                    "clock: PLLN out of range");
      static_assert(pdiv == 2 or pdiv == 4 or pdiv == 6 or pdiv == 8,
                    "clock: PLLP is 2, 4, 6 or 8");
      static_assert(P::template get<q, 4> >= 2 and P::template get<q, 4> <= 15,
                    "clock: PLLQ is 2 to 15");
      static_assert(P::template get<r, 2> >= 2 and P::template get<r, 2> <= 7,
                    "clock: PLLR is 2 to 7");
      static_assert(vco_in >= 950'000 and vco_in <= 2'100'000,
                    "clock: VCO input (in / m) out of range");
      static_assert(vco_out >= L.vco_out_min and vco_out <= 432'000'000,
                    "clock: VCO output (in / m * n) out of range");
      return vco_out / pdiv;
    } else {
      static_assert(false, "clock: unsupported SYSCLK source on this family");
    }
  }

  template <class P>
  static consteval auto has_r() -> bool {
    return P::template get<r, 0> != 0;
  }

  template <class T>
  static consteval auto check() -> bool {
    static_assert(T::sysclk_hz <= L.sysclk_max, "clock: SYSCLK too fast");
    static_assert(T::pclk1_hz <= L.apb1_max, "clock: APB1 too fast");
    static_assert(T::pclk2_hz <= L.apb2_max, "clock: APB2 too fast");
    static_assert(T::apb3_div == 1, "clock: this family has no APB3");
    return true;
  }

  template <class T>
  static void apply(auto rcc, auto flash, auto pwr) {
    using S                   = typename T::sysclk;
    using R                   = root_t<S>;
    constexpr std::uint8_t sw = is_hsi<S> ? 0 : is_hse<S> ? 1 : 2;
    constexpr bool         scale1 =
      L.power == f4_power::scale1_84 and T::hclk_hz > 84'000'000;
    constexpr bool overdrive =
      L.power == f4_power::overdrive and T::hclk_hz > L.overdrive_above;

    // Wait states for 2.7 to 3.6 V: 30 MHz per state. On F2/F4 ACR has
    // write-only cache-reset bits, so it is written whole: latency, then
    // prefetch, instruction and data cache on.
    constexpr std::uint32_t ws = wait_states(T::hclk_hz, 30'000'000);
    if constexpr (L.caches) {
      set_reg<"flash", "acr">(flash, ws | 0b111u << 8);
    } else {
      set<"flash", "acr">(flash, value<"latency">{ws});
    }
    if constexpr (scale1 or overdrive) {
      set<"rcc", "apb1enr">(rcc, value<"pwren">{1});
    }
    if constexpr (scale1) {
      // Takes effect when the PLL starts; VOSRDY follows.
      set<"pwr", "cr">(pwr, value<"vos">{0b11});
    }
    if constexpr (is_hse<R>) {
      set<"rcc", "cr">(rcc, value<"hsebyp">{R::bypass});
      set<"rcc", "cr">(rcc, value<"hseon">{1});
      wait_for<"rcc", "cr", "hserdy">(rcc, 1);
    }
    if constexpr (is_pll<S>) {
      using P                    = pll_traits<S>;
      // PLLCFGR fields are single bits in most SVDs, so the register is
      // written whole; reserved bits keep their reset value (PLLR 2 = bit 29).
      constexpr std::uint32_t mv = P::template get<m, 16>,
                              nv = P::template get<n, 192>,
                              pv = P::template get<p, 2>,
                              qv = P::template get<q, 4>,
                              rv = P::template get<r, 2>;
      set_reg<"rcc", "pllcfgr">(rcc, mv | nv << 6 | (pv / 2 - 1) << 16 |
                                       std::uint32_t{is_hse<R>} << 22 |
                                       qv << 24 | rv << 28);
      set<"rcc", "cr">(rcc, value<"pllon">{1});
      wait_for<"rcc", "cr", "pllrdy">(rcc, 1);
    }
    if constexpr (scale1) {
      wait_for<"pwr", "csr", "vosrdy">(pwr, 1);
    }
    if constexpr (overdrive) {
      // F4: CR/CSR, F7: CR1/CSR1.
      constexpr bool f7 = has_reg<decltype(pwr), "pwr", "cr1">;
      if constexpr (f7) {
        set<"pwr", "cr1">(pwr, value<"oden">{1});
        wait_for<"pwr", "csr1", "odrdy">(pwr, 1);
        set<"pwr", "cr1">(pwr, value<"odswen">{1});
        wait_for<"pwr", "csr1", "odswrdy">(pwr, 1);
      } else {
        set<"pwr", "cr">(pwr, value<"oden">{1});
        wait_for<"pwr", "csr", "odrdy">(pwr, 1);
        set<"pwr", "cr">(pwr, value<"odswen">{1});
        wait_for<"pwr", "csr", "odswrdy">(pwr, 1);
      }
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
