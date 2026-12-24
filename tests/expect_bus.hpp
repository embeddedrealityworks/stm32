#pragma once

// Compile-time write check: a Groov bus that static_asserts the masks of its
// writes against E. Building the test is the test.

#include <stm32/common/instances.hpp>

#include <async/just.hpp>
#include <groov/groov.hpp>

#include <cstdint>
#include <type_traits>

namespace expect {
struct write {
  // Mask: bits written. IdMask/IdValue: the other bits, written with their
  // identity (no-effect) value. Mask | IdMask covering the register means no
  // read back.
  std::uint32_t mask, id_mask, id_value;
};

template <write E>
struct bus {
  template <stdx::ct_string Name,
            auto            Mask,
            decltype(Mask)  IdMask,
            decltype(Mask)  IdValue>
  static auto write(auto, decltype(Mask)) -> async::sender auto {
    // Mask 0 is Groov's own bus_for concept check, not a real write.
    if constexpr (Mask != 0) {
      static_assert(Mask == E.mask);
      static_assert(IdMask == E.id_mask);
      static_assert(IdValue == E.id_value);
    }
    return async::just();
  }

  template <stdx::ct_string, auto Mask>
  static auto read(auto) -> async::sender auto {
    return async::just(decltype(Mask){});
  }
};

// The same registers as group G, on bus<E>.
template <write E, typename G>
struct rebind;

template <write E, stdx::ct_string Name, typename Bus, typename... Rs>
struct rebind<E, groov::group<Name, Bus, Rs...>> {
  using type = groov::group<Name, bus<E>, Rs...>;
};

// Instance (e.g. mcu::gpioa) on a bus expecting E.
template <write E, auto const &Instance>
constexpr auto on = typename rebind<
  E,
  erworks::stm32::group_of_t<std::remove_cvref_t<decltype(Instance)>>>::type{};
} // namespace expect
