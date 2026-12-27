#pragma once

/// @defgroup clock_pll1 Clock: H5, U5, WBA
/// H5, U5, WBA: PLL1 in RCC_PLL1CFGR/PLL1DIVR, SW in CFGR1, dividers in CFGR2,
/// voltage scaling in PWR_VOSCR (H5) or PWR_VOSR (U5, WBA). VCO = in / m * n;
/// SYSCLK from P (H5) or R (U5, WBA).
#include <stm32/clock/tree.hpp>

namespace erworks::stm32::clock {
/// @addtogroup clock_pll1
/// @{

enum class pll1_kind { h5, u5, wba };

/// U5 MSIS ranges, MSISRANGE 0 to 15.
inline constexpr std::array<std::uint32_t, 16> msi_ranges_u5{
  48'000'000, 24'000'000, 16'000'000, 12'000'000, 4'000'000, 2'000'000,
  1'330'000,  1'000'000,  3'072'000,  1'536'000,  1'024'000, 768'000,
  400'000,    200'000,    133'000,    100'000};

struct pll1_limits {
  pll1_kind                                   kind;
  std::uint32_t                               reset_hz;
  std::uint32_t                               hsi_hz;
  std::uint32_t                               sysclk_max;
  std::uint32_t                               hse_min;
  std::uint32_t                               hse_max;
  unsigned                                    m_max;
  std::uint32_t                               vco_out_min;
  std::uint32_t                               vco_out_max;
  /// Voltage scales, lowest first: the HCLK each allows, the PWR VOS value that
  /// selects it, and the flash wait-state table (HCLK limit per state) in it.
  std::array<std::uint32_t, 4>                vos_max;
  std::array<std::uint8_t, 4>                 vos_bits;
  std::array<std::array<std::uint32_t, 8>, 4> flash;
  std::uint8_t                                reset_vos; ///< index into vos_max
  std::uint8_t sw_msi  = 0, sw_hsi, sw_hse, sw_pll;
  std::uint8_t src_msi = 1, src_hsi, src_hse = 3;
};

template <pll1_limits L>
struct pll1 {
  static constexpr auto limits              = L;
  static constexpr bool h5                  = L.kind == pll1_kind::h5;
  static constexpr bool u5                  = L.kind == pll1_kind::u5;
  static constexpr bool wba                 = L.kind == pll1_kind::wba;
  /// For the kernel clocks (<stm32/clock/kernel.hpp>).
  static constexpr bool sysclk_from_p       = h5;
  static constexpr bool hsi_div_for_kernels = true;
  static constexpr bool starts_on_msi       = u5;

  template <class S>
  static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return L.reset_hz;
    } else if constexpr (is_hsi<S>) {
      static_assert(h5 or S::div == 0, "clock: this family has no HSI divider");
      // H5: HSI 64 MHz / HSIDIV, /2 at reset.
      return h5 ? L.hsi_hz / (S::div == 0 ? 2 : S::div) : L.hsi_hz;
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz >= L.hse_min and S::hz <= L.hse_max,
                    "clock: HSE out of range");
      return S::hz;
    } else if constexpr (is_msi<S>) {
      static_assert(u5, "clock: this family has no MSI");
      return msi_ranges_u5[msi_range(S::hz, msi_ranges_u5)];
    } else if constexpr (is_pll<S>) {
      using P   = pll_traits<S>;
      using src = typename S::source;
      static_assert(is_hsi<src> or is_hse<src> or (u5 and is_msi<src>),
                    "clock: PLL1 input is HSI, HSE or (U5) MSIS");
      static_assert(P::template only<m, n, p, q, r>,
                    "clock: PLL1 takes m, n, p, q, r");
      constexpr unsigned mv = P::template get<m, 1>, nv = P::template get<n, 4>;
      constexpr auto     ref = hz<src>() / mv;
      constexpr auto     vco = ref * nv;
      constexpr unsigned out =
        h5 ? P::template get<p, 2> : P::template get<r, 1>;
      static_assert(mv >= 1 and mv <= L.m_max, "clock: PLL1M out of range");
      static_assert(nv >= 4 and nv <= 512, "clock: PLL1N is 4 to 512");
      static_assert(out >= 1 and out <= 128, "clock: PLL1 divider is 1 to 128");
      static_assert(not h5 or out % 2 == 0, "clock: H5 PLL1P is even");
      static_assert(ref >= (h5 ? 2'000'000u : 4'000'000u) and ref <= 16'000'000,
                    "clock: PLL1 input (in / m) out of range");
      static_assert(vco >= L.vco_out_min and vco <= L.vco_out_max,
                    "clock: PLL1 VCO (in / m * n) out of range");
      return vco / out;
    } else {
      static_assert(false, "clock: unsupported SYSCLK source on this family");
    }
  }

  template <class T>
  static consteval auto vos() -> std::uint8_t {
    for (std::uint8_t i = 0; i < 4; ++i) {
      if (L.vos_max[i] != 0 and T::hclk_hz <= L.vos_max[i]) {
        return i;
      }
    }
    invalid_clock_setting(); // HCLK above every voltage scale
    return 0;
  }

  template <class T>
  static consteval auto wait_states() -> std::uint8_t {
    auto const &t = L.flash[vos<T>()];
    for (std::uint8_t ws = 0; ws < 8 and t[ws] != 0; ++ws) {
      if (T::hclk_hz <= t[ws]) {
        return ws;
      }
    }
    invalid_clock_setting();
    return 0;
  }

  template <class T>
  static consteval auto check() -> bool {
    static_assert(T::sysclk_hz <= L.sysclk_max, "clock: SYSCLK too fast");
    (void) vos<T>();
    (void) wait_states<T>();
    return true;
  }

  template <class T>
  static void apply(auto rcc, auto flash, auto pwr) {
    using S                      = typename T::sysclk;
    using R                      = root_t<S>;
    using G                      = decltype(rcc);
    constexpr std::uint8_t sw    = is_msi<S>   ? L.sw_msi
                                   : is_hsi<S> ? L.sw_hsi
                                   : is_hse<S> ? L.sw_hse
                                               : L.sw_pll;
    constexpr std::uint8_t scale = vos<T>();

    // Voltage scale up from reset, then wait states.
    if constexpr (scale > L.reset_vos) {
      if constexpr (u5) {
        set<"rcc", "ahb3enr">(rcc, value<"pwren">{1});
      } else if constexpr (wba) {
        set<"rcc", "ahb4enr">(rcc, value<"pwren">{1});
      }
      if constexpr (h5) {
        set<"pwr", "voscr">(pwr, value<"vos">{L.vos_bits[scale]});
        wait_for<"pwr", "vossr", "vosrdy">(pwr, 1);
      } else {
        set<"pwr", "vosr">(pwr, value<"vos">{L.vos_bits[scale]});
        wait_for<"pwr", "vosr", "vosrdy">(pwr, 1);
      }
    }
    constexpr std::uint8_t ws = wait_states<T>();
    if constexpr (h5) {
      // WRHIGHFREQ: flash programming delay, 0 to 84 MHz, 1 to 168, 2 above.
      constexpr std::uint8_t wrhigh = T::hclk_hz <= 84'000'000    ? 0
                                      : T::hclk_hz <= 168'000'000 ? 1
                                                                  : 2;
      set<"flash", "acr">(flash, value<"latency">{ws},
                          value<"wrhighfreq">{wrhigh});
    } else {
      set<"flash", "acr">(flash, value<"latency">{ws});
    }
    wait_for<"flash", "acr", "latency">(flash, ws);

    if constexpr (is_msi<R> and msi_hz_of<R> != L.reset_hz) {
      set<"rcc", "icscr1">(
        rcc, value<"msisrange">{msi_range(msi_hz_of<R>, msi_ranges_u5)},
        value<"msirgsel">{1});
      wait_for<"rcc", "cr", "msisrdy">(rcc, 1);
    }
    if constexpr (is_hsi<R>) {
      start_hsi(rcc);
      if constexpr (h5) {
        set<"rcc", "cr">(rcc, value<"hsidiv">{log2_bits(
                                hsi_div_of<R> == 0 ? 2 : hsi_div_of<R>, 3)});
        wait_for<"rcc", "cr", "hsidivf">(rcc, 1);
      }
    }
    if constexpr (is_hse<R>) {
      start_hse<R>(rcc);
    }
    if constexpr (is_pll<S>) {
      using P                = pll_traits<S>;
      constexpr unsigned mv  = P::template get<m, 1>;
      constexpr auto     ref = hz<R>() / mv;
      constexpr unsigned src = is_msi<R>   ? L.src_msi
                               : is_hsi<R> ? L.src_hsi
                                           : L.src_hse;
      // Input range: H5 2-4, 4-8, 8-16 MHz (wide VCO, 2 MHz and up); U5,
      // WBA 4-8 (0) or 8-16 (3).
      constexpr unsigned rge = h5 ? (ref < 4'000'000   ? 1
                                     : ref < 8'000'000 ? 2
                                                       : 3)
                                  : (ref < 8'000'000 ? 0 : 3);
      constexpr unsigned pv = P::template get<p, 2>, qv = P::template get<q, 2>,
                         rv = P::template get<r, 2>;
      if constexpr (u5) {
        // EPOD booster input (PLL1 source / MBOOST) at most 16 MHz.
        constexpr std::uint32_t in     = hz<R>();
        constexpr unsigned      mboost = in <= 16'000'000   ? 0
                                         : in <= 32'000'000 ? 1
                                                            : 2;
        set<"rcc", "pll1cfgr">(rcc, value<"pll1mboost">{mboost});
      }
      if constexpr (has_field<G, "rcc", "pll1cfgr", "divm1">) {
        set<"rcc", "pll1cfgr">(rcc, value<"pll1src">{src}, value<"divm1">{mv},
                               value<"pll1rge">{rge});
      } else {
        set<"rcc", "pll1cfgr">(rcc, value<"pll1src">{src},
                               value<"pll1m">{h5 ? mv : mv - 1},
                               value<"pll1rge">{rge});
      }
      set<"rcc", "pll1divr">(rcc, value<"pll1n">{P::template get<n, 4> - 1},
                             value<"pll1p">{pv - 1}, value<"pll1q">{qv - 1},
                             value<"pll1r">{rv - 1});
      set<"rcc", "pll1cfgr">(
        rcc, value<"pll1pen">{h5 or P::template get<p, 0> != 0},
        value<"pll1qen">{P::template get<q, 0> != 0},
        value<"pll1ren">{not h5 or P::template get<r, 0> != 0});
      if constexpr (u5 and scale >= 2) {
        // Range 1 and 2 above 55 MHz run the PLL through the EPOD booster.
        set<"pwr", "vosr">(pwr, value<"boosten">{1});
        wait_for<"pwr", "vosr", "boostrdy">(pwr, 1);
      }
      set<"rcc", "cr">(rcc, value<"pll1on">{1});
      wait_for<"rcc", "cr", "pll1rdy">(rcc, 1);
    }
    if constexpr (wba) {
      // AHB5 (radio) at most 32 MHz: HPRE5 /1 /2 /3 /4 /6 from PLL1.
      constexpr std::uint32_t sys   = T::sysclk_hz;
      constexpr std::uint8_t  hpre5 = sys <= 32'000'000   ? 0b000
                                      : sys <= 64'000'000 ? 0b100
                                      : sys <= 96'000'000 ? 0b101
                                                          : 0b110;
      if constexpr (is_pll<S>) {
        set<"rcc", "cfgr4">(rcc, value<"hpre5">{hpre5});
      }
      // WBA HPRE is 3 bits: /1, then /2 /4 /8 /16 as 0b100 to 0b111.
      constexpr std::uint8_t hpre =
        T::ahb_div == 1 ? 0 : 0b011 + log2_bits(T::ahb_div, 4);
      set<"rcc", "cfgr2">(rcc, value<"hpre">{hpre},
                          value<"ppre1">{ppre_bits(T::apb1_div)},
                          value<"ppre2">{ppre_bits(T::apb2_div)});
      set<"rcc", "cfgr3">(rcc, value<"ppre7">{ppre_bits(T::apb3_div)});
    } else if constexpr (h5) {
      set<"rcc", "cfgr2">(rcc, value<"hpre">{hpre_bits(T::ahb_div)},
                          value<"ppre1">{ppre_bits(T::apb1_div)},
                          value<"ppre2">{ppre_bits(T::apb2_div)},
                          value<"ppre3">{ppre_bits(T::apb3_div)});
    } else {
      set<"rcc", "cfgr2">(rcc, value<"hpre">{hpre_bits(T::ahb_div)},
                          value<"ppre1">{ppre_bits(T::apb1_div)},
                          value<"ppre2">{ppre_bits(T::apb2_div)});
      set<"rcc", "cfgr3">(rcc, value<"ppre3">{ppre_bits(T::apb3_div)});
    }
    set<"rcc", "cfgr1">(rcc, value<"sw">{sw});
    wait_for<"rcc", "cfgr1", "sws">(rcc, sw);
  }

  /// The VCO of PLL2 or PLL3.
  template <class Pll>
  static consteval auto extra_vco() -> std::uint32_t {
    return wide_vco<Pll, L.vco_out_min, L.vco_out_max>(hz<root_t<Pll>>());
  }

  /// PLL2 and PLL3 (H5), for kernel clocks.
  template <class T>
  static void start_extra(auto rcc)
  requires h5
  {
    start_extra_source<T>(rcc);
    [&]<unsigned... I>(std::integer_sequence<unsigned, I...>) {
      (start_one<T, I + 2>(rcc), ...);
    }(std::make_integer_sequence<unsigned, 2>{});
  }

  /// One of them: its input, multiplier, dividers, then on.
  template <class T, unsigned I>
  static void start_one(auto rcc) {
    using Pll = std::conditional_t<I == 2, typename T::pll2, typename T::pll3>;
    if constexpr (not std::is_void_v<Pll>) {
      using P = pll_traits<Pll>;
      static_assert(extra_vco<Pll>() != 0); // the limits, used or not
      using G                    = decltype(rcc);
      static constexpr auto id   = pll_name<I>;
      static constexpr auto cfgr = id + stdx::ct_string{"cfgr"},
                            divr = id + stdx::ct_string{"divr"};
      static_assert(has_reg<G, "rcc", cfgr>, "clock: this part has no PLL3");
      constexpr unsigned    mv   = P::template get<m, 1>;
      static constexpr auto divm = [] {
        if constexpr (has_field<G, "rcc", cfgr, id + stdx::ct_string{"m"}>) {
          return id + stdx::ct_string{"m"};
        } else {
          return stdx::ct_string{"divm"} + digit<I>;
        }
      }();
      set<"rcc", cfgr>(
        rcc,
        value<id + stdx::ct_string{"src"}>{is_hsi<root_t<Pll>> ? L.src_hsi
                                                               : L.src_hse},
        value<divm>{mv},
        value<id + stdx::ct_string{"rge"}>{wide_range(hz<root_t<Pll>>() / mv)},
        value<id + stdx::ct_string{"pen"}>{P::template get<p, 0> != 0},
        value<id + stdx::ct_string{"qen"}>{P::template get<q, 0> != 0},
        value<id + stdx::ct_string{"ren"}>{P::template get<r, 0> != 0});
      set<"rcc", divr>(
        rcc, value<id + stdx::ct_string{"n"}>{P::template get<n, 4> - 1},
        value<id + stdx::ct_string{"p"}>{P::template get<p, 2> - 1},
        value<id + stdx::ct_string{"q"}>{P::template get<q, 2> - 1},
        value<id + stdx::ct_string{"r"}>{P::template get<r, 2> - 1});
      set<"rcc", "cr">(rcc, value<id + stdx::ct_string{"on"}>{1});
      wait_for<"rcc", "cr", id + stdx::ct_string{"rdy"}>(rcc, 1);
    }
  }
};

/// @}
} // namespace erworks::stm32::clock
