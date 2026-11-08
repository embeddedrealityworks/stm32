#pragma once

#include <conc/concurrency.hpp>

#include <concepts>
#include <cstdint>
#include <utility>

namespace erworks::stm32 {

// Saves PRIMASK and restores it on exit, so nested critical sections are safe.
struct [[nodiscard]] critical_section {
  critical_section() {
    asm volatile("mrs %0, primask\n cpsid i" : "=r"(primask) : : "memory");
  }
  ~critical_section() {
    asm volatile("msr primask, %0" : : "r"(primask) : "memory");
  }
  critical_section(critical_section const &) = delete;
  auto operator=(critical_section const &) -> critical_section & = delete;

private:
  std::uint32_t primask;
};

struct concurrency_policy {
  // Single core, global interrupt switch: the tag (first template arg) is ignored.
  template <typename = void, std::invocable F, std::predicate... Pred>
    requires(sizeof...(Pred) < 2)
  static auto call_in_critical_section(F &&f, Pred &&...pred)
    -> decltype(std::forward<F>(f)()) {
    while (true) {
      [[maybe_unused]] critical_section cs{};
      if ((... and pred())) {
        return std::forward<F>(f)();
      }
    }
  }
};

} // namespace erworks::stm32

template <>
inline auto conc::injected_policy<> = erworks::stm32::concurrency_policy{};

#if defined(__ARM_ARCH_6M__)
#include <conc/atomic.hpp>

namespace erworks::stm32 {
// Armv6-M has no exclusive loads/stores, so clang turns every atomic into an
// __atomic_* libcall that nothing provides. Single core: masking IRQs suffices.
struct atomic_policy {
  template <typename T>
  static auto load(T const &t, std::memory_order = std::memory_order_seq_cst) -> T {
    [[maybe_unused]] critical_section cs{};
    return t;
  }
  template <typename T>
  static auto store(T &t, T value, std::memory_order = std::memory_order_seq_cst) -> void {
    [[maybe_unused]] critical_section cs{};
    t = value;
  }
  template <typename T>
  static auto exchange(T &t, T value, std::memory_order = std::memory_order_seq_cst) -> T {
    [[maybe_unused]] critical_section cs{};
    return std::exchange(t, value);
  }
  template <typename T, typename Op>
  static auto fetch(T &t, Op op) -> T {
    [[maybe_unused]] critical_section cs{};
    return std::exchange(t, static_cast<T>(op(t)));
  }
  template <typename T>
  static auto fetch_add(T &t, T v, std::memory_order = std::memory_order_seq_cst) -> T {
    return fetch(t, [&](T old) { return old + v; });
  }
  template <typename T>
  static auto fetch_sub(T &t, T v, std::memory_order = std::memory_order_seq_cst) -> T {
    return fetch(t, [&](T old) { return old - v; });
  }
  template <typename T>
  static auto fetch_and(T &t, T v, std::memory_order = std::memory_order_seq_cst) -> T {
    return fetch(t, [&](T old) { return old & v; });
  }
  template <typename T>
  static auto fetch_or(T &t, T v, std::memory_order = std::memory_order_seq_cst) -> T {
    return fetch(t, [&](T old) { return old | v; });
  }
  template <typename T>
  static auto fetch_xor(T &t, T v, std::memory_order = std::memory_order_seq_cst) -> T {
    return fetch(t, [&](T old) { return old ^ v; });
  }
};
static_assert(::atomic::policy<atomic_policy>);
} // namespace erworks::stm32

template <>
inline auto atomic::injected_policy<> = erworks::stm32::atomic_policy{};
#endif
