#pragma once

#include <groov/groov.hpp>

#include "../../common/access.hpp"
#include "../../common/bittypes.hpp"

// NVIC, ARMv6-M (DDI0419): one register of each, IPR word access only (the
// bus always writes words), no IABR or STIR.
// Fields are named by IRQ number (IRQ 37 is iser1.setena37, pri37 in ipr9):
// ISER/ICER read the enable, ISPR/ICPR the pending state; write with
// groov::set (ISER, ISPR) or groov::clear (ICER, ICPR), the other bits are
// written 0 and not read back.
// shortcut: sized to the largest STM32 IRQ number on this core (svd2groov
// checks it), not the architecture maximum; grow NVIC_IRQS for a new part.
// NOLINTBEGIN(*-magic-numbers)
namespace erworks::stm32::core::cm0p::nvic {

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using iser0_tt = groov::reg<
  Name,
  std::uint32_t,
  static_cast<std::uintptr_t>(Baseaddress + Offset),
  common::access::rs,
  groov::field<"setena31", common::bit_enable, 31, 31, common::access::rs>,
  groov::field<"setena30", common::bit_enable, 30, 30, common::access::rs>,
  groov::field<"setena29", common::bit_enable, 29, 29, common::access::rs>,
  groov::field<"setena28", common::bit_enable, 28, 28, common::access::rs>,
  groov::field<"setena27", common::bit_enable, 27, 27, common::access::rs>,
  groov::field<"setena26", common::bit_enable, 26, 26, common::access::rs>,
  groov::field<"setena25", common::bit_enable, 25, 25, common::access::rs>,
  groov::field<"setena24", common::bit_enable, 24, 24, common::access::rs>,
  groov::field<"setena23", common::bit_enable, 23, 23, common::access::rs>,
  groov::field<"setena22", common::bit_enable, 22, 22, common::access::rs>,
  groov::field<"setena21", common::bit_enable, 21, 21, common::access::rs>,
  groov::field<"setena20", common::bit_enable, 20, 20, common::access::rs>,
  groov::field<"setena19", common::bit_enable, 19, 19, common::access::rs>,
  groov::field<"setena18", common::bit_enable, 18, 18, common::access::rs>,
  groov::field<"setena17", common::bit_enable, 17, 17, common::access::rs>,
  groov::field<"setena16", common::bit_enable, 16, 16, common::access::rs>,
  groov::field<"setena15", common::bit_enable, 15, 15, common::access::rs>,
  groov::field<"setena14", common::bit_enable, 14, 14, common::access::rs>,
  groov::field<"setena13", common::bit_enable, 13, 13, common::access::rs>,
  groov::field<"setena12", common::bit_enable, 12, 12, common::access::rs>,
  groov::field<"setena11", common::bit_enable, 11, 11, common::access::rs>,
  groov::field<"setena10", common::bit_enable, 10, 10, common::access::rs>,
  groov::field<"setena9", common::bit_enable, 9, 9, common::access::rs>,
  groov::field<"setena8", common::bit_enable, 8, 8, common::access::rs>,
  groov::field<"setena7", common::bit_enable, 7, 7, common::access::rs>,
  groov::field<"setena6", common::bit_enable, 6, 6, common::access::rs>,
  groov::field<"setena5", common::bit_enable, 5, 5, common::access::rs>,
  groov::field<"setena4", common::bit_enable, 4, 4, common::access::rs>,
  groov::field<"setena3", common::bit_enable, 3, 3, common::access::rs>,
  groov::field<"setena2", common::bit_enable, 2, 2, common::access::rs>,
  groov::field<"setena1", common::bit_enable, 1, 1, common::access::rs>,
  groov::field<"setena0", common::bit_enable, 0, 0, common::access::rs>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using icer0_tt = groov::reg<
  Name,
  std::uint32_t,
  static_cast<std::uintptr_t>(Baseaddress + Offset),
  common::access::rc_w1,
  groov::field<"clrena31", common::bit_enable, 31, 31, common::access::rc_w1>,
  groov::field<"clrena30", common::bit_enable, 30, 30, common::access::rc_w1>,
  groov::field<"clrena29", common::bit_enable, 29, 29, common::access::rc_w1>,
  groov::field<"clrena28", common::bit_enable, 28, 28, common::access::rc_w1>,
  groov::field<"clrena27", common::bit_enable, 27, 27, common::access::rc_w1>,
  groov::field<"clrena26", common::bit_enable, 26, 26, common::access::rc_w1>,
  groov::field<"clrena25", common::bit_enable, 25, 25, common::access::rc_w1>,
  groov::field<"clrena24", common::bit_enable, 24, 24, common::access::rc_w1>,
  groov::field<"clrena23", common::bit_enable, 23, 23, common::access::rc_w1>,
  groov::field<"clrena22", common::bit_enable, 22, 22, common::access::rc_w1>,
  groov::field<"clrena21", common::bit_enable, 21, 21, common::access::rc_w1>,
  groov::field<"clrena20", common::bit_enable, 20, 20, common::access::rc_w1>,
  groov::field<"clrena19", common::bit_enable, 19, 19, common::access::rc_w1>,
  groov::field<"clrena18", common::bit_enable, 18, 18, common::access::rc_w1>,
  groov::field<"clrena17", common::bit_enable, 17, 17, common::access::rc_w1>,
  groov::field<"clrena16", common::bit_enable, 16, 16, common::access::rc_w1>,
  groov::field<"clrena15", common::bit_enable, 15, 15, common::access::rc_w1>,
  groov::field<"clrena14", common::bit_enable, 14, 14, common::access::rc_w1>,
  groov::field<"clrena13", common::bit_enable, 13, 13, common::access::rc_w1>,
  groov::field<"clrena12", common::bit_enable, 12, 12, common::access::rc_w1>,
  groov::field<"clrena11", common::bit_enable, 11, 11, common::access::rc_w1>,
  groov::field<"clrena10", common::bit_enable, 10, 10, common::access::rc_w1>,
  groov::field<"clrena9", common::bit_enable, 9, 9, common::access::rc_w1>,
  groov::field<"clrena8", common::bit_enable, 8, 8, common::access::rc_w1>,
  groov::field<"clrena7", common::bit_enable, 7, 7, common::access::rc_w1>,
  groov::field<"clrena6", common::bit_enable, 6, 6, common::access::rc_w1>,
  groov::field<"clrena5", common::bit_enable, 5, 5, common::access::rc_w1>,
  groov::field<"clrena4", common::bit_enable, 4, 4, common::access::rc_w1>,
  groov::field<"clrena3", common::bit_enable, 3, 3, common::access::rc_w1>,
  groov::field<"clrena2", common::bit_enable, 2, 2, common::access::rc_w1>,
  groov::field<"clrena1", common::bit_enable, 1, 1, common::access::rc_w1>,
  groov::field<"clrena0", common::bit_enable, 0, 0, common::access::rc_w1>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ispr0_tt = groov::reg<
  Name,
  std::uint32_t,
  static_cast<std::uintptr_t>(Baseaddress + Offset),
  common::access::rs,
  groov::field<"setpend31", common::bit_flag, 31, 31, common::access::rs>,
  groov::field<"setpend30", common::bit_flag, 30, 30, common::access::rs>,
  groov::field<"setpend29", common::bit_flag, 29, 29, common::access::rs>,
  groov::field<"setpend28", common::bit_flag, 28, 28, common::access::rs>,
  groov::field<"setpend27", common::bit_flag, 27, 27, common::access::rs>,
  groov::field<"setpend26", common::bit_flag, 26, 26, common::access::rs>,
  groov::field<"setpend25", common::bit_flag, 25, 25, common::access::rs>,
  groov::field<"setpend24", common::bit_flag, 24, 24, common::access::rs>,
  groov::field<"setpend23", common::bit_flag, 23, 23, common::access::rs>,
  groov::field<"setpend22", common::bit_flag, 22, 22, common::access::rs>,
  groov::field<"setpend21", common::bit_flag, 21, 21, common::access::rs>,
  groov::field<"setpend20", common::bit_flag, 20, 20, common::access::rs>,
  groov::field<"setpend19", common::bit_flag, 19, 19, common::access::rs>,
  groov::field<"setpend18", common::bit_flag, 18, 18, common::access::rs>,
  groov::field<"setpend17", common::bit_flag, 17, 17, common::access::rs>,
  groov::field<"setpend16", common::bit_flag, 16, 16, common::access::rs>,
  groov::field<"setpend15", common::bit_flag, 15, 15, common::access::rs>,
  groov::field<"setpend14", common::bit_flag, 14, 14, common::access::rs>,
  groov::field<"setpend13", common::bit_flag, 13, 13, common::access::rs>,
  groov::field<"setpend12", common::bit_flag, 12, 12, common::access::rs>,
  groov::field<"setpend11", common::bit_flag, 11, 11, common::access::rs>,
  groov::field<"setpend10", common::bit_flag, 10, 10, common::access::rs>,
  groov::field<"setpend9", common::bit_flag, 9, 9, common::access::rs>,
  groov::field<"setpend8", common::bit_flag, 8, 8, common::access::rs>,
  groov::field<"setpend7", common::bit_flag, 7, 7, common::access::rs>,
  groov::field<"setpend6", common::bit_flag, 6, 6, common::access::rs>,
  groov::field<"setpend5", common::bit_flag, 5, 5, common::access::rs>,
  groov::field<"setpend4", common::bit_flag, 4, 4, common::access::rs>,
  groov::field<"setpend3", common::bit_flag, 3, 3, common::access::rs>,
  groov::field<"setpend2", common::bit_flag, 2, 2, common::access::rs>,
  groov::field<"setpend1", common::bit_flag, 1, 1, common::access::rs>,
  groov::field<"setpend0", common::bit_flag, 0, 0, common::access::rs>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using icpr0_tt = groov::reg<
  Name,
  std::uint32_t,
  static_cast<std::uintptr_t>(Baseaddress + Offset),
  common::access::rc_w1,
  groov::field<"clrpend31", common::bit_flag, 31, 31, common::access::rc_w1>,
  groov::field<"clrpend30", common::bit_flag, 30, 30, common::access::rc_w1>,
  groov::field<"clrpend29", common::bit_flag, 29, 29, common::access::rc_w1>,
  groov::field<"clrpend28", common::bit_flag, 28, 28, common::access::rc_w1>,
  groov::field<"clrpend27", common::bit_flag, 27, 27, common::access::rc_w1>,
  groov::field<"clrpend26", common::bit_flag, 26, 26, common::access::rc_w1>,
  groov::field<"clrpend25", common::bit_flag, 25, 25, common::access::rc_w1>,
  groov::field<"clrpend24", common::bit_flag, 24, 24, common::access::rc_w1>,
  groov::field<"clrpend23", common::bit_flag, 23, 23, common::access::rc_w1>,
  groov::field<"clrpend22", common::bit_flag, 22, 22, common::access::rc_w1>,
  groov::field<"clrpend21", common::bit_flag, 21, 21, common::access::rc_w1>,
  groov::field<"clrpend20", common::bit_flag, 20, 20, common::access::rc_w1>,
  groov::field<"clrpend19", common::bit_flag, 19, 19, common::access::rc_w1>,
  groov::field<"clrpend18", common::bit_flag, 18, 18, common::access::rc_w1>,
  groov::field<"clrpend17", common::bit_flag, 17, 17, common::access::rc_w1>,
  groov::field<"clrpend16", common::bit_flag, 16, 16, common::access::rc_w1>,
  groov::field<"clrpend15", common::bit_flag, 15, 15, common::access::rc_w1>,
  groov::field<"clrpend14", common::bit_flag, 14, 14, common::access::rc_w1>,
  groov::field<"clrpend13", common::bit_flag, 13, 13, common::access::rc_w1>,
  groov::field<"clrpend12", common::bit_flag, 12, 12, common::access::rc_w1>,
  groov::field<"clrpend11", common::bit_flag, 11, 11, common::access::rc_w1>,
  groov::field<"clrpend10", common::bit_flag, 10, 10, common::access::rc_w1>,
  groov::field<"clrpend9", common::bit_flag, 9, 9, common::access::rc_w1>,
  groov::field<"clrpend8", common::bit_flag, 8, 8, common::access::rc_w1>,
  groov::field<"clrpend7", common::bit_flag, 7, 7, common::access::rc_w1>,
  groov::field<"clrpend6", common::bit_flag, 6, 6, common::access::rc_w1>,
  groov::field<"clrpend5", common::bit_flag, 5, 5, common::access::rc_w1>,
  groov::field<"clrpend4", common::bit_flag, 4, 4, common::access::rc_w1>,
  groov::field<"clrpend3", common::bit_flag, 3, 3, common::access::rc_w1>,
  groov::field<"clrpend2", common::bit_flag, 2, 2, common::access::rc_w1>,
  groov::field<"clrpend1", common::bit_flag, 1, 1, common::access::rc_w1>,
  groov::field<"clrpend0", common::bit_flag, 0, 0, common::access::rc_w1>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ipr0_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"pri3", std::uint8_t, 31, 24>,
                           groov::field<"pri2", std::uint8_t, 23, 16>,
                           groov::field<"pri1", std::uint8_t, 15, 8>,
                           groov::field<"pri0", std::uint8_t, 7, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ipr1_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"pri7", std::uint8_t, 31, 24>,
                           groov::field<"pri6", std::uint8_t, 23, 16>,
                           groov::field<"pri5", std::uint8_t, 15, 8>,
                           groov::field<"pri4", std::uint8_t, 7, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ipr2_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"pri11", std::uint8_t, 31, 24>,
                           groov::field<"pri10", std::uint8_t, 23, 16>,
                           groov::field<"pri9", std::uint8_t, 15, 8>,
                           groov::field<"pri8", std::uint8_t, 7, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ipr3_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"pri15", std::uint8_t, 31, 24>,
                           groov::field<"pri14", std::uint8_t, 23, 16>,
                           groov::field<"pri13", std::uint8_t, 15, 8>,
                           groov::field<"pri12", std::uint8_t, 7, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ipr4_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"pri19", std::uint8_t, 31, 24>,
                           groov::field<"pri18", std::uint8_t, 23, 16>,
                           groov::field<"pri17", std::uint8_t, 15, 8>,
                           groov::field<"pri16", std::uint8_t, 7, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ipr5_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"pri23", std::uint8_t, 31, 24>,
                           groov::field<"pri22", std::uint8_t, 23, 16>,
                           groov::field<"pri21", std::uint8_t, 15, 8>,
                           groov::field<"pri20", std::uint8_t, 7, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ipr6_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"pri27", std::uint8_t, 31, 24>,
                           groov::field<"pri26", std::uint8_t, 23, 16>,
                           groov::field<"pri25", std::uint8_t, 15, 8>,
                           groov::field<"pri24", std::uint8_t, 7, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ipr7_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"pri31", std::uint8_t, 31, 24>,
                           groov::field<"pri30", std::uint8_t, 23, 16>,
                           groov::field<"pri29", std::uint8_t, 15, 8>,
                           groov::field<"pri28", std::uint8_t, 7, 0>>;

template <std::uint32_t Baseaddress>
using nvic_t = groov::group<"nvic",
                            groov::mmio_bus<>,
                            iser0_tt<"iser0", Baseaddress, 0x0>,
                            icer0_tt<"icer0", Baseaddress, 0x80>,
                            ispr0_tt<"ispr0", Baseaddress, 0x100>,
                            icpr0_tt<"icpr0", Baseaddress, 0x180>,
                            ipr0_tt<"ipr0", Baseaddress, 0x300>,
                            ipr1_tt<"ipr1", Baseaddress, 0x304>,
                            ipr2_tt<"ipr2", Baseaddress, 0x308>,
                            ipr3_tt<"ipr3", Baseaddress, 0x30c>,
                            ipr4_tt<"ipr4", Baseaddress, 0x310>,
                            ipr5_tt<"ipr5", Baseaddress, 0x314>,
                            ipr6_tt<"ipr6", Baseaddress, 0x318>,
                            ipr7_tt<"ipr7", Baseaddress, 0x31c>>;

inline constexpr std::uint32_t NVIC_BASE = 0xE000'E100U;
inline constexpr std::uint32_t NVIC_IRQS = 32;

// NOLINTEND(*-magic-numbers)
} // namespace erworks::stm32::core::cm0p::nvic
