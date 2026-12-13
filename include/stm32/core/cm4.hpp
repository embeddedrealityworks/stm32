#pragma once

#include "cm4/systick.hpp"
#include "cm4/nvic.hpp"
#include "cm4/scb.hpp"
#include "cm4/mpu.hpp"
#include "cm4/fpu.hpp"
#include "cm4/coredebug.hpp"
#include "cm4/dwt.hpp"
#include "cm4/itm.hpp"
#include "cm4/tpiu.hpp"

namespace erworks::stm32::cores::cm4 {
  inline constexpr auto systick = core::cm4::systick::systick_t<core::cm4::systick::SYSTICK_BASE>{};
  inline constexpr auto scb = core::cm4::scb::scb_t<core::cm4::scb::SCB_BASE>{};
  inline constexpr auto nvic = core::cm4::nvic::nvic_t<core::cm4::nvic::NVIC_BASE>{};
  inline constexpr auto mpu = core::cm4::mpu::mpu_t<core::cm4::mpu::MPU_BASE>{};
  inline constexpr auto fpu = core::cm4::fpu::fpu_t<core::cm4::fpu::FPU_BASE>{};
  inline constexpr auto coredebug = core::cm4::coredebug::coredebug_t<core::cm4::coredebug::COREDEBUG_BASE>{};
  inline constexpr auto dwt = core::cm4::dwt::dwt_t<core::cm4::dwt::DWT_BASE>{};
  inline constexpr auto itm = core::cm4::itm::itm_t<core::cm4::itm::ITM_BASE>{};
  inline constexpr auto tpiu = core::cm4::tpiu::tpiu_t<core::cm4::tpiu::TPIU_BASE>{};

}
