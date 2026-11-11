#pragma once

#include <groov/groov.hpp>

#include "../../common/access.hpp"
#include "../../common/bittypes.hpp"
#include "../../common/bus.hpp"

// NOLINTBEGIN(*-magic-numbers)
namespace erworks::stm32::core::fpu {

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using fpccr_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::rw,
                            groov::field<"aspen", common::bit_enable, 31, 31>,
                            groov::field<"lspen", common::bit_enable, 30, 30>,
                            groov::field<"lspens", common::bit_value, 29, 29>,
                            groov::field<"clronret", common::bit_value, 28, 28>,
                            groov::field<"clronrets", common::bit_value, 27, 27>,
                            groov::field<"ts", common::bit_value, 26, 26>,
                            groov::field<"reserved0", std::uint16_t, 25, 11, common::access::ro>,
                            groov::field<"ufrdy", common::bit_ready, 10, 10>,
                            groov::field<"splimviol", common::bit_value, 9, 9>,
                            groov::field<"monrdy", common::bit_ready, 8, 8>,
                            groov::field<"sfrdy", common::bit_ready, 7, 7>,
                            groov::field<"bfrdy", common::bit_ready, 6, 6>,
                            groov::field<"mmrdy", common::bit_ready, 5, 5>,
                            groov::field<"hfrdy", common::bit_ready, 4, 4>,
                            groov::field<"thread", common::bit_value, 3, 3>,
                            groov::field<"s", common::bit_value, 2, 2>,
                            groov::field<"user", common::bit_value, 1, 1>,
                            groov::field<"lspact", common::bit_value, 0, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using fpcar_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::rw,
                            groov::field<"address", std::uint32_t, 31, 3>,
                            groov::field<"reserved0", std::uint8_t, 2, 0, common::access::ro>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using fpdscr_tt = groov::reg<Name,
                             std::uint32_t,
                             static_cast<std::uintptr_t>(Baseaddress + Offset),
                             common::access::rw,
                             groov::field<"reserved2", std::uint8_t, 31, 27, common::access::ro>,
                             groov::field<"ahp", common::bit_value, 26, 26>,
                             groov::field<"dn", common::bit_value, 25, 25>,
                             groov::field<"fz", common::bit_value, 24, 24>,
                             groov::field<"rmode", std::uint8_t, 23, 22>,
                             groov::field<"reserved1", std::uint8_t, 21, 20, common::access::ro>,
                             groov::field<"fz16", common::bit_value, 19, 19>,
                             groov::field<"ltpsize", std::uint8_t, 18, 16>,
                             groov::field<"reserved0", std::uint16_t, 15, 0, common::access::ro>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using mvfr0_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::ro,
                            groov::field<"fpround", std::uint8_t, 31, 28>,
                            groov::field<"reserved1", std::uint8_t, 27, 24, common::access::ro>,
                            groov::field<"fpsqrt", std::uint8_t, 23, 20>,
                            groov::field<"fpdivide", std::uint8_t, 19, 16>,
                            groov::field<"reserved0", std::uint8_t, 15, 12, common::access::ro>,
                            groov::field<"fpdp", std::uint8_t, 11, 8>,
                            groov::field<"fpsp", std::uint8_t, 7, 4>,
                            groov::field<"simdreg", std::uint8_t, 3, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using mvfr1_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::ro,
                            groov::field<"fmac", std::uint8_t, 31, 28>,
                            groov::field<"fphp", std::uint8_t, 27, 24>,
                            groov::field<"fp16", std::uint8_t, 23, 20>,
                            groov::field<"reserved0", std::uint8_t, 19, 12, common::access::ro>,
                            groov::field<"mve", std::uint8_t, 11, 8>,
                            groov::field<"fpdnan", std::uint8_t, 7, 4>,
                            groov::field<"fpftz", std::uint8_t, 3, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using mvfr2_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::ro,
                            groov::field<"reserved1", std::uint32_t, 31, 8, common::access::ro>,
                            groov::field<"fpmisc", std::uint8_t, 7, 4>,
                            groov::field<"reserved0", std::uint8_t, 3, 0, common::access::ro>>;

template <std::uint32_t Baseaddress>
using fpu_t = groov::group<"fpu",
                           common::word_bus<>,
                           fpccr_tt<"fpccr", Baseaddress, 0x4>,
                           fpcar_tt<"fpcar", Baseaddress, 0x8>,
                           fpdscr_tt<"fpdscr", Baseaddress, 0xc>,
                           mvfr0_tt<"mvfr0", Baseaddress, 0x10>,
                           mvfr1_tt<"mvfr1", Baseaddress, 0x14>,
                           mvfr2_tt<"mvfr2", Baseaddress, 0x18>>;

inline constexpr std::uint32_t FPU_BASE = 0xE000'EF30U;

} // namespace erworks::stm32::core::fpu

// NOLINTEND(*-magic-numbers)
