#pragma once

#include <groov/groov.hpp>

#include "../../common/access.hpp"
#include "../../common/bittypes.hpp"

// NOLINTBEGIN(*-magic-numbers)

// Trace port interface unit (ARMv7-M): the SWO baud rate and protocol.
namespace erworks::stm32::core::cm7::tpiu {

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using cspsr_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::rw,
                            groov::field<"cspsr", std::uint32_t, 31, 0>>;

// SWO baud = trace clock / (prescaler + 1)
template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using acpr_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"reserved0", std::uint32_t, 31, 13, common::access::ro>,
                           groov::field<"prescaler", std::uint16_t, 12, 0>>;

// txmode: 0 sync, 1 SWO Manchester, 2 SWO NRZ (UART)
template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using sppr_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"reserved0", std::uint32_t, 31, 2, common::access::ro>,
                           groov::field<"txmode", std::uint8_t, 1, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ffcr_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"reserved1", std::uint32_t, 31, 9, common::access::ro>,
                           groov::field<"trigin", common::bit_enable, 8, 8>,
                           groov::field<"reserved0", std::uint8_t, 7, 2, common::access::ro>,
                           groov::field<"enfcont", common::bit_enable, 1, 1>,
                           groov::field<"reserved2", common::bit_value, 0, 0, common::access::ro>>;

template <std::uint32_t Baseaddress>
using tpiu_t = groov::group<"tpiu",
                            groov::mmio_bus<>,
                            cspsr_tt<"cspsr", Baseaddress, 0x4>,
                            acpr_tt<"acpr", Baseaddress, 0x10>,
                            sppr_tt<"sppr", Baseaddress, 0xf0>,
                            ffcr_tt<"ffcr", Baseaddress, 0x304>>;

inline constexpr std::uint32_t TPIU_BASE = 0xE004'0000U;

} // namespace erworks::stm32::core::cm7::tpiu

// NOLINTEND(*-magic-numbers)
