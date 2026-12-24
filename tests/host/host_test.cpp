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
}
