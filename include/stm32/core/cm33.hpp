#pragma once

#include "cm33/coredebug.hpp"
#include "cm33/dcb.hpp"
#include "cm33/dwt.hpp"
#include "cm33/fpu.hpp"
#include "cm33/itm.hpp"
#include "cm33/mpu.hpp"
#include "cm33/sau.hpp"
#include "cm33/nvic.hpp"
#include "cm33/scb.hpp"
#include "cm33/systick.hpp"

namespace erworks::stm32::cores::cm33 {
inline constexpr auto coredebug =
  core::cm33::coredebug::coredebug_t<core::cm33::coredebug::COREDEBUG_BASE>{};
inline constexpr auto dcb = core::cm33::dcb::dcb_t<core::cm33::dcb::DCB_BASE>{};
inline constexpr auto dwt = core::cm33::dwt::dwt_t<core::cm33::dwt::DWT_BASE>{};
inline constexpr auto fpu = core::cm33::fpu::fpu_t<core::cm33::fpu::FPU_BASE>{};
inline constexpr auto itm = core::cm33::itm::itm_t<core::cm33::itm::ITM_BASE>{};
inline constexpr auto mpu = core::cm33::mpu::mpu_t<core::cm33::mpu::MPU_BASE>{};
inline constexpr auto sau = core::cm33::sau::sau_t<core::cm33::sau::SAU_BASE>{};
inline constexpr auto scb = core::cm33::scb::scb_t<core::cm33::scb::SCB_BASE>{};
inline constexpr auto nvic = core::cm33::nvic::nvic_t<core::cm33::nvic::NVIC_BASE>{};
inline constexpr auto systick =
  core::cm33::systick::systick_t<core::cm33::systick::SYSTICK_BASE>{};
} // namespace erworks::stm32::cores::cm33
