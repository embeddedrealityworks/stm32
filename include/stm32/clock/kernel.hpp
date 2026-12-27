#pragma once

/// @defgroup clock_kernel Kernel clocks
/// The clock each peripheral works from, where RCC has a selector for it.
///
/// Without a setting it is chosen here, from the clocks that run: the reset
/// choice, or else the first other one the selector offers (H7's SPI1 comes out
/// of reset on PLL1Q, which seldom runs, and gets HSI). USB takes one of 48
/// MHz. A setting of the cross file, `stm32_kernel_clocks = ['spi1=pll2_p']`,
/// comes first. Peripherals on one selector share the choice.
///
/// The families' tables, `kernels()`, name a selector's peripherals, its field
/// and its sources by field value. Their values are from ST's LL drivers.
#include <stm32/clock/tree.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace erworks::stm32::clock {
/// @addtogroup clock_kernel
/// @{

/// What a selector's sources must run at to be chosen without a setting.
enum class needs : std::uint8_t {
  any,      ///< Anything.
  setting,  ///< Only by a setting: SAI, whose rate the application chooses.
  mhz48,    ///< 48 MHz, for USB.
  up_to_48, ///< At most 48 MHz.
};

/// One selector.
struct kernel_mux {
  std::string_view      names; ///< Its peripherals, separated by spaces.
  std::string_view      reg;   ///< The RCC register.
  std::string_view      field; ///< The field.
  std::array<source, 8> from;  ///< The sources by field value.
  needs                 need   = needs::any;
  source                prefer = source::none; ///< Looked at first.
};

/// @cond INTERNAL
namespace kernel_detail {
  /// The peripheral's name in the tables: USB by any controller, one FDCAN.
  constexpr auto key(std::string_view n) -> std::string_view {
    if (n.ends_with("_s")) {
      n.remove_suffix(2); // H5's secure view
    }
    // H5's and H7RS's otg_hs has a selector of its own, not in the tables.
    return n.starts_with("usb") or (n.starts_with("otg") and n != "otg_hs")
             ? "usb"
           : n.starts_with("fdcan") ? "fdcan"
                                    : n;
  }

  constexpr auto lists(std::string_view names, std::string_view n) -> bool {
    while (not names.empty()) {
      auto const end = std::min(names.find(' '), names.size());
      if (names.substr(0, end) == n) {
        return true;
      }
      names.remove_prefix(std::min(end + 1, names.size()));
    }
    return false;
  }

  template <class F>
  constexpr bool has_table = requires { F::kernels(); };

  template <class F, std::size_t I, bool Field>
  constexpr auto text = [] {
    constexpr auto m = F::kernels()[I];
    constexpr auto s = Field ? m.field : m.reg;
    return stdx::ct_string<s.size() + 1>{s.data(), s.size()};
  }();

  /// Selector I is in this part's RCC.
  template <class F, class G, std::size_t I>
  consteval auto present() -> bool {
    if constexpr (has_reg<G, "rcc", text<F, I, false>>) {
      return has_field<G, "rcc", text<F, I, false>, text<F, I, true>>;
    } else {
      return false;
    }
  }

  /// The selector of Name on this part, as an index into the table; -1: none.
  template <class F, class G, stdx::ct_string Name, std::size_t I = 0>
  consteval auto find() -> int {
    if constexpr (not has_table<F>) {
      return -1;
    } else if constexpr (I == F::kernels().size()) {
      return -1;
    } else if constexpr (not lists(F::kernels()[I].names,
                                   key(std::string_view{Name}))) {
      return find<F, G, Name, I + 1>();
    } else if constexpr (present<F, G, I>()) {
      return static_cast<int>(I);
    } else {
      return find<F, G, Name, I + 1>();
    }
  }

  template <class G, stdx::ct_string Reg, stdx::ct_string Prefix>
  constexpr bool has_hsi48 = [] {
    if constexpr (has_reg<G, "rcc", Reg>) {
      return has_field<G, "rcc", Reg, Prefix + stdx::ct_string{"on"}>;
    } else {
      return false;
    }
  }();

  /// Calls f with the register and the field prefix of HSI48's switch: CR,
  /// spelled RC48 in H743's SVD; F0 CR2; L0, L4, L5, G4 CRRCR.
  template <class G>
  constexpr auto hsi48_at(auto f) -> bool {
    if constexpr (has_hsi48<G, "cr", "hsi48">) {
      f.template operator()<"cr", "hsi48">();
    } else if constexpr (has_hsi48<G, "cr", "rc48">) {
      f.template operator()<"cr", "rc48">();
    } else if constexpr (has_hsi48<G, "cr2", "hsi48">) {
      f.template operator()<"cr2", "hsi48">();
    } else if constexpr (has_hsi48<G, "crrcr", "hsi48">) {
      f.template operator()<"crrcr", "hsi48">();
    } else {
      return false;
    }
    return true;
  }

  /// VCO / div for a PLL output; 0 when its divider was not given.
  consteval auto output(std::uint32_t vco, unsigned div) -> std::uint32_t {
    return div == 0 ? 0 : vco / div;
  }

  template <class T, class Pll>
  consteval auto extra(source s, source p) -> std::uint32_t {
    if constexpr (std::is_void_v<Pll>) {
      return 0;
    } else {
      using P            = pll_traits<Pll>;
      constexpr auto vco = T::family::template extra_vco<Pll>();
      return output(vco, s == p ? P::template get<clock::p, 0>
                         : static_cast<int>(s) == static_cast<int>(p) + 1
                           ? P::template get<q, 0>
                           : P::template get<r, 0>);
    }
  }

  template <class T>
  consteval auto pll1(source s) -> std::uint32_t {
    using S = typename T::sysclk;
    if constexpr (requires { T::family::template pll1_output<T>(s); }) {
      return is_pll<S> ? T::family::template pll1_output<T>(s) : 0;
    } else if constexpr (is_pll<S>) {
      using P                 = pll_traits<S>;
      // SYSCLK comes from P or R, at /2 when not given.
      constexpr bool     on_p = T::family::sysclk_from_p;
      constexpr unsigned main =
        on_p ? P::template get<p, 2> : P::template get<r, 2>;
      // SYSCLK is rounded down: back up to the VCO, a multiple of n.
      constexpr std::uint64_t times = P::template get<n, 1>;
      constexpr auto          vco   = static_cast<std::uint32_t>(
        (std::uint64_t{T::sysclk_hz} * main + times - 1) / times * times);
      return s == (on_p ? source::pll1_p : source::pll1_r) ? T::sysclk_hz
             : s == source::pll1_p ? output(vco, P::template get<p, 0>)
             : s == source::pll1_q ? output(vco, P::template get<q, 0>)
                                   : output(vco, P::template get<r, 0>);
    } else {
      return 0;
    }
  }

  template <class Pll>
  constexpr bool on_hse = false;
  template <class S, class... Ps>
  constexpr bool on_hse<pll<S, Ps...>> = is_hse<S>;

  /// HSE's frequency when something in the tree has started it.
  template <class T>
  consteval auto hse_hz() -> std::uint32_t {
    if constexpr (is_hse<root_t<typename T::sysclk>>) {
      return root_t<typename T::sysclk>::hz;
    } else if constexpr (on_hse<typename T::pll2>) {
      return root_t<typename T::pll2>::hz;
    } else if constexpr (on_hse<typename T::pll3>) {
      return root_t<typename T::pll3>::hz;
    } else {
      return 0;
    }
  }

  template <class T>
  consteval auto hsi_hz() -> std::uint32_t {
    using F = typename T::family;
    using R = root_t<typename T::sysclk>;
    if constexpr (is_hsi<R> and F::hsi_div_for_kernels) {
      return F::template hz<R>();
    } else {
      return F::template hz<hsi<0>>();
    }
  }

  template <class T>
  consteval auto msi_hz() -> std::uint32_t {
    using R = root_t<typename T::sysclk>;
    // It goes on at the reset range when SYSCLK leaves it.
    return is_msi<R>                  ? msi_hz_of<R>
           : T::family::starts_on_msi ? T::family::template hz<reset>()
                                      : 0;
  }
} // namespace kernel_detail

/// @endcond

/// A source's frequency; 0 when it does not run, or is not known here.
/// @tparam T the clock tree.
/// @tparam G the RCC group.
template <class T, class G>
consteval auto source_hz(source s) -> std::uint32_t {
  namespace kd = kernel_detail;
  switch (s) {
  case source::pclk1:
    return T::pclk1_hz;
  case source::pclk2:
    return T::pclk2_hz;
  case source::pclk3:
    return T::pclk3_hz;
  case source::hclk:
    return T::hclk_hz;
  case source::sysclk:
    return T::sysclk_hz;
  case source::hsi:
  case source::per: // CKPERSEL stays at HSI
    return kd::hsi_hz<T>();
  case source::hsi48:
    return kd::hsi48_at<G>([]<stdx::ct_string, stdx::ct_string> {}) ? 48'000'000
                                                                    : 0;
  case source::hse:
    return kd::hse_hz<T>();
  case source::msi:
    return kd::msi_hz<T>();
  case source::lse:
    return 32768;
  case source::lsi:
    return 32000;
  case source::pll1_p:
  case source::pll1_q:
  case source::pll1_r:
    return kd::pll1<T>(s);
  case source::pll2_p:
  case source::pll2_q:
  case source::pll2_r:
    return kd::extra<T, typename T::pll2>(s, source::pll2_p);
  case source::pll3_p:
  case source::pll3_q:
  case source::pll3_r:
    return kd::extra<T, typename T::pll3>(s, source::pll3_p);
  default:
    return 0;
  }
}

/// A peripheral's kernel clock.
struct kernel_choice {
  bool          has_mux = false;        ///< RCC has a selector for it.
  bool          given   = false;        ///< By a setting.
  std::uint8_t  value   = 0;            ///< The field's value.
  source        from    = source::none; ///< none: nothing suitable runs.
  std::uint32_t hz      = 0;            ///< Its frequency.
};

/// @cond INTERNAL
namespace kernel_detail {
  /// The setting for selector I, or none.
  template <class T, class G, int I>
  consteval auto setting() -> source {
    return []<class... Ks>(settings<Ks...>) {
      source s    = source::none;
      auto   take = [&](int i, source from) {
        if (i == I) {
          if (s != source::none and s != from) {
            invalid_clock_setting(); // two settings for one shared selector
          }
          s = from;
        }
      };
      (take(find<typename T::family, G, Ks::name>(), Ks::from), ...);
      return s;
    }(typename T::kernels{});
  }
} // namespace kernel_detail

/// @endcond

/// The kernel clock of a peripheral.
/// @tparam T the clock tree.
/// @tparam G the RCC group.
/// @tparam Name the peripheral's.
template <class T, class G, stdx::ct_string Name>
constexpr kernel_choice kernel_of = [] {
  namespace kd    = kernel_detail;
  using F         = typename T::family;
  constexpr int i = kd::find<F, G, Name>();
  kernel_choice c{};
  if constexpr (i >= 0) {
    constexpr auto m   = F::kernels()[static_cast<std::size_t>(i)];
    constexpr auto set = kd::setting<T, G, i>();

    c.has_mux        = true;
    c.given          = set != source::none;
    // LSE and LSI are the RTC's to start: only by a setting.
    auto const suits = [&](source s) {
      auto const hz = source_hz<T, G>(s);
      return m.need != needs::setting and s != source::lse and
             s != source::lsi and hz != 0 and
             (m.need == needs::any or
              (hz <= 48'120'000 and
               (m.need == needs::up_to_48 or hz >= 47'880'000)));
    };
    auto const take = [&](source s) {
      for (std::size_t v = 0; v < m.from.size(); ++v) {
        if (s != source::none and m.from[v] == s) {
          c.value = static_cast<std::uint8_t>(v);
          c.from  = s;
          c.hz    = source_hz<T, G>(s);
          return;
        }
      }
    };
    if (c.given) {
      take(set);
    } else if (suits(m.prefer)) {
      take(m.prefer);
    } else {
      for (auto const s : m.from) {
        if (suits(s)) {
          take(s);
          break;
        }
      }
    }
  }
  return c;
}();

/// Starts the peripheral's kernel clock, where it is one of the internal
/// oscillators, and selects it.
/// @tparam T the clock tree.
/// @tparam Name the peripheral's.
template <class T, stdx::ct_string Name, class G>
void enable_kernel(G rcc) {
  namespace kd     = kernel_detail;
  constexpr auto c = kernel_of<T, G, Name>;
  if constexpr (c.from == source::hsi and T::family::starts_on_msi) {
    start_hsi(rcc);
  }
  if constexpr (c.from == source::hsi48) {
    kd::hsi48_at<G>([&]<stdx::ct_string Reg, stdx::ct_string Prefix> {
      set<"rcc", Reg>(rcc, value<Prefix + stdx::ct_string{"on"}>{1});
      wait_for<"rcc", Reg, Prefix + stdx::ct_string{"rdy"}>(rcc, 1);
    });
  }
  if constexpr (c.value != 0) {
    constexpr auto i =
      static_cast<std::size_t>(kd::find<typename T::family, G, Name>());
    set<"rcc", kd::text<typename T::family, i, false>>(
      rcc, value<kd::text<typename T::family, i, true>>{c.value});
  }
}

/// Whether a setting can be kept: a selector, one of its sources, running.
template <class T, class G, class K>
consteval auto check_kernel() -> bool {
  constexpr auto c = kernel_of<T, G, K::name>;
  static_assert(c.has_mux, "clock: stm32_kernel_clocks names a peripheral "
                           "without a selector on this part");
  static_assert(not c.has_mux or c.from == K::from,
                "clock: this peripheral's selector does not have the source "
                "that stm32_kernel_clocks gives it");
  static_assert(c.from != K::from or c.hz != 0,
                "clock: the source that stm32_kernel_clocks gives does not run "
                "(a PLL output without its divider, HSE unused?)");
  return true;
}

/// @}
} // namespace erworks::stm32::clock
