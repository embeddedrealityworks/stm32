#pragma once

#include <stm32/common/instances.hpp>

#include "cm3/coredebug.hpp"
#include "cm3/dwt.hpp"
#include "cm3/itm.hpp"
#include "cm3/mpu.hpp"
#include "cm3/nvic.hpp"
#include "cm3/scb.hpp"
#include "cm3/systick.hpp"
#include "cm3/tpiu.hpp"

namespace erworks::stm32::cores::cm3 {
inline constexpr auto systick = core_instance<"systick",
                                              core::cm3::systick::SYSTICK_BASE,
                                              core::cm3::systick::systick_t>{};
inline constexpr auto scb =
  core_instance<"scb", core::cm3::scb::SCB_BASE, core::cm3::scb::scb_t>{};
inline constexpr auto nvic =
  core_instance<"nvic", core::cm3::nvic::NVIC_BASE, core::cm3::nvic::nvic_t>{};
inline constexpr auto mpu =
  core_instance<"mpu", core::cm3::mpu::MPU_BASE, core::cm3::mpu::mpu_t>{};
inline constexpr auto itm =
  core_instance<"itm", core::cm3::itm::ITM_BASE, core::cm3::itm::itm_t>{};
inline constexpr auto tpiu =
  core_instance<"tpiu", core::cm3::tpiu::TPIU_BASE, core::cm3::tpiu::tpiu_t>{};
inline constexpr auto dwt =
  core_instance<"dwt", core::cm3::dwt::DWT_BASE, core::cm3::dwt::dwt_t>{};
inline constexpr auto coredebug =
  core_instance<"coredebug",
                core::cm3::coredebug::COREDEBUG_BASE,
                core::cm3::coredebug::coredebug_t>{};
} // namespace erworks::stm32::cores::cm3
