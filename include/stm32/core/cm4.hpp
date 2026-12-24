#pragma once

#include <stm32/common/instances.hpp>

#include "cm4/coredebug.hpp"
#include "cm4/dwt.hpp"
#include "cm4/fpu.hpp"
#include "cm4/itm.hpp"
#include "cm4/mpu.hpp"
#include "cm4/nvic.hpp"
#include "cm4/scb.hpp"
#include "cm4/systick.hpp"
#include "cm4/tpiu.hpp"

namespace erworks::stm32::cores::cm4 {
inline constexpr auto systick = core_instance<"systick",
                                              core::cm4::systick::SYSTICK_BASE,
                                              core::cm4::systick::systick_t>{};
inline constexpr auto scb =
  core_instance<"scb", core::cm4::scb::SCB_BASE, core::cm4::scb::scb_t>{};
inline constexpr auto nvic =
  core_instance<"nvic", core::cm4::nvic::NVIC_BASE, core::cm4::nvic::nvic_t>{};
inline constexpr auto mpu =
  core_instance<"mpu", core::cm4::mpu::MPU_BASE, core::cm4::mpu::mpu_t>{};
inline constexpr auto fpu =
  core_instance<"fpu", core::cm4::fpu::FPU_BASE, core::cm4::fpu::fpu_t>{};
inline constexpr auto coredebug =
  core_instance<"coredebug",
                core::cm4::coredebug::COREDEBUG_BASE,
                core::cm4::coredebug::coredebug_t>{};
inline constexpr auto dwt =
  core_instance<"dwt", core::cm4::dwt::DWT_BASE, core::cm4::dwt::dwt_t>{};
inline constexpr auto itm =
  core_instance<"itm", core::cm4::itm::ITM_BASE, core::cm4::itm::itm_t>{};
inline constexpr auto tpiu =
  core_instance<"tpiu", core::cm4::tpiu::TPIU_BASE, core::cm4::tpiu::tpiu_t>{};

} // namespace erworks::stm32::cores::cm4
