#pragma once
// H5 (RM0481, RM0492): SYSCLK up to 250 MHz from HSI 64 MHz / 2 at reset, in
// VOS3 (100 MHz) until raised; SYSCLK from PLL1P (wide VCO, 192-836 MHz).
#include <stm32/clock/kernel.hpp>
#include <stm32/clock/pll1.hpp>

namespace erworks::stm32::clock {
template <stdx::ct_string Line>
struct h5 : pll1<pll1_limits{
              .kind        = pll1_kind::h5,
              .reset_hz    = 32'000'000,
              .hsi_hz      = 64'000'000,
              .sysclk_max  = 250'000'000,
              .hse_min     = 4'000'000,
              .hse_max     = 50'000'000,
              .m_max       = 63,
              .vco_out_min = 192'000'000,
              .vco_out_max = 836'000'000,
              .vos_max     = {100'000'000, 150'000'000, 200'000'000, 250'000'000},
              .vos_bits    = {0b00, 0b01, 0b10, 0b11},
              .flash       = {{{20'000'000, 40'000'000, 60'000'000, 80'000'000,
                                100'000'000},
                               {30'000'000, 60'000'000, 90'000'000, 120'000'000,
                                150'000'000},
                               {34'000'000, 68'000'000, 102'000'000, 136'000'000,
                                170'000'000, 200'000'000},
                               {42'000'000, 84'000'000, 126'000'000, 168'000'000,
                                210'000'000, 250'000'000}}},
              .reset_vos   = 0,
              .sw_hsi      = 0,
              .sw_hse      = 2,
              .sw_pll      = 3,
              .src_hsi     = 1}> {
  /// The kernel clock selectors, see <stm32/clock/kernel.hpp>.
  static consteval auto kernels() {
    // H503: no PLL3, PLL2 in its place.
    constexpr bool small = static_cast<std::string_view>(Line) == "h503";
    return std::array{
      kernel_mux{"usart1", "ccipr1", "usart1sel", {source::pclk2, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"usart2", "ccipr1", "usart2sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"usart3", "ccipr1", "usart3sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"uart4", "ccipr1", "uart4sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"uart5", "ccipr1", "uart5sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"usart6", "ccipr1", "usart6sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"uart7", "ccipr1", "uart7sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"uart8", "ccipr1", "uart8sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"uart9", "ccipr1", "uart9sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"usart10", "ccipr1", "usart10sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"usart11", "ccipr2", "usart11sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"uart12 usart12", "ccipr2", "uart12sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"uart12 usart12", "ccipr2", "usart12sel", {source::pclk1, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"lpuart1", "ccipr3", "lpuart1sel", {source::pclk3, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::lse}},
      kernel_mux{"spi1", "ccipr3", "spi1sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}},
      kernel_mux{"spi2", "ccipr3", "spi2sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}},
      kernel_mux{"spi3", "ccipr3", "spi3sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}},
      kernel_mux{"spi4", "ccipr3", "spi4sel", {source::pclk2, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::hse}},
      kernel_mux{"spi5", "ccipr3", "spi5sel", {source::pclk3, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::hse}},
      kernel_mux{"spi6", "ccipr3", "spi6sel", {source::pclk2, source::pll2_q, source::pll3_q, source::hsi, source::csi, source::hse}},
      kernel_mux{"i2c1", "ccipr4", "i2c1sel", {source::pclk1, small ? source::pll2_r : source::pll3_r, source::hsi, source::csi}},
      kernel_mux{"i2c2", "ccipr4", "i2c2sel", {source::pclk1, small ? source::pll2_r : source::pll3_r, source::hsi, source::csi}},
      kernel_mux{"i2c3", "ccipr4", "i2c3sel", {source::pclk3, small ? source::pll2_r : source::pll3_r, source::hsi, source::csi}},
      kernel_mux{"i2c4", "ccipr4", "i2c4sel", {source::pclk3, small ? source::pll2_r : source::pll3_r, source::hsi, source::csi}},
      kernel_mux{"i3c i3c1", "ccipr4", "i3c1sel", {source::pclk1, small ? source::pll2_r : source::pll3_r, source::hsi, source::none}},
      kernel_mux{"i3c2", "ccipr4", "i3c2sel", {source::pclk3, small ? source::pll2_r : source::pll3_r, source::hsi, source::none}},
      kernel_mux{"lptim1", "ccipr2", "lptim1sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim2", "ccipr2", "lptim2sel", {source::pclk1, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim3", "ccipr2", "lptim3sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim4", "ccipr2", "lptim4sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim5", "ccipr2", "lptim5sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"lptim6", "ccipr2", "lptim6sel", {source::pclk3, source::pll2_p, source::pll3_r, source::lse, source::lsi, source::per}},
      kernel_mux{"fdcan", "ccipr5", "fdcansel", {source::hse, source::pll1_q, source::pll2_q}},
      kernel_mux{"fdcan", "ccipr5", "fdcan12sel", {source::hse, source::pll1_q, source::pll2_q}},
      kernel_mux{"fdcan", "ccipr5", "fdcan1sel", {source::hse, source::pll1_q, source::pll2_q}},
      kernel_mux{"usb", "ccipr4", "usbsel", {source::none, source::pll1_q, small ? source::pll2_q : source::pll3_q, source::hsi48}, needs::mhz48, source::hsi48},
      kernel_mux{"usb", "ccipr4", "usbfssel", {source::none, source::pll1_q, small ? source::pll2_q : source::pll3_q, source::hsi48}, needs::mhz48, source::hsi48},
      kernel_mux{"usb", "ccipr4", "otgfssel", {source::hsi48, source::pll1_q, source::pll3_q}, needs::mhz48},
      kernel_mux{"rng", "ccipr5", "rngsel", {source::hsi48, source::pll1_q, source::lse, source::lsi}, needs::up_to_48},
      kernel_mux{"sdmmc sdmmc1", "ccipr4", "sdmmc1sel", {source::pll1_q, source::pll2_r}},
      kernel_mux{"sdmmc2", "ccipr4", "sdmmc2sel", {source::pll1_q, source::pll2_r}},
      kernel_mux{"sai1", "ccipr5", "sai1sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}, needs::setting},
      kernel_mux{"sai2", "ccipr5", "sai2sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}, needs::setting},
      kernel_mux{"mdf", "ccipr5", "mdf1sel", {source::pll1_q, source::pll2_p, source::pll3_p, source::pin, source::per}},
      kernel_mux{"octospi octospi1", "ccipr4", "octospi1sel", {source::hclk, source::pll1_q, source::pll2_r, source::per}},
      kernel_mux{"octospi2", "ccipr5", "octospi2sel", {source::hclk, source::pll1_q, source::pll2_r, source::per}},
    };
  }
};
} // namespace erworks::stm32::clock
