#pragma once
// Clock tree as a type, for <stm32/clock/<family>.hpp>:
//
//   using clocks = clock::tree<clock::f4<"f411">,
//                              clock::pll<clock::hsi<>, clock::n<336>, clock::p<4>>,
//                              clock::apb1<2>>;
//   clocks::hclk_hz;                           // 84'000'000, at compile time
//   clocks::apply(mcu::rcc, mcu::flash, mcu::pwr);
//
// The family computes the frequencies and static_asserts them against its
// limits; apply() raises the voltage scale and flash wait states, starts the
// oscillators and the PLL, sets the bus dividers and switches SYSCLK. It runs
// once from reset, so nothing is ever lowered or switched back.
#include <async/just.hpp>
#include <async/sync_wait.hpp>
#include <groov/groov.hpp>

#include <stdx/ct_string.hpp>

#include <boost/mp11/list.hpp>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

namespace erworks::stm32::clock {

// --- Sources --------------------------------------------------------------

struct reset {}; // SYSCLK stays as it comes out of reset; apply() does nothing

// Stands in for a group the part does not have (N6 FLASH); resolves nothing.
struct none {
  template <class P> static constexpr auto resolve(P) { return groov::mismatch_t{}; }
};

// Div 0: the family's reset divider (C0 HSISYS /4, H5 /2, H7 /1...).
template <unsigned Div = 0> struct hsi {
  static constexpr unsigned div = Div;
};

template <std::uint32_t Hz, bool Bypass = false> struct hse {
  static constexpr std::uint32_t hz     = Hz;
  static constexpr bool          bypass = Bypass;
};

template <std::uint32_t Hz> struct msi {
  static constexpr std::uint32_t hz = Hz;
};

struct hsi48 {}; // HSI48 (F0), HSIUSB48 (C0)

// PLL: m divides the input, n multiplies, p/q/r divide the outputs. Families
// with a plain multiplier (F0/F1/F3/L0/L1) take n as PLLMUL; F0/F1/F3 take m as
// PREDIV, L0/L1 take r as PLLDIV. A parameter left out takes the family default.
template <unsigned V> struct m {
  static constexpr unsigned value = V;
};
template <unsigned V> struct n {
  static constexpr unsigned value = V;
};
template <unsigned V> struct p {
  static constexpr unsigned value = V;
};
template <unsigned V> struct q {
  static constexpr unsigned value = V;
};
template <unsigned V> struct r {
  static constexpr unsigned value = V;
};

template <class Src, class... Params> struct pll {
  using source = Src;
};

// Bus dividers; 0 or left out is /1.
template <unsigned D> struct ahb {
  static constexpr unsigned value = D;
};
template <unsigned D> struct apb1 {
  static constexpr unsigned value = D;
};
template <unsigned D> struct apb2 {
  static constexpr unsigned value = D;
};
template <unsigned D> struct apb3 {
  static constexpr unsigned value = D;
};

// Power supply where the board decides it (H7 with SMPS): 0 the part's
// default, 1 LDO, 2 direct SMPS.
template <unsigned S> struct supply {
  static constexpr unsigned value = S;
};
namespace supplies {
  inline constexpr unsigned part_default = 0, ldo = 1, direct_smps = 2;
}

// --- Compile-time lookup --------------------------------------------------

namespace detail {
  template <template <unsigned> class P, class T>
  struct param : std::false_type {
    static constexpr unsigned value = 0;
  };
  template <template <unsigned> class P, unsigned V>
  struct param<P, P<V>> : std::true_type {
    static constexpr unsigned value = V;
  };
} // namespace detail

// Value of parameter P among Ts; Default when absent or 0.
template <template <unsigned> class P, unsigned Default, class... Ts>
constexpr unsigned get = [] {
  unsigned v = 0;
  ((detail::param<P, Ts>::value != 0 ? void(v = detail::param<P, Ts>::value)
                                     : void()),
   ...);
  return v != 0 ? v : Default;
}();

template <template <unsigned> class P, class... Ts>
constexpr bool has = ((detail::param<P, Ts>::value != 0) or ...);

template <class T, template <unsigned> class... Ps>
constexpr bool one_of = (detail::param<Ps, T>::value or ...);

template <class T> constexpr bool is_pll = false;
template <class S, class... Ps> constexpr bool is_pll<pll<S, Ps...>> = true;
template <class T> constexpr bool is_hse = false;
template <std::uint32_t H, bool B> constexpr bool is_hse<hse<H, B>> = true;
template <class T> constexpr bool is_msi = false;
template <std::uint32_t H> constexpr bool is_msi<msi<H>> = true;
template <class T> constexpr bool is_hsi = false;
template <unsigned D> constexpr bool is_hsi<hsi<D>> = true;
template <class T> constexpr bool is_hsi48 = std::is_same_v<T, hsi48>;

// HSI divider and MSI frequency of a source, 0 for any other source.
template <class T> constexpr unsigned hsi_div_of = 0;
template <unsigned D> constexpr unsigned hsi_div_of<hsi<D>> = D;
template <class T> constexpr std::uint32_t msi_hz_of = 0;
template <std::uint32_t H> constexpr std::uint32_t msi_hz_of<msi<H>> = H;

// Parameters of a PLL, and its value for P with a default.
template <class Pll> struct pll_traits;
template <class S, class... Ps> struct pll_traits<pll<S, Ps...>> {
  template <template <unsigned> class P, unsigned Default>
  static constexpr unsigned get = clock::get<P, Default, Ps...>;
  // Every parameter given is one the family's PLL takes.
  template <template <unsigned> class... Allowed>
  static constexpr bool only = (one_of<Ps, Allowed...> and ...);
};

// The oscillator behind SYSCLK: the PLL's input for a PLL.
template <class T> struct root {
  using type = T;
};
template <class S, class... Ps> struct root<pll<S, Ps...>> {
  using type = S;
};
template <class T> using root_t = typename root<T>::type;

// --- The tree -------------------------------------------------------------

template <class Family, class Sys, class... Divs> struct tree {
  static_assert((one_of<Divs, ahb, apb1, apb2, apb3, supply> and ...),
                "clock::tree takes a family, a SYSCLK source, ahb<>, apb1<>, "
                "apb2<>, apb3<> dividers and a supply<>");

  using family = Family;
  using sysclk = Sys;
  static constexpr bool configured = not std::is_same_v<Sys, reset>;

  static constexpr unsigned ahb_div  = get<ahb, 1, Divs...>;
  static constexpr unsigned apb1_div = get<apb1, 1, Divs...>;
  static constexpr unsigned apb2_div = get<apb2, 1, Divs...>;
  static constexpr unsigned apb3_div = get<apb3, 1, Divs...>;
  static constexpr unsigned power    = get<supply, 0, Divs...>;

  static constexpr std::uint32_t sysclk_hz = Family::template hz<Sys>();
  static constexpr std::uint32_t hclk_hz   = sysclk_hz / ahb_div;
  static constexpr std::uint32_t pclk1_hz  = hclk_hz / apb1_div;
  static constexpr std::uint32_t pclk2_hz  = hclk_hz / apb2_div;
  static constexpr std::uint32_t pclk3_hz  = hclk_hz / apb3_div;

  static void apply(auto rcc, auto flash, auto pwr) {
    if constexpr (configured) {
      static_assert(Family::template check<tree>());
      Family::template apply<tree>(rcc, flash, pwr);
    }
  }
};

// --- Settings -------------------------------------------------------------

void invalid_clock_setting(); // not constexpr: reaching it in a consteval
                              // function is a compile error

// AHB divider, 4-bit HPRE: /1 /2 /4 /8 /16 /64 /128 /256 /512.
consteval auto hpre_bits(unsigned div) -> std::uint8_t {
  switch (div) {
  case 1: return 0b0000;
  case 2: return 0b1000;
  case 4: return 0b1001;
  case 8: return 0b1010;
  case 16: return 0b1011;
  case 64: return 0b1100;
  case 128: return 0b1101;
  case 256: return 0b1110;
  case 512: return 0b1111;
  default: invalid_clock_setting(); return 0;
  }
}

// APB divider, 3-bit PPRE: /1 /2 /4 /8 /16.
consteval auto ppre_bits(unsigned div) -> std::uint8_t {
  switch (div) {
  case 1: return 0b000;
  case 2: return 0b100;
  case 4: return 0b101;
  case 8: return 0b110;
  case 16: return 0b111;
  default: invalid_clock_setting(); return 0;
  }
}

// log2 of a power of two up to 2^Max, for dividers encoded as an exponent.
consteval auto log2_bits(unsigned div, unsigned max) -> std::uint8_t {
  for (unsigned b = 0; b <= max; ++b) {
    if (div == 1u << b) {
      return static_cast<std::uint8_t>(b);
    }
  }
  invalid_clock_setting();
  return 0;
}

// Fewest wait states for hz at per_ws hertz per state.
consteval auto wait_states(std::uint32_t hz, std::uint32_t per_ws)
  -> std::uint8_t {
  return static_cast<std::uint8_t>((hz - 1) / per_ws);
}

// Fewest wait states from a table of upper limits (limits[ws] = max hz).
template <std::size_t N>
consteval auto wait_states(std::uint32_t hz,
                           std::array<std::uint32_t, N> const &limits)
  -> std::uint8_t {
  for (std::size_t ws = 0; ws < N; ++ws) {
    if (hz <= limits[ws]) {
      return static_cast<std::uint8_t>(ws);
    }
  }
  invalid_clock_setting();
  return 0;
}

// --- Register access by SVD name -----------------------------------------
//
// SVDs name the same register "cr", "rcc_cr" or, after the instance,
// "gpioa_moder"; some split a field into bits ("hpre0".."hpre3", "sw0",
// "sw1"). A field is named once, as <"rcc", "cfgr", "hpre">, and resolved
// against the group at compile time.

// An instance's name without its security alias: sec_gpioa, gpioa_s -> gpioa.
template <stdx::ct_string N>
constexpr auto plain_name = [] {
  constexpr std::string_view s{N};
  constexpr std::size_t      a = s.starts_with("sec_") ? 4 : 0;
  constexpr std::size_t      b = s.ends_with("_ns") ? 3 : s.ends_with("_s") ? 2 : 0;
  constexpr auto             v = s.substr(a, s.size() - a - b);
  return stdx::ct_string<v.size() + 1>{v.data(), v.size()};
}();

// --- Name index -------------------------------------------------------------
//
// Resolving a groov path through a group instantiates a template for every
// register and field the walk tries, once per distinct path; probing names
// (has_reg, has_field, reg_name's spellings, hal's enable search) made that
// gigabytes on large groups (N6 RCC: 250 registers, 2910 fields). Instead
// each group's names are flattened once into a constexpr array, and probes
// walk it the way groov::detail::recursive_resolve walks the types: a node
// whose name is the path's root takes the rest of the path, else each child
// tries the whole path; one resolving child is a match, none or several fail.
// Only the final access resolves through groov.
namespace index {
struct node {
  std::string_view name;
  std::size_t      size; // this node and its descendants (children follow it)
  bool             reg;  // has an address: a register
};

template <class L> struct kids;
template <class T> struct subtree {
  using k                            = kids<typename T::children_t>;
  static constexpr std::size_t size = 1 + k::size;
  static constexpr void fill(node *out, std::size_t &i) {
    out[i++] = {std::string_view{T::name}, size, requires { T::address; }};
    k::fill(out, i);
  }
};
template <class... Ts> struct kids<boost::mp11::mp_list<Ts...>> {
  static constexpr std::size_t size = (std::size_t{0} + ... + subtree<Ts>::size);
  static constexpr void fill([[maybe_unused]] node *out, [[maybe_unused]] std::size_t &i) {
    (subtree<Ts>::fill(out, i), ...);
  }
};

// The group's tree, depth first: node 0 is the group.
template <class G>
constexpr auto tree = [] {
  std::array<node, subtree<G>::size> t{};
  std::size_t                        i = 0;
  subtree<G>::fill(t.data(), i);
  return t;
}();

inline constexpr std::size_t none = ~std::size_t{0};

// The node the path p resolves to under node i, or none (no match, or ambiguous).
constexpr auto resolve(std::span<node const> t, std::size_t i, std::span<std::string_view const> p)
  -> std::size_t {
  if (p.front() == t[i].name) {
    p = p.subspan(1);
    if (p.empty()) {
      return i;
    }
  }
  std::size_t found = none;
  for (std::size_t c = i + 1; c < i + t[i].size; c += t[c].size) {
    if (auto const r = resolve(t, c, p); r != none) {
      if (found != none) {
        return none; // ambiguous
      }
      found = r;
    }
  }
  return found;
}

template <class G, stdx::ct_string... Ps>
constexpr std::size_t find(groov::path<Ps...>) {
  std::array<std::string_view, sizeof...(Ps)> const p{std::string_view{Ps}...};
  return resolve(tree<G>, 0, p);
}
} // namespace index

// groov::can_resolve<G, Path>, through the index for a group (a disabled
// instance or clock::none resolves nothing).
template <class G, class Path>
constexpr bool resolvable = [] {
  if constexpr (groov::containerlike<G>) {
    return index::find<G>(Path{}) != index::none;
  } else {
    return groov::can_resolve<G, Path>;
  }
}();

// A register by that name: a path can also end at a field ("keyr" is
// flash_keyr's only field on G4).
template <class G, stdx::ct_string Name>
constexpr bool is_reg = [] {
  if constexpr (groov::containerlike<G>) {
    constexpr auto i = index::find<G>(groov::path<Name>{});
    return i != index::none and index::tree<G>[i].reg;
  } else {
    return false;
  }
}();

// The prefix the group's registers carry ("tim2" when TIM5's are tim2_cr1):
// up to the first '_' of its first register, or empty.
template <class G>
struct layout_prefix_of {
  static constexpr auto value = stdx::ct_string{""};
};
template <stdx::ct_string N, typename B, typename R, typename... Rs>
struct layout_prefix_of<groov::group<N, B, R, Rs...>> {
  static constexpr auto value = [] {
    constexpr std::string_view s{R::name};
    constexpr auto             v = s.substr(0, s.find('_') == s.npos ? 0 : s.find('_'));
    return stdx::ct_string<v.size() + 1>{v.data(), v.size()};
  }();
};

// A name without its trailing digits: lpuart1 -> lpuart.
template <stdx::ct_string N>
constexpr auto stem_name = [] {
  constexpr std::string_view s{N};
  constexpr auto             v = s.substr(0, s.find_last_not_of("0123456789") + 1);
  return stdx::ct_string<v.size() + 1>{v.data(), v.size()};
}();

// Name, or where the SVD splits a register by mode its plain view:
// cr1_disabled / cr1_fifo_disabled (USART with FIFO off; same address).
template <class G, stdx::ct_string Name>
constexpr auto view_name = [] {
  constexpr auto off      = Name + stdx::ct_string{"_disabled"};
  constexpr auto fifo_off = Name + stdx::ct_string{"_fifo_disabled"};
  if constexpr (is_reg<G, Name>) {
    return Name;
  } else if constexpr (is_reg<G, off>) {
    return off;
  } else if constexpr (is_reg<G, fifo_off>) {
    return fifo_off;
  } else {
    return Name;
  }
}();
template <class G, stdx::ct_string Name>
constexpr bool has_view = is_reg<G, view_name<G, Name>>;

// The register's name in this SVD: Reg, or prefixed by the peripheral
// (rcc_cr), the instance (gpioa_moder), the instance without its number
// (lpuart_isr on lpuart1) or another instance sharing the layout (usart1_isr
// on uart12, tim2_cr1 on G4's tim5);
// each possibly split by mode.
template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
constexpr auto reg_name = [] {
  constexpr auto u           = stdx::ct_string{"_"};
  constexpr auto by_periph   = Periph + u + Reg;
  constexpr auto by_instance = plain_name<G::name> + u + Reg;
  constexpr auto by_stem     = stem_name<plain_name<G::name>> + u + Reg;
  constexpr auto by_first    = layout_prefix_of<G>::value + u + Reg;
  if constexpr (has_view<G, Reg>) {
    return view_name<G, Reg>;
  } else if constexpr (has_view<G, by_periph>) {
    return view_name<G, by_periph>;
  } else if constexpr (has_view<G, by_instance>) {
    return view_name<G, by_instance>;
  } else if constexpr (has_view<G, by_stem>) {
    return view_name<G, by_stem>;
  } else if constexpr (has_view<G, by_first>) {
    return view_name<G, by_first>;
  } else {
    return by_periph; // not there: has_reg is false, access fails to compile
  }
}();

template <unsigned I>
constexpr auto digit = [] {
  char const s[] = {static_cast<char>('0' + I), 0};
  return stdx::ct_string<2>{s, 1};
}();

template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
using reg_path = groov::path<reg_name<G, Periph, Reg>>;

template <class G, stdx::ct_string Periph, stdx::ct_string Reg,
          stdx::ct_string Field>
using field_path = groov::path<reg_name<G, Periph, Reg>, Field>;

template <class G, stdx::ct_string Periph, stdx::ct_string Reg,
          stdx::ct_string Field, unsigned I>
using bit_path = groov::path<reg_name<G, Periph, Reg>, Field + digit<I>>;

template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
constexpr bool has_reg = is_reg<G, reg_name<G, Periph, Reg>>;

// Width when split into bits, else 0. Stops at the first missing bit, so a
// field that is not split costs one lookup.
template <class G, stdx::ct_string Periph, stdx::ct_string Reg,
          stdx::ct_string Field, unsigned I = 0>
constexpr unsigned split_width = [] {
  if constexpr (I < 10 and
                resolvable<G, bit_path<G, Periph, Reg, Field, I>>) {
    return 1 + split_width<G, Periph, Reg, Field, I + 1>;
  } else {
    return 0u;
  }
}();

template <class G, stdx::ct_string Periph, stdx::ct_string Reg,
          stdx::ct_string Field>
constexpr bool has_field =
  resolvable<G, field_path<G, Periph, Reg, Field>> or
  split_width<G, Periph, Reg, Field> != 0;

// Single-bit masks of a field, low bit first (test helper: the mock bus uses
// it to play ready flags).
template <class G, stdx::ct_string Periph, stdx::ct_string Reg,
          stdx::ct_string Field>
constexpr auto bit_masks = [] {
  std::array<std::uint32_t, 32> out{};
  unsigned                      w = 0;
  if constexpr (resolvable<G, field_path<G, Periph, Reg, Field>>) {
    constexpr auto mask = decltype(G::resolve(
      field_path<G, Periph, Reg, Field>{}))::template mask<std::uint32_t>;
    for (unsigned b = 0; b < 32; ++b) {
      if ((mask >> b & 1u) != 0) {
        out[w++] = 1u << b;
      }
    }
  } else {
    [&]<unsigned... I>(std::integer_sequence<unsigned, I...>) {
      ((out[w++] = decltype(G::resolve(bit_path<G, Periph, Reg, Field, I>{}))::
         template mask<std::uint32_t>),
       ...);
    }(std::make_integer_sequence<unsigned,
                                 split_width<G, Periph, Reg, Field>>{});
  }
  return std::pair{out, w};
}();

template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
constexpr std::uintptr_t reg_address = static_cast<std::uintptr_t>(
  decltype(G::resolve(reg_path<G, Periph, Reg>{}))::address);

template <stdx::ct_string Field> struct value {
  std::uint32_t v;
};

// One field's write specs: the field itself, or each of its bits.
template <class G, stdx::ct_string Periph, stdx::ct_string Reg,
          stdx::ct_string Field>
constexpr auto specs(std::uint32_t v) {
  using path = field_path<G, Periph, Reg, Field>;
  if constexpr (resolvable<G, path>) {
    using type = typename decltype(G::resolve(path{}))::type_t;
    return std::tuple{path{} = static_cast<type>(v)};
  } else {
    constexpr unsigned w = split_width<G, Periph, Reg, Field>;
    static_assert(w != 0, "clock: no such register field on this part");
    return [&]<unsigned... I>(std::integer_sequence<unsigned, I...>) {
      return std::tuple{(bit_path<G, Periph, Reg, Field, I>{} =
                           static_cast<typename decltype(G::resolve(
                             bit_path<G, Periph, Reg, Field, I>{}))::type_t>(
                             (v >> I) & 1u))...};
    }(std::make_integer_sequence<unsigned, w>{});
  }
}

inline void write_now(auto group, auto... specs) {
  async::just(group(specs...)) | groov::sync_write();
}

// Writes fields of one register in one read-modify-write:
//   set<"rcc", "cfgr">(rcc, value<"hpre">{8}, value<"ppre1">{4});
template <stdx::ct_string Periph, stdx::ct_string Reg, class G,
          stdx::ct_string... Fs>
void set(G group, value<Fs>... vs) {
  std::apply([&](auto... s) { write_now(group, s...); },
             std::tuple_cat(specs<G, Periph, Reg, Fs>(vs.v)...));
}

// Writes a whole register.
template <stdx::ct_string Periph, stdx::ct_string Reg, class G>
void set_reg(G group, std::uint32_t v) {
  write_now(group, reg_path<G, Periph, Reg>{} = v);
}

// One whole-register read straight from the group's bus: groov::sync_read's
// checks format the whole group into a message, which on large groups (H5's
// RCC) is more than a constant expression may take.
template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
auto read_reg(G /*group*/) -> std::uint32_t {
  using reg = decltype(G::resolve(reg_path<G, Periph, Reg>{}));
  using T   = typename reg::type_t;
  auto r    = G::bus_t::template read<reg::name, static_cast<T>(~T{})>(
                groov::get_address<reg>()) |
              async::sync_wait();
  return static_cast<std::uint32_t>(stdx::get<0>(*r));
}

// The bits of field Path in a value of its register.
template <class G, class Path>
constexpr auto field_of(std::uint32_t v) -> std::uint32_t {
  constexpr std::uint32_t mask = decltype(G::resolve(Path{}))::template mask<std::uint32_t>;
  return (v & mask) >> std::countr_zero(mask);
}

template <stdx::ct_string Periph, stdx::ct_string Reg, stdx::ct_string Field,
          class G>
auto read(G group) -> std::uint32_t {
  using path           = field_path<G, Periph, Reg, Field>;
  std::uint32_t const v = read_reg<G, Periph, Reg>(group);
  if constexpr (resolvable<G, path>) {
    return field_of<G, path>(v);
  } else {
    constexpr unsigned w = split_width<G, Periph, Reg, Field>;
    static_assert(w != 0, "clock: no such register field on this part");
    return [&]<unsigned... I>(std::integer_sequence<unsigned, I...>) {
      return ((field_of<G, bit_path<G, Periph, Reg, Field, I>>(v) << I) | ...);
    }(std::make_integer_sequence<unsigned, w>{});
  }
}

template <stdx::ct_string Periph, stdx::ct_string Reg, stdx::ct_string Field,
          class G>
void wait_for(G group, std::uint32_t v) {
  while (read<Periph, Reg, Field>(group) != v) {}
}

// --- Common steps -----------------------------------------------------------

// HSE on, crystal or external clock (HSEBYP; WL: HSEBYPPWR, the TCXO supply).
template <class Hse> void start_hse(auto rcc) {
  using G = decltype(rcc);
  if constexpr (Hse::bypass) {
    // Writable only while HSE is off, so before HSEON.
    if constexpr (has_field<G, "rcc", "cr", "hsebyp">) {
      set<"rcc", "cr">(rcc, value<"hsebyp">{1});
    } else if constexpr (has_field<G, "rcc", "cr", "hsebyppwr">) {
      set<"rcc", "cr">(rcc, value<"hsebyppwr">{1});
    } else {
      static_assert(false, "clock: this part has no HSE bypass");
    }
  }
  set<"rcc", "cr">(rcc, value<"hseon">{1});
  wait_for<"rcc", "cr", "hserdy">(rcc, 1);
}

template <class G> void start_hsi(G rcc) {
  set<"rcc", "cr">(rcc, value<"hsion">{1});
  wait_for<"rcc", "cr", "hsirdy">(rcc, 1);
}

// Roughly 1 us at up to 100 MHz, for steps the reference manual asks to space.
inline void short_delay() {
  for (int i = 0; i < 100; ++i) {
    asm volatile("nop");
  }
}

// MSI range index for hz in a table of ranges.
template <std::size_t N>
consteval auto msi_range(std::uint32_t hz,
                         std::array<std::uint32_t, N> const &ranges)
  -> std::uint8_t {
  for (std::size_t i = 0; i < N; ++i) {
    if (ranges[i] == hz) {
      return static_cast<std::uint8_t>(i);
    }
  }
  invalid_clock_setting(); // msi_hz is not one of the family's MSI ranges
  return 0;
}

// L4, L5, U0, WB, WL MSIRANGE: 100 kHz to 48 MHz.
inline constexpr std::array<std::uint32_t, 12> msi_ranges_l4{
  100'000,   200'000,    400'000,    800'000,    1'000'000,  2'000'000,
  4'000'000, 8'000'000, 16'000'000, 24'000'000, 32'000'000, 48'000'000};

} // namespace erworks::stm32::clock
