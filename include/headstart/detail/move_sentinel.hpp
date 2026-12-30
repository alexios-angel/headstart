#ifndef HEADSTART_DETAIL_MOVE_SENTINEL_HPP
#define HEADSTART_DETAIL_MOVE_SENTINEL_HPP

#include "iterator_concepts.hpp"
#include "move_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The end of a range of move_iterators, when it isn't one itself.

#if HEADSTART_CONCEPTS
namespace headstart {
inline namespace HEADSTART_ABI {

/// Another sentinel, made to be compared with a move_iterator.
template <semiregular S> class move_sentinel {
public:
  constexpr move_sentinel() : last_() {}
  constexpr explicit move_sentinel(S sentinel)
      : last_(static_cast<S &&>(sentinel)) {}
  template <class Other>
    requires convertible_to<const Other &, S>
  constexpr move_sentinel(const move_sentinel<Other> &other)
      : last_(other.base()) {}
  template <class Other>
    requires assignable_from<S &, const Other &>
  constexpr move_sentinel &operator=(const move_sentinel<Other> &other) {
    last_ = other.base();
    return *this;
  }
  [[nodiscard]] constexpr S base() const { return last_; }

private:
  S last_;
};

template <class It, sentinel_for<It> S>
  requires requires(const It &it, const S &last) {
    { it == last } -> convertible_to<bool>;
  }
[[nodiscard]] constexpr bool operator==(const move_iterator<It> &it,
                                        const move_sentinel<S> &last) {
  return it.base() == last.base();
}
template <class It, sized_sentinel_for<It> S>
[[nodiscard]] constexpr iter_difference_t<It>
operator-(const move_sentinel<S> &last, const move_iterator<It> &it) {
  return last.base() - it.base();
}
template <class It, sized_sentinel_for<It> S>
[[nodiscard]] constexpr iter_difference_t<It>
operator-(const move_iterator<It> &it, const move_sentinel<S> &last) {
  return it.base() - last.base();
}

} // namespace HEADSTART_ABI
} // namespace headstart
#endif

#endif
