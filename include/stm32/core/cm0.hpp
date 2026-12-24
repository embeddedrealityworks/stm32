#pragma once

#include <stm32/common/instances.hpp>

#include "cm0/nvic.hpp"
#include "cm0/scb.hpp"
#include "cm0/systick.hpp"

namespace erworks::stm32::cores::cm0 {

inline constexpr auto systick = core_instance<"systick",
                                              core::cm0::systick::SYSTICK_BASE,
                                              core::cm0::systick::systick_t>{};
inline constexpr auto scb =
  core_instance<"scb", core::cm0::scb::SCB_BASE, core::cm0::scb::scb_t>{};
inline constexpr auto nvic =
  core_instance<"nvic", core::cm0::nvic::NVIC_BASE, core::cm0::nvic::nvic_t>{};

} // namespace erworks::stm32::cores::cm0
