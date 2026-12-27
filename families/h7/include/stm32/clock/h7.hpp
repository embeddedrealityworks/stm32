#pragma once
// H7 (RM0433 H742/H743/H745/H747/H750/H753/H755/H757, RM0468 H723/H725/H730/
// H733/H735, RM0455 H7A3/H7B0/H7B3): SYSCLK from HSI 64 MHz at reset, in VOS3
// until raised. SYSCLK from PLL1P; HCLK = SYSCLK / ahb (D1CPRE stays /1);
// apb1/apb2 are the D2 (CD) APBs, apb3 sets both the D1 (CD) and D3 (SRD) APBs.
// H7R/H7S have another RCC: see <stm32/clock/h7rs.hpp>.
#include <stm32/clock/h7rs.hpp>
#include <stm32/clock/kernel.hpp>
#include <stm32/clock/tree.hpp>

#include <string_view>

namespace erworks::stm32::clock {

enum class h7_line { classic, h72x, h7ab };

struct h7_limits {
  h7_line line;
  bool    ldo_only; // no SMPS: the supply is LDO
  // Voltage scales, lowest first (VOS3, VOS2, VOS1, VOS0): SYSCLK and HCLK
  // limits, PWR VOS value, flash wait-state table (HCLK per state).
  std::array<std::uint32_t, 4>                sys_max;
  std::array<std::uint32_t, 4>                hclk_max;
  std::array<std::uint8_t, 4>                 vos_bits;
  std::array<std::array<std::uint32_t, 8>, 4> flash;
  std::uint8_t                                wrhigh_max;
  std::uint32_t                               vco_min;
  std::uint32_t                               vco_max;
};

consteval auto h7_limits_for(std::string_view l) -> h7_limits {
  auto const in = [&](auto... ls) { return ((l == ls) or ...); };
  if (in("h723", "h725", "h730", "h733", "h735", "h73x")) {
    return {.line       = h7_line::h72x,
            .ldo_only   = in("h723", "h730", "h733"),
            .sys_max    = {170'000'000, 300'000'000, 400'000'000, 520'000'000},
            .hclk_max   = {85'000'000, 150'000'000, 200'000'000, 260'000'000},
            .vos_bits   = {0b01, 0b10, 0b11, 0b00},
            .flash      = {{{35'000'000, 70'000'000, 85'000'000},
                            {50'000'000, 100'000'000, 150'000'000},
                            {67'000'000, 133'000'000, 200'000'000},
                            {70'000'000, 140'000'000, 210'000'000, 275'000'000}}},
            .wrhigh_max = 3,
            .vco_min    = 192'000'000,
            .vco_max    = 836'000'000};
  }
  if (in("h7a3", "h7b0", "h7b3")) {
    return {.line       = h7_line::h7ab,
            .ldo_only   = false, // the Q variants have an SMPS
            .sys_max    = {88'000'000, 160'000'000, 225'000'000, 280'000'000},
            .hclk_max   = {88'000'000, 160'000'000, 225'000'000, 280'000'000},
            .vos_bits   = {0b00, 0b01, 0b10, 0b11},
            .flash      = {{{22'000'000, 44'000'000, 66'000'000, 88'000'000},
                            {34'000'000, 68'000'000, 102'000'000, 136'000'000,
                             160'000'000},
                            {38'000'000, 76'000'000, 114'000'000, 152'000'000,
                             190'000'000, 225'000'000},
                            {42'000'000, 84'000'000, 126'000'000, 168'000'000,
                             210'000'000, 252'000'000, 280'000'000}}},
            .wrhigh_max = 3,
            .vco_min    = 128'000'000,
            .vco_max    = 560'000'000};
  }
  // shortcut: VOS0 (480 MHz, SYSCFG ODEN) is not offered on the classic line;
  // add it when a board needs more than 400 MHz.
  return {.line       = h7_line::classic,
          .ldo_only   = in("h742", "h743", "h750", "h753"),
          .sys_max    = {200'000'000, 300'000'000, 400'000'000, 0},
          .hclk_max   = {100'000'000, 150'000'000, 200'000'000, 0},
          .vos_bits   = {0b01, 0b10, 0b11, 0},
          .flash      = {{{45'000'000, 90'000'000, 135'000'000, 180'000'000,
                           225'000'000},
                          {55'000'000, 110'000'000, 165'000'000, 220'000'000},
                          {70'000'000, 140'000'000, 210'000'000},
                          {}}},
          .wrhigh_max = 2,
          .vco_min    = 192'000'000,
          .vco_max    = 836'000'000};
}

template <h7_limits L> struct h7_model {
  static constexpr auto          limits = L;
  static constexpr std::uint32_t hsi_hz = 64'000'000;
  static constexpr bool          ab     = L.line == h7_line::h7ab;
  /// For the kernel clocks (<stm32/clock/kernel.hpp>).
  static constexpr bool sysclk_from_p = true, hsi_div_for_kernels = true,
                        starts_on_msi = false;

  template <class S> static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return hsi_hz;
    } else if constexpr (is_hsi<S>) {
      return hsi_hz / (S::div == 0 ? 1 : S::div);
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz >= 4'000'000 and S::hz <= 50'000'000,
                    "clock: HSE out of range");
      return S::hz;
    } else if constexpr (is_pll<S>) {
      using P   = pll_traits<S>;
      using src = typename S::source;
      static_assert(is_hsi<src> or is_hse<src>, "clock: PLL1 input is HSI or HSE");
      static_assert(P::template only<m, n, p, q, r>,
                    "clock: PLL1 takes m, n, p, q, r");
      constexpr unsigned mv = P::template get<m, 32>, nv = P::template get<n, 129>,
                         pv = P::template get<p, 2>;
      constexpr auto     ref = hz<src>() / mv;
      constexpr auto     vco = ref * nv;
      static_assert(mv >= 1 and mv <= 63, "clock: DIVM1 is 1 to 63");
      static_assert(nv >= 4 and nv <= 512, "clock: DIVN1 is 4 to 512");
      // H72x also takes 1; elsewhere DIVP1 is even.
      static_assert(pv <= 128 and (pv % 2 == 0 or (pv == 1 and L.line == h7_line::h72x)),
                    "clock: DIVP1 is even, 2 to 128 (H72x: or 1)");
      static_assert(ref >= 2'000'000 and ref <= 16'000'000,
                    "clock: PLL1 input (in / m) is 2 to 16 MHz (wide VCO)");
      static_assert(vco >= L.vco_min and vco <= L.vco_max,
                    "clock: PLL1 VCO (in / m * n) out of range");
      return vco / pv;
    } else {
      static_assert(false, "clock: unsupported SYSCLK source on this family");
    }
  }

  template <class T> static consteval auto vos() -> std::uint8_t {
    for (std::uint8_t i = 0; i < 4; ++i) {
      if (L.sys_max[i] != 0 and T::sysclk_hz <= L.sys_max[i] and
          T::hclk_hz <= L.hclk_max[i]) {
        return i;
      }
    }
    invalid_clock_setting(); // SYSCLK or HCLK above every voltage scale
    return 0;
  }

  template <class T> static consteval auto wait_states() -> std::uint8_t {
    auto const &t = L.flash[vos<T>()];
    for (std::uint8_t ws = 0; ws < 8 and t[ws] != 0; ++ws) {
      if (T::hclk_hz <= t[ws]) {
        return ws;
      }
    }
    invalid_clock_setting();
    return 0;
  }

  template <class T> static consteval auto check() -> bool {
    constexpr auto scale = vos<T>();
    (void)wait_states<T>();
    static_assert(T::pclk1_hz <= L.hclk_max[scale] / 2 and
                    T::pclk2_hz <= L.hclk_max[scale] / 2 and
                    T::pclk3_hz <= L.hclk_max[scale] / 2,
                  "clock: APB above half the HCLK limit");
    static_assert(scale == 0 or L.ldo_only or T::power != supplies::part_default,
                  "clock: this H7 has an SMPS: set the supply option (ldo or "
                  "direct-smps, as the board is wired) to raise the voltage");
    static_assert(not L.ldo_only or T::power != supplies::direct_smps,
                  "clock: this H7 has no SMPS");
    return true;
  }

  template <class T> static void apply(auto rcc, auto flash, auto pwr) {
    using S  = typename T::sysclk;
    using R  = root_t<S>;
    using PW = decltype(pwr);
    constexpr std::uint8_t sw    = is_hsi<S> ? 0 : is_hse<S> ? 2 : 3;
    constexpr std::uint8_t scale = vos<T>();

    if constexpr (scale > 0) {
      // The supply is written once after reset (it locks), then the active
      // voltage is ready.
      constexpr bool smps = T::power == supplies::direct_smps;
      if constexpr (has_field<PW, "pwr", "cr3", "scuen">) {
        set<"pwr", "cr3">(pwr, value<"scuen">{0}, value<"ldoen">{1},
                          value<"bypass">{0});
      } else if constexpr (has_field<PW, "pwr", "cr3", "smpsen">) {
        set<"pwr", "cr3">(pwr, value<"smpsen">{smps}, value<"ldoen">{not smps},
                          value<"bypass">{0});
      } else {
        set<"pwr", "cr3">(pwr, value<"sden">{smps}, value<"ldoen">{not smps},
                          value<"bypass">{0});
      }
      wait_for<"pwr", "csr1", "actvosrdy">(pwr, 1);
      if constexpr (ab) {
        set<"pwr", "srdcr">(pwr, value<"vos">{L.vos_bits[scale]});
        wait_for<"pwr", "srdcr", "vosrdy">(pwr, 1);
      } else {
        set<"pwr", "d3cr">(pwr, value<"vos">{L.vos_bits[scale]});
        wait_for<"pwr", "d3cr", "vosrdy">(pwr, 1);
      }
    }
    constexpr std::uint8_t ws     = wait_states<T>();
    constexpr std::uint8_t wrhigh = ws < L.wrhigh_max ? ws : L.wrhigh_max;
    set<"flash", "acr">(flash, value<"latency">{ws}, value<"wrhighfreq">{wrhigh});
    wait_for<"flash", "acr", "latency">(flash, ws);

    if constexpr (is_hsi<R> and hsi_div_of<R> > 1) {
      set<"rcc", "cr">(rcc, value<"hsidiv">{log2_bits(hsi_div_of<R>, 3)});
      wait_for<"rcc", "cr", "hsidivf">(rcc, 1);
    }
    if constexpr (is_hse<R>) {
      start_hse<R>(rcc);
    }
    if constexpr (is_pll<S>) {
      using P = pll_traits<S>;
      constexpr unsigned mv  = P::template get<m, 32>;
      constexpr auto     ref = hz<R>() / mv;
      constexpr unsigned rge = ref < 4'000'000 ? 1 : ref < 8'000'000 ? 2 : 3;
      set<"rcc", "pllckselr">(rcc, value<"pllsrc">{is_hse<R> ? 2u : 0u},
                              value<"divm1">{mv});
      set<"rcc", "pllcfgr">(rcc, value<"pll1rge">{rge}, value<"pll1vcosel">{0},
                            value<"pll1fracen">{0}, value<"divp1en">{1},
                            value<"divq1en">{P::template get<q, 0> != 0},
                            value<"divr1en">{P::template get<r, 0> != 0});
      set<"rcc", "pll1divr">(rcc, value<"divn1">{P::template get<n, 129> - 1},
                             value<"divp1">{P::template get<p, 2> - 1},
                             value<"divq1">{P::template get<q, 2> - 1},
                             value<"divr1">{P::template get<r, 2> - 1});
      set<"rcc", "cr">(rcc, value<"pll1on">{1});
      wait_for<"rcc", "cr", "pll1rdy">(rcc, 1);
    }
    if constexpr (ab) {
      set<"rcc", "cdcfgr1">(rcc, value<"hpre">{hpre_bits(T::ahb_div)},
                            value<"cdppre">{ppre_bits(T::apb3_div)});
      set<"rcc", "cdcfgr2">(rcc, value<"cdppre1">{ppre_bits(T::apb1_div)},
                            value<"cdppre2">{ppre_bits(T::apb2_div)});
      set<"rcc", "srdcfgr">(rcc, value<"srdppre">{ppre_bits(T::apb3_div)});
    } else {
      set<"rcc", "d1cfgr">(rcc, value<"hpre">{hpre_bits(T::ahb_div)},
                           value<"d1ppre">{ppre_bits(T::apb3_div)});
      set<"rcc", "d2cfgr">(rcc, value<"d2ppre1">{ppre_bits(T::apb1_div)},
                           value<"d2ppre2">{ppre_bits(T::apb2_div)});
      set<"rcc", "d3cfgr">(rcc, value<"d3ppre">{ppre_bits(T::apb3_div)});
    }
    set<"rcc", "cfgr">(rcc, value<"sw">{sw});
    wait_for<"rcc", "cfgr", "sws">(rcc, sw);
  }

  /// The VCO of PLL2 or PLL3.
  template <class Pll>
  static consteval auto extra_vco() -> std::uint32_t {
    return wide_vco<Pll, L.vco_min, L.vco_max>(hz<root_t<Pll>>());
  }

  /// PLL2 and PLL3, for kernel clocks. The three PLLs share one input.
  template <class T> static void start_extra(auto rcc) {
    start_extra_source<T>(rcc);
    start_one<T, 2>(rcc);
    start_one<T, 3>(rcc);
  }

  /// One of them: its input, multiplier, dividers, then on.
  template <class T, unsigned I> static void start_one(auto rcc) {
    using Pll = std::conditional_t<I == 2, typename T::pll2, typename T::pll3>;
    if constexpr (not std::is_void_v<Pll>) {
      using P = pll_traits<Pll>;
      static_assert(extra_vco<Pll>() != 0); // the limits, used or not
      static constexpr auto id = pll_name<I>;
      static constexpr auto num = digit<I>;
      constexpr unsigned mv = P::template get<m, 32>;
      using str = stdx::ct_string<5>;
      set<"rcc", "pllckselr">(rcc, value<"pllsrc">{is_hse<root_t<Pll>> ? 2u : 0u},
                              value<str{"divm"} + num>{mv});
      set<"rcc", "pllcfgr">(
        rcc, value<id + stdx::ct_string{"rge"}>{wide_range(hz<root_t<Pll>>() / mv)},
        value<id + stdx::ct_string{"vcosel"}>{0},
        value<id + stdx::ct_string{"fracen"}>{0},
        value<str{"divp"} + num + stdx::ct_string{"en"}>{P::template get<p, 0> != 0},
        value<str{"divq"} + num + stdx::ct_string{"en"}>{P::template get<q, 0> != 0},
        value<str{"divr"} + num + stdx::ct_string{"en"}>{P::template get<r, 0> != 0});
      set<"rcc", id + stdx::ct_string{"divr"}>(
        rcc, value<str{"divn"} + num>{P::template get<n, 4> - 1},
        value<str{"divp"} + num>{P::template get<p, 2> - 1},
        value<str{"divq"} + num>{P::template get<q, 2> - 1},
        value<str{"divr"} + num>{P::template get<r, 2> - 1});
      set<"rcc", "cr">(rcc, value<id + stdx::ct_string{"on"}>{1});
      wait_for<"rcc", "cr", id + stdx::ct_string{"rdy"}>(rcc, 1);
    }
  }

  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    return std::array{
      kernel_mux{"usart1 usart6 usart9 uart9 usart10", "d2ccip2r", "usart16910sel", {source::pclk2, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"usart1 usart6 usart9 uart9 usart10", "d2ccip2r", "usart16sel", {source::pclk2, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"usart2 usart3 uart4 uart5 uart7 uart8", "d2ccip2r", "usart234578sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"lpuart1", "d3ccipr", "lpuart1sel", {source::pclk3, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"i2c1 i2c2 i2c3 i2c5", "d2ccip2r", "i2c123sel", {source::pclk1, source::pll3_r, source::hsi, source::csi}},
      kernel_mux{"i2c4", "d3ccipr", "i2c4sel", {source::pclk3, source::pll3_r, source::hsi, source::csi}},
      kernel_mux{"spi1 spi2 spi3", "d2ccip1r", "spi123sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}},
      kernel_mux{"spi4 spi5", "d2ccip1r", "spi45sel", {source::pclk2, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::hse}},
      kernel_mux{"spi6", "d3ccipr", "spi6sel", {source::pclk3, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::hse}},
      kernel_mux{"lptim1", "d2ccip2r", "lptim1sel", {source::pclk1, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim2", "d3ccipr", "lptim2sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim3 lptim4 lptim5", "d3ccipr", "lptim345sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"fdcan", "d2ccip1r", "fdcansel", {source::hse, source::pll1_q, source::pll2_q}},
      kernel_mux{"usb", "d2ccip2r", "usbsel", {source::none, source::pll1_q, source::pll3_q, source::hsi48}, needs::mhz48, source::hsi48},
      kernel_mux{"rng", "d2ccip2r", "rngsel", {source::hsi48, source::pll1_q, source::lse, source::lsi}, needs::up_to_48},
      kernel_mux{"sdmmc1 sdmmc2", "d1ccipr", "sdmmcsel", {source::pll1_q, source::pll2_r}},
      kernel_mux{"sai1", "d2ccip1r", "sai1sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}, needs::setting},
      kernel_mux{"sai2 sai3", "d2ccip1r", "sai23sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}, needs::setting},
      kernel_mux{"swpmi", "d2ccip1r", "swpmisel", {source::pclk1, source::hsi}},
      kernel_mux{"swpmi", "d2ccip1r", "swpsel", {source::pclk1, source::hsi}},
      kernel_mux{"octospi1 octospi2", "d1ccipr", "octospisel", {source::hclk, source::pll1_q, source::pll2_r, source::per}},
      kernel_mux{"quadspi", "d1ccipr", "qspisel", {source::hclk, source::pll1_q, source::pll2_r, source::per}},
      kernel_mux{"usart1 usart6 usart9 uart9 usart10", "cdccip2r", "usart16910sel", {source::pclk2, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"usart2 usart3 uart4 uart5 uart7 uart8", "cdccip2r", "usart234578sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"lpuart1", "srdccipr", "lpuart1sel", {source::pclk3, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"i2c1 i2c2 i2c3 i2c5", "cdccip2r", "i2c123sel", {source::pclk1, source::pll3_r, source::hsi, source::csi}},
      kernel_mux{"i2c4", "srdccipr", "i2c4sel", {source::pclk3, source::pll3_r, source::hsi, source::csi}},
      kernel_mux{"spi1 spi2 spi3", "cdccip1r", "spi123sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}},
      kernel_mux{"spi4 spi5", "cdccip1r", "spi45sel", {source::pclk2, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::hse}},
      kernel_mux{"spi6", "srdccipr", "spi6sel", {source::pclk3, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::hse}},
      kernel_mux{"lptim1", "cdccip2r", "lptim1sel", {source::pclk1, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim2", "srdccipr", "lptim2sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim3", "srdccipr", "lptim3sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"fdcan", "cdccip1r", "fdcansel", {source::hse, source::pll1_q, source::pll2_q}},
      kernel_mux{"usb", "cdccip2r", "usbsel", {source::none, source::pll1_q, source::pll3_q, source::hsi48}, needs::mhz48, source::hsi48},
      kernel_mux{"rng", "cdccip2r", "rngsel", {source::hsi48, source::pll1_q, source::lse, source::lsi}, needs::up_to_48},
      kernel_mux{"sdmmc1 sdmmc2", "cdccipr", "sdmmcsel", {source::pll1_q, source::pll2_r}},
      kernel_mux{"sai1", "cdccip1r", "sai1sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}, needs::setting},
      kernel_mux{"swpmi", "cdccip1r", "swpmisel", {source::pclk1, source::hsi}},
      kernel_mux{"octospi1 octospi2", "cdccipr", "octospisel", {source::hclk, source::pll1_q, source::pll2_r, source::per}},
    };
  }
};

template <stdx::ct_string Line>
struct h7 : std::conditional_t<
              static_cast<std::string_view>(Line).starts_with("h7r") or
                static_cast<std::string_view>(Line).starts_with("h7s"),
              h7rs, h7_model<h7_limits_for(static_cast<std::string_view>(Line))>> {};

} // namespace erworks::stm32::clock
