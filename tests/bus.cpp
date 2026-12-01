// Compile-time test of groov::mmio_bus as the STM32 bus: writes are full
// words (STM32 APB bridges replicate a narrow write on every byte lane, so a
// byte BSRR.BR5 also set BS5 on an F103RB), and a write whose other bits all
// have identities does not read. Needs the fork's word-aligned mmio_bus
// (upstream PR #198); groov::byte_enabled_mmio_bus fails with "narrow store".
// Building this file is the test.
#include <stm32/common/concurrency.hpp>

#include <groov/groov.hpp>

#include <async/just.hpp>
#include <async/then.hpp>

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace {
struct iface {
  template <typename T>
  constexpr static std::size_t alignment = alignof(T);

  template <std::unsigned_integral T>
  static auto store(std::uintptr_t) {
    static_assert(sizeof(T) == 4, "narrow store");
    return async::then([](T) {});
  }

  template <std::unsigned_integral T>
  static auto load(std::uintptr_t) -> async::sender auto {
    return async::just(T{});
  }
};

using bus = groov::mmio_bus<iface>;

template <std::uint32_t Mask, std::uint32_t IdMask>
using write_t = decltype(bus::write<"r", Mask, IdMask, std::uint32_t{}>(
  std::uintptr_t{}, std::uint32_t{}));

// A store with no load in front of it.
using store_only_t =
  decltype(async::just(std::uint32_t{}) | iface::store<std::uint32_t>(0));

// GPIO BSRR.BR5: byte 2 alone would do for byte_enabled_mmio_bus; mmio_bus
// stores the word and does not read.
static_assert(std::is_same_v<write_t<1u << 21, ~(1u << 21)>, store_only_t>);
// A field with no identities around it is a read-modify-write.
static_assert(not std::is_same_v<write_t<0xffu, 0u>, store_only_t>);

// ITM stimulus port as a byte register: no word spec fits it, and the full
// write still stores one byte without reading first.
struct byte_iface : iface {
  template <std::unsigned_integral T>
  static auto store(std::uintptr_t) {
    return async::then([](T) {});
  }
};
using byte_bus = groov::mmio_bus<byte_iface>;
static_assert(std::is_same_v<
              decltype(byte_bus::write<"u8", std::uint8_t{0xff},
                                       std::uint8_t{}, std::uint8_t{}>(
                std::uintptr_t{}, std::uint8_t{})),
              decltype(async::just(std::uint8_t{}) |
                       byte_iface::store<std::uint8_t>(0))>);
} // namespace
