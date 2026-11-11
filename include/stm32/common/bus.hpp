#pragma once

#include <groov/groov.hpp>

#include <async/just.hpp>
#include <async/then.hpp>

#include <concepts>
#include <cstdint>

// Register bus for the STM32 peripherals and the Cortex-M core registers:
// every access is a full-width store or load.
// groov::mmio_bus narrows a write to a byte or halfword when the other bits
// have identities, but STM32 APB bridges (F1 and others) replicate a narrow
// write on every byte lane, so BSRR.BR5 = 1 as a byte also sets BS5 (seen on
// an F103RB: the LED never turned off).
// shortcut: no 8/16-bit access at all, so FIFO SPI DR cannot push a single
// 8-bit frame; add a per-register width (SVD <size> or the overlay) when a
// driver needs it.
namespace erworks::stm32::common {

template <typename Iface = groov::cpp_mem_iface>
struct word_bus {
  template <stdx::ct_string,
            auto           Mask,
            decltype(Mask) IdMask,
            decltype(Mask) IdValue>
  requires std::unsigned_integral<decltype(Mask)>
  static auto write(auto addr, decltype(Mask) value) -> async::sender auto {
    using T = decltype(Mask);
    static_assert((Mask & IdMask) == T{});
    static_assert((Mask & IdValue) == T{});
    auto const iaddr = static_cast<std::uintptr_t>(addr);

    if constexpr (static_cast<T>(Mask | IdMask) == static_cast<T>(~T{})) {
      // Every bit is written or has an identity: no read back.
      return async::just(static_cast<T>((value & Mask) | IdValue)) |
             Iface::template store<T>(iaddr);
    } else {
      return Iface::template load<T>(iaddr) | async::then([=](T old) -> T {
               return (value & Mask) | (old & ~Mask & ~IdMask) | IdValue;
             }) |
             Iface::template store<T>(iaddr);
    }
  }

  template <stdx::ct_string, std::unsigned_integral auto Mask>
  static auto read(auto addr) -> async::sender auto {
    return Iface::template load<decltype(Mask)>(
      static_cast<std::uintptr_t>(addr));
  }
};

} // namespace erworks::stm32::common
