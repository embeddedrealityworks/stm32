#pragma once

#include "cm0p/systick.hpp"
#include "cm0p/nvic.hpp"
#include "cm0p/scb.hpp"
#include "cm0p/mpu.hpp"

namespace erworks::stm32::cores::cm0p {

  inline constexpr auto systick = core::cm0p::systick::systick_t<core::cm0p::systick::SYSTICK_BASE>{};
  inline constexpr auto scb = core::cm0p::scb::scb_t<core::cm0p::scb::SCB_BASE>{};
  inline constexpr auto nvic = core::cm0p::nvic::nvic_t<core::cm0p::nvic::NVIC_BASE>{};
  inline constexpr auto mpu = core::cm0p::mpu::mpu_t<core::cm0p::mpu::MPU_BASE>{};
}
