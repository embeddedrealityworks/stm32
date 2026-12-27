#pragma once

/// @defgroup clock_tree Clock tree
/// Clock tree as a type, for `<stm32/clock/<family>.hpp>`:
///
/// @code
/// using clocks =
///   clock::tree<clock::f4<"f411">,
///               clock::pll<clock::hsi<>, clock::n<336>, clock::p<4>>,
///               clock::apb1<2>>;
/// clocks::hclk_hz; // 84'000'000, at compile time
/// clocks::apply(mcu::rcc, mcu::flash, mcu::pwr);
/// @endcode
///
/// The family computes the frequencies and static_asserts them against its
/// limits; apply() raises the voltage scale and flash wait states, starts the
/// oscillators and the PLL, sets the bus dividers and switches SYSCLK. It runs
/// once from reset, so nothing is ever lowered or switched back.
#include <async/sync_wait.hpp>
#include <groov/groov.hpp>
#include <stm32/common/instances.hpp>

#include <stdx/ct_string.hpp>

#include <boost/mp11/algorithm.hpp>
#include <boost/mp11/list.hpp>

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>

namespace erworks::stm32::clock {
/// @addtogroup clock_tree
/// @{

// --- Sources --------------------------------------------------------------

/// SYSCLK stays as it comes out of reset; apply() does nothing
struct reset {};

/// Stands in for a group the part does not have (N6 FLASH); resolves nothing.
struct none {
  template <class P>
  static constexpr auto resolve(P) {
    return groov::mismatch_t{};
  }
};

/// The group, or none for a placeholder (mcu::clock_flash on a part without
/// one).
template <class G>
constexpr auto or_none(G g) {
  if constexpr (detail::is_placeholder<G>) {
    return none{};
  } else {
    return g;
  }
}

/// Div 0: the family's reset divider (C0 HSISYS /4, H5 /2, H7 /1...).
template <unsigned Div = 0>
struct hsi {
  static constexpr unsigned div = Div;
};

/// The external oscillator: a crystal, or a clock signal with Bypass.
template <std::uint32_t Hz, bool Bypass = false>
struct hse {
  static constexpr std::uint32_t hz     = Hz;
  static constexpr bool          bypass = Bypass;
};

/// The multi-speed internal oscillator.
template <std::uint32_t Hz>
struct msi {
  static constexpr std::uint32_t hz = Hz;
};

/// HSI48 (F0), HSIUSB48 (C0)
struct hsi48 {};

/// PLL: m divides the input, n multiplies, p/q/r divide the outputs. Families
/// with a plain multiplier (F0/F1/F3/L0/L1) take n as PLLMUL; F0/F1/F3 take m
/// as PREDIV, L0/L1 take r as PLLDIV. A parameter left out takes the family
/// default.
template <unsigned V>
struct m {
  static constexpr unsigned value = V;
};

template <unsigned V>
struct n {
  static constexpr unsigned value = V;
};

template <unsigned V>
struct p {
  static constexpr unsigned value = V;
};

template <unsigned V>
struct q {
  static constexpr unsigned value = V;
};

template <unsigned V>
struct r {
  static constexpr unsigned value = V;
};

/// The PLL from Src, with m, n, p, q and r as Params.
template <class Src, class... Params>
struct pll {
  using source = Src;
};

/// Bus dividers; 0 or left out is /1.
template <unsigned D>
struct ahb {
  static constexpr unsigned value = D;
};

template <unsigned D>
struct apb1 {
  static constexpr unsigned value = D;
};

template <unsigned D>
struct apb2 {
  static constexpr unsigned value = D;
};

template <unsigned D>
struct apb3 {
  static constexpr unsigned value = D;
};

/// Power supply where the board decides it (H7 with SMPS): 0 the part's
/// default, 1 LDO, 2 direct SMPS.
template <unsigned S>
struct supply {
  static constexpr unsigned value = S;
};

/// PLL2 and PLL3 (H5, H7; PLLI2S and PLLSAI on F4, F7; PLLSAI1 and PLLSAI2 on
/// L4, L5), for kernel clocks: as pll, an output running when its divider is
/// given.
template <class Src, class... Params>
struct pll2 {
  using type = pll<Src, Params...>;
};

template <class Src, class... Params>
struct pll3 {
  using type = pll<Src, Params...>;
};

/// What a kernel clock selector can take.
enum class source : std::uint8_t {
  none, ///< Nothing, or nothing the tree knows.
  pclk1,
  pclk2,
  pclk3, ///< APB3; H7's APB3 and APB4.
  hclk,
  sysclk,
  hsi,
  hsi48,
  hse,
  lse,
  lsi,
  csi,
  msi,
  per, ///< H5's and H7's per_ck: HSI.
  pin, ///< A clock from outside.
  pll1_p,
  pll1_q,
  pll1_r,
  pll2_p,
  pll2_q,
  pll2_r,
  pll3_p,
  pll3_q,
  pll3_r,
};

/// A setting: the peripheral Name works from From (<stm32/clock/kernel.hpp>).
template <stdx::ct_string Name, source From>
struct kernel {
  static constexpr auto   name = Name;
  static constexpr source from = From;
};

/// The settings of a tree.
template <class... Ks>
struct settings {};

/// @cond INTERNAL
// In kernel.hpp.
template <class T, class G, class K>
consteval auto check_kernel() -> bool;
/// @endcond

namespace supplies {
  /// @addtogroup clock_tree
  /// @{

  inline constexpr unsigned part_default = 0, ldo = 1, direct_smps = 2;
  /// @}
} // namespace supplies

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

/// Value of parameter P among Ts; Default when absent or 0.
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

template <class T>
constexpr bool is_pll = false;
template <class S, class... Ps>
constexpr bool is_pll<pll<S, Ps...>> = true;
template <class T>
constexpr bool is_hse = false;
template <std::uint32_t H, bool B>
constexpr bool is_hse<hse<H, B>> = true;
template <class T>
constexpr bool is_msi = false;
template <std::uint32_t H>
constexpr bool is_msi<msi<H>> = true;
template <class T>
constexpr bool is_hsi = false;
template <unsigned D>
constexpr bool is_hsi<hsi<D>> = true;
template <class T>
constexpr bool is_hsi48 = std::is_same_v<T, hsi48>;

/// HSI divider and MSI frequency of a source, 0 for any other source.
template <class T>
constexpr unsigned hsi_div_of = 0;
template <unsigned D>
constexpr unsigned hsi_div_of<hsi<D>> = D;
template <class T>
constexpr std::uint32_t msi_hz_of = 0;
template <std::uint32_t H>
constexpr std::uint32_t msi_hz_of<msi<H>> = H;

/// Parameters of a PLL, and its value for P with a default.
template <class Pll>
struct pll_traits;

template <class S, class... Ps>
struct pll_traits<pll<S, Ps...>> {
  template <template <unsigned> class P, unsigned Default>
  static constexpr unsigned get = clock::get<P, Default, Ps...>;
  /// Every parameter given is one the family's PLL takes.
  template <template <unsigned> class... Allowed>
  static constexpr bool only = (one_of<Ps, Allowed...> and ...);
};

/// The oscillator behind SYSCLK: the PLL's input for a PLL.
template <class T>
struct root {
  using type = T;
};

template <class S, class... Ps>
struct root<pll<S, Ps...>> {
  using type = S;
};
template <class T>
using root_t = typename root<T>::type;

namespace detail {
  template <class T>
  struct extra {
    static constexpr unsigned pll = 0;
    static constexpr bool     set = false;
    using type                    = void;
  };

  template <class S, class... Ps>
  struct extra<pll2<S, Ps...>> : pll2<S, Ps...> {
    static constexpr unsigned pll = 2;
    static constexpr bool     set = false;
  };

  template <class S, class... Ps>
  struct extra<pll3<S, Ps...>> : pll3<S, Ps...> {
    static constexpr unsigned pll = 3;
    static constexpr bool     set = false;
  };

  template <stdx::ct_string N, source F>
  struct extra<kernel<N, F>> {
    static constexpr unsigned pll = 0;
    static constexpr bool     set = true;
    using type                    = void;
  };

  /// The parameters of PLL N among the tree's options, or void.
  template <unsigned N, class... Ts>
  struct extra_pll {
    using type = void;
  };

  template <unsigned N, class T, class... Ts>
  struct extra_pll<N, T, Ts...> :
    std::conditional_t<extra<T>::pll == N, extra<T>, extra_pll<N, Ts...>> {};

  template <class Out, class... Ts>
  struct settings_of {
    using type = Out;
  };

  template <class... Ks, class T, class... Ts>
  struct settings_of<settings<Ks...>, T, Ts...> :
    settings_of<
      std::conditional_t<extra<T>::set, settings<Ks..., T>, settings<Ks...>>,
      Ts...> {};
} // namespace detail

// --- The tree -------------------------------------------------------------

/// The clock tree: SYSCLK from Sys, then the bus dividers and the supply.
template <class Family, class Sys, class... Divs>
struct tree {
  static_assert(((one_of<Divs, ahb, apb1, apb2, apb3, supply> or
                  detail::extra<Divs>::pll != 0 or detail::extra<Divs>::set) and
                 ...),
                "clock::tree takes a family, a SYSCLK source, ahb<>, apb1<>, "
                "apb2<>, apb3<> dividers, a supply<>, pll2<>, pll3<> and "
                "kernel<> settings");

  using family                     = Family;
  using sysclk                     = Sys;
  static constexpr bool configured = not std::is_same_v<Sys, reset>;

  using pll2    = typename detail::extra_pll<2, Divs...>::type;
  using pll3    = typename detail::extra_pll<3, Divs...>::type;
  using kernels = typename detail::settings_of<settings<>, Divs...>::type;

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
    if constexpr (not std::is_void_v<pll2> or not std::is_void_v<pll3>) {
      static_assert(
        requires { Family::template start_extra<tree>(rcc); },
        "clock: stm32_pll2_* and stm32_pll3_* are for F2, F4, F7, H5, H7, L4, "
        "L5");
      Family::template start_extra<tree>(rcc);
    }
    static_assert([]<class... Ks>(settings<Ks...>) {
      return (check_kernel<tree, decltype(rcc), Ks>() and ...);
    }(kernels{}));
  }
};

// --- Settings -------------------------------------------------------------

void invalid_clock_setting(); ///< not constexpr: reaching it in a consteval
                              ///< function is a compile error

/// AHB divider, 4-bit HPRE: /1 /2 /4 /8 /16 /64 /128 /256 /512.
consteval auto hpre_bits(unsigned div) -> std::uint8_t {
  switch (div) {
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

/// APB divider, 3-bit PPRE: /1 /2 /4 /8 /16.
consteval auto ppre_bits(unsigned div) -> std::uint8_t {
  switch (div) {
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

/// log2 of a power of two up to 2^Max, for dividers encoded as an exponent.
consteval auto log2_bits(unsigned div, unsigned max) -> std::uint8_t {
  for (unsigned b = 0; b <= max; ++b) {
    if (div == 1u << b) {
      return static_cast<std::uint8_t>(b);
    }
  }
  invalid_clock_setting();
  return 0;
}

/// Fewest wait states for hz at per_ws hertz per state.
consteval auto wait_states(std::uint32_t hz, std::uint32_t per_ws)
  -> std::uint8_t {
  return static_cast<std::uint8_t>((hz - 1) / per_ws);
}

/// Fewest wait states from a table of upper limits (limits[ws] = max hz).
template <std::size_t N>
consteval auto wait_states(std::uint32_t                       hz,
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
// Registers go by their bare name ("cr", "moder": svd2groov drops the
// instance or type prefix some SVDs use); some SVDs split a field into bits
// ("hpre0".."hpre3", "sw0", "sw1"). A field is named once, as <"rcc", "cfgr",
// "hpre">, and resolved against the group at compile time.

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
  /// @addtogroup clock_tree
  /// @{
  struct node {
    std::string_view name;
    std::size_t size; ///< this node and its descendants (children follow it)
    bool        reg;  ///< has an address: a register
  };

  template <class L>
  struct kids;

  template <class T>
  struct subtree {
    using k                           = kids<typename T::children_t>;
    static constexpr std::size_t size = 1 + k::size;

    static constexpr void fill(node *out, std::size_t &i) {
      out[i++] = {std::string_view{T::name}, size, requires { T::address; }};
      k::fill(out, i);
    }
  };

  template <class... Ts>
  struct kids<boost::mp11::mp_list<Ts...>> {
    static constexpr std::size_t size =
      (std::size_t{0} + ... + subtree<Ts>::size);

    static constexpr void fill([[maybe_unused]] node        *out,
                               [[maybe_unused]] std::size_t &i) {
      (subtree<Ts>::fill(out, i), ...);
    }
  };

  /// The group's tree, depth first: node 0 is the group.
  template <class G>
  constexpr auto tree = [] {
    using root = subtree<group_of_t<G>>;
    std::array<node, root::size> t{};
    std::size_t                  i = 0;
    root::fill(t.data(), i);
    return t;
  }();

  inline constexpr std::size_t none = ~std::size_t{0};

  /// The node the path p resolves to under node i, or none (no match, or
  /// ambiguous).
  constexpr auto resolve(std::span<node const>             t,
                         std::size_t                       i,
                         std::span<std::string_view const> p) -> std::size_t {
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
    std::array<std::string_view, sizeof...(Ps)> const p{
      std::string_view{Ps}...};
    return resolve(tree<G>, 0, p);
  }

  /// @}
} // namespace index

/// A group or a handle to one, not a placeholder.
template <class G>
constexpr bool has_registers =
  groov::containerlike<G> or std::derived_from<G, stm32::detail::handle>;

/// groov::can_resolve<G, Path>, through the index for a group (a disabled
/// instance or clock::none resolves nothing).
template <class G, class Path>
constexpr bool resolvable = [] {
  if constexpr (has_registers<G>) {
    return index::find<G>(Path{}) != index::none;
  } else {
    return groov::can_resolve<G, Path>;
  }
}();

/// The position of the register by that name among G's children, or none.
/// Fields don't count, as they would in a groov path ("keyr" is flash_keyr's
/// only field on G4, "test" both a register and a field of FDCAN's CCCR).
template <class G, stdx::ct_string Name>
constexpr std::size_t reg_index = [] {
  if constexpr (has_registers<G>) {
    constexpr auto &t = index::tree<G>;
    for (std::size_t c = 1, n = 0; c < t.size(); c += t[c].size, ++n) {
      if (t[c].reg and t[c].name == std::string_view{Name}) {
        return n;
      }
    }
  }
  return index::none;
}();

/// G has a register by that name.
template <class G, stdx::ct_string Name>
constexpr bool is_reg = reg_index<G, Name> != index::none;

/// Name, or where the SVD splits a register by mode its plain view:
/// cr1_disabled / cr1_fifo_disabled (USART with FIFO off; same address).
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

/// The register's name in this SVD: Reg, or its view where split by mode.
template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
constexpr auto reg_name = view_name<G, Reg>;

template <unsigned I>
constexpr auto digit = [] {
  char const s[] = {static_cast<char>('0' + I), 0};
  return stdx::ct_string<2>{s, 1};
}();

template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
using reg_path = groov::path<reg_name<G, Periph, Reg>>;

/// The register itself, also where a field elsewhere shares its name.
template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
using reg_type = boost::mp11::mp_at_c<typename group_of_t<G>::children_t,
                                      reg_index<G, reg_name<G, Periph, Reg>>>;

/// What a write needs to know of each field of register R.
struct field_info {
  std::string_view name;
  std::uint32_t    mask;
  std::uint32_t    id_mask;  ///< Bits that some value leaves unchanged,
  std::uint32_t    id_value; ///< and that value (write-1-to-clear flags: 0).
  bool             read_only;
  bool             write_only; ///< Without such a value: no write can spare it.
};
template <class R>
constexpr auto field_table = []<class... Fs>(boost::mp11::mp_list<Fs...>) {
  using T = typename R::type_t;
  return std::array<field_info, sizeof...(Fs)>{
    field_info{
               std::string_view{Fs::name}, Fs::template mask<T>,
               Fs::template identity_mask<T>, Fs::template identity_value<T>,
               groov::read_only_write_function<typename Fs::write_fn_t>,
               groov::write_only_write_function<typename Fs::write_fn_t> and
        not groov::identity_write_function<typename Fs::write_fn_t>}
    ...
  };
}(typename R::children_t{});

template <class R, stdx::ct_string Field>
constexpr std::size_t field_index = [] {
  std::size_t i = 0;
  while (field_table<R>[i].name != std::string_view{Field}) {
    ++i;
  }
  return i;
}();

/// Register R's field by that name.
template <class R, stdx::ct_string Field>
using field_type =
  boost::mp11::mp_at_c<typename R::children_t, field_index<R, Field>>;

template <class G,
          stdx::ct_string Periph,
          stdx::ct_string Reg,
          stdx::ct_string Field>
using field_path = groov::path<reg_name<G, Periph, Reg>, Field>;

template <class G,
          stdx::ct_string Periph,
          stdx::ct_string Reg,
          stdx::ct_string Field,
          unsigned        I>
using bit_path = groov::path<reg_name<G, Periph, Reg>, Field + digit<I>>;

template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
constexpr bool has_reg = is_reg<G, reg_name<G, Periph, Reg>>;

/// Width when split into bits, else 0. Stops at the first missing bit, so a
/// field that is not split costs one lookup.
template <class G,
          stdx::ct_string Periph,
          stdx::ct_string Reg,
          stdx::ct_string Field,
          unsigned        I = 0>
constexpr unsigned split_width = [] {
  if constexpr (I < 10 and resolvable<G, bit_path<G, Periph, Reg, Field, I>>) {
    return 1 + split_width<G, Periph, Reg, Field, I + 1>;
  } else {
    return 0u;
  }
}();

template <class G,
          stdx::ct_string Periph,
          stdx::ct_string Reg,
          stdx::ct_string Field>
constexpr bool has_field = resolvable<G, field_path<G, Periph, Reg, Field>> or
                           split_width<G, Periph, Reg, Field> != 0;

/// Single-bit masks of a field, low bit first (test helper: the mock bus uses
/// it to play ready flags).
template <class G,
          stdx::ct_string Periph,
          stdx::ct_string Reg,
          stdx::ct_string Field>
constexpr auto bit_masks = [] {
  std::array<std::uint32_t, 32> out{};
  unsigned                      w = 0;
  if constexpr (resolvable<G, field_path<G, Periph, Reg, Field>>) {
    constexpr auto mask =
      field_type<reg_type<G, Periph, Reg>, Field>::template mask<std::uint32_t>;
    for (unsigned b = 0; b < 32; ++b) {
      if ((mask >> b & 1u) != 0) {
        out[w++] = 1u << b;
      }
    }
  } else {
    [&]<unsigned... I>(std::integer_sequence<unsigned, I...>) {
      ((out[w++] = field_type<reg_type<G, Periph, Reg>,
                              Field + digit<I>>::template mask<std::uint32_t>),
       ...);
    }(std::make_integer_sequence<unsigned,
                                 split_width<G, Periph, Reg, Field>>{});
  }
  return std::pair{out, w};
}();

template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
constexpr std::uintptr_t reg_address =
  static_cast<std::uintptr_t>(reg_type<G, Periph, Reg>::address);

template <stdx::ct_string Field>
struct value {
  std::uint32_t v;
};

/// Field in v and its bits in mask: the field itself, or each of its bits.
template <class G,
          stdx::ct_string Periph,
          stdx::ct_string Reg,
          stdx::ct_string Field>
struct place {
  using reg = reg_type<G, Periph, Reg>;
  using T   = typename reg::type_t;

  static constexpr bool whole =
    resolvable<G, field_path<G, Periph, Reg, Field>>;
  static constexpr unsigned width =
    whole ? 0 : split_width<G, Periph, Reg, Field>;
  static_assert(whole or width != 0,
                "clock: no such register field on this part");

  static constexpr void insert(T &v, std::uint32_t x) {
    if constexpr (whole) {
      using field = field_type<reg, Field>;
      field::insert(v, static_cast<typename field::type_t>(x));
    } else {
      [&]<unsigned... I>(std::integer_sequence<unsigned, I...>) {
        (field_type<reg, Field + digit<I>>::insert(
           v, static_cast<typename field_type<reg, Field + digit<I>>::type_t>(
                (x >> I) & 1U)),
         ...);
      }(std::make_integer_sequence<unsigned, width>{});
    }
  }

  static constexpr T mask = [] {
    if constexpr (whole) {
      return field_type<reg, Field>::template mask<T>;
    } else {
      return []<unsigned... I>(std::integer_sequence<unsigned, I...>) {
        return static_cast<T>(
          (field_type<reg, Field + digit<I>>::template mask<T> | ...));
      }(std::make_integer_sequence<unsigned, width>{});
    }
  }();
};

/// Writes fields of one register in one read-modify-write (none where the other
/// fields can be spared without a read):
///   set<"rcc", "cfgr">(rcc, value<"hpre">{8}, value<"ppre1">{4});
/// It is groov::write, with the masks from field_table instead of type lists: a
/// fraction of the compile time.
template <stdx::ct_string Periph,
          stdx::ct_string Reg,
          class G,
          stdx::ct_string... Fs>
void set(G /*group*/, value<Fs>... vs) {
  using reg = reg_type<G, Periph, Reg>;
  using bus = typename group_of_t<G>::bus_t;
  using T   = typename reg::type_t;

  constexpr T    mask    = (place<G, Periph, Reg, Fs>::mask | ...);
  constexpr T    touched = groov::transform_mask<bus>(mask);
  constexpr auto others  = [] {
    struct {
      T    id_mask = reg::unused_mask, id_value = reg::unused_identity_value;
      bool writable = true, spared = true;
    } r;
    for (auto const &f : field_table<reg>) {
      if ((f.mask & mask) != 0) {
        r.writable = r.writable and not f.read_only;
      } else {
        r.id_mask  = static_cast<T>(r.id_mask | f.id_mask);
        r.id_value = static_cast<T>(r.id_value | f.id_value);
        r.spared   = r.spared and not(f.write_only and (f.mask & touched) != 0);
      }
    }
    return r;
  }();
  static_assert(others.writable, "clock: write to a read-only field");
  static_assert(others.spared,
                "clock: write would read back a write-only field");

  T v{};
  (place<G, Periph, Reg, Fs>::insert(v, vs.v), ...);
  static_cast<void>(
    groov::detail::write<reg, bus, mask, others.id_mask, others.id_value>(v) |
    async::sync_wait());
}

/// Writes a whole register.
template <stdx::ct_string Periph, stdx::ct_string Reg, class G>
void set_reg(G /*group*/, std::uint32_t v) {
  using reg = reg_type<G, Periph, Reg>;
  using T   = typename reg::type_t;
  static_cast<void>(
    groov::detail::write<reg, typename group_of_t<G>::bus_t,
                         static_cast<T>(~T{}), T{}, T{}>(static_cast<T>(v)) |
    async::sync_wait());
}

/// One whole-register read straight from the group's bus: groov::sync_read's
/// checks format the whole group into a message, which on large groups (H5's
/// RCC) is more than a constant expression may take.
template <class G, stdx::ct_string Periph, stdx::ct_string Reg>
auto read_reg(G /*group*/) -> std::uint32_t {
  using reg = reg_type<G, Periph, Reg>;
  using T   = typename reg::type_t;
  auto r = group_of_t<G>::bus_t::template read<reg::name, static_cast<T>(~T{})>(
             groov::get_address<reg>()) |
           async::sync_wait();
  return static_cast<std::uint32_t>(stdx::get<0>(*r));
}

/// The bits of Field in a value of its register R.
template <class R, stdx::ct_string Field>
constexpr auto field_of(std::uint32_t v) -> std::uint32_t {
  constexpr std::uint32_t mask =
    field_type<R, Field>::template mask<std::uint32_t>;
  return (v & mask) >> std::countr_zero(mask);
}

template <stdx::ct_string Periph,
          stdx::ct_string Reg,
          stdx::ct_string Field,
          class G>
auto read(G group) -> std::uint32_t {
  using reg             = reg_type<G, Periph, Reg>;
  std::uint32_t const v = read_reg<G, Periph, Reg>(group);
  if constexpr (resolvable<G, field_path<G, Periph, Reg, Field>>) {
    return field_of<reg, Field>(v);
  } else {
    constexpr unsigned w = split_width<G, Periph, Reg, Field>;
    static_assert(w != 0, "clock: no such register field on this part");
    return [&]<unsigned... I>(std::integer_sequence<unsigned, I...>) {
      return ((field_of<reg, Field + digit<I>>(v) << I) | ...);
    }(std::make_integer_sequence<unsigned, w>{});
  }
}

template <stdx::ct_string Periph,
          stdx::ct_string Reg,
          stdx::ct_string Field,
          class G>
void wait_for(G group, std::uint32_t v) {
  while (read<Periph, Reg, Field>(group) != v) {}
}

// --- Common steps -----------------------------------------------------------

/// HSE on, crystal or external clock (HSEBYP; WL: HSEBYPPWR, the TCXO supply).
template <class Hse>
void start_hse(auto rcc) {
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

template <class G>
void start_hsi(G rcc) {
  if constexpr (has_field<G, "rcc", "cr", "hsi16on">) { // L0
    set<"rcc", "cr">(rcc, value<"hsi16on">{1});
    wait_for<"rcc", "cr", "hsi16rdyf">(rcc, 1);
  } else {
    set<"rcc", "cr">(rcc, value<"hsion">{1});
    wait_for<"rcc", "cr", "hsirdy">(rcc, 1);
  }
}

/// The input of PLL2 and PLL3: HSE, or HSI where MSI is the reset clock,
/// started if SYSCLK does not use it.
template <class T, class G>
void start_extra_source(G rcc) {
  using Pll = std::conditional_t<std::is_void_v<typename T::pll2>,
                                 typename T::pll3, typename T::pll2>;
  using S   = root_t<Pll>;
  using R   = root_t<typename T::sysclk>;
  static_assert(is_hse<S> or is_hsi<S> or
                  (is_msi<S> and T::family::starts_on_msi),
                "clock: PLL2, PLL3 input is HSI or HSE, or MSI on L4, L5");
  if constexpr (is_msi<S>) {
    static_assert(std::is_same_v<S, R> or
                    (not is_msi<R> and T::family::template hz<S>() ==
                                         T::family::template hz<reset>()),
                  "clock: PLL2 and PLL3 take MSI as SYSCLK has it, or as reset "
                  "leaves it");
  }
  static_assert(not is_pll<typename T::sysclk> or std::is_same_v<S, R>,
                "clock: PLL2 and PLL3 take pll_source, as PLL1 does");
  static_assert(not is_hsi<S> or hsi_div_of<S> == 0 or std::is_same_v<S, R>,
                "clock: hsi_div needs SYSCLK from HSI");
  if constexpr (is_hse<S> and not is_hse<R>) {
    start_hse<S>(rcc);
  }
  if constexpr (is_hsi<S> and T::family::starts_on_msi and not is_hsi<R>) {
    start_hsi(rcc);
  }
}

/// "pll2", "pll3".
template <unsigned I>
constexpr auto pll_name = stdx::ct_string{"pll"} + digit<I>;

/// RGE of a wide VCO's input: 2 to 4, 4 to 8, 8 to 16 MHz.
consteval auto wide_range(std::uint32_t ref) -> std::uint8_t {
  return ref < 4'000'000 ? 1 : ref < 8'000'000 ? 2 : 3;
}

/// The VCO of an H5 or H7 PLL2 or PLL3 from in, checked.
template <class Pll, std::uint32_t Min, std::uint32_t Max>
consteval auto wide_vco(std::uint32_t in) -> std::uint32_t {
  using P = pll_traits<Pll>;
  static_assert(P::template get<m, 0> >= 1 and P::template get<m, 0> <= 63,
                "clock: stm32_pll2_m, stm32_pll3_m is 1 to 63");
  static_assert(P::template get<n, 0> >= 4 and P::template get<n, 0> <= 512,
                "clock: stm32_pll2_n, stm32_pll3_n is 4 to 512");
  static_assert(P::template get<p, 0> <= 128 and
                  P::template get<q, 0> <= 128 and P::template get<r, 0> <= 128,
                "clock: a PLL2 or PLL3 divider is 1 to 128");
  auto const ref = in / P::template get<m, 1>;
  auto const vco = ref * P::template get<n, 4>;
  if (ref < 2'000'000 or ref > 16'000'000 or vco < Min or vco > Max) {
    invalid_clock_setting(); // PLL2, PLL3: in / m is 2 to 16 MHz, times n the
                             // VCO
  }
  return vco;
}

/// Roughly 1 us at up to 100 MHz, for steps the reference manual asks to space.
inline void short_delay() {
  for (int i = 0; i < 100; ++i) {
    asm volatile("nop");
  }
}

/// MSI range index for hz in a table of ranges.
template <std::size_t N>
consteval auto msi_range(std::uint32_t                       hz,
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

/// L4, L5, U0, WB, WL MSIRANGE: 100 kHz to 48 MHz.
inline constexpr std::array<std::uint32_t, 12> msi_ranges_l4{
  100'000,   200'000,   400'000,    800'000,    1'000'000,  2'000'000,
  4'000'000, 8'000'000, 16'000'000, 24'000'000, 32'000'000, 48'000'000};

/// @}
} // namespace erworks::stm32::clock
