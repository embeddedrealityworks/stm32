#pragma once

#include <groov/groov.hpp>

#include "../../common/access.hpp"
#include "../../common/bittypes.hpp"

// NOLINTBEGIN(*-magic-numbers)
namespace erworks::stm32::core::cm4::scb {

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using cpuid_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::ro,
                            groov::field<"implementer", std::uint8_t, 31, 24>,
                            groov::field<"variant", std::uint8_t, 23, 20>,
                            groov::field<"architecture", std::uint8_t, 19, 16>,
                            groov::field<"partno", std::uint16_t, 15, 4>,
                            groov::field<"revision", std::uint8_t, 3, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using icsr_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"nmipendset", common::bit_reset, 31, 31>,
                           groov::field<"reserved3", std::uint8_t, 30, 29, common::access::ro>,
                           groov::field<"pendsvset", common::bit_reset, 28, 28>,
                           groov::field<"pendsvclr", common::bit_reset, 27, 27>,
                           groov::field<"pendstset", common::bit_reset, 26, 26>,
                           groov::field<"pendstclr", common::bit_reset, 25, 25>,
                           groov::field<"reserved2", bool, 24, 24, common::access::ro>,
                           groov::field<"isrpreempt", common::bit_value, 23, 23>,
                           groov::field<"isrpending", common::bit_value, 22, 22>,
                           groov::field<"reserved1", bool, 21, 21, common::access::ro>,
                           groov::field<"vectpending", std::uint16_t, 20, 12>,
                           groov::field<"rettobase", common::bit_value, 11, 11>,
                           groov::field<"reserved0", std::uint8_t, 10, 9, common::access::ro>,
                           groov::field<"vectactive", std::uint16_t, 8, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using vtor_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"tbloff", std::uint32_t, 31, 7>,
                           groov::field<"reserved0", std::uint8_t, 6, 0, common::access::ro>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using aircr_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::rw,
                            groov::field<"vectkey", std::uint16_t, 31, 16>,
                            groov::field<"vectkeystat", std::uint16_t, 31, 16>,
                            groov::field<"endianess", common::bit_value, 15, 15>,
                            groov::field<"reserved1", std::uint8_t, 14, 11, common::access::ro>,
                            groov::field<"prigroup", std::uint8_t, 10, 8>,
                            groov::field<"reserved0", std::uint8_t, 7, 3, common::access::ro>,
                            groov::field<"sysresetreq", common::bit_value, 2, 2>,
                            groov::field<"vectclractive", common::bit_value, 1, 1>,
                            groov::field<"vectreset", common::bit_value, 0, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using scr_tt = groov::reg<Name,
                          std::uint32_t,
                          static_cast<std::uintptr_t>(Baseaddress + Offset),
                          common::access::rw,
                          groov::field<"reserved2", std::uint32_t, 31, 5, common::access::ro>,
                          groov::field<"sevonpend", common::bit_value, 4, 4>,
                          groov::field<"reserved1", bool, 3, 3, common::access::ro>,
                          groov::field<"sleepdeep", common::bit_value, 2, 2>,
                          groov::field<"sleeponexit", common::bit_value, 1, 1>,
                          groov::field<"reserved0", bool, 0, 0, common::access::ro>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ccr_tt = groov::reg<Name,
                          std::uint32_t,
                          static_cast<std::uintptr_t>(Baseaddress + Offset),
                          common::access::rw,
                          groov::field<"reserved2", std::uint32_t, 31, 10, common::access::ro>,
                          groov::field<"stkalign", common::bit_value, 9, 9>,
                          groov::field<"bfhfnmign", common::bit_value, 8, 8>,
                          groov::field<"reserved1", std::uint8_t, 7, 5, common::access::ro>,
                          groov::field<"div_0_trp", common::bit_enable, 4, 4>,
                          groov::field<"unalign_trp", common::bit_enable, 3, 3>,
                          groov::field<"reserved0", bool, 2, 2, common::access::ro>,
                          groov::field<"usersetmpend", common::bit_enable, 1, 1>,
                          groov::field<"nonbasethrdena", common::bit_enable, 0, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using shcsr_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::rw,
                            groov::field<"reserved3", std::uint16_t, 31, 19, common::access::ro>,
                            groov::field<"usgfaultena", common::bit_enable, 18, 18>,
                            groov::field<"busfaultena", common::bit_enable, 17, 17>,
                            groov::field<"memfaultena", common::bit_enable, 16, 16>,
                            groov::field<"svcallpended", common::bit_value, 15, 15>,
                            groov::field<"busfaultpended", common::bit_value, 14, 14>,
                            groov::field<"memfaultpended", common::bit_value, 13, 13>,
                            groov::field<"usgfaultpended", common::bit_value, 12, 12>,
                            groov::field<"systickact", common::bit_value, 11, 11>,
                            groov::field<"pendsvact", common::bit_value, 10, 10>,
                            groov::field<"reserved2", bool, 9, 9, common::access::ro>,
                            groov::field<"monitoract", common::bit_value, 8, 8>,
                            groov::field<"svcallact", common::bit_value, 7, 7>,
                            groov::field<"reserved1", std::uint8_t, 6, 4, common::access::ro>,
                            groov::field<"usgfaultact", common::bit_value, 3, 3>,
                            groov::field<"reserved0", bool, 2, 2, common::access::ro>,
                            groov::field<"busfaultact", common::bit_value, 1, 1>,
                            groov::field<"memfaultact", common::bit_value, 0, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using cfsr_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"usgfaultsr", std::uint16_t, 31, 16>,
                           groov::field<"busfaultsr", std::uint8_t, 15, 8>,
                           groov::field<"memfaultsr", std::uint8_t, 7, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using hfsr_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"debugevt", common::bit_value, 31, 31>,
                           groov::field<"forced", common::bit_value, 30, 30>,
                           groov::field<"reserved1", std::uint32_t, 29, 2, common::access::ro>,
                           groov::field<"vecttbl", common::bit_value, 1, 1>,
                           groov::field<"reserved0", bool, 0, 0, common::access::ro>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using dfsr_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"reserved0", std::uint32_t, 31, 5, common::access::ro>,
                           groov::field<"external", common::bit_value, 4, 4>,
                           groov::field<"vcatch", common::bit_value, 3, 3>,
                           groov::field<"dwttrap", common::bit_value, 2, 2>,
                           groov::field<"bkpt", common::bit_value, 1, 1>,
                           groov::field<"halted", common::bit_value, 0, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using mmfar_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::rw,
                            groov::field<"mmfar", std::uint32_t, 31, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using bfar_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"bfar", std::uint32_t, 31, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using afsr_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"afsr", std::uint32_t, 31, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using dfr_tt = groov::reg<Name,
                          std::uint32_t,
                          static_cast<std::uintptr_t>(Baseaddress + Offset),
                          common::access::ro,
                          groov::field<"dfr", std::uint32_t, 31, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using adr_tt = groov::reg<Name,
                          std::uint32_t,
                          static_cast<std::uintptr_t>(Baseaddress + Offset),
                          common::access::ro,
                          groov::field<"adr", std::uint32_t, 31, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using cpacr_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::rw,
                            groov::field<"cpacr", std::uint32_t, 31, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using stir_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::wo,
                           groov::field<"reserved0", std::uint32_t, 31, 9, common::access::ro>,
                           groov::field<"intid", std::uint16_t, 8, 0>>;

template <std::uint32_t Baseaddress>
using scb_t = groov::group<"scb",
                           groov::mmio_bus<>,
                           cpuid_tt<"cpuid", Baseaddress, 0x0>,
                           icsr_tt<"icsr", Baseaddress, 0x4>,
                           vtor_tt<"vtor", Baseaddress, 0x8>,
                           aircr_tt<"aircr", Baseaddress, 0xc>,
                           scr_tt<"scr", Baseaddress, 0x10>,
                           ccr_tt<"ccr", Baseaddress, 0x14>,
                           shcsr_tt<"shcsr", Baseaddress, 0x24>,
                           cfsr_tt<"cfsr", Baseaddress, 0x28>,
                           hfsr_tt<"hfsr", Baseaddress, 0x2c>,
                           dfsr_tt<"dfsr", Baseaddress, 0x30>,
                           mmfar_tt<"mmfar", Baseaddress, 0x34>,
                           bfar_tt<"bfar", Baseaddress, 0x38>,
                           afsr_tt<"afsr", Baseaddress, 0x3c>,
                           dfr_tt<"dfr", Baseaddress, 0x48>,
                           adr_tt<"adr", Baseaddress, 0x4c>,
                           cpacr_tt<"cpacr", Baseaddress, 0x88>,
                           stir_tt<"stir", Baseaddress, 0x200>>;

inline constexpr std::uint32_t SCB_BASE = 0xE000'ED00U;

} // namespace erworks::stm32::core::cm4::scb
  // NOLINTEND(*-magic-numbers)
