// Shared helpers for src/<family>/clockconfig.cpp, which sets the clock tree
// from the .ioc (<stm32/config.hpp>). _reset calls clockconfig() before
// constructors and main().
#pragma once

#include <stm32/mcu.hpp>

#include <async/just.hpp>

#include <cstdint>
#include <string_view>

using groov::literals::operator""_f;
using groov::literals::operator""_r;

namespace erworks::stm32 {
void clockconfig();

// Settings from <stm32/config.hpp>; '' or 0 there means "this family's default"
// (CubeMX leaves defaults out of the .ioc, include/stm32/meson.build fills them
// in).
namespace clock_setup {
  void invalid_clock_setting(); // not constexpr: calling it in a consteval is a
                                // compile error

  consteval auto suffix(std::string_view s) -> unsigned { // RCC_PLL_MUL16 -> 16
    unsigned value = 0, scale = 1;
    for (; not s.empty() and s.back() >= '0' and s.back() <= '9';
         s.remove_suffix(1)) {
      value += static_cast<unsigned>(s.back() - '0') * scale;
      scale *= 10;
    }
    return value;
  }

  // Clock values differ in type by family (PLLM is 8u on F4, "RCC_PLLM_DIV4" on
  // G4; L4's hclk_hz is "47333333.333333336"), so numbers go through num().
  consteval auto num(unsigned value) -> unsigned {
    return value;
  }

  consteval auto num(std::string_view text) -> unsigned { // trailing digits
    return suffix(text.substr(0, text.find('.')));
  }

  constexpr std::uint8_t unknown = 0xff;

  consteval auto sw_bits(std::string_view source) -> std::uint8_t {
    if (source.empty() or source.ends_with("HSI")) {
      return 0;
    }
    if (source.ends_with("HSE")) {
      return 1;
    }
    if (source.ends_with("PLLCLK")) {
      return 2;
    }
    return unknown; // e.g. HSI48 or MSI: the family file adds its own
  }

  consteval auto hpre_bits(unsigned div) -> std::uint8_t { // RCC_SYSCLK_DIVn
    switch (div == 0 ? 1 : div) {
    case 1:
      return 0b0000;
    case 2:
      return 0b1000;
    case 4:
      return 0b1001;
    case 8:
      return 0b1010;
    case 16:
      return 0b1011;
    case 64:
      return 0b1100;
    case 128:
      return 0b1101;
    case 256:
      return 0b1110;
    case 512:
      return 0b1111;
    default:
      invalid_clock_setting();
      return 0;
    }
  }

  consteval auto ppre_bits(unsigned div) -> std::uint8_t { // RCC_HCLK_DIVn
    switch (div == 0 ? 1 : div) {
    case 1:
      return 0b000;
    case 2:
      return 0b100;
    case 4:
      return 0b101;
    case 8:
      return 0b110;
    case 16:
      return 0b111;
    default:
      invalid_clock_setting();
      return 0;
    }
  }

  constexpr unsigned hclk_hz = num(config::hclk_hz);
  constexpr bool     from_ioc =
    hclk_hz != 0; // else no clock in the .ioc: keep reset
  constexpr auto sw      = sw_bits(config::sysclk_source);
  constexpr bool use_pll = sw == 2;
  constexpr bool pll_from_hse =
    config::pll_source.find("HSE") != std::string_view::npos;
  constexpr bool use_hse = sw == 1 or (use_pll and pll_from_hse);

  void write_now(auto... specs) {
    async::just(specs...) | groov::sync_write();
  }

  void start_hse(auto rcc) {
    // HSEBYP is writable only while HSE is off.
    write_now(rcc("cr.hsebyp"_f = config::hse_mode == "bypass"));
    write_now(rcc("cr.hseon"_f = true));
    while (groov::sync_read(rcc / "cr.hserdy"_f) != common::bit_ready::READY) {}
  }

  void start_pll(auto rcc) {
    write_now(rcc("cr.pllon"_f = true));
    while (groov::sync_read(rcc / "cr.pllrdy"_f) != common::bit_ready::READY) {}
  }
} // namespace clock_setup
} // namespace erworks::stm32
