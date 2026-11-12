// Blinks PA5 like blinky.cpp, but every toggle runs in an interrupt handler:
// the main loop pends IRQ 28 (TIM2 on F1 and F4; the timer itself is never
// started) through NVIC ISPR, then through SCB STIR, and TIM2_IRQHandler
// toggles the LED. A steady LED means one of the two paths does not fire.
#include <stm32/mcu.hpp>

#include <async/just.hpp>

#include <cstdint>

using groov::literals::operator""_f;
using erworks::stm32::common::bit_enable;
using erworks::stm32::common::bit_flag;
using erworks::stm32::common::gpio_f1_cnf;
using erworks::stm32::common::gpio_f1_mode;
using erworks::stm32::common::gpio_level;
using erworks::stm32::common::gpio_mode;

namespace {
constexpr auto family = mcu::config::mcu_family;

void write_now(auto... fields) {
  async::just(fields...) | groov::sync_write();
}

constexpr std::uint32_t hclk_hz     = mcu::config::hclk_hz != 0
                                        ? mcu::config::hclk_hz
                                      : family == "f1" ? 800'0000
                                                       : 1600'0000;
constexpr std::uint32_t half_second = hclk_hz / 8 / 2;
static_assert(half_second - 1 <= 0xff'ffff,
              "0.5 s exceeds SysTick's 24-bit reload");

void wait_half_second() {
  auto const countflag = mcu::systick / "ctrl.countflag"_f;
  while (groov::sync_read(countflag) != bit_flag::SET) {}
}

auto const setup = [](auto rcc, auto gpioa) {
  if constexpr (family == "f1") {
    write_now(rcc("apb2enr.iopaen"_f = bit_enable::ON));
    write_now(gpioa("crl.mode5"_f = gpio_f1_mode::OUTPUT_2MHZ,
                    "crl.cnf5"_f  = gpio_f1_cnf::PUSH_PULL));
  } else if constexpr (family == "f4") {
    write_now(rcc("ahb1enr.gpioaen"_f = bit_enable::ON));
    write_now(gpioa("moder.moder5"_f = gpio_mode::OUTPUT));
  } else {
    static_assert(family == "f1",
                  "blinky_irq: add this family's RCC and GPIO setup");
  }
};
} // namespace

extern "C" void TIM2_IRQHandler() {
  if (groov::sync_read(mcu::gpioa / "odr.odr5"_f) == gpio_level::HIGH) {
    write_now(mcu::gpioa("bsrr.br5"_f = bit_enable::ON));
  } else {
    write_now(mcu::gpioa("bsrr.bs5"_f = bit_enable::ON));
  }
}

auto main() -> int {
  setup(mcu::rcc, mcu::gpioa);
  write_now(mcu::systick("load.reload"_f = half_second - 1));
  write_now(mcu::systick("val.current"_f = 0u));
  write_now(mcu::systick("ctrl.clksource"_f = false,
                         "ctrl.enable"_f    = bit_enable::ON));

  write_now(mcu::nvic("ipr7.pri28"_f = std::uint8_t{0x80}));
  write_now(mcu::nvic("iser0.setena28"_f = groov::set));
  while (true) {
    wait_half_second();
    write_now(mcu::nvic("ispr0.setpend28"_f = groov::set));
    wait_half_second();
    write_now(mcu::scb("stir.intid"_f = std::uint16_t{28}));
  }
}
