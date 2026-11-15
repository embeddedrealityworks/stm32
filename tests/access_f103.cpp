// The access overlay on real STM32F103 registers (RM0008): a one-field write
// leaves the other flags untouched. Building this file is the test.
#define STM32_ALL_PERIPHERALS // every instance, whatever the peripherals option enables
#include "expect_bus.hpp"

#include <stm32/common/concurrency.hpp>
#include <stm32/f1/stm32f103.hpp>

#include <type_traits>

using groov::literals::operator""_f;
namespace mcu = erworks::stm32;
using expect::on;
namespace common = erworks::stm32::common;

// F1 GPIO CRL/CRH field types from the overlay (common/fieldtypes.hpp).
template <auto Path>
using field_t =
  typename groov::resolve_t<std::remove_cvref_t<decltype(mcu::gpioa)>,
                            decltype(Path)>::type_t;
static_assert(std::is_same_v<field_t<"crl.mode5"_f>, common::gpio_f1_mode>);
static_assert(std::is_same_v<field_t<"crh.cnf9"_f>, common::gpio_f1_cnf>);
static_assert(std::is_same_v<field_t<"idr.idr5"_f>, common::gpio_level>);

void access_f103_test() {
  // GPIO BSRR/BRR: write-only set/reset, no read back.
  [[maybe_unused]] auto bs =
    groov::write(on<{1u << 5, ~(1u << 5), 0}, mcu::gpioa>("bsrr.bs5"_f = true));
  [[maybe_unused]] auto br =
    groov::write(on<{1u << 5, ~(1u << 5), 0}, mcu::gpioa>("brr.br5"_f = true));
  // DMA IFCR: clear one channel flag only.
  [[maybe_unused]] auto ifcr = groov::write(
    on<{1u << 1, ~(1u << 1), 0}, mcu::dma1>("ifcr.ctcif1"_f = true));
  // EXTI PR: rc_w1, the other pending lines are written 0.
  [[maybe_unused]] auto pr =
    groov::write(on<{1u, ~1u, 0}, mcu::exti>("pr.pr0"_f = true));
  // TIM SR: rc_w0, the other flags (CCxIF, TIF, CCxOF) are written 1.
  [[maybe_unused]] auto tim =
    groov::write(on<{1u, ~1u, 0x1e5e}, mcu::tim2>("sr.uif"_f = false));
  // USART SR: rc_w0 CTS, LBD and TC written 1; read-only bits 0.
  [[maybe_unused]] auto usart = groov::write(
    on<{1u << 5, ~(1u << 5), 0x340}, mcu::usart1>("sr.rxne"_f = false));
  // I2C SR1: rc_w0 error flags written 1.
  [[maybe_unused]] auto i2c = groov::write(
    on<{1u << 10, ~(1u << 10), 0xdb00}, mcu::i2c1>("sr1.af"_f = false));
  // SPI SR: only CRCERR is writable.
  [[maybe_unused]] auto spi = groov::write(
    on<{1u << 4, ~(1u << 4), 0}, mcu::spi1>("sr.crcerr"_f = false));
  // ADC SR: rc_w0, the other flags written 1.
  [[maybe_unused]] auto adc = groov::write(
    on<{1u << 1, ~(1u << 1), 0x1d}, mcu::adc1>("sr.eoc"_f = false));
  // RCC CIR: clear bits written 0, interrupt enables read back (RMW).
  [[maybe_unused]] auto cir =
    groov::write(on<{1u << 16, ~((1u << 16) | 0x1f00u), 0}, mcu::rcc>(
      "cir.lsirdyc"_f = true));
  // USB EP0R: DTOG/STAT toggle bits written 0, CTR_RX/CTR_TX written 1,
  // EA/EP_TYPE/EP_KIND/SETUP read back (RMW).
  [[maybe_unused]] auto epr = groov::write(
    on<{1u << 14, 0xffff'b0f0u, 0x8080}, mcu::usb>("ep0r.dtog_rx"_f = true));
  // CAN TSR: clear one mailbox's RQCP; ABRQ (rs) and the others written 0.
  [[maybe_unused]] auto tsr =
    groov::write(on<{1u, ~1u, 0}, mcu::can1>("can_tsr.rqcp0"_f = true));
  // CAN TSR: rs ABRQ0 through groov::set, the rc_w1 flags written 0.
  [[maybe_unused]] auto abrq = groov::write(
    on<{1u << 7, ~(1u << 7), 0}, mcu::can1>("can_tsr.abrq0"_f = groov::set));
  // FLASH SR: rc_w1 EOP, no read back.
  [[maybe_unused]] auto flash =
    groov::write(on<{1u << 5, ~(1u << 5), 0}, mcu::flash>("sr.eop"_f = true));
}
