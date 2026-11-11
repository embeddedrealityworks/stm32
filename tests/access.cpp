// Compile-time test of common/access.hpp: a one-field write must leave the
// other fields untouched. Building this file is the test.
#include "expect_bus.hpp"

#include <stm32/common/access.hpp>
#include <stm32/common/bittypes.hpp>
#include <stm32/common/concurrency.hpp>

#include <cstdint>

namespace access = erworks::stm32::common::access;
namespace common = erworks::stm32::common;

using groov::literals::operator""_f;

namespace {
template <stdx::ct_string Name, std::uintptr_t Address, typename... Fields>
using reg = groov::reg<Name, std::uint32_t, Address, access::rw, Fields...>;

template <stdx::ct_string Name, unsigned Msb, unsigned Lsb>
using reserved = groov::field<Name, std::uint32_t, Msb, Lsb, access::ro>;

template <expect::write E>
using test_group =
  groov::group<"g",
               expect::bus<E>,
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
                   groov::field<"ea", std::uint8_t, 3, 0>>,
               reg<"mfcr",
                   0x10,
                   reserved<"res", 31, 9>,
                   groov::field<"ovf", bool, 8, 8, access::rc_w1>,
                   groov::field<"cnt", std::uint8_t, 7, 0, access::rc_r>>,
               reg<"cr",
                   0x14,
                   reserved<"res", 31, 2>,
                   groov::field<"nen", common::bit_nenable, 1, 1>,
                   groov::field<"en", common::bit_enable, 0, 0>>>;

template <expect::write E>
constexpr auto g = test_group<E>{};
} // namespace

void access_test() {
  // rc_w0 flags: clear uif, write 1 to cc1if; no read back
  [[maybe_unused]] auto sr =
    groov::write(g<{0x1, ~0x1u, 0x2}>("sr.uif"_f = false));
  // rc_w1 flags: clear f0, write 0 to f1
  [[maybe_unused]] auto isr =
    groov::write(g<{0x1, ~0x1u, 0x0}>("isr.f0"_f = true));
  // write-only set/reset: one bit, no read back
  [[maybe_unused]] auto bsrr =
    groov::write(g<{1u << 5, ~(1u << 5), 0x0}>("bsrr.bs5"_f = true));
  // toggle bits written as 0 while ea is read back
  [[maybe_unused]] auto epr =
    groov::write(g<{1u << 6, 0xffff'ffffu & ~0x4fu, 0x0}>("epr.dtog"_f = true));
  // read-to-clear counter never forces the read that would clear it
  [[maybe_unused]] auto mfcr =
    groov::write(g<{1u << 8, ~(1u << 8), 0x0}>("mfcr.ovf"_f = true));
  // groov::enable/disable find ENABLE/DISABLE; the other field is read back
  [[maybe_unused]] auto en =
    groov::write(g<{0x1, ~0x3u, 0x0}>("cr.en"_f = groov::enable));
  [[maybe_unused]] auto nen =
    groov::write(g<{0x2, ~0x3u, 0x0}>("cr.nen"_f = groov::disable));
}
