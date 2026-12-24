// Compile-time test of the family header machinery (common/instances.hpp): a
// line picks each instance's group version, absent instances are placeholders,
// and a handle forms no group before it is used. Building this file is the
// test; it builds for any configured part.
#include <stm32/mcu.hpp>

#include <array>
#include <cstdint>
#include <type_traits>

namespace stm32  = erworks::stm32;
namespace detail = erworks::stm32::detail;

namespace {
template <stdx::ct_string Name, std::uint32_t Base>
struct v0 {};

template <stdx::ct_string Name, std::uint32_t Base>
struct v1 {};

// Two lines: gpioa is v0 on line 0, v1 on line 1; adc only on line 1.
constexpr std::array<stm32::member<2>, 2> table{
  {
   {"adc", {-1, 0}},
   {"gpioa", {0, 1}},
   }
};

template <std::size_t Line, std::size_t Row, stdx::ct_string Name>
using pick_t = stm32::member_t<table, Line, Row, Name, 0x1000, v0, v1>;

static_assert(std::is_same_v<stm32::group_of_t<pick_t<0, 1, "gpioa">>,
                             v0<"gpioa", 0x1000>>);
static_assert(std::is_same_v<stm32::group_of_t<pick_t<1, 1, "gpioa">>,
                             v1<"gpioa", 0x1000>>);
static_assert(std::is_same_v<pick_t<0, 0, "adc">, detail::absent<"adc">>);

static_assert(stm32::has(table, 1, "adc") and not stm32::has(table, 0, "adc"));
static_assert(stm32::at<1>({0x10u, 0x20u}) == 0x20u);
static_assert(stm32::pick<1>(1, 'c') == 'c');

// A handle forms its group only on use: this one's version doesn't compile.
template <stdx::ct_string Name, std::uint32_t Base>
struct broken {
  static_assert(Base == 0, "the group was formed");
};

[[maybe_unused]] constexpr stm32::instance<"unused", 0x1000, broken> unused{};
static_assert(std::is_empty_v<decltype(unused)>);

// An alias with no candidate on the part is an absent one of its own name.
static_assert(
  std::is_same_v<decltype(stm32::first_present<"x">()), detail::absent<"x">>);
static_assert(
  std::is_same_v<decltype(stm32::first_present<"x">(detail::absent<"a">{}, 7)),
                 int>);

// The configured part: its line, and what every part has.
static_assert(stm32::family::lines[stm32::family::line] ==
              stm32::config::stm32_mcu);
static_assert(not detail::is_placeholder<decltype(mcu::rcc)>);
static_assert(not detail::is_placeholder<decltype(mcu::gpioa)>);
static_assert(not detail::is_placeholder<decltype(mcu::clock_flash)>);
} // namespace
