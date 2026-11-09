// Links a firmware image for the configured part: startup, both vector tables,
// the linker script and a dotted-path Groov write.
#include <stm32/mcu.hpp>

#include <async/just.hpp>

#include <cstddef>

auto periph_smoke() -> std::size_t; // periph.cpp

using namespace groov::literals;

auto main() -> int {
  async::just(mcu::systick("ctrl.enable"_f = erworks::stm32::common::bit_enable::ON)) |
    groov::sync_write();
  return periph_smoke() == 0 ? 1 : 0;
}
