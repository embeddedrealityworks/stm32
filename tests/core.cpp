// Built once per core (tests/meson.build sets CORE_HEADER, CORE_NAME and
// CORE_<cpu>): the core's instance list, and NVIC writes that touch only the
// named IRQ. Building this file is the test.
#include "expect_bus.hpp"

#include <stm32/common/concurrency.hpp>

#include CORE_HEADER

#include <cstdint>
#include <tuple>
#include <type_traits>

using groov::literals::operator""_f;
using groov::literals::operator""_r;
namespace mcu = erworks::stm32::cores::CORE_NAME;

// Every instance the core header must define.
[[maybe_unused]] constexpr auto instances = std::tuple{
  mcu::systick, mcu::scb, mcu::nvic,
#if !defined(CORE_cm0)
  mcu::mpu,
#endif
#if !defined(CORE_cm0) && !defined(CORE_cm0p)
  mcu::itm,     mcu::dwt, mcu::coredebug,
#endif
#if defined(CORE_cm4) || defined(CORE_cm7) || defined(CORE_cm33) ||            \
  defined(CORE_cm55)
  mcu::fpu,
#endif
#if defined(CORE_cm33) || defined(CORE_cm55)
  mcu::dcb,     mcu::sau,
#endif
};

namespace nvic = erworks::stm32::core::CORE_NAME::nvic;
namespace scb  = erworks::stm32::core::CORE_NAME::scb;

// The registers under test on a bus expecting E: a small group, since
// rebinding the whole NVIC (up to 98 registers) per write costs ~200 MB each.
template <expect::write E, typename... Rs>
constexpr auto on_regs = groov::group<"t", expect::bus<E>, Rs...>{};
using iser0            = nvic::iser0_tt<"iser0", nvic::NVIC_BASE, 0x0>;
using icer0            = nvic::icer0_tt<"icer0", nvic::NVIC_BASE, 0x80>;
using ispr0            = nvic::ispr0_tt<"ispr0", nvic::NVIC_BASE, 0x100>;
using icpr0            = nvic::icpr0_tt<"icpr0", nvic::NVIC_BASE, 0x180>;
using ipr1             = nvic::ipr1_tt<"ipr1", nvic::NVIC_BASE, 0x304>;

// Register addresses in the real groups.
template <typename G, typename P>
constexpr auto address = decltype(G::resolve(P{}))::address;
using nvic_t           = std::remove_cvref_t<decltype(mcu::nvic)>;
static_assert(address<nvic_t, decltype("iser0"_r)> == 0xE000'E100);
static_assert(address<nvic_t, decltype("icpr0"_r)> == 0xE000'E280);
static_assert(address<nvic_t, decltype("ipr7"_r)> == 0xE000'E41C);

void core_test() {
  // ISER/ICER/ISPR/ICPR: one IRQ, the others written 0, no read back.
  [[maybe_unused]] auto en = groov::write(
    on_regs<{1u << 5, ~(1u << 5), 0}, iser0>("iser0.setena5"_f = groov::set));
  [[maybe_unused]] auto dis = groov::write(
    on_regs<{1u << 5, ~(1u << 5), 0}, icer0>("icer0.clrena5"_f = groov::clear));
  [[maybe_unused]] auto pend =
    groov::write(on_regs<{1u << 31, ~(1u << 31), 0}, ispr0>(
      "ispr0.setpend31"_f = groov::set));
  [[maybe_unused]] auto unpend = groov::write(
    on_regs<{1u, ~1u, 0}, icpr0>("icpr0.clrpend0"_f = groov::clear));
  // IPR: one priority byte, the other three read back.
  [[maybe_unused]] auto pri = groov::write(
    on_regs<{0xffu << 8, 0, 0}, ipr1>("ipr1.pri5"_f = std::uint8_t{0x80}));
#if !defined(CORE_cm0) && !defined(CORE_cm0p)
  // IRQ 37 is the second word.
  static_assert(address<nvic_t, decltype("iser1"_r)> == 0xE000'E104);
  [[maybe_unused]] auto en37 =
    groov::write(on_regs<{1u << 5, ~(1u << 5), 0},
                         nvic::iser1_tt<"iser1", nvic::NVIC_BASE, 0x4>>(
      "iser1.setena37"_f = groov::set));
  // STIR: write-only, the whole register written.
  using scb_t = std::remove_cvref_t<decltype(mcu::scb)>;
  static_assert(address<scb_t, decltype("stir"_r)> == 0xE000'EF00);
  [[maybe_unused]] auto stir = groov::write(
    on_regs<{0x1ffu, ~0x1ffu, 0}, scb::stir_tt<"stir", scb::SCB_BASE, 0x200>>(
      "stir.intid"_f = std::uint16_t{37}));
#endif
}
