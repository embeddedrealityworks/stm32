// Host unit tests on mock peripherals (mock_bus.hpp), for the configured part:
// register writes go to a map and a log instead of the bus.
#include <stm32/clock.hpp>
#include <stm32/mcu.hpp>

#include <async/just.hpp>

#include <boost/ut.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <iostream>
#include <string_view>
#include <tuple>
#include <vector>

using boost::ut::expect;
using boost::ut::operator""_test;
using groov::literals::operator""_f;
using groov::literals::operator""_r;
namespace mcu = erworks::stm32;
namespace clk = erworks::stm32::clock;

namespace {
void write_now(auto... specs) {
  async::just(specs...) | groov::sync_write();
}

// The name index (clock::index) answers as groov's own resolve does: hits,
// misses, fields reached without their register, two-part paths and
// ambiguous names (a field name in several registers), and is_reg for a
// register but not a field.
template <class G, stdx::ct_string... Ps>
constexpr bool index_agrees = clk::resolvable<G, groov::path<Ps...>> ==
                              groov::can_resolve<G, groov::path<Ps...>>;
template <class G, stdx::ct_string N>
constexpr bool reg_agrees = clk::is_reg<G, N> == [] {
  if constexpr (groov::can_resolve<G, groov::path<N>>) {
    return requires { decltype(G::resolve(groov::path<N>{}))::address; };
  } else {
    return false;
  }
}();
using rcc_t   = decltype(mcu::rcc);
using gpioa_t = decltype(mcu::gpioa);
static_assert(index_agrees<rcc_t, "cr"> and index_agrees<rcc_t, "cfgr"> and
              index_agrees<rcc_t, "hsion"> and index_agrees<rcc_t, "pllon"> and
              index_agrees<rcc_t, "sw"> and index_agrees<rcc_t, "rcc"> and
              index_agrees<rcc_t, "nosuch">);
static_assert(index_agrees<rcc_t, "cfgr", "sw"> and
              index_agrees<rcc_t, "cr", "hsion"> and
              index_agrees<rcc_t, "rcc", "cr", "hsion"> and
              index_agrees<rcc_t, "cr", "nosuch"> and
              index_agrees<rcc_t, "nosuch", "hsion">);
static_assert(index_agrees<gpioa_t, "moder"> and
              index_agrees<gpioa_t, "moder0"> and
              index_agrees<gpioa_t, "mode0"> and
              index_agrees<gpioa_t, "odr", "odr0">);
static_assert(reg_agrees<rcc_t, "cr"> and reg_agrees<rcc_t, "hsion"> and
              reg_agrees<gpioa_t, "moder"> and reg_agrees<gpioa_t, "nosuch">);

// A register is found also where another register's field has its name, as
// FDCAN's TEST and CCCR.TEST.
using shadowed_t = groov::group<"can",
                                groov::mmio_bus<>,
                                groov::reg<"cccr",
                                           std::uint32_t,
                                           std::uintptr_t{0x18},
                                           groov::w::replace,
                                           groov::field<"test", bool, 7, 7>>,
                                groov::reg<"test",
                                           std::uint32_t,
                                           std::uintptr_t{0x10},
                                           groov::w::replace,
                                           groov::field<"lbck", bool, 4, 4>>>;
static_assert(not groov::can_resolve<shadowed_t, groov::path<"test">>);
static_assert(clk::reg_address<shadowed_t, "can", "test"> == 0x10);
static_assert(clk::reg_address<shadowed_t, "can", "cccr"> == 0x18 and
              not clk::has_reg<shadowed_t, "can", "lbck">);

// Every kind of field a write has to spare: read-write, flags cleared by 1 and
// by 0, read-only, and one split into bits. On the mock bus by its name.
using mixed_t = groov::group<
  "rcc",
  groov::mmio_bus<>,
  groov::reg<
    "r",
    std::uint32_t,
    std::uintptr_t{0x20},
    groov::w::replace,
    groov::field<"mode", std::uint8_t, 2, 0>,
    groov::field<"on", bool, 3, 3>,
    groov::field<"done", bool, 4, 4, groov::w::one_to_clear>,
    groov::field<"err", bool, 5, 5, groov::w::zero_to_clear>,
    groov::field<"busy", bool, 6, 6, groov::read_only<groov::w::ignore>>,
    groov::field<"div0", bool, 8, 8>,
    groov::field<"div1", bool, 12, 12>>,
  groov::reg<
    "f",
    std::uint32_t,
    std::uintptr_t{0x24},
    groov::w::replace,
    groov::field<"done", bool, 0, 0, groov::w::one_to_clear>,
    groov::
      field<"rest", std::uint32_t, 31, 1, groov::read_only<groov::w::ignore>>>>;

// The bus accesses of f() on a register that reads 0xFFFF.
auto accesses(auto f) -> std::vector<mock::access> {
  mock::reset();
  mock::regs[0x20] = mock::regs[0x24] = 0xFFFF;
  f();
  return mock::log;
}

// A field by SVD name (see clock::set), for reading the mock registers.
template <class G, stdx::ct_string P, stdx::ct_string R, stdx::ct_string F>
struct field {
  static constexpr bool exists = [] {
    if constexpr (clk::has_reg<G, P, R>) {
      return clk::has_field<G, P, R, F>;
    } else {
      return false;
    }
  }();

  static auto address() -> std::uintptr_t {
    return clk::reg_address<G, P, R>;
  }

  static auto get(std::uint32_t raw) -> std::uint32_t {
    auto const &[masks, width] = clk::bit_masks<G, P, R, F>;
    std::uint32_t v            = 0;
    for (unsigned i = 0; i < width; ++i) {
      v |= ((raw & masks[i]) != 0 ? 1u : 0u) << i;
    }
    return v;
  }

  static void put(std::uint32_t &raw, std::uint32_t v) {
    auto const &[masks, width] = clk::bit_masks<G, P, R, F>;
    for (unsigned i = 0; i < width; ++i) {
      raw = (v >> i & 1u) != 0 ? raw | masks[i] : raw & ~masks[i];
    }
  }

  static auto now() -> std::uint32_t {
    return get(mock::regs[address()]);
  }
};

// The hardware's side: after a store to From, To follows it: 1 while From is
// non-zero (a ready flag), the same value (copy: SWS follows SW), or 1 after
// any store (applied: WB/WL HPREF once the divider takes).
struct rule {
  std::uintptr_t        from;
  std::function<void()> play;
};

std::vector<rule> rules;

enum class mode { ready, copy, applied };

template <class From, class To, mode M = mode::ready>
void follow() {
  if constexpr (From::exists and To::exists) {
    rules.push_back({From::address(), [] {
                       auto const v = From::now();
                       To::put(mock::regs[To::address()],
                               M == mode::copy    ? v
                               : M == mode::ready ? std::uint32_t{v != 0}
                                                  : 1u);
                     }});
  }
}

template <class G>
void play_rcc() {
  follow<field<G, "rcc", "cr", "hsion">, field<G, "rcc", "cr", "hsirdy">>();
  follow<field<G, "rcc", "cr", "hseon">, field<G, "rcc", "cr", "hserdy">>();
  follow<field<G, "rcc", "cr", "pllon">, field<G, "rcc", "cr", "pllrdy">>();
  follow<field<G, "rcc", "cr", "pll1on">, field<G, "rcc", "cr", "pll1rdy">>();
  follow<field<G, "rcc", "cr", "pll2on">, field<G, "rcc", "cr", "pll2rdy">>();
  follow<field<G, "rcc", "cr", "pll3on">, field<G, "rcc", "cr", "pll3rdy">>();
  follow<field<G, "rcc", "cr", "plli2son">,
         field<G, "rcc", "cr", "plli2srdy">>();
  follow<field<G, "rcc", "cr", "pllsaion">,
         field<G, "rcc", "cr", "pllsairdy">>();
  follow<field<G, "rcc", "cr", "pllsai1on">,
         field<G, "rcc", "cr", "pllsai1rdy">>();
  follow<field<G, "rcc", "cr", "pllsai2on">,
         field<G, "rcc", "cr", "pllsai2rdy">>();
  follow<field<G, "rcc", "cr", "msion">, field<G, "rcc", "cr", "msirdy">>();
  follow<field<G, "rcc", "cr", "msison">, field<G, "rcc", "cr", "msisrdy">>();
  follow<field<G, "rcc", "cr", "hsi48on">, field<G, "rcc", "cr", "hsi48rdy">>();
  follow<field<G, "rcc", "cr2", "hsi48on">,
         field<G, "rcc", "cr2", "hsi48rdy">>();
  follow<field<G, "rcc", "crrcr", "hsi48on">,
         field<G, "rcc", "crrcr", "hsi48rdy">>();
  follow<field<G, "rcc", "cr", "hsiusb48on">,
         field<G, "rcc", "cr", "hsiusb48rdy">>();
  follow<field<G, "rcc", "cr", "rc48on">, field<G, "rcc", "cr", "rc48rdy">>();
  follow<field<G, "rcc", "cr", "hsi16on">,
         field<G, "rcc", "cr", "hsi16rdyf">>();
  follow<field<G, "rcc", "cr", "hsipllon">,
         field<G, "rcc", "cr", "hsipllrdy">>();
  // H5, H7: the new HSI divider has taken
  follow<field<G, "rcc", "cr", "hsidiv">, field<G, "rcc", "cr", "hsidivf">,
         mode::applied>();
  // N6: ready flags in RCC_SR
  follow<field<G, "rcc", "cr", "hseon">, field<G, "rcc", "sr", "hserdy">>();
  follow<field<G, "rcc", "cr", "msion">, field<G, "rcc", "sr", "msirdy">>();
  follow<field<G, "rcc", "cr", "pll1on">, field<G, "rcc", "sr", "pll1rdy">>();
  follow<field<G, "rcc", "csr", "hseons">, field<G, "rcc", "sr", "hserdy">>();
  follow<field<G, "rcc", "csr", "msions">, field<G, "rcc", "sr", "msirdy">>();
  // WB0x, WL3x: the status copies of HSESEL and CLKSYSDIV
  follow<field<G, "rcc", "cfgr", "hsesel">,
         field<G, "rcc", "cfgr", "hsesel_status">, mode::copy>();
  follow<field<G, "rcc", "cfgr", "clksysdiv">,
         field<G, "rcc", "cfgr", "clksysdiv_status">, mode::copy>();
  follow<field<G, "rcc", "cfgr", "sw">, field<G, "rcc", "cfgr", "sws">,
         mode::copy>();
  follow<field<G, "rcc", "cfgr1", "sw">, field<G, "rcc", "cfgr1", "sws">,
         mode::copy>();
  follow<field<G, "rcc", "cfgr1", "syssw">, field<G, "rcc", "cfgr1", "syssws">,
         mode::copy>();
  follow<field<G, "rcc", "cfgr1", "cpusw">, field<G, "rcc", "cfgr1", "cpusws">,
         mode::copy>();
  follow<field<G, "rcc", "cfgr", "hpre">, field<G, "rcc", "cfgr", "hpref">,
         mode::applied>();
  follow<field<G, "rcc", "cfgr", "hpre">, field<G, "rcc", "cfgr", "ppre1f">,
         mode::applied>();
  follow<field<G, "rcc", "cfgr", "hpre">, field<G, "rcc", "cfgr", "ppre2f">,
         mode::applied>();
}

template <class G>
void play_pwr() {
  // H7: the active voltage is ready once the supply is written
  follow<field<G, "pwr", "cr3", "ldoen">, field<G, "pwr", "csr1", "actvosrdy">,
         mode::applied>();
  follow<field<G, "pwr", "cr", "vos">, field<G, "pwr", "csr", "vosrdy">,
         mode::applied>();
  follow<field<G, "pwr", "cr", "oden">, field<G, "pwr", "csr", "odrdy">>();
  follow<field<G, "pwr", "cr", "odswen">, field<G, "pwr", "csr", "odswrdy">>();
  follow<field<G, "pwr", "cr1", "oden">, field<G, "pwr", "csr1", "odrdy">>();
  follow<field<G, "pwr", "cr1", "odswen">,
         field<G, "pwr", "csr1", "odswrdy">>();
  follow<field<G, "pwr", "d3cr", "vos">, field<G, "pwr", "d3cr", "vosrdy">,
         mode::applied>();
  follow<field<G, "pwr", "srdcr", "vos">, field<G, "pwr", "srdcr", "vosrdy">,
         mode::applied>();
  follow<field<G, "pwr", "voscr", "vos">, field<G, "pwr", "vossr", "vosrdy">,
         mode::applied>();
  follow<field<G, "pwr", "voscr", "vos">, field<G, "pwr", "voscr", "vosrdy">,
         mode::applied>();
  follow<field<G, "pwr", "vosr", "vos">, field<G, "pwr", "vosr", "vosrdy">,
         mode::applied>();
  follow<field<G, "pwr", "vosr", "boosten">,
         field<G, "pwr", "vosr", "boostrdy">>();
  follow<field<G, "pwr", "vosr", "r1en">, field<G, "pwr", "vosr", "r1rdy">>();
  follow<field<G, "pwr", "vosr", "r2en">, field<G, "pwr", "vosr", "r2rdy">>();
}

void install_rules() {
  for (auto const &r : rules) {
    mock::on_store[r.from] = [from = r.from](std::uint32_t &) {
      for (auto const &x : rules) {
        if (x.from == from) {
          x.play();
        }
      }
    };
  }
}

template <class F>
void seed() {
  if constexpr (F::exists) {
    F::put(mock::regs[F::address()], 1);
  }
}

// Index of the first store after which F reads v, or the log size.
template <class F>
auto first_store(std::uint32_t v) -> std::size_t {
  for (std::size_t i = 0; i < mock::log.size(); ++i) {
    auto const &a = mock::log[i];
    if (a.store and a.address == F::address() and F::get(a.value) == v) {
      return i;
    }
  }
  return mock::log.size();
}

// F, set when clockconfig() returns, was set before the switch at to_sw.
template <class F>
void before_switch(std::size_t to_sw, char const *what) {
  if constexpr (F::exists) {
    // Only fields clockconfig wrote (the seeded reset oscillators may not be).
    if (auto const v = F::now(); v != 0) {
      if (auto const at = first_store<F>(v); at != mock::log.size()) {
        expect(at < to_sw) << what << "before the switch";
      }
    }
  }
}
// The first name of a selector's peripherals.
template <class F, std::size_t I>
[[maybe_unused]] constexpr auto first_name = [] {
  constexpr auto all = F::kernels()[I].names;
  constexpr auto n   = all.substr(0, all.find(' '));
  return stdx::ct_string<n.size() + 1>{n.data(), n.size()};
}();

// Selector I of this part: its field holds every source of the table; each
// source that runs can be set, and reaches the field.
template <class T, class F, std::size_t I>
[[maybe_unused]] void check_selector() {
  constexpr auto m = F::kernels()[I];
  if constexpr (not m.names.empty() and
                clk::kernel_detail::present<F, rcc_t, I>()) {
    using sel = field<rcc_t, "rcc", clk::kernel_detail::text<F, I, false>,
                      clk::kernel_detail::text<F, I, true>>;
    constexpr auto width =
      clk::bit_masks<rcc_t, "rcc", clk::kernel_detail::text<F, I, false>,
                     clk::kernel_detail::text<F, I, true>>.second;
    [&]<std::size_t... V>(std::index_sequence<V...>) {
      (
        [&] {
          constexpr auto from = m.from[V];
          static_assert(from == clk::source::none or V < (1U << width),
                        "a source beyond the selector's field");
          if constexpr (from != clk::source::none and
                        clk::source_hz<T, rcc_t>(from) != 0) {
            using set = clk::tree<F, typename T::sysclk,
                                  clk::kernel<first_name<F, I>, from>>;
            mock::reset();
            rules.clear();
            play_rcc<rcc_t>();
            install_rules();
            // Another row of the same name may come first (F3's USART1).
            if constexpr (clk::kernel_detail::find<F, rcc_t,
                                                   first_name<F, I>>() ==
                          static_cast<int>(I)) {
              constexpr auto c = clk::kernel_of<set, rcc_t, first_name<F, I>>;
              static_assert(c.given and c.from == from and c.hz != 0);
              clk::enable_kernel<set, first_name<F, I>>(mcu::rcc);
              expect(sel::now() == c.value and m.from[c.value] == from)
                << m.names << "source" << V;
              if constexpr (from == clk::source::hsi and F::starts_on_msi) {
                using l0 = field<rcc_t, "rcc", "cr", "hsi16on">;
                using on =
                  std::conditional_t<l0::exists, l0,
                                     field<rcc_t, "rcc", "cr", "hsion">>;
                expect(on::now() == 1U) << "HSI is off out of reset";
              }
            }
          }
        }(),
        ...);
    }(std::make_index_sequence<8>{});
  }
}

template <class T>
void check_selectors() {
  using F = typename T::family;
  if constexpr (clk::kernel_detail::has_table<F>) {
    [&]<std::size_t... I>(std::index_sequence<I...>) {
      (check_selector<clk::tree<F, typename T::sysclk>, F, I>(), ...);
    }(std::make_index_sequence<F::kernels().size()>{});
  }
}

// A register's value; through F, so that a part without it can discard the use.
template <class F, stdx::ct_string Reg>
[[maybe_unused]] auto reg_now() -> std::uint32_t {
  return mock::regs[clk::reg_address<rcc_t, "rcc", Reg>];
}

// PLL2 and PLL3 and what they give kernel clocks, on the families with them.
// H5, H7: PLL2 at 8 MHz * 50 / 4, 8 and 5, for SPI and FDCAN.
template <class F>
void pll2_case() {
  [[maybe_unused]] auto const fresh = [] {
    mock::reset();
    rules.clear();
    play_rcc<rcc_t>();
    play_pwr<decltype(mcu::pwr)>();
    install_rules();
  };
  constexpr std::string_view fam  = mcu::config::mcu_family;
  constexpr std::string_view line = mcu::config::mcu_line;
  if constexpr (fam == "h5" or (fam == "h7" and not line.starts_with("h7r") and
                                not line.starts_with("h7s"))) {
    using osc = clk::hse<8'000'000>;
    using T =
      clk::tree<F, osc,
                clk::pll2<osc, clk::m<1>, clk::n<50>, clk::p<4>, clk::q<8>>,
                clk::kernel<"spi1", clk::source::pll2_p>,
                clk::kernel<"fdcan1", clk::source::pll2_q>>;
    using none = clk::tree<F, osc>;
    static_assert(clk::kernel_of<T, rcc_t, "spi1">.hz == 100'000'000);
    static_assert(clk::kernel_of<T, rcc_t, "fdcan1">.hz == 50'000'000);
    static_assert(clk::source_hz<T, rcc_t>(clk::source::pll2_r) == 0);
    // Without settings: SPI1's reset source, PLL1Q, is off; FDCAN has HSE.
    static_assert(clk::kernel_of<none, rcc_t, "spi1">.from == clk::source::per);
    static_assert(clk::kernel_of<none, rcc_t, "fdcan1">.from ==
                  clk::source::hse);
    static_assert(clk::kernel_of<none, rcc_t, "usb">.from ==
                  clk::source::hsi48);
    fresh();
    F::template start_extra<T>(mcu::rcc);
    if constexpr (fam == "h5") {
      using d = field<rcc_t, "rcc", "pll2divr", "pll2n">;
      expect(d::now() == 49U and
             field<rcc_t, "rcc", "pll2divr", "pll2p">::now() == 3U and
             field<rcc_t, "rcc", "pll2divr", "pll2q">::now() == 7U);
      expect(field<rcc_t, "rcc", "pll2cfgr", "pll2pen">::now() == 1U and
             field<rcc_t, "rcc", "pll2cfgr", "pll2qen">::now() == 1U and
             field<rcc_t, "rcc", "pll2cfgr", "pll2ren">::now() == 0U and
             field<rcc_t, "rcc", "pll2cfgr", "pll2src">::now() == 3U and
             field<rcc_t, "rcc", "pll2cfgr", "pll2rge">::now() == 3U);
    } else {
      expect(field<rcc_t, "rcc", "pllckselr", "divm2">::now() == 1U and
             field<rcc_t, "rcc", "pllckselr", "pllsrc">::now() == 2U);
      expect(field<rcc_t, "rcc", "pll2divr", "divn2">::now() == 49U and
             field<rcc_t, "rcc", "pll2divr", "divp2">::now() == 3U and
             field<rcc_t, "rcc", "pll2divr", "divq2">::now() == 7U);
      expect(field<rcc_t, "rcc", "pllcfgr", "divp2en">::now() == 1U and
             field<rcc_t, "rcc", "pllcfgr", "divr2en">::now() == 0U and
             field<rcc_t, "rcc", "pllcfgr", "pll2rge">::now() == 3U);
    }
    expect(field<rcc_t, "rcc", "cr", "pll2on">::now() == 1U);
  }
  // PLLI2S and PLLSAI, from HSE with SYSCLK on HSE: 8 / 8 * 192 = 192 MHz.
  if constexpr (fam == "f2" or fam == "f4" or fam == "f7") {
    using osc  = clk::hse<8'000'000>;
    using i2s  = clk::pll2<osc, clk::m<8>, clk::n<192>, clk::r<5>>;
    using cr   = field<rcc_t, "rcc", "cr", "plli2son">;
    using cr3  = field<rcc_t, "rcc", "cr", "pllsaion">;
    auto start = [&]<class T>(T) {
      fresh();
      F::template start_extra<T>(mcu::rcc);
    };
    if constexpr (cr::exists) {
      using T = clk::tree<F, osc, i2s>;
      static_assert(clk::source_hz<T, rcc_t>(clk::source::pll2_r) ==
                    38'400'000);
      start(T{});
      auto const c = reg_now<F, "plli2scfgr">();
      expect((c & 0x7000'7FC0U) == (5U << 28 | 192U << 6)) << c;
      // M: its own on F411, F412, F413, F423 and F446.
      constexpr bool own = line == "f411" or line == "f412" or line == "f413" or
                           line == "f423" or line == "f446";
      expect((c & 0x3FU) == (own ? 8U : 0U)) << c;
      expect(reg_now<F, "pllcfgr">() == (0x2400'3000U | 1U << 22 | 8U));
      expect(cr::now() == 1U);
    }
    static_assert(cr3::exists or fam == "f2" or
                  not clk::has_reg<rcc_t, "rcc", "pllsaicfgr">);
    if constexpr (cr3::exists) {
      constexpr bool has_p =
        fam == "f7" or line == "f446" or line == "f469" or line == "f479";
      using plain = clk::pll3<osc, clk::m<8>, clk::n<192>, clk::q<6>>;
      using sai   = std::conditional_t<
        has_p, clk::pll3<osc, clk::m<8>, clk::n<192>, clk::q<6>, clk::p<4>>,
        plain>;
      using T =
        clk::tree<F, osc, i2s, sai, clk::kernel<"sai1", clk::source::pll3_q>>;
      static_assert(clk::kernel_of<T, rcc_t, "sai1">.hz == 32'000'000);
      static_assert(not clk::kernel_of<T, rcc_t, "sai1">.has_mux or
                    clk::kernel_of<T, rcc_t, "sai1">.value == 0);
      start(T{});
      auto const c = reg_now<F, "pllsaicfgr">();
      expect((c & 0x0F03'7FC0U) ==
             (6U << 24 | (has_p ? 1U << 16 : 0U) | 192U << 6))
        << c;
      expect(cr::now() == 1U and cr3::now() == 1U);
      if constexpr (has_p) {
        // 48 MHz from PLLSAI P, as PLL Q does not run.
        static_assert(clk::kernel_of<T, rcc_t, "otg_fs_global">.from ==
                      clk::source::pll3_p);
        clk::enable_kernel<T, "otg_fs_global">(mcu::rcc);
        constexpr bool dck2 = line != "f469" and line != "f479";
        using at            = std::conditional_t<
          fam == "f7" and field<rcc_t, "rcc", "dkcfgr2", "ck48msel">::exists,
          field<rcc_t, "rcc", "dkcfgr2", "ck48msel">,
          std::conditional_t<dck2, field<rcc_t, "rcc", "dckcfgr2", "ck48msel">,
                             field<rcc_t, "rcc", "dckcfgr", "msel">>>;
        expect(at::now() == 1U);
      }
    }
  }
  // PLLSAI1 at 4 (MSI at reset) / 1 * 48 = 192 MHz: P 7 or 17, Q 48, R 24 MHz.
  if constexpr (fam == "l4" or fam == "l5") {
    using osc = clk::msi<4'000'000>;
    using sys = clk::hse<8'000'000>;
    using T =
      clk::tree<F, sys,
                clk::pll2<osc, clk::n<48>, clk::p<17>, clk::q<4>, clk::r<8>>,
                clk::kernel<"rng", clk::source::pll2_q>>;
    static_assert(clk::kernel_of<T, rcc_t, "rng">.hz == 48'000'000);
    static_assert(clk::source_hz<T, rcc_t>(clk::source::pll2_p) ==
                  192'000'000 / 17);
    constexpr bool div7 = line.starts_with("l47") or line.starts_with("l48");
    constexpr std::uint32_t outputs = (div7 ? 1U << 17 : 17U << 27) | 1U << 16 |
                                      1U << 20 | 1U << 21 | 1U << 24 | 3U << 25;
    fresh();
    F::template start_extra<T>(mcu::rcc);
    expect(reg_now<F, "pllsai1cfgr">() ==
           (outputs | 48U << 8 | (fam == "l5" ? 1U : 0U)));
    if constexpr (fam == "l4") {
      expect(field<rcc_t, "rcc", "pllcfgr", "pllsrc">::now() == 1U);
    }
    expect(field<rcc_t, "rcc", "cr", "pllsai1on">::now() == 1U);
    // The main PLL has the same outputs: SYSCLK 192 / 8.
    using Main =
      clk::tree<F, clk::pll<osc, clk::n<48>, clk::p<17>, clk::q<4>, clk::r<8>>>;
    fresh();
    F::template apply<Main>(mcu::rcc, mcu::flash, mcu::pwr);
    expect(reg_now<F, "pllcfgr">() == (outputs | 48U << 8 | 1U));
    if constexpr (field<rcc_t, "rcc", "cr", "pllsai2on">::exists) {
      using T2 = clk::tree<F, clk::pll<sys, clk::m<1>, clk::n<16>, clk::r<4>>,
                           clk::pll3<sys, clk::m<1>, clk::n<43>, clk::p<7>>,
                           clk::kernel<"sai1", clk::source::pll3_p>>;
      static_assert(clk::kernel_of<T2, rcc_t, "sai1">.value == 1 and
                    clk::kernel_of<T2, rcc_t, "sai1">.hz == 344'000'000 / 7);
      fresh();
      F::template start_extra<T2>(mcu::rcc);
      expect(reg_now<F, "pllsai2cfgr">() ==
             ((div7 ? 0U : 7U << 27) | 1U << 16 | 43U << 8 |
              (fam == "l5" ? 3U : 0U)));
    }
  }
  if constexpr (fam == "g4") {
    using osc = clk::hse<8'000'000>;
    // 8 / 2 * 72 = 288 MHz: R 144, Q 48.
    using T =
      clk::tree<F, clk::pll<osc, clk::m<2>, clk::n<72>, clk::q<6>, clk::r<2>>>;
    static_assert(clk::source_hz<T, rcc_t>(clk::source::pll1_q) == 48'000'000);
    static_assert(clk::kernel_of<T, rcc_t, "usb_fs_device">.from ==
                  clk::source::hsi48);
    static_assert(clk::kernel_of<T, rcc_t, "fdcan1">.from ==
                  clk::source::pclk1);
    static_assert(clk::kernel_of<T, rcc_t, "quadspi">.hz == 144'000'000);
  }
  if constexpr (fam == "g0") {
    // VCO 344 MHz: SYSCLK 344 / 7 rounds down, Q must not.
    using T = clk::tree<F, clk::pll<clk::hse<8'000'000>, clk::m<1>, clk::n<43>,
                                    clk::q<4>, clk::r<7>>>;
    static_assert(clk::source_hz<T, rcc_t>(clk::source::pll1_q) == 86'000'000);
  }
  if constexpr (fam == "f3") {
    using osc = clk::hse<8'000'000>;
    using T72 = clk::tree<F, clk::pll<osc, clk::n<9>>, clk::apb1<2>>;
    using T48 = clk::tree<F, clk::pll<osc, clk::n<6>>, clk::apb1<2>>;
    static_assert(clk::kernel_of<T72, rcc_t, "usb">.value == 0 and
                  clk::kernel_of<T48, rcc_t, "usb">.value == 1);
    static_assert(clk::kernel_of<T72, rcc_t, "i2c1">.hz == 8'000'000);
    static_assert(clk::kernel_of<T72, rcc_t, "usart1">.hz == 72'000'000);
    static_assert(clk::kernel_of<T72, rcc_t, "usart2">.hz == 36'000'000);
  }
}
} // namespace

auto main() -> int {
  "clock::set writes what groov writes"_test = [] {
    static constexpr mixed_t g{};
    expect(accesses([] {
             clk::set<"rcc", "r">(g, clk::value<"mode">{5});
           }) == accesses([] {
             write_now(g("r.mode"_f = std::uint8_t{5}));
           }));
    expect(accesses([] {
             clk::set<"rcc", "r">(g, clk::value<"on">{0},
                                  clk::value<"done">{1});
           }) == accesses([] {
             write_now(g("r.on"_f = false, "r.done"_f = true));
           }));
    expect(accesses([] {
             clk::set<"rcc", "r">(g, clk::value<"div">{2});
           }) == accesses([] {
             write_now(g("r.div0"_f = false, "r.div1"_f = true));
           }));
    auto const flag = accesses([] {
      clk::set<"rcc", "f">(g, clk::value<"done">{1});
    });
    expect(flag == accesses([] {
             write_now(g("f.done"_f = true));
           }));
    expect(flag.size() == 1U); // no read back: the other bits can be spared
  };

  auto const iser0 = mock::address(mcu::nvic, "iser0"_r);
  auto const ipr7  = mock::address(mcu::nvic, "ipr7"_r);

  "nvic enable is one store of one bit"_test = [&] {
    mock::reset();
    write_now(mcu::nvic("iser0.setena28"_f = groov::set));
    expect(mock::log == std::vector<mock::access>{
                          {iser0, 1u << 28, true}
    });
  };

  "nvic disable writes ICER, not ISER"_test = [&] {
    mock::reset();
    write_now(mcu::nvic("icer0.clrena28"_f = groov::clear));
    auto const icer0 = mock::address(mcu::nvic, "icer0"_r);
    expect(mock::log == std::vector<mock::access>{
                          {icer0, 1u << 28, true}
    });
  };

  "nvic priority keeps the other three IRQs' priorities"_test = [&] {
    mock::reset();
    mock::regs[ipr7] = 0x1122'3344;
    write_now(mcu::nvic("ipr7.pri28"_f = std::uint8_t{0x80}));
    expect(mock::log == std::vector<mock::access>{
                          {ipr7,           0, false},
                          {ipr7, 0x1122'3380,  true}
    });
  };

  "clockconfig follows the clock options in a safe order"_test = [] {
    using clocks = mcu::config::clocks;
    using groups = decltype(std::tuple{STM32_CLOCK_GROUPS});
    using R      = std::tuple_element_t<0, groups>;
    using F      = std::tuple_element_t<1, groups>;
    using P      = std::tuple_element_t<2, groups>;
    std::cout << "sysclk " << clocks::sysclk_hz << " hclk " << clocks::hclk_hz
              << " pclk1 " << clocks::pclk1_hz << " pclk2 " << clocks::pclk2_hz
              << '\n';
    mock::reset();
    // Out of reset the reset clock runs: MSI (L4, L5, U0, WB, WL), MSIS (U5)
    // or HSI.
    seed<field<R, "rcc", "cr", "msion">>();
    seed<field<R, "rcc", "cr", "msirdy">>();
    seed<field<R, "rcc", "cr", "msison">>();
    seed<field<R, "rcc", "cr", "msisrdy">>();
    seed<field<R, "rcc", "cr", "hsion">>();
    seed<field<R, "rcc", "cr", "hsirdy">>();
    rules.clear();
    play_rcc<R>();
    play_pwr<P>();
    install_rules();

    mcu::config::clocks::apply(
      STM32_CLOCK_GROUPS); // what stm32hal's clockconfig() runs

    if constexpr (not clocks::configured) {
      expect(mock::log.empty()) << "reset clock: no access";
    } else {
      // The switch is the last step: wait states, voltage, oscillators and
      // the PLL are all set before SYSCLK moves to them.
      using sw          = field<R, "rcc", "cfgr", "sw">;
      using sws         = field<R, "rcc", "cfgr", "sws">;
      using sw1         = field<R, "rcc", "cfgr1", "sw">;
      using sws1        = field<R, "rcc", "cfgr1", "sws">;
      std::size_t to_sw = mock::log.size();
      if constexpr (sw::exists) {
        expect(sw::now() == sws::now()) << "SWS follows SW";
        to_sw = sw::now() != 0 ? first_store<sw>(sw::now()) : to_sw;
      } else if constexpr (sw1::exists) {
        expect(sw1::now() == sws1::now()) << "SWS follows SW";
        to_sw = sw1::now() != 0 ? first_store<sw1>(sw1::now()) : to_sw;
      }
      expect(to_sw < mock::log.size() or mock::log.size() > 0)
        << "clockconfig wrote something";
      before_switch<field<F, "flash", "acr", "latency">>(to_sw, "wait states ");
      before_switch<field<R, "rcc", "cr", "pllon">>(to_sw, "PLL ");
      before_switch<field<R, "rcc", "cr", "pll1on">>(to_sw, "PLL1 ");
      before_switch<field<R, "rcc", "cr", "hseon">>(to_sw, "HSE ");
      before_switch<field<R, "rcc", "cr", "msion">>(to_sw, "MSI ");
      before_switch<field<P, "pwr", "cr", "vos">>(to_sw, "VOS ");
      before_switch<field<P, "pwr", "cr1", "vos">>(to_sw, "VOS ");
      before_switch<field<P, "pwr", "vosr", "vos">>(to_sw, "VOS ");
      before_switch<field<P, "pwr", "voscr", "vos">>(to_sw, "VOS ");
      before_switch<field<P, "pwr", "d3cr", "vos">>(to_sw, "VOS ");
    }
  };

  "every kernel clock selector is written as its table says"_test = [] {
    check_selectors<mcu::config::clocks>();
  };

  "PLL2 and a kernel clock setting reach the registers"_test = [] {
    pll2_case<mcu::config::clocks::family>();
  };
}
