#pragma once

#include <stm32/common/instances.hpp>

#include "cm0p/mpu.hpp"
#include "cm0p/nvic.hpp"
#include "cm0p/scb.hpp"
#include "cm0p/systick.hpp"

namespace erworks::stm32::cores::cm0p {

inline constexpr auto systick = core_instance<"systick",
                                              core::cm0p::systick::SYSTICK_BASE,
                                              core::cm0p::systick::systick_t>{};
inline constexpr auto scb =
  core_instance<"scb", core::cm0p::scb::SCB_BASE, core::cm0p::scb::scb_t>{};
inline constexpr auto nvic = core_instance<"nvic",
                                           core::cm0p::nvic::NVIC_BASE,
                                           core::cm0p::nvic::nvic_t>{};
inline constexpr auto mpu =
  core_instance<"mpu", core::cm0p::mpu::MPU_BASE, core::cm0p::mpu::mpu_t>{};
} // namespace erworks::stm32::cores::cm0p
