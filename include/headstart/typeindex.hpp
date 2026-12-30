#ifndef HEADSTART_TYPEINDEX_HPP
#define HEADSTART_TYPEINDEX_HPP

#include "detail/hash.hpp"
#include "detail/relations.hpp"
#include "detail/type_info.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// A type as a value that can be compared, sorted and looked up. Without any
/// C++ library a program has no typeid, and this header is empty.

#if __has_include(<typeinfo>)

namespace headstart {
inline namespace HEADSTART_ABI {

/// What typeid(T) gives, but it can be copied. The order of two types is
/// another one in each program, so only == works in a constant.
class type_index {
public:
  constexpr type_index(const std::type_info &type) noexcept : type_(&type) {}

  [[nodiscard]] size_t hash_code() const noexcept { return type_->hash_code(); }
  [[nodiscard]] const char *name() const noexcept { return type_->name(); }

  [[nodiscard]] friend constexpr bool operator==(const type_index &a,
                                                 const type_index &b) noexcept {
    return a.type_ == b.type_ ||
           (!__builtin_is_constant_evaluated() && *a.type_ == *b.type_);
  }
  [[nodiscard]] friend constexpr bool operator!=(const type_index &a,
                                                 const type_index &b) noexcept {
    return !(a == b);
  }
  [[nodiscard]] friend bool operator<(const type_index &a,
                                      const type_index &b) noexcept {
    return a.type_->before(*b.type_);
  }
  [[nodiscard]] friend bool operator>(const type_index &a,
                                      const type_index &b) noexcept {
    return b < a;
  }
  [[nodiscard]] friend bool operator<=(const type_index &a,
                                       const type_index &b) noexcept {
    return !(b < a);
  }
  [[nodiscard]] friend bool operator>=(const type_index &a,
                                       const type_index &b) noexcept {
    return !(a < b);
  }
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  template <class None = int>
  [[nodiscard]] auto operator<=>(const type_index &other) const noexcept
      -> detail::known<std::strong_ordering, None> {
    using order = typename detail::later<std::strong_ordering, None>::type;
    return *this == other  ? order::equal
           : *this < other ? order::less
                           : order::greater;
  }
#endif

private:
  const std::type_info *type_;
};

template <> struct hash<type_index> {
  [[nodiscard]] size_t operator()(const type_index &type) const noexcept {
    return type.hash_code();
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
