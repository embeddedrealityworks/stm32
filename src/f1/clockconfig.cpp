// F1 clock tree from the .ioc; helpers in src/clockconfig.hpp.
#include "../clockconfig.hpp"

namespace erworks::stm32 {
namespace clock_setup {
  void configure(auto rcc, auto flash) {
    static_assert(sw != unknown, "unsupported system clock source in the .ioc");
    // Wait states before the clock goes up: 24 MHz per state.
    write_now(flash("acr.latency"_f =
                      static_cast<std::uint8_t>((hclk_hz - 1) / 2400'0000)));
    if constexpr (use_hse) {
      start_hse(rcc);
    }
    if constexpr (use_pll) {
      constexpr unsigned mul =
        num(config::pll_mul) != 0 ? num(config::pll_mul) : 2;
      static_assert(mul >= 2 and mul <= 16, "F1 PLL multiplier is 2 to 16");
      write_now(rcc("cfgr.pllsrc"_f   = pll_from_hse, // else HSI/2
                    "cfgr.pllxtpre"_f = num(config::hse_prediv) == 2,
                    "cfgr.pllmul"_f   = static_cast<std::uint8_t>(mul - 2)));
      start_pll(rcc);
    }
    write_now(rcc("cfgr.hpre"_f  = hpre_bits(num(config::ahb_div)),
                  "cfgr.ppre1"_f = ppre_bits(num(config::apb1_div)),
                  "cfgr.ppre2"_f = ppre_bits(num(config::apb2_div))));
    write_now(rcc("cfgr.sw"_f = sw));
    while (groov::sync_read(rcc / "cfgr.sws"_f) != sw) {}
  }
} // namespace clock_setup

void clockconfig() {
  if constexpr (clock_setup::from_ioc) {
    clock_setup::configure(mcu::rcc, mcu::flash);
  }
}
} // namespace erworks::stm32
