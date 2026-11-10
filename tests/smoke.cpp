// Links a firmware image for the configured part: startup, both vector tables,
// the linker script and a dotted-path Groov write.
#include <stm32/mcu.hpp>

#include <async/just.hpp>

using groov::literals::operator""_f;

auto main() -> int {
  async::just(
    mcu::systick("ctrl.enable"_f = erworks::stm32::common::bit_enable::ON)) |
    groov::sync_write();
  return 0;
}
