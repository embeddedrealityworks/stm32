// Blinks the user LED on PA5 (LD2 on Nucleo-64 boards): 0.5 s on, 0.5 s off.
#include <stm32/mcu.hpp>

#include <async/just.hpp>

#include <cstdint>

using groov::literals::operator""_f;
using groov::literals::operator""_r;
using erworks::stm32::common::bit_enable;
using erworks::stm32::common::bit_flag;
using erworks::stm32::common::gpio_f1_cnf;
using erworks::stm32::common::gpio_f1_mode;
using erworks::stm32::common::gpio_mode;

namespace {
constexpr auto family = mcu::config::mcu_family;

void write_now(auto... fields) {
  async::just(fields...) | groov::sync_write();
}

// SysTick from AHB/8 reloads every 0.5 s. Without a clock in the .ioc the part
// runs on its reset HSI.
constexpr std::uint32_t hclk_hz     = mcu::config::hclk_hz != 0
                                        ? mcu::config::hclk_hz
                                      : family == "f1" ? 800'0000
                                                       : 1600'0000;
constexpr std::uint32_t half_second = hclk_hz / 8 / 2;
static_assert(half_second - 1 <= 0xff'ffff,
              "0.5 s exceeds SysTick's 24-bit reload");

void start_timer() {
  write_now(mcu::systick("load.reload"_f = half_second - 1));
  write_now(mcu::systick("val.current"_f = 0u)); // any write clears the counter
  write_now(mcu::systick("ctrl.clksource"_f = false, // AHB/8
                         "ctrl.enable"_f    = bit_enable::ON));
}

// COUNTFLAG is set when the counter wraps and cleared by reading CTRL.
void wait_half_second() {
  auto const countflag = mcu::systick / "ctrl.countflag"_f;
  while (groov::sync_read(countflag) != bit_flag::SET) {}
}

// Generic, so only this family's branch is instantiated (the registers differ).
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
                  "blinky: add this family's RCC and GPIO setup");
  }
};
} // namespace

auto main() -> int {
  setup(mcu::rcc, mcu::gpioa);
  start_timer();
  // BSRR is write-only, so it is written whole: bit 5 sets PA5, bit 21 resets
  // it.
  while (true) {
    write_now(mcu::gpioa("bsrr.bs5"_f = bit_enable::ON));
    wait_half_second();
    write_now(mcu::gpioa("bsrr.br5"_f = bit_enable::ON));
    wait_half_second();
  }
}
