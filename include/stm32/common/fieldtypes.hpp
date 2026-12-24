#pragma once

/// @defgroup fieldtypes Field types
/// Multi-value field types, assigned to fields by scripts/access-overlay.toml
/// ("type"). The SVDs name enumerated values only by number (B_0x0), so these
/// are written from the reference manuals.
#include <cstdint>

namespace erworks::stm32::common {
/// @addtogroup fieldtypes
/// @{

// NOLINTBEGIN(*-identifier-naming)

/// GPIO MODER.
enum class gpio_mode : std::uint8_t {
  INPUT     = 0,
  OUTPUT    = 1,
  ALTERNATE = 2,
  ANALOG    = 3,
};

/// GPIO OTYPER.
enum class gpio_otype : bool {
  PUSH_PULL  = false,
  OPEN_DRAIN = true,
};

/// GPIO OSPEEDR. The meaning of each step differs per family (L1: 400 kHz to
/// 40 MHz); the names follow the HAL's GPIO_SPEED_FREQ_*.
enum class gpio_speed : std::uint8_t {
  LOW       = 0,
  MEDIUM    = 1,
  HIGH      = 2,
  VERY_HIGH = 3,
};

/// GPIO OSPEEDR on F0 and F3: 0bx0 is low, 0b11 high.
enum class gpio_speed_f0 : std::uint8_t {
  LOW    = 0,
  MEDIUM = 1,
  HIGH   = 3,
};

/// GPIO PUPDR.
enum class gpio_pull : std::uint8_t {
  NONE = 0,
  UP   = 1,
  DOWN = 2,
};

/// GPIO AFRL/AFRH alternate function; which peripheral each one is depends on
/// the pin (datasheet).
enum class gpio_af : std::uint8_t {
  AF0,
  AF1,
  AF2,
  AF3,
  AF4,
  AF5,
  AF6,
  AF7,
  AF8,
  AF9,
  AF10,
  AF11,
  AF12,
  AF13,
  AF14,
  AF15,
};

/// GPIO IDR/ODR pin level.
enum class gpio_level : bool {
  LOW  = false,
  HIGH = true,
};

/// F1 GPIO CRL/CRH MODE: input, or output with its maximum speed.
enum class gpio_f1_mode : std::uint8_t {
  INPUT        = 0,
  OUTPUT_10MHZ = 1,
  OUTPUT_2MHZ  = 2,
  OUTPUT_50MHZ = 3,
};

/// F1 GPIO CRL/CRH CNF: the first three for input MODE, the last four for
/// output.
enum class gpio_f1_cnf : std::uint8_t {
  ANALOG        = 0,
  FLOATING      = 1,
  PULL          = 2, ///< pull-up or pull-down, chosen by ODR
  PUSH_PULL     = 0,
  OPEN_DRAIN    = 1,
  AF_PUSH_PULL  = 2,
  AF_OPEN_DRAIN = 3,
};

// NOLINTEND(*-identifier-naming)

/// @}
} // namespace erworks::stm32::common
