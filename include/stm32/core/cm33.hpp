#pragma once

#include <stm32/common/instances.hpp>

#include "cm33/coredebug.hpp"
#include "cm33/dcb.hpp"
#include "cm33/dwt.hpp"
#include "cm33/fpu.hpp"
#include "cm33/itm.hpp"
#include "cm33/mpu.hpp"
#include "cm33/nvic.hpp"
#include "cm33/sau.hpp"
#include "cm33/scb.hpp"
#include "cm33/systick.hpp"

namespace erworks::stm32::cores::cm33 {
inline constexpr auto coredebug =
  core_instance<"coredebug",
                core::cm33::coredebug::COREDEBUG_BASE,
                core::cm33::coredebug::coredebug_t>{};
inline constexpr auto dcb =
  core_instance<"dcb", core::cm33::dcb::DCB_BASE, core::cm33::dcb::dcb_t>{};
inline constexpr auto dwt =
  core_instance<"dwt", core::cm33::dwt::DWT_BASE, core::cm33::dwt::dwt_t>{};
inline constexpr auto fpu =
  core_instance<"fpu", core::cm33::fpu::FPU_BASE, core::cm33::fpu::fpu_t>{};
inline constexpr auto itm =
  core_instance<"itm", core::cm33::itm::ITM_BASE, core::cm33::itm::itm_t>{};
inline constexpr auto mpu =
  core_instance<"mpu", core::cm33::mpu::MPU_BASE, core::cm33::mpu::mpu_t>{};
inline constexpr auto sau =
  core_instance<"sau", core::cm33::sau::SAU_BASE, core::cm33::sau::sau_t>{};
inline constexpr auto scb =
  core_instance<"scb", core::cm33::scb::SCB_BASE, core::cm33::scb::scb_t>{};
inline constexpr auto nvic    = core_instance<"nvic",
                                              core::cm33::nvic::NVIC_BASE,
                                              core::cm33::nvic::nvic_t>{};
inline constexpr auto systick = core_instance<"systick",
                                              core::cm33::systick::SYSTICK_BASE,
                                              core::cm33::systick::systick_t>{};
} // namespace erworks::stm32::cores::cm33
