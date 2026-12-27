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

/// PLLP on L4 and L5, whose three PLLs have one layout. The L4 SVDs are wrong:
/// L47x and L48x list a PLLPDIV that is not there, L433 and L443 lack theirs.
enum class pllr_p {
  by_svd,  ///< other families: PLLPDIV or PLLP as the SVD has it
  div7_17, ///< L471, L475, L476, L485, L486: /7 or /17
  pdiv,    ///< PLLPDIV, /2 to /31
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
  pllr_p                       p           = pllr_p::by_svd;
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
      constexpr unsigned rv = P::template get<r, 2>;
      static_assert(rv >= 2 and rv <= 8, "clock: PLLR is 2 to 8");
      return vco<S>() / rv;
    } else {
      static_assert(false, "clock: unsupported SYSCLK source on this family");
    }
  }

  /// The VCO of a PLL, its settings checked.
  template <class S>
  static consteval auto vco() -> std::uint32_t {
    using P               = pll_traits<S>;
    constexpr unsigned mv = P::template get<m, 1>, nv = P::template get<n, 8>;
    constexpr auto     vco_in  = hz<typename S::source>() / mv;
    constexpr auto     vco_out = vco_in * nv;
    static_assert(mv >= 1 and mv <= 16, "clock: PLLM out of range");
    static_assert(nv >= L.n_min and nv <= L.n_max, "clock: PLLN out of range");
    static_assert(vco_in >= L.vco_in_min and vco_in <= 16'000'000,
                  "clock: VCO input (in / m) out of range");
    static_assert(vco_out >= L.vco_out_min and vco_out <= L.vco_out_max,
                  "clock: VCO output (in / m * n) out of range");
    return vco_out;
  }

  /// The VCO of PLLSAI1 (PLL2) or PLLSAI2 (PLL3).
  template <class Pll>
  static consteval auto extra_vco() -> std::uint32_t {
    return vco<Pll>();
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

  template <class T>
  static constexpr bool has_extra = not std::is_void_v<typename T::pll2> or
                                    not std::is_void_v<typename T::pll3>;

  /// L5 voltage range for HCLK: 2 up to 26 MHz, 1 up to 80, else 0. Range 2
  /// holds the PLL outputs to 26 MHz, so not with PLLSAI1 or PLLSAI2.
  template <class T>
  static consteval auto l5_range() -> std::uint8_t {
    return T::hclk_hz <= 26'000'000 and not has_extra<T> ? 2
           : T::hclk_hz <= 80'000'000                    ? 1
                                                         : 0;
  }

  template <class T>
  static consteval auto wait_states() -> std::uint8_t {
    if constexpr (L.power == pllr_power::l5) {
      constexpr auto range = l5_range<T>();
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
      set<"pwr", "cr1">(pwr, value<"vos">{l5_range<T>()});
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
      if constexpr (L.p != pllr_p::by_svd) {
        set_reg<"rcc", "pllcfgr">(rcc, src | (mv - 1) << 4 | word<S, true>());
      } else {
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
            set<"rcc", "pllcfgr">(rcc, value<"pllpdiv">{pv},
                                  value<"pllpen">{1});
          } else {
            static_assert(pv >= 2 and pv <= 32, "clock: PLLP is 2 to 32");
            set<"rcc", "pllcfgr">(rcc, value<"pllp">{pv - 1},
                                  value<"pllpen">{1});
          }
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

  /// L4, L5: N and the outputs of one of the three PLLs, as its register has
  /// them. R: PLLR runs even when not given (SYSCLK's).
  template <class Pll, bool R>
  static consteval auto word() -> std::uint32_t {
    using P               = pll_traits<Pll>;
    constexpr unsigned pv = P::template get<p, 0>, qv = P::template get<q, 0>,
                       rv = P::template get < r, R ? 2 : 0 > ;
    static_assert(L.p != pllr_p::div7_17 or pv == 0 or pv == 7 or pv == 17,
                  "clock: PLLP is 7 or 17 on this part");
    static_assert(pv == 0 or (pv >= 2 and pv <= 31), "clock: PLLP is 2 to 31");
    static_assert(qv % 2 == 0 and qv <= 8, "clock: PLLQ is 2, 4, 6 or 8");
    static_assert(rv % 2 == 0 and rv <= 8, "clock: PLLR is 2, 4, 6 or 8");
    std::uint32_t w = P::template get<n, 8> << 8;
    if (pv != 0) {
      w |=
        1U << 16 | (L.p == pllr_p::pdiv ? pv << 27 : (pv == 17 ? 1U << 17 : 0));
    }
    if (qv != 0) {
      w |= 1U << 20 | (qv / 2 - 1) << 21;
    }
    if (rv != 0) {
      w |= 1U << 24 | (rv / 2 - 1) << 25;
    }
    return w;
  }

  /// PLLSAI1 (PLL2) and PLLSAI2 (PLL3) of L4 and L5, for kernel clocks.
  template <class T, class G>
  static void start_extra(G rcc)
  requires(L.p != pllr_p::by_svd)
  {
    static_assert(L.power != pllr_power::l5 or T::configured,
                  "clock: PLL2 and PLL3 need a stm32_sysclk_source on L5: "
                  "reset leaves the core voltage too low for them");
    start_extra_source<T>(rcc);
    start_one<T, typename T::pll2, "pllsai1">(rcc);
    start_one<T, typename T::pll3, "pllsai2">(rcc);
  }

  /// One of them. The source (but on L5) and M (but on L4+, L5) are the main
  /// PLL's.
  template <class T, class Pll, stdx::ct_string Id, class G>
  static void start_one(G rcc) {
    if constexpr (not std::is_void_v<Pll>) {
      static constexpr auto cfgr = Id + stdx::ct_string{"cfgr"};
      static_assert(has_reg<G, "rcc", cfgr>,
                    "clock: this part has no PLLSAI2 (stm32_pll3_*)");
      static_assert(vco<Pll>() != 0); // the limits, used or not
      using X = pll_traits<Pll>;
      using S = root_t<Pll>;
      constexpr bool own_m =
        has_field<G, "rcc", cfgr, Id + stdx::ct_string{"m"}>;
      constexpr bool own_src =
        has_field<G, "rcc", cfgr, Id + stdx::ct_string{"src"}>;
      static_assert((X::template get<q, 0> == 0 or
                     has_field<G, "rcc", cfgr, Id + stdx::ct_string{"q"}>) and
                      (X::template get<r, 0> == 0 or
                       has_field<G, "rcc", cfgr, Id + stdx::ct_string{"r"}>),
                    "clock: PLLSAI2 of this part lacks an output that "
                    "stm32_pll3_* gives");
      constexpr unsigned src = is_msi<S> ? 1 : is_hsi<S> ? 2 : 3;
      constexpr unsigned mv  = X::template get<m, 1>;
      static_assert(own_m or mv == shared_m<T>(),
                    "clock: PLLSAI1 and PLLSAI2 share pll_m on this part");
      static_assert(own_m or mv <= 8, "clock: PLLM out of range on this part");
      if constexpr (not own_src and not is_pll<typename T::sysclk>) {
        set<"rcc", "pllcfgr">(rcc, value<"pllsrc">{src});
        if constexpr (not own_m) {
          set<"rcc", "pllcfgr">(rcc, value<"pllm">{mv - 1});
        }
      }
      set_reg<"rcc", cfgr>(rcc, (own_src ? src : 0U) |
                                  (own_m ? mv - 1 : 0U) << 4 |
                                  word<Pll, false>());
      set<"rcc", "cr">(rcc, value<Id + stdx::ct_string{"on"}>{1});
      wait_for<"rcc", "cr", Id + stdx::ct_string{"rdy"}>(rcc, 1);
    }
  }

  /// PLLCFGR's M: SYSCLK's, else the first of the two others'.
  template <class T>
  static consteval auto shared_m() -> unsigned {
    using S = typename T::sysclk;
    using E = std::conditional_t<std::is_void_v<typename T::pll2>,
                                 typename T::pll3, typename T::pll2>;
    return pll_traits<std::conditional_t<is_pll<S>, S, E>>::template get<m, 1>;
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
