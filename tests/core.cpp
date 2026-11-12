// Built once per core (tests/meson.build sets CORE_HEADER and CORE_<cpu>):
// the core's instance list, and NVIC writes that touch only the named IRQ.
// Building this file is the test.
#include "expect_bus.hpp"

#include <stm32/common/concurrency.hpp>

#include CORE_HEADER

#include <cstdint>
#include <tuple>

using groov::literals::operator""_f;
namespace mcu = erworks::stm32;
using expect::on;

// Every instance the core header must define.
[[maybe_unused]] constexpr auto instances = std::tuple{
  mcu::systick, mcu::scb, mcu::nvic,
#if !defined(CORE_cm0)
  mcu::mpu,
#endif
#if !defined(CORE_cm0) && !defined(CORE_cm0p)
  mcu::itm, mcu::dwt, mcu::coredebug,
#endif
#if defined(CORE_cm4) || defined(CORE_cm7) || defined(CORE_cm33) || \
  defined(CORE_cm55)
  mcu::fpu,
#endif
#if defined(CORE_cm33) || defined(CORE_cm55)
  mcu::dcb, mcu::sau,
#endif
};

void core_test() {
  // ISER/ICER/ISPR/ICPR: one IRQ, the others written 0, no read back.
  [[maybe_unused]] auto en = groov::write(
    on<{1u << 5, ~(1u << 5), 0}, mcu::nvic>("iser0.setena5"_f = groov::set));
  [[maybe_unused]] auto dis = groov::write(
    on<{1u << 5, ~(1u << 5), 0}, mcu::nvic>("icer0.clrena5"_f = groov::clear));
  [[maybe_unused]] auto pend = groov::write(
    on<{1u << 31, ~(1u << 31), 0}, mcu::nvic>("ispr0.setpend31"_f = groov::set));
  [[maybe_unused]] auto unpend = groov::write(on<{1u, ~1u, 0}, mcu::nvic>(
    "icpr0.clrpend0"_f = groov::clear));
  // IPR: one priority byte, the other three read back.
  [[maybe_unused]] auto pri = groov::write(
    on<{0xffu << 8, 0, 0}, mcu::nvic>("ipr1.pri5"_f = std::uint8_t{0x80}));
#if !defined(CORE_cm0) && !defined(CORE_cm0p)
  // IRQ 37 is the second word.
  [[maybe_unused]] auto en37 = groov::write(
    on<{1u << 5, ~(1u << 5), 0}, mcu::nvic>("iser1.setena37"_f = groov::set));
  // STIR: write-only, the whole register written.
  [[maybe_unused]] auto stir = groov::write(
    on<{0x1ffu, ~0x1ffu, 0}, mcu::scb>("stir.intid"_f = std::uint16_t{37}));
#endif
}
