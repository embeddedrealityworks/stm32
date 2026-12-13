#pragma once

#include "cm7/systick.hpp"
#include "cm7/nvic.hpp"
#include "cm7/scb.hpp"
#include "cm7/mpu.hpp"
#include "cm7/fpu.hpp"
#include "cm7/coredebug.hpp"
#include "cm7/dwt.hpp"
#include "cm7/itm.hpp"
#include "cm7/tpiu.hpp"

namespace erworks::stm32::cores::cm7 {

  inline constexpr auto systick = core::cm7::systick::systick_t<core::cm7::systick::SYSTICK_BASE>{};
  inline constexpr auto scb = core::cm7::scb::scb_t<core::cm7::scb::SCB_BASE>{};
  inline constexpr auto nvic = core::cm7::nvic::nvic_t<core::cm7::nvic::NVIC_BASE>{};
  inline constexpr auto mpu = core::cm7::mpu::mpu_t<core::cm7::mpu::MPU_BASE>{};
  inline constexpr auto fpu = core::cm7::fpu::fpu_t<core::cm7::fpu::FPU_BASE>{};
  inline constexpr auto coredebug = core::cm7::coredebug::coredebug_t<core::cm7::coredebug::COREDEBUG_BASE>{};
  inline constexpr auto dwt = core::cm7::dwt::dwt_t<core::cm7::dwt::DWT_BASE>{};
  inline constexpr auto itm = core::cm7::itm::itm_t<core::cm7::itm::ITM_BASE>{};
  inline constexpr auto tpiu = core::cm7::tpiu::tpiu_t<core::cm7::tpiu::TPIU_BASE>{};
}
