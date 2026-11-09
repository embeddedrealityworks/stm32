// Per-peripheral headers work without <stm32/mcu.hpp>, and their instances link
// next to a file that includes it (smoke.cpp).
#include <stm32/mcu/core.hpp>
#include <stm32/mcu/rcc.hpp>

#include <async/just.hpp>

#include <cstddef>

using namespace groov::literals;

auto periph_smoke() -> std::size_t {
  async::just(mcu::systick("ctrl.enable"_f = erworks::stm32::common::bit_enable::OFF)) |
    groov::sync_write();
  return mcu::rcc.name.size(); // every part has an RCC; its fields differ
}
