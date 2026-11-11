// F4 clock tree from the .ioc; helpers in src/clockconfig.hpp.
#include "../clockconfig.hpp"

namespace erworks::stm32 {
namespace clock_setup {
  // A template so the can_resolve branches below stay uninstantiated.
  void configure(auto rcc, auto flash) {
    static_assert(sw != unknown, "unsupported system clock source in the .ioc");
    // shortcut: PWR VOS and over-drive are left at reset, which covers
    // F401/F411 up to 84 MHz and F405/F407 up to 168 MHz; set them before
    // faster clocks. Wait states for 2.7 to 3.6 V: 30 MHz per state. ACR has
    // write-only cache-reset bits, so it is written whole: latency, then
    // prefetch, instruction and data cache on.
    write_now(
      flash("acr"_r = std::uint32_t{(hclk_hz - 1) / 3000'0000} | 0b111u << 8));
    if constexpr (use_hse) {
      start_hse(rcc);
    }
    if constexpr (use_pll) {
      // PLLCFGR fields are single bits in the SVD, so the register is written
      // whole.
      constexpr std::uint32_t
        m = num(config::pll_m) != 0 ? num(config::pll_m) : 16,
        n = num(config::pll_n) != 0 ? num(config::pll_n) : 192,
        p = num(config::pll_p) != 0 ? num(config::pll_p) : 2,
        q = num(config::pll_q) != 0 ? num(config::pll_q) : 4,
        // PLLR (F412, F413, F446...; reserved elsewhere): reset 2
        r = num(config::pll_r) != 0 ? num(config::pll_r) : 2;
      static_assert(m >= 2 and m <= 63 and n >= 50 and n <= 432 and
                      p % 2 == 0 and p <= 8 and q >= 2 and q <= 15 and
                      r >= 2 and r <= 7,
                    "F4 PLL setting out of range");
      write_now(rcc("pllcfgr"_r = m | n << 6 | (p / 2 - 1) << 16 |
                                  std::uint32_t{pll_from_hse} << 22 | q << 24 |
                                  r << 28));
      start_pll(rcc);
    }
    write_now(rcc("cfgr.hpre"_f  = hpre_bits(num(config::ahb_div)),
                  "cfgr.ppre1"_f = ppre_bits(num(config::apb1_div)),
                  "cfgr.ppre2"_f = ppre_bits(num(config::apb2_div))));
    // Most F4 SVDs split SW/SWS into bits; F412, F469 and F479 do not.
    if constexpr (groov::can_resolve<decltype(rcc), decltype("cfgr.sw"_f)>) {
      write_now(rcc("cfgr.sw"_f = sw));
      while (groov::sync_read(rcc / "cfgr.sws"_f) != sw) {}
    } else {
      write_now(
        rcc("cfgr.sw0"_f = (sw & 1) != 0, "cfgr.sw1"_f = (sw & 2) != 0));
      using common::bit_flag;
      while (groov::sync_read(rcc / "cfgr.sws0"_f) !=
               static_cast<bit_flag>((sw & 1) != 0) or
             groov::sync_read(rcc / "cfgr.sws1"_f) !=
               static_cast<bit_flag>((sw & 2) != 0)) {}
    }
  }
} // namespace clock_setup

void clockconfig() {
  if constexpr (clock_setup::from_ioc) {
    clock_setup::configure(mcu::rcc, mcu::flash);
  }
}
} // namespace erworks::stm32
