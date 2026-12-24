#pragma once

#include <stm32/common/instances.hpp>

#include "cm55/coredebug.hpp"
#include "cm55/dcb.hpp"
#include "cm55/dwt.hpp"
#include "cm55/fpu.hpp"
#include "cm55/itm.hpp"
#include "cm55/mpu.hpp"
#include "cm55/nvic.hpp"
#include "cm55/sau.hpp"
#include "cm55/scb.hpp"
#include "cm55/systick.hpp"

namespace erworks::stm32::cores::cm55 {
inline constexpr auto coredebug =
  core_instance<"coredebug",
                core::cm55::coredebug::COREDEBUG_BASE,
                core::cm55::coredebug::coredebug_t>{};
inline constexpr auto dcb =
  core_instance<"dcb", core::cm55::dcb::DCB_BASE, core::cm55::dcb::dcb_t>{};
inline constexpr auto dwt =
  core_instance<"dwt", core::cm55::dwt::DWT_BASE, core::cm55::dwt::dwt_t>{};
inline constexpr auto fpu =
  core_instance<"fpu", core::cm55::fpu::FPU_BASE, core::cm55::fpu::fpu_t>{};
inline constexpr auto itm =
  core_instance<"itm", core::cm55::itm::ITM_BASE, core::cm55::itm::itm_t>{};
inline constexpr auto mpu =
  core_instance<"mpu", core::cm55::mpu::MPU_BASE, core::cm55::mpu::mpu_t>{};
inline constexpr auto sau =
  core_instance<"sau", core::cm55::sau::SAU_BASE, core::cm55::sau::sau_t>{};
inline constexpr auto scb =
  core_instance<"scb", core::cm55::scb::SCB_BASE, core::cm55::scb::scb_t>{};
inline constexpr auto nvic    = core_instance<"nvic",
                                              core::cm55::nvic::NVIC_BASE,
                                              core::cm55::nvic::nvic_t>{};
inline constexpr auto systick = core_instance<"systick",
                                              core::cm55::systick::SYSTICK_BASE,
                                              core::cm55::systick::systick_t>{};
} // namespace erworks::stm32::cores::cm55
