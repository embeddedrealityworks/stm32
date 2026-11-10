// Compile-time test of common/access.hpp: a one-field write must leave the
// other fields untouched. The bus static_asserts the masks Groov hands it, so
// building this file is the test.
#include <stm32/common/access.hpp>
#include <stm32/common/concurrency.hpp>

#include <async/just.hpp>

#include <cstdint>
#include <string_view>

namespace access = erworks::stm32::common::access;

using groov::literals::operator""_f;

namespace {
struct expected_write {
  std::uint32_t mask, id_mask, id_value;
};

// Mask: bits written. IdMask/IdValue: the bits written with their identity
// (no-effect) value. Mask | IdMask covering the register means no read back.
consteval auto expected(std::string_view reg) -> expected_write {
  if (reg == "sr") { // rc_w0 flags: clear uif, write 1 to cc1if
    return {0x1, ~0x1u, 0x2};
  }
  if (reg == "isr") { // rc_w1 flags: clear f0, write 0 to f1
    return {0x1, ~0x1u, 0x0};
  }
  if (reg == "bsrr") { // write-only set/reset: one bit, no read back
    return {1u << 5, ~(1u << 5), 0x0};
  }
  if (reg == "epr") { // toggle bits written as 0 while ea is read back
    return {1u << 6, 0xffff'ffffu & ~0x4fu, 0x0};
  }
  return {}; // unreachable: every register below is listed
}

struct expect_bus {
  template <stdx::ct_string Name,
            auto            Mask,
            decltype(Mask)  IdMask,
            decltype(Mask)  IdValue>
  static auto write(auto, decltype(Mask)) -> async::sender auto {
    // Mask 0 is Groov's own bus_for concept check, not a real write.
    if constexpr (Mask != 0) {
      constexpr auto e = expected(std::string_view{Name});
      static_assert(Mask == e.mask);
      static_assert(IdMask == e.id_mask);
      static_assert(IdValue == e.id_value);
    }
    return async::just();
  }

  template <stdx::ct_string, auto Mask>
  static auto read(auto) -> async::sender auto {
    return async::just(decltype(Mask){});
  }
};

template <stdx::ct_string Name, std::uintptr_t Address, typename... Fields>
using reg = groov::reg<Name, std::uint32_t, Address, access::rw, Fields...>;

template <stdx::ct_string Name, unsigned Msb, unsigned Lsb>
using reserved = groov::field<Name, std::uint32_t, Msb, Lsb, access::ro>;

using test_group =
  groov::group<"g",
               expect_bus,
               reg<"sr",
                   0x0,
                   reserved<"res", 31, 2>,
                   groov::field<"cc1if", bool, 1, 1, access::rc_w0>,
                   groov::field<"uif", bool, 0, 0, access::rc_w0>>,
               reg<"isr",
                   0x4,
                   reserved<"res", 31, 2>,
                   groov::field<"f1", bool, 1, 1, access::rc_w1>,
                   groov::field<"f0", bool, 0, 0, access::rc_w1>>,
               groov::reg<"bsrr",
                          std::uint32_t,
                          0x8,
                          access::wo,
                          reserved<"res1", 31, 22>,
                          groov::field<"br5", bool, 21, 21, access::w1c>,
                          reserved<"res0", 20, 6>,
                          groov::field<"bs5", bool, 5, 5, access::w1s>,
                          reserved<"res", 4, 0>>,
               reg<"epr",
                   0xc,
                   reserved<"res", 31, 7>,
                   groov::field<"dtog", bool, 6, 6, access::t>,
                   groov::field<"stat", std::uint8_t, 5, 4, access::t>,
                   groov::field<"ea", std::uint8_t, 3, 0>>>;

constexpr auto g = test_group{};
} // namespace

void access_test() {
  [[maybe_unused]] auto sr   = groov::write(g("sr.uif"_f = false));
  [[maybe_unused]] auto isr  = groov::write(g("isr.f0"_f = true));
  [[maybe_unused]] auto bsrr = groov::write(g("bsrr.bs5"_f = true));
  [[maybe_unused]] auto epr  = groov::write(g("epr.dtog"_f = true));
}
