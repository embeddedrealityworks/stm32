#pragma once

#include <groov/groov.hpp>

#include "../../common/access.hpp"
#include "../../common/bittypes.hpp"
#include "../../common/bus.hpp"

// NOLINTBEGIN(*-magic-numbers)

namespace erworks::stm32::core::systick {

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using ctrl_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"reserved1", std::uint16_t, 31, 17, common::access::ro>,
                           groov::field<"countflag", common::bit_flag, 16, 16>,
                           groov::field<"reserved0", std::uint16_t, 15, 3, common::access::ro>,
                           groov::field<"clksource", common::bit_value, 2, 2>,
                           groov::field<"tickint", common::bit_enable, 1, 1>,
                           groov::field<"enable", common::bit_enable, 0, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using load_tt = groov::reg<Name,
                           std::uint32_t,
                           static_cast<std::uintptr_t>(Baseaddress + Offset),
                           common::access::rw,
                           groov::field<"reserved0", std::uint8_t, 31, 24, common::access::ro>,
                           groov::field<"reload", std::uint32_t, 23, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using val_tt = groov::reg<Name,
                          std::uint32_t,
                          static_cast<std::uintptr_t>(Baseaddress + Offset),
                          common::access::rw,
                          groov::field<"reserved0", std::uint8_t, 31, 24, common::access::ro>,
                          groov::field<"current", std::uint32_t, 23, 0>>;

template <stdx::ct_string Name, std::uint32_t Baseaddress, std::uint32_t Offset>
using calib_tt = groov::reg<Name,
                            std::uint32_t,
                            static_cast<std::uintptr_t>(Baseaddress + Offset),
                            common::access::ro,
                            groov::field<"noref", common::bit_flag, 31, 31>,
                            groov::field<"skew", common::bit_flag, 30, 30>,
                            groov::field<"reserved0", std::uint8_t, 29, 24, common::access::ro>,
                            groov::field<"tenms", std::uint32_t, 23, 0>>;

template <std::uint32_t Baseaddress>
using systick_t = groov::group<"systick",
                               common::word_bus<>,
                               ctrl_tt<"ctrl", Baseaddress, 0x0>,
                               load_tt<"load", Baseaddress, 0x4>,
                               val_tt<"val", Baseaddress, 0x8>,
                               calib_tt<"calib", Baseaddress, 0xc>>;

inline constexpr std::uint32_t SYSTICK_BASE = 0xE000'E010U;

} // namespace erworks::stm32::core::systick

// NOLINTEND(*-magic-numbers)
