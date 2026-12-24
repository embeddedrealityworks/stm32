#pragma once

/// @defgroup clock_wb0 Clock: WB0x, WL3x
/// WB0x (RM0505, RM0530: WB05/06/07/09) and WL3x (RM0511): radio SoCs with
/// their own RCC. SYSCLK = HSI64 / CLKSYSDIV (/4, 16 MHz at reset), HSE 32 MHz,
/// or 64 MHz from the PLL locked to HSE (HSIPLL); flash one wait state above
/// 32 MHz (FLASH_CTRL).
#include <stm32/clock/tree.hpp>

namespace erworks::stm32::clock {
/// @addtogroup clock_wb0
/// @{
struct wb0 {
  template <class S>
  static consteval auto hz() -> std::uint32_t {
    if constexpr (std::is_same_v<S, reset>) {
      return 16'000'000;
    } else if constexpr (is_hsi<S>) {
      constexpr unsigned div = S::div == 0 ? 4 : S::div;
      static_assert(div >= 2 and div <= 64 and (div & (div - 1)) == 0,
                    "clock: HSI64 divides by 2 to 64 (CLKSYSDIV)");
      return 64'000'000 / div;
    } else if constexpr (is_hse<S>) {
      static_assert(S::hz == 32'000'000 and not S::bypass,
                    "clock: HSE is the 32 MHz radio crystal");
      return 32'000'000;
    } else if constexpr (is_pll<S>) {
      static_assert(
        std::is_same_v<S, pll<hse<32'000'000>>>,
        "clock: the PLL takes HSE 32 MHz and no parameters (64 MHz)");
      return 64'000'000;
    } else {
      static_assert(false, "clock: SYSCLK is HSI, HSE or PLL");
    }
  }

  template <class T>
  static consteval auto check() -> bool {
    static_assert(T::ahb_div == 1 and T::apb1_div == 1 and T::apb2_div == 1 and
                    T::apb3_div == 1,
                  "clock: no bus dividers here; divide with hsi<div>");
    return true;
  }

  template <class T>
  static void apply(auto rcc, auto flash, auto) {
    using S                       = typename T::sysclk;
    // CLKSYSDIV: 64 MHz / 2^n.
    constexpr std::uint8_t sysdiv = log2_bits(64'000'000 / T::sysclk_hz, 6);
    if constexpr (T::sysclk_hz > 32'000'000) {
      set<"flash", "config">(flash, value<"wait_state">{1});
      wait_for<"flash", "config", "wait_state">(flash, 1);
    }
    if constexpr (not is_hsi<S>) {
      set<"rcc", "cr">(rcc, value<"hseon">{1});
      wait_for<"rcc", "cr", "hserdy">(rcc, 1);
      set<"rcc", "cfgr">(rcc, value<"hsesel">{1});
      wait_for<"rcc", "cfgr", "hsesel_status">(rcc, 1);
    }
    if constexpr (is_pll<S>) {
      set<"rcc", "cr">(rcc, value<"hsipllon">{1});
      wait_for<"rcc", "cr", "hsipllrdy">(rcc, 1);
    }
    set<"rcc", "cfgr">(rcc, value<"clksysdiv">{sysdiv});
    wait_for<"rcc", "cfgr", "clksysdiv_status">(rcc, sysdiv);
  }
};

/// @}
} // namespace erworks::stm32::clock
