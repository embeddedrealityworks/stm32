// Host unit tests on mock peripherals (mock_bus.hpp), for the configured part:
// register writes go to a map and a log instead of the bus.
#include "clockconfig.hpp" // src/: the clock settings clockconfig() derives

#include <boost/ut.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

using boost::ut::expect;
using boost::ut::operator""_test;
namespace mcu = erworks::stm32;

namespace {
auto stores_to(std::uintptr_t addr) -> std::vector<std::size_t> {
  std::vector<std::size_t> at;
  for (std::size_t i = 0; i < mock::log.size(); ++i) {
    if (mock::log[i].store and mock::log[i].address == addr) {
      at.push_back(i);
    }
  }
  return at;
}

// Index of the first store to addr with all of bits set, or log size.
auto first_store(std::uintptr_t addr, std::uint32_t bits) -> std::size_t {
  for (auto const i : stores_to(addr)) {
    if ((mock::log[i].value & bits) == bits) {
      return i;
    }
  }
  return mock::log.size();
}
} // namespace

auto main() -> int {
  auto const iser0 = mock::address(mcu::nvic, "iser0"_r);
  auto const ipr7  = mock::address(mcu::nvic, "ipr7"_r);

  "nvic enable is one store of one bit"_test = [&] {
    mock::reset();
    mcu::clock_setup::write_now(mcu::nvic("iser0.setena28"_f = groov::set));
    expect(mock::log == std::vector<mock::access>{{iser0, 1u << 28, true}});
  };

  "nvic disable writes ICER, not ISER"_test = [&] {
    mock::reset();
    mcu::clock_setup::write_now(mcu::nvic("icer0.clrena28"_f = groov::clear));
    auto const icer0 = mock::address(mcu::nvic, "icer0"_r);
    expect(mock::log == std::vector<mock::access>{{icer0, 1u << 28, true}});
  };

  "nvic priority keeps the other three IRQs' priorities"_test = [&] {
    mock::reset();
    mock::regs[ipr7] = 0x1122'3344;
    mcu::clock_setup::write_now(
      mcu::nvic("ipr7.pri28"_f = std::uint8_t{0x80}));
    expect(mock::log == std::vector<mock::access>{
                          {ipr7, 0, false}, {ipr7, 0x1122'3380, true}});
  };

  // Generic, so the family branches below are only instantiated for their
  // family (F1 has no PLLCFGR).
  auto const clock_test = [](auto rcc, auto flash) {
    constexpr auto family = mcu::config::mcu_family;
    if constexpr ((family == "f1" or family == "f4") and
                  mcu::clock_setup::from_ioc) {
      namespace cs = mcu::clock_setup;
      mock::reset();
      auto const cr   = mock::address(rcc, "cr"_r);
      auto const cfgr = mock::address(rcc, "cfgr"_r);
      auto const acr  = mock::address(flash, "acr"_r);
      // RCC: HSERDY follows HSEON, PLLRDY follows PLLON, SWS follows SW.
      mock::on_store[cr] = [](std::uint32_t &v) {
        v = (v & ~(1u << 17 | 1u << 25)) | (v >> 16 & 1u) << 17 |
            (v >> 24 & 1u) << 25;
      };
      mock::on_store[cfgr] = [](std::uint32_t &v) {
        v = (v & ~0xcu) | (v & 0x3u) << 2;
      };

      mcu::clockconfig();

      expect((mock::regs[cfgr] >> 2 & 0x3u) == cs::sw) << "SWS";
      // Fewest wait states for hclk_hz (2.7 to 3.6 V).
      constexpr std::uint32_t per_ws = family == "f1" ? 2400'0000 : 3000'0000;
      auto const latency = mock::regs[acr] & (family == "f1" ? 0x7u : 0xfu);
      expect(cs::hclk_hz <= (latency + 1) * per_ws and
             cs::hclk_hz > latency * per_ws)
        << "latency" << latency;
      // Wait states before the clock goes up.
      auto const to_sw =
        cs::sw == 0 ? mock::log.size() : first_store(cfgr, cs::sw);
      expect(first_store(acr, 0) < to_sw) << "FLASH ACR before SW";
      if constexpr (cs::use_pll) {
        auto const pll_on = first_store(cr, 1u << 24);
        std::size_t pll_cfg = 0;
        if constexpr (family == "f1") {
          pll_cfg = first_store(cfgr, 0);
        } else {
          pll_cfg = first_store(mock::address(rcc, "pllcfgr"_r), 0);
        }
        expect(pll_cfg < pll_on) << "PLL set up before PLLON";
        expect(pll_on < to_sw) << "PLLON before SW";
      }
      if constexpr (cs::use_hse) {
        expect(first_store(cr, 1u << 16) < to_sw) << "HSEON before SW";
      }
    }
  };
  "clockconfig follows the .ioc in a safe order"_test = [&] {
    clock_test(mcu::rcc, mcu::flash);
  };
}
