#pragma once

/// @defgroup clock_pllr Clock: G0, G4, GB, L4, L5, U0, WB, WL
/// G0, G4, GB, L4, L5, U0, WB, WL: PLL in RCC_PLLCFGR with named fields, SYSCLK
/// from PLLR. VCO = in / m * n, R = VCO / r. Field encodings follow the SVD
/// widths: PLLR/PLLQ of 2 bits take r/2 - 1 (G4, L4, L5), of 3 bits r - 1; P is
/// PLLPDIV where present, else PLLP = p - 1.
#include <stm32/clock/tree.hpp>

namespace erworks::stm32::clock {
/// @addtogroup clock_pllr
/// @{

enum class pllr_power {
  none,  ///< the reset voltage range covers every SYSCLK
  boost, ///< G4, L4+: range 1 boost (PWR_CR5.R1MODE = 0) above boost_above
  l5,    ///< L5: VOS range 2 up to 26 MHz, 1 up to 80, 0 up to 110
};

struct pllr_limits {
  std::uint32_t                reset_hz; ///< MSI 4 MHz or HSI16
  std::uint32_t                sysclk_max;
  std::uint32_t                apb_max;
  bool                         two_apb = true;
  bool                         msi     = true;
  bool                         hsi_div = false; ///< G0 HSISYS = HSI16 / HSIDIV
  std::uint8_t                 sw_msi  = 0;
  std::uint8_t                 sw_hsi  = 1;
  std::uint8_t                 sw_hse  = 2;
  std::uint8_t                 sw_pll  = 3;
  std::uint32_t                hse_min = 4'000'000;
  std::uint32_t                hse_max = 48'000'000;
  unsigned                     n_min;
  unsigned                     n_max;
  std::uint32_t                vco_in_min = 2'660'000;
  std::uint32_t                vco_out_min;
  std::uint32_t                vco_out_max = 344'000'000;
  /// Flash: HCLK upper limit per wait state (0 ends the table), in the voltage
  /// range used; high: boost or L5 range 0; low: L5 range 2.
  std::array<std::uint32_t, 8> flash;
  std::array<std::uint32_t, 8> flash_high{};
  std::array<std::uint32_t, 8> flash_low{};
  pllr_power                   power       = pllr_power::none;
  std::uint32_t                boost_above = 0;
};

namespace detail {
  template <std::size_t N>
  consteval auto table_max(std::array<std::uint32_t, N> const &t)
    -> std::uint32_t {
    std::uint32_t m = 0;
    for (auto v : t) {
      m = v > m ? v : m;
    }
    return m;
  }

  template <std::size_t N>
  consteval auto flash_ws(std::uint32_t                       hz,
                          std::array<std::uint32_t, N> const &t)
    -> std::uint8_t {
    for (std::size_t ws = 0; ws < N and t[ws] != 0; ++ws) {
      if (hz <= t[ws]) {
        return static_cast<std::uint8_t>(ws);
      }
    }
    invalid_clock_setting(); // HCLK above the flash table
    return 0;
  }
} // namespace detail

template <pllr_limits L>
struct pllr {
  static constexpr auto          limits              = L;
  /// For the kernel clocks (<stm32/clock/kernel.hpp>).
  static constexpr bool          sysclk_from_p       = false;
  static constexpr bool          hsi_div_for_kernels = false;
  static constexpr bool          starts_on_msi       = L.msi;
  static constexpr std::uint32_t hsi_hz              = 16'000'000;

  template <class S>
  static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return L.reset_hz;
    } else if constexpr (is_hsi<S>) {
      static_assert(L.hsi_div or S::div == 0,
                    "clock: this family has no HSI divider");
      return hsi_hz / (S::div == 0 ? 1 : S::div);
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz >= L.hse_min and S::hz <= L.hse_max,
                    "clock: HSE out of range");
      return S::hz;
    } else if constexpr (is_msi<S>) {
      static_assert(L.msi, "clock: this family has no MSI");
      return msi_ranges_l4[msi_range(S::hz, msi_ranges_l4)];
    } else if constexpr (is_pll<S>) {
      using P   = pll_traits<S>;
      using src = typename S::source;
      static_assert(is_hsi<src> or is_hse<src> or (L.msi and is_msi<src>),
                    "clock: PLL input is HSI16, HSE or MSI");
      static_assert(hsi_div_of<src> == 0,
                    "clock: the PLL takes HSI16 undivided");
      static_assert(P::template only<m, n, p, q, r>,
                    "clock: PLL takes m, n, p, q, r");
      constexpr unsigned mv = P::template get<m, 1>, nv = P::template get<n, 8>,
                         rv      = P::template get<r, 2>;
      constexpr auto     vco_in  = hz<src>() / mv;
      constexpr auto     vco_out = vco_in * nv;
      static_assert(mv >= 1 and mv <= 16, "clock: PLLM out of range");
      static_assert(nv >= L.n_min and nv <= L.n_max,
                    "clock: PLLN out of range");
      static_assert(rv >= 2 and rv <= 8, "clock: PLLR is 2 to 8");
      static_assert(vco_in >= L.vco_in_min and vco_in <= 16'000'000,
                    "clock: VCO input (in / m) out of range");
      static_assert(vco_out >= L.vco_out_min and vco_out <= L.vco_out_max,
                    "clock: VCO output (in / m * n) out of range");
      return vco_out / rv;
    } else {
      static_assert(false, "clock: unsupported SYSCLK source on this family");
    }
  }

  template <class T>
  static consteval auto check() -> bool {
    static_assert(T::sysclk_hz <= L.sysclk_max, "clock: SYSCLK too fast");
    static_assert(T::hclk_hz <= L.sysclk_max, "clock: HCLK too fast");
    static_assert(T::pclk1_hz <= L.apb_max, "clock: APB1 too fast");
    static_assert(L.two_apb or T::apb2_div == 1,
                  "clock: this family has one APB (apb1)");
    static_assert(T::pclk2_hz <= L.apb_max, "clock: APB2 too fast");
    static_assert(T::apb3_div == 1, "clock: this family has no APB3");
    return true;
  }

  /// L5 voltage range for HCLK: 2 up to 26 MHz, 1 up to 80, else 0.
  static consteval auto l5_range(std::uint32_t hclk) -> std::uint8_t {
    return hclk <= 26'000'000 ? 2 : hclk <= 80'000'000 ? 1 : 0;
  }

  template <class T>
  static consteval auto wait_states() -> std::uint8_t {
    if constexpr (L.power == pllr_power::l5) {
      constexpr auto range = l5_range(T::hclk_hz);
      return detail::flash_ws(T::hclk_hz, range == 0   ? L.flash_high
                                          : range == 1 ? L.flash
                                                       : L.flash_low);
    } else if constexpr (L.power == pllr_power::boost and
                         T::hclk_hz > L.boost_above) {
      return detail::flash_ws(T::hclk_hz, L.flash_high);
    } else {
      return detail::flash_ws(T::hclk_hz, L.flash);
    }
  }

  template <class T>
  static void apply(auto rcc, auto flash, auto pwr) {
    using S                   = typename T::sysclk;
    using R                   = root_t<S>;
    using G                   = decltype(rcc);
    constexpr std::uint8_t sw = is_msi<S>   ? L.sw_msi
                                : is_hsi<S> ? L.sw_hsi
                                : is_hse<S> ? L.sw_hse
                                            : L.sw_pll;
    constexpr bool         boost =
      L.power == pllr_power::boost and T::hclk_hz > L.boost_above;
    constexpr bool l5 = L.power == pllr_power::l5;
    // Above 80 MHz the switch goes through AHB /2 for 1 us (G4, L4+, L5).
    constexpr bool soft_start =
      (boost or l5) and T::hclk_hz > 80'000'000 and T::ahb_div == 1;

    // Voltage first, then wait states, both up from reset.
    if constexpr (boost or l5) {
      if constexpr (has_field<G, "rcc", "apb1enr1", "pwren">) {
        set<"rcc", "apb1enr1">(rcc, value<"pwren">{1});
      }
    }
    if constexpr (boost) {
      set<"pwr", "cr5">(pwr, value<"r1mode">{0});
    }
    if constexpr (l5) {
      set<"pwr", "cr1">(pwr, value<"vos">{l5_range(T::hclk_hz)});
      wait_for<"pwr", "sr2", "vosf">(pwr, 0);
    }
    set<"flash", "acr">(flash, value<"latency">{wait_states<T>()});

    if constexpr (is_msi<R> and msi_hz_of<R> != L.reset_hz) {
      // MSI runs from reset; a new range is taken while it is ready.
      constexpr std::uint8_t range = msi_range(R::hz, msi_ranges_l4);
      if constexpr (has_field<G, "rcc", "cr", "msirgsel">) {
        set<"rcc", "cr">(rcc, value<"msirange">{range}, value<"msirgsel">{1});
      } else {
        set<"rcc", "cr">(rcc, value<"msirange">{range});
      }
      wait_for<"rcc", "cr", "msirdy">(rcc, 1);
    }
    if constexpr (is_hsi<R>) {
      start_hsi(rcc);
      if constexpr (L.hsi_div) {
        set<"rcc", "cr">(
          rcc, value<"hsidiv">{log2_bits(R::div == 0 ? 1 : R::div, 7)});
      }
    }
    if constexpr (is_hse<R>) {
      start_hse<R>(rcc);
    }
    if constexpr (is_pll<S>) {
      using P                = pll_traits<S>;
      constexpr unsigned src = is_msi<R> ? 1 : is_hsi<R> ? 2 : 3;
      constexpr unsigned mv = P::template get<m, 1>, nv = P::template get<n, 8>;
      constexpr auto     enc = [](unsigned v, unsigned width) {
        return width == 2 ? v / 2 - 1 : v - 1; // 2 bits: /2 /4 /6 /8
      };
      constexpr unsigned rw = bit_masks<G, "rcc", "pllcfgr", "pllr">.second;
      constexpr unsigned qw = bit_masks<G, "rcc", "pllcfgr", "pllq">.second;
      constexpr unsigned mw = bit_masks<G, "rcc", "pllcfgr", "pllm">.second;
      constexpr unsigned rv = P::template get<r, 2>;
      constexpr unsigned qv = P::template get<q, 2>;
      static_assert(mv <= 1u << mw, "clock: PLLM out of range on this part");
      static_assert(rw != 2 or rv % 2 == 0, "clock: PLLR is 2, 4, 6 or 8");
      static_assert(qw != 2 or qv % 2 == 0, "clock: PLLQ is 2, 4, 6 or 8");
      set<"rcc", "pllcfgr">(rcc, value<"pllsrc">{src}, value<"pllm">{mv - 1},
                            value<"plln">{nv}, value<"pllr">{enc(rv, rw)},
                            value<"pllren">{1});
      if constexpr (P::template get<q, 0> != 0) {
        set<"rcc", "pllcfgr">(rcc, value<"pllq">{enc(qv, qw)},
                              value<"pllqen">{1});
      }
      if constexpr (P::template get<p, 0> != 0) {
        constexpr unsigned pv = P::template get<p, 0>;
        if constexpr (has_field<G, "rcc", "pllcfgr", "pllpdiv">) {
          static_assert(pv >= 2 and pv <= 31, "clock: PLLP is 2 to 31");
          set<"rcc", "pllcfgr">(rcc, value<"pllpdiv">{pv}, value<"pllpen">{1});
        } else {
          static_assert(pv >= 2 and pv <= 32, "clock: PLLP is 2 to 32");
          set<"rcc", "pllcfgr">(rcc, value<"pllp">{pv - 1}, value<"pllpen">{1});
        }
      }
      set<"rcc", "cr">(rcc, value<"pllon">{1});
      wait_for<"rcc", "cr", "pllrdy">(rcc, 1);
    }
    set_dividers<T, soft_start ? 2 : T::ahb_div>(rcc);
    set<"rcc", "cfgr">(rcc, value<"sw">{sw});
    wait_for<"rcc", "cfgr", "sws">(rcc, sw);
    if constexpr (soft_start) {
      short_delay();
      set_dividers<T, 1>(rcc);
    }
  }

  template <class T, unsigned Ahb, class G>
  static void set_dividers(G rcc) {
    if constexpr (L.two_apb) {
      set<"rcc", "cfgr">(rcc, value<"hpre">{hpre_bits(Ahb)},
                         value<"ppre1">{ppre_bits(T::apb1_div)},
                         value<"ppre2">{ppre_bits(T::apb2_div)});
    } else {
      set<"rcc", "cfgr">(rcc, value<"hpre">{hpre_bits(Ahb)},
                         value<"ppre">{ppre_bits(T::apb1_div)});
    }
    // WB, WL: the new dividers apply when their flags read 1.
    if constexpr (has_field<G, "rcc", "cfgr", "hpref">) {
      wait_for<"rcc", "cfgr", "hpref">(rcc, 1);
      wait_for<"rcc", "cfgr", "ppre1f">(rcc, 1);
      wait_for<"rcc", "cfgr", "ppre2f">(rcc, 1);
    }
  }
};

/// @}
} // namespace erworks::stm32::clock
