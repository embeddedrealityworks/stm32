#pragma once

#include <stm32/common/instances.hpp>

#include "cm7/coredebug.hpp"
#include "cm7/dwt.hpp"
#include "cm7/fpu.hpp"
#include "cm7/itm.hpp"
#include "cm7/mpu.hpp"
#include "cm7/nvic.hpp"
#include "cm7/scb.hpp"
#include "cm7/systick.hpp"
#include "cm7/tpiu.hpp"

namespace erworks::stm32::cores::cm7 {

inline constexpr auto systick = core_instance<"systick",
                                              core::cm7::systick::SYSTICK_BASE,
                                              core::cm7::systick::systick_t>{};
inline constexpr auto scb =
  core_instance<"scb", core::cm7::scb::SCB_BASE, core::cm7::scb::scb_t>{};
inline constexpr auto nvic =
  core_instance<"nvic", core::cm7::nvic::NVIC_BASE, core::cm7::nvic::nvic_t>{};
inline constexpr auto mpu =
  core_instance<"mpu", core::cm7::mpu::MPU_BASE, core::cm7::mpu::mpu_t>{};
inline constexpr auto fpu =
  core_instance<"fpu", core::cm7::fpu::FPU_BASE, core::cm7::fpu::fpu_t>{};
inline constexpr auto coredebug =
  core_instance<"coredebug",
                core::cm7::coredebug::COREDEBUG_BASE,
                core::cm7::coredebug::coredebug_t>{};
inline constexpr auto dwt =
  core_instance<"dwt", core::cm7::dwt::DWT_BASE, core::cm7::dwt::dwt_t>{};
inline constexpr auto itm =
  core_instance<"itm", core::cm7::itm::ITM_BASE, core::cm7::itm::itm_t>{};
inline constexpr auto tpiu =
  core_instance<"tpiu", core::cm7::tpiu::TPIU_BASE, core::cm7::tpiu::tpiu_t>{};
} // namespace erworks::stm32::cores::cm7
