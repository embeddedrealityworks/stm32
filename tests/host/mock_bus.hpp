#pragma once
// Mock peripherals for the host tests. Include before any other header (the
// meson build force-includes it), so groov swaps this bus in for the groups
// listed below. Registers live in a map keyed by address, every load and
// store is logged, and on_store hooks play the hardware (RCC: a ready flag
// follows its ON bit).
#include <groov/test.hpp>

#include <async/just_result_of.hpp>

#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace mock {

struct access {
  std::uintptr_t address;
  std::uint32_t  value; // 0 for loads
  bool           store;
  auto           operator==(access const &) const -> bool = default;
};

inline std::map<std::uintptr_t, std::uint32_t> regs; // unset reads as 0
inline std::vector<access>                     log;
inline std::map<std::uintptr_t, std::function<void(std::uint32_t &)>>
  on_store;

inline void reset() {
  regs.clear();
  log.clear();
  on_store.clear();
}

// Like groov::mmio_bus: full-width stores, with no load when the written and
// identity bits cover the register.
template <stdx::ct_string>
struct bus {
  template <stdx::ct_string, auto Mask>
  static auto read(auto addr) -> async::sender auto {
    return async::just_result_of([=] {
      auto const a = static_cast<std::uintptr_t>(addr);
      log.push_back({a, 0, false});
      return static_cast<decltype(Mask)>(regs[a]);
    });
  }

  template <stdx::ct_string, auto Mask, auto IdMask, auto IdValue>
  static auto write(auto addr, auto value) -> async::sender auto {
    using T = decltype(Mask);
    return async::just_result_of([=] -> void {
      auto const a = static_cast<std::uintptr_t>(addr);
      T          v = static_cast<T>((value & Mask) | IdValue);
      if constexpr (static_cast<T>(Mask | IdMask) != static_cast<T>(~T{})) {
        log.push_back({a, 0, false});
        v |= static_cast<T>(regs[a]) & ~Mask & ~IdMask;
      }
      log.push_back({a, v, true});
      regs[a] = v;
      if (auto const h = on_store.find(a); h != on_store.end()) {
        h->second(regs[a]);
      }
    });
  }
};

// Address of a register: mock::address(mcu::rcc, "cr"_r).
template <typename Group, typename Path>
constexpr auto address(Group, Path p) -> std::uintptr_t {
  return static_cast<std::uintptr_t>(decltype(Group::resolve(p))::address);
}

} // namespace mock

// Every group the host tests and the code under test touch; any other group
// keeps groov::mmio_bus and would write real addresses.
namespace groov::test {
using test_bus_list = make_test_bus_list<test_bus<"rcc", mock::bus<"rcc">>,
                                         test_bus<"flash", mock::bus<"flash">>,
                                         test_bus<"pwr", mock::bus<"pwr">>,
                                         test_bus<"gpioa", mock::bus<"gpioa">>,
                                         test_bus<"nvic", mock::bus<"nvic">>,
                                         test_bus<"scb", mock::bus<"scb">>,
                                         test_bus<"systick", mock::bus<"systick">>>;
} // namespace groov::test
