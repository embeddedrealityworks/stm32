#pragma once

/// @defgroup atomic Atomics
/// Passed as ATOMIC_CFG by meson.build, so conc/atomic.hpp includes it at its
/// end in every translation unit, not only those that include <stm32/mcu.hpp>.

#if defined(__ARM_ARCH_6M__)
#include <stm32/common/concurrency.hpp>

#include <conc/atomic.hpp>

#include <atomic>
#include <utility>

namespace erworks::stm32 {
/// @addtogroup atomic
/// @{

/// Armv6-M has no exclusive loads/stores, so clang turns every atomic into an
/// __atomic_* libcall that nothing provides. Single core: masking IRQs
/// suffices.
struct atomic_policy {
  template <typename T>
  static auto load(T const &t, std::memory_order = std::memory_order_seq_cst)
    -> T {
    [[maybe_unused]] critical_section cs{};
    return t;
  }

  template <typename T>
  static auto store(T &t,
                    T  value,
                    std::memory_order = std::memory_order_seq_cst) -> void {
    [[maybe_unused]] critical_section cs{};
    t = value;
  }

  template <typename T>
  static auto exchange(T &t,
                       T  value,
                       std::memory_order = std::memory_order_seq_cst) -> T {
    [[maybe_unused]] critical_section cs{};
    return std::exchange(t, value);
  }

  template <typename T, typename Op>
  static auto fetch(T &t, Op op) -> T {
    [[maybe_unused]] critical_section cs{};
    return std::exchange(t, static_cast<T>(op(t)));
  }

  template <typename T>
  static auto
    fetch_add(T &t, T v, std::memory_order = std::memory_order_seq_cst) -> T {
    return fetch(t, [&](T old) {
      return old + v;
    });
  }

  template <typename T>
  static auto
    fetch_sub(T &t, T v, std::memory_order = std::memory_order_seq_cst) -> T {
    return fetch(t, [&](T old) {
      return old - v;
    });
  }

  template <typename T>
  static auto
    fetch_and(T &t, T v, std::memory_order = std::memory_order_seq_cst) -> T {
    return fetch(t, [&](T old) {
      return old & v;
    });
  }

  template <typename T>
  static auto fetch_or(T &t, T v, std::memory_order = std::memory_order_seq_cst)
    -> T {
    return fetch(t, [&](T old) {
      return old | v;
    });
  }

  template <typename T>
  static auto
    fetch_xor(T &t, T v, std::memory_order = std::memory_order_seq_cst) -> T {
    return fetch(t, [&](T old) {
      return old ^ v;
    });
  }
};

static_assert(::atomic::policy<atomic_policy>);
/// @}
} // namespace erworks::stm32

/// @cond INTERNAL
template <>
inline auto atomic::injected_policy<> = erworks::stm32::atomic_policy{};
/// @endcond
#endif
