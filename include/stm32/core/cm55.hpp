#pragma once

#include "cm55/coredebug.hpp"
#include "cm55/dcb.hpp"
#include "cm55/dwt.hpp"
#include "cm55/fpu.hpp"
#include "cm55/itm.hpp"
#include "cm55/mpu.hpp"
#include "cm55/sau.hpp"
#include "cm55/nvic.hpp"
#include "cm55/scb.hpp"
#include "cm55/systick.hpp"

namespace erworks::stm32::cores::cm55 {
inline constexpr auto coredebug =
  core::cm55::coredebug::coredebug_t<core::cm55::coredebug::COREDEBUG_BASE>{};
inline constexpr auto dcb = core::cm55::dcb::dcb_t<core::cm55::dcb::DCB_BASE>{};
inline constexpr auto dwt = core::cm55::dwt::dwt_t<core::cm55::dwt::DWT_BASE>{};
inline constexpr auto fpu = core::cm55::fpu::fpu_t<core::cm55::fpu::FPU_BASE>{};
inline constexpr auto itm = core::cm55::itm::itm_t<core::cm55::itm::ITM_BASE>{};
inline constexpr auto mpu = core::cm55::mpu::mpu_t<core::cm55::mpu::MPU_BASE>{};
inline constexpr auto sau = core::cm55::sau::sau_t<core::cm55::sau::SAU_BASE>{};
inline constexpr auto scb = core::cm55::scb::scb_t<core::cm55::scb::SCB_BASE>{};
inline constexpr auto nvic = core::cm55::nvic::nvic_t<core::cm55::nvic::NVIC_BASE>{};
inline constexpr auto systick =
  core::cm55::systick::systick_t<core::cm55::systick::SYSTICK_BASE>{};
}
