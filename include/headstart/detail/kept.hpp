#ifndef HEADSTART_DETAIL_KEPT_HPP
#define HEADSTART_DETAIL_KEPT_HPP

#include "construct.hpp"
#include "type_info.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Room for a value whose type only its maker knows. function and any are made
/// of this.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A value in memory of its own.
struct kept_base {};
template <class T> struct kept_box : kept_base {
  T value;
  template <class... Args>
  constexpr explicit kept_box(int, Args &&...args)
      : value(static_cast<Args &&>(args)...) {}
  kept_box(const kept_box &) = delete;
  kept_box &operator=(const kept_box &) = delete;
  // In a constant, Visual Studio finds only one that is written.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 ~kept_box() {}
};

/// Where the value is. A small one is in the bytes.
union kept_space {
  kept_base *box = nullptr;
  alignas(void *) unsigned char bytes[2 * sizeof(void *)];
};

/// What there is to know about the type of the value.
struct kept_facts {
  void (*copy)(kept_space &to, const kept_space &from);
  void (*destroy)(kept_space &);
  bool is_small;
  bool is_nothing;
  /// Nothing in a file without RTTI. It has a place all the same, because other
  /// files of the program may have RTTI.
  const std::type_info *type;

  /// Whether the space is all that has to be copied and moved, and nothing has
  /// to be ended.
  [[nodiscard]] constexpr bool is_only_bytes() const noexcept {
    return is_nothing || (is_small && !__builtin_is_constant_evaluated());
  }
};

#ifdef __cpp_rtti
/// The type that these facts are about, or void.
constexpr const std::type_info &type_behind(const kept_facts *facts) noexcept {
  return facts != nullptr && facts->type != nullptr ? *facts->type
                                                    : typeid(void);
}
#endif

/// How a T is kept. A small one that is only bytes stays inside. All others,
/// and in a constant the small ones too, get memory of their own. If the owner
/// can do without the object, one without data isn't kept at all.
template <class T, bool CanDoWithout> struct HEADSTART_ONE_PER_PROGRAM kept {
  static constexpr bool is_nothing = CanDoWithout && __is_empty(T) &&
                                     __is_trivially_copyable(T) &&
                                     __is_trivially_constructible(T);
  static constexpr bool is_small = __is_trivially_copyable(T) &&
                                   sizeof(T) <= sizeof(kept_space) &&
                                   alignof(T) <= alignof(kept_space);

  static constexpr T &at(const kept_space &space) noexcept {
    if constexpr (is_small) {
      if (!__builtin_is_constant_evaluated()) {
        return *reinterpret_cast<T *>(const_cast<unsigned char *>(space.bytes));
      }
    }
    return static_cast<kept_box<T> *>(space.box)->value;
  }
  template <class... Args>
  static constexpr void make([[maybe_unused]] kept_space &space,
                             [[maybe_unused]] Args &&...args) {
    if constexpr (is_small && !is_nothing) {
      if (!__builtin_is_constant_evaluated()) {
        ::new (placement{}, static_cast<void *>(space.bytes))
            T(static_cast<Args &&>(args)...);
        return;
      }
    }
    if constexpr (!is_nothing) {
      space.box = new kept_box<T>(0, static_cast<Args &&>(args)...);
    }
  }
  static constexpr void copy(kept_space &to, const kept_space &from) {
    kept::make(to, static_cast<const T &>(kept::at(from)));
  }
  static constexpr void destroy(kept_space &space) {
    delete static_cast<kept_box<T> *>(space.box);
  }
  static constexpr kept_facts facts = {
      copy,       destroy, is_small, is_nothing,
#ifdef __cpp_rtti
      &typeid(T),
#else
      nullptr,
#endif
  };
  /// Whether these are the facts about a T. A DLL of Windows has facts of its
  /// own about it.
  static constexpr bool knows(const kept_facts *some) noexcept {
#ifdef __cpp_rtti
    if (!__builtin_is_constant_evaluated() && some != &facts) {
      return some != nullptr && some->type != nullptr &&
             *some->type == typeid(T);
    }
#endif
    return some == &facts;
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
