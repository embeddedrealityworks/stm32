#pragma once

#include <groov/groov.hpp>

#include "../../common/access.hpp"
#include "../../common/bittypes.hpp"
#include "../../common/bus.hpp"

// NOLINTBEGIN(*-magic-numbers)

namespace erworks::stm32::core::dcb {

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using dhcsr_tt =
  groov::reg<Name,
             std::uint32_t,
             static_cast<std::uintptr_t>(Baseaddress + Offset),
             common::access::rw,
             groov::field<"dbgkey", std::uint16_t, 31, 16>,
             groov::field<"s_restart_st", common::bit_value, 26, 26>,
             groov::field<"s_reset_st", common::bit_value, 25, 25>,
             groov::field<"s_retire_st", common::bit_value, 24, 24>,
             groov::field<"s_fpd", common::bit_value, 23, 23>,
             groov::field<"s_suide", common::bit_enable, 22, 22>,
             groov::field<"s_nsuide", common::bit_enable, 21, 21>,
             groov::field<"s_sde", common::bit_enable, 20, 20>,
             groov::field<"s_lockup", common::bit_locked, 19, 19>,
             groov::field<"s_sleep", common::bit_value, 18, 18>,
             groov::field<"s_halt", common::bit_value, 17, 17>,
             groov::field<"s_regrdy", common::bit_ready, 16, 16>,
             groov::field<"reserved1", std::uint16_t, 15, 7, common::access::ro>,
             groov::field<"c_pmov", common::bit_value, 6, 6>,
             groov::field<"c_snapstall", common::bit_value, 5, 5>,
             groov::field<"reserved0", bool, 4, 4, common::access::ro>,
             groov::field<"c_maskints", common::bit_value, 3, 3>,
             groov::field<"c_step", common::bit_value, 2, 2>,
             groov::field<"c_halt", common::bit_value, 1, 1>,
             groov::field<"c_debugen", common::bit_enable, 0, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using dcrsr_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::wo,
                            groov::field<"reserved1", std::uint16_t, 31, 17, common::access::ro>,
                            groov::field<"regwnr", common::bit_value, 16, 16>,
                            groov::field<"reserved0", std::uint16_t, 15, 7, common::access::ro>,
                            groov::field<"regsel", std::uint8_t, 6, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using dcrdr_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::rw,
                            groov::field<"dbgtmp", std::uint32_t, 31, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using demcr_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::rw,
                            groov::field<"reserved3", std::uint8_t, 31, 25, common::access::ro>,
                            groov::field<"trcena", common::bit_enable, 24, 24>,
                            groov::field<"monprkey", common::bit_value, 23, 23>,
                            groov::field<"reserved2", bool, 22, 22, common::access::ro>,
                            groov::field<"umon_en", common::bit_enable, 21, 21>,
                            groov::field<"sdme", common::bit_value, 20, 20>,
                            groov::field<"mon_req", common::bit_value, 19, 19>,
                            groov::field<"mon_step", common::bit_value, 18, 18>,
                            groov::field<"mon_pend", common::bit_value, 17, 17>,
                            groov::field<"mon_en", common::bit_enable, 16, 16>,
                            groov::field<"reserved1", std::uint8_t, 15, 12, common::access::ro>,
                            groov::field<"vc_sferr", common::bit_enable, 11, 11>,
                            groov::field<"vc_harderr", common::bit_enable, 10, 10>,
                            groov::field<"vc_interr", common::bit_enable, 9, 9>,
                            groov::field<"vc_buserr", common::bit_enable, 8, 8>,
                            groov::field<"vc_staterr", common::bit_enable, 7, 7>,
                            groov::field<"vc_chkerr", common::bit_enable, 6, 6>,
                            groov::field<"vc_nocperr", common::bit_enable, 5, 5>,
                            groov::field<"vc_mmerr", common::bit_enable, 4, 4>,
                            groov::field<"reserved0", std::uint8_t, 3, 1, common::access::ro>,
                            groov::field<"vc_corereset", common::bit_enable, 0, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using dscemcr_tt = groov::reg<Name,
                              std::uint32_t,
                              static_cast<std::uintptr_t>(Baseaddress + Offset),
                              common::access::wo,
                              groov::field<"reserved4", std::uint16_t, 31, 20, common::access::ro>,
                              groov::field<"clr_mon_req", common::bit_reset, 19, 19>,
                              groov::field<"reserved3", bool, 18, 18, common::access::ro>,
                              groov::field<"clr_mon_pend", common::bit_reset, 17, 17>,
                              groov::field<"reserved2", std::uint16_t, 16, 4, common::access::ro>,
                              groov::field<"set_mon_req", common::bit_reset, 3, 3>,
                              groov::field<"reserved1", bool, 2, 2, common::access::ro>,
                              groov::field<"set_mon_pend", common::bit_reset, 1, 1>,
                              groov::field<"reserved0", bool, 0, 0, common::access::ro>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using dauthctrl_tt =
  groov::reg<Name,
             std::uint32_t,
             static_cast<std::uintptr_t>(Baseaddress + Offset),
             common::access::rw,
             groov::field<"reserved1", std::uint32_t, 31, 11, common::access::ro>,
             groov::field<"uiden", common::bit_enable, 10, 10>,
             groov::field<"uidapen", common::bit_enable, 9, 9>,
             groov::field<"fsdma", common::bit_value, 8, 8>,
             groov::field<"reserved0", std::uint8_t, 7, 4, common::access::ro>,
             groov::field<"intspniden", common::bit_enable, 3, 3>,
             groov::field<"spnidensel", common::bit_value, 2, 2>,
             groov::field<"intspiden", common::bit_enable, 1, 1>,
             groov::field<"spidensel", common::bit_value, 0, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using dscsr_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::rw,
                            groov::field<"reserved1", std::uint16_t, 31, 18, common::access::ro>,
                            groov::field<"cdskey", common::bit_value, 17, 17>,
                            groov::field<"cds", common::bit_value, 16, 16>,
                            groov::field<"reserved0", std::uint16_t, 15, 2, common::access::ro>,
                            groov::field<"sbrsel", common::bit_value, 1, 1>,
                            groov::field<"sbrselen", common::bit_enable, 0, 0>>;

template <std::uint32_t Baseaddress>
using dcb_t = groov::group<"dcb",
                           common::word_bus<>,
                           dhcsr_tt<"dhcsr", Baseaddress, 0x0>,
                           dcrsr_tt<"dcrsr", Baseaddress, 0x4>,
                           dcrdr_tt<"dcrdr", Baseaddress, 0x8>,
                           demcr_tt<"demcr", Baseaddress, 0xc>,
                           dscemcr_tt<"dscemcr", Baseaddress, 0x10>,
                           dauthctrl_tt<"dauthctrl", Baseaddress, 0x14>,
                           dscsr_tt<"dscsr", Baseaddress, 0x18>>;

inline constexpr std::uint32_t DCB_BASE = 0xE000'EDF0U;

} // namespace erworks::stm32::core::dcb

// NOLINTEND(*-magic-numbers)
