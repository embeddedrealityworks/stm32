#pragma once

#include "cm0/nvic.hpp"
#include "cm0/scb.hpp"
#include "cm0/systick.hpp"

namespace erworks::stm32::cores::cm0 {

inline constexpr auto          systick =
  core::cm0::systick::systick_t<core::cm0::systick::SYSTICK_BASE>{};
inline constexpr auto scb = core::cm0::scb::scb_t<core::cm0::scb::SCB_BASE>{};
inline constexpr auto nvic = core::cm0::nvic::nvic_t<core::cm0::nvic::NVIC_BASE>{};

} // namespace erworks::stm32::cores::cm0
