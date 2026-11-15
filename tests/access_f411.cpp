// The access overlay on real STM32F411 registers (RM0383): a one-field write
// leaves the other flags untouched. Building this file is the test.
#define STM32_ALL_PERIPHERALS // every instance, whatever the peripherals option enables
#include "expect_bus.hpp"

#include <stm32/common/concurrency.hpp>
#include <stm32/f4/stm32f411.hpp>

#include <type_traits>

using groov::literals::operator""_f;
namespace mcu = erworks::stm32;
using expect::on;
namespace common = erworks::stm32::common;

// GPIO field types from the overlay (common/fieldtypes.hpp).
template <auto Path>
using field_t =
  typename groov::resolve_t<std::remove_cvref_t<decltype(mcu::gpioa)>,
                            decltype(Path)>::type_t;
static_assert(std::is_same_v<field_t<"moder.moder5"_f>, common::gpio_mode>);
static_assert(std::is_same_v<field_t<"otyper.ot5"_f>, common::gpio_otype>);
static_assert(
  std::is_same_v<field_t<"ospeedr.ospeedr5"_f>, common::gpio_speed>);
static_assert(std::is_same_v<field_t<"pupdr.pupdr5"_f>, common::gpio_pull>);
static_assert(std::is_same_v<field_t<"afrl.afrl5"_f>, common::gpio_af>);
static_assert(std::is_same_v<field_t<"idr.idr5"_f>, common::gpio_level>);

void access_f411_test() {
  // GPIO BSRR: write-only reset bit, no read back.
  [[maybe_unused]] auto br = groov::write(
    on<{1u << 21, ~(1u << 21), 0}, mcu::gpioa>("bsrr.br5"_f = true));
  // DMA LIFCR: clear one stream flag only.
  [[maybe_unused]] auto lifcr = groov::write(
    on<{1u << 5, ~(1u << 5), 0}, mcu::dma2>("lifcr.ctcif0"_f = true));
  // EXTI PR: rc_w1, the other pending lines are written 0.
  [[maybe_unused]] auto pr =
    groov::write(on<{1u, ~1u, 0}, mcu::exti>("pr.pr0"_f = true));
  // TIM SR: rc_w0, the other flags written 1.
  [[maybe_unused]] auto tim = groov::write(
    on<{1u << 1, ~(1u << 1), 0x1e5d}, mcu::tim2>("sr.cc1if"_f = false));
  // USART SR: rc_w0 CTS, LBD and RXNE written 1; read-only bits 0.
  [[maybe_unused]] auto usart = groov::write(
    on<{1u << 6, ~(1u << 6), 0x320}, mcu::usart2>("sr.tc"_f = false));
  // I2C SR1: rc_w0 error flags written 1.
  [[maybe_unused]] auto i2c = groov::write(
    on<{1u << 8, ~(1u << 8), 0xde00}, mcu::i2c1>("sr1.berr"_f = false));
  // ADC SR: rc_w0, the other flags written 1.
  [[maybe_unused]] auto adc = groov::write(
    on<{1u << 5, ~(1u << 5), 0x1f}, mcu::adc1>("sr.ovr"_f = false));
  // RCC CIR: clear bits written 0, interrupt enables read back (RMW).
  [[maybe_unused]] auto cir =
    groov::write(on<{1u << 20, ~((1u << 20) | 0x3f00u), 0}, mcu::rcc>(
      "cir.pllrdyc"_f = true));
  // FLASH SR: rc_w1 EOP, no read back.
  [[maybe_unused]] auto flash =
    groov::write(on<{1u, ~1u, 0}, mcu::flash>("sr.eop"_f = true));
  // OTG HPRT: PENA and the change flags written 0 (writing 1 would disable
  // the port or clear them); PTCTL, PRST, PSUSP, PRES read back (RMW).
  [[maybe_unused]] auto hprt = groov::write(
    on<{1u << 12, 0xfffe'0e3fu, 0}, mcu::otg_fs_host>("fs_hprt.ppwr"_f = true));
}
