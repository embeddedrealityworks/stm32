#pragma once
// Layout of compiled groov groups, for scripts/conformance.py: every register
// and field of a set of instances as (address, register, field, msb, lsb),
// compared at compile time with the list the script reads from the SVD.

#include <groov/groov.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace conformance {

struct entry {
  std::uint64_t    address;
  std::string_view reg, field; // field "" is the register itself
  unsigned         msb, lsb;
  constexpr auto   operator<=>(entry const &) const = default;
};

template <stdx::ct_string S>
constexpr auto view = std::string_view{S.begin(), S.end()};

template <typename F>
struct field_info;

template <stdx::ct_string Name,
          typename T,
          std::size_t Msb,
          std::size_t Lsb,
          typename W,
          typename... Sub>
struct field_info<groov::field<Name, T, Msb, Lsb, W, Sub...>> {
  static constexpr auto name = view<Name>;
  static constexpr auto msb  = static_cast<unsigned>(Msb);
  static constexpr auto lsb  = static_cast<unsigned>(Lsb);
};

template <typename R>
struct reg_entries;

template <stdx::ct_string Name,
          typename T,
          auto Address,
          typename W,
          typename... Fs>
struct reg_entries<groov::reg<Name, T, Address, W, Fs...>> {
  static constexpr auto value = std::array{
    entry{Address, view<Name>, "", 0, 0},
    entry{Address, view<Name>, field_info<Fs>::name, field_info<Fs>::msb,
          field_info<Fs>::lsb}...};
};

template <typename G>
struct group_entries;

template <stdx::ct_string Name, typename Bus, typename... Rs>
struct group_entries<groov::group<Name, Bus, Rs...>> {
  static constexpr auto append(std::vector<entry> &out) -> void {
    auto const add = [&](auto const &es) {
      for (auto const &e : es) {
        // Generated padding, not in the SVD.
        if (not e.field.starts_with("reserved")) {
          out.push_back(e);
        }
      }
    };
    (add(reg_entries<Rs>::value), ...);
  }
};

// 0 when the instances hold exactly the expected entries (sorted, as the
// script emits them); otherwise 1 + the index of the first expected entry
// that differs.
template <std::size_t N, typename... Instances>
consteval auto check(entry const (&expected)[N], Instances const &...)
  -> std::size_t {
  std::vector<entry> actual;
  (group_entries<Instances>::append(actual), ...);
  std::ranges::sort(actual);
  auto const [e, a] = std::ranges::mismatch(expected, actual);
  if (e == std::end(expected) and a == actual.end()) {
    return 0;
  }
  return static_cast<std::size_t>(e - std::begin(expected)) + 1;
}

} // namespace conformance
