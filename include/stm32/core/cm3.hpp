#pragma once

#include "cm3/coredebug.hpp"
#include "cm3/dwt.hpp"
#include "cm3/itm.hpp"
#include "cm3/tpiu.hpp"
#include "cm3/mpu.hpp"
#include "cm3/nvic.hpp"
#include "cm3/scb.hpp"
#include "cm3/systick.hpp"

namespace erworks::stm32::cores::cm3 {
inline constexpr auto systick =
  core::cm3::systick::systick_t<core::cm3::systick::SYSTICK_BASE>{};
inline constexpr auto scb = core::cm3::scb::scb_t<core::cm3::scb::SCB_BASE>{};
inline constexpr auto nvic = core::cm3::nvic::nvic_t<core::cm3::nvic::NVIC_BASE>{};
inline constexpr auto mpu = core::cm3::mpu::mpu_t<core::cm3::mpu::MPU_BASE>{};
inline constexpr auto itm = core::cm3::itm::itm_t<core::cm3::itm::ITM_BASE>{};
inline constexpr auto tpiu = core::cm3::tpiu::tpiu_t<core::cm3::tpiu::TPIU_BASE>{};
inline constexpr auto dwt = core::cm3::dwt::dwt_t<core::cm3::dwt::DWT_BASE>{};
inline constexpr auto coredebug =
  core::cm3::coredebug::coredebug_t<core::cm3::coredebug::COREDEBUG_BASE>{};
} // namespace erworks::stm32::cores::cm3
