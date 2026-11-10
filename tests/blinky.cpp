// Blinks the user LED on PA5 (LD2 on Nucleo-64 boards).
#include <stm32/mcu.hpp>

#include <async/just.hpp>

#include <cstdint>

using namespace groov::literals;
using erworks::stm32::common::bit_enable;

namespace {
constexpr auto family = mcu::config::mcu_family;

void write_now(auto... fields) { async::just(fields...) | groov::sync_write(); }

void delay() {
  for (std::uint32_t i = 0; i < 200'000; ++i) {
    asm volatile("");
  }
}

// Generic, so only this family's branch is instantiated (the registers differ).
auto const setup = [](auto rcc, auto gpioa) {
  if constexpr (family == "f1") {
    write_now(rcc("apb2enr.iopaen"_f = bit_enable::ON));
    write_now(gpioa("crl.mode5"_f = 0b10, "crl.cnf5"_f = 0b00)); // 2 MHz push-pull output
  } else if constexpr (family == "f4") {
    write_now(rcc("ahb1enr.gpioaen"_f = bit_enable::ON));
    write_now(gpioa("moder.moder5"_f = 0b01)); // general-purpose output
  } else {
    static_assert(family == "f1", "blinky: add this family's RCC and GPIO setup");
  }
};
} // namespace

auto main() -> int {
  setup(mcu::rcc, mcu::gpioa);
  // BSRR is write-only, so it is written whole: bit 5 sets PA5, bit 21 resets it.
  while (true) {
    write_now(mcu::gpioa("bsrr"_r = std::uint32_t{1} << 5));
    delay();
    write_now(mcu::gpioa("bsrr"_r = std::uint32_t{1} << 21));
    delay();
  }
}
