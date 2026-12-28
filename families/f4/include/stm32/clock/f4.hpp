#pragma once
// F4 (RM0090, RM0368, RM0383, RM0390, RM0401, RM0402, RM0430, RM0386).
#include <stm32/clock/kernel.hpp>
#include <stm32/clock/pllcfgr.hpp>

#include <string_view>

namespace erworks::stm32::clock {
consteval auto f4_limits(std::string_view line) -> pllcfgr_limits {
  auto const in = [&](auto... ls) { return ((line == ls) or ...); };
  if (in("f401")) {
    return {.sysclk_max  = 84'000'000,
            .apb1_max    = 42'000'000,
            .apb2_max    = 84'000'000,
            .vco_out_min = 192'000'000,
            .n_min       = 192};
  }
  if (in("f410", "f411", "f412", "f413", "f423")) {
    return {.sysclk_max = 100'000'000,
            .apb1_max   = 50'000'000,
            .apb2_max   = 100'000'000,
            .has_r      = not in("f411"),
            .power      = f4_power::scale1_84,
            .plli2s_m   = in("f411")};
  }
  if (in("f405", "f407", "f415", "f417")) {
    return {.sysclk_max = 168'000'000,
            .apb1_max   = 42'000'000,
            .apb2_max   = 84'000'000};
  }
  // F427, F429, F437, F439, F446, F469, F479
  return {.sysclk_max = 180'000'000,
          .apb1_max   = 45'000'000,
          .apb2_max   = 90'000'000,
          .has_r      = in("f446", "f469", "f479"),
          .power      = f4_power::overdrive};
}

template <stdx::ct_string Line>
struct f4 : pllcfgr<f4_limits(static_cast<std::string_view>(Line))> {
  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    // CK48MSEL's other source: PLLI2S Q on F412, F413, F423, else PLLSAI P.
    constexpr auto l    = static_cast<std::string_view>(Line);
    constexpr auto ck48 = l == "f412" or l == "f413" or l == "f423" ? source::pll2_q : source::pll3_p;
    return std::array{
      kernel_mux{"fmpi2c", "dckcfgr2", "fmpi2c1sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"fmpi2c", "dckcfgr2", "i2cfmp1sel", {source::pclk1, source::sysclk, source::hsi}},
      kernel_mux{"i2s1 i2s2 i2s5", "dckcfgr", "i2ssrc", {source::pll1_r, source::pin}}, // F410; and the PLL's own source
      kernel_mux{"lptim lptim1", "dckcfgr2", "lptim1sel", {source::pclk1, source::hsi, source::lsi, source::lse}},
      kernel_mux{"usb rng sdio", "dckcfgr2", "ck48msel", {source::pll1_q, ck48}, needs::mhz48},
      kernel_mux{"usb rng sdio", "dckcfgr", "msel", {source::pll1_q, ck48}, needs::mhz48}, // F469's CK48MSEL
      kernel_mux{"sai1", "dckcfgr", "sai1asrc", {source::pll3_q, source::pll2_q, source::pin}, needs::setting}, // block A
      kernel_mux{"sai1", "dckcfgr", "sai1src", {source::pll3_q, source::pll2_q, source::pll1_r, source::pin}, needs::setting},
      kernel_mux{"sai2", "dckcfgr", "sai2src", {source::pll3_q, source::pll2_q, source::pll1_r}, needs::setting},
    };
  }
};
} // namespace erworks::stm32::clock
