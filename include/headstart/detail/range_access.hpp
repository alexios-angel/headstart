#ifndef HEADSTART_DETAIL_RANGE_ACCESS_HPP
#define HEADSTART_DETAIL_RANGE_ACCESS_HPP

#include "initializer_list.hpp"
#include "reverse_iterator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// begin(v), size(v) and the like, for containers and arrays.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Where a container or an array begins, and where it ends.
template <class C, class... Never>
[[nodiscard]] constexpr auto
begin(C &c, detail::never<Never>...) noexcept(noexcept(c.begin()))
    -> decltype(c.begin()) {
  return c.begin();
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
begin(const C &c, detail::never<Never>...) noexcept(noexcept(c.begin()))
    -> decltype(c.begin()) {
  return c.begin();
}
template <class T, size_t N, class... Never>
[[nodiscard]] constexpr T *begin(T (&array)[N],
                                 detail::never<Never>...) noexcept {
  return array;
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
end(C &c, detail::never<Never>...) noexcept(noexcept(c.end()))
    -> decltype(c.end()) {
  return c.end();
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
end(const C &c, detail::never<Never>...) noexcept(noexcept(c.end()))
    -> decltype(c.end()) {
  return c.end();
}
template <class T, size_t N, class... Never>
[[nodiscard]] constexpr T *end(T (&array)[N],
                               detail::never<Never>...) noexcept {
  return array + N;
}
/// The same for iterators that only read.
template <class C, class... Never>
[[nodiscard]] constexpr auto
cbegin(const C &c,
       detail::never<Never>...) noexcept(noexcept(headstart::begin(c)))
    -> decltype(headstart::begin(c)) {
  return headstart::begin(c);
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
cend(const C &c, detail::never<Never>...) noexcept(noexcept(headstart::end(c)))
    -> decltype(headstart::end(c)) {
  return headstart::end(c);
}

/// The same from the back to the front.
template <class C, class... Never>
[[nodiscard]] constexpr auto
rbegin(C &c, detail::never<Never>...) noexcept(noexcept(c.rbegin()))
    -> decltype(c.rbegin()) {
  return c.rbegin();
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
rbegin(const C &c, detail::never<Never>...) noexcept(noexcept(c.rbegin()))
    -> decltype(c.rbegin()) {
  return c.rbegin();
}
template <class T, size_t N, class... Never>
[[nodiscard]] constexpr reverse_iterator<T *>
rbegin(T (&array)[N], detail::never<Never>...) noexcept {
  return reverse_iterator<T *>(array + N);
}
template <class T, class... Never>
[[nodiscard]] constexpr reverse_iterator<const T *>
rbegin(std::initializer_list<T> list, detail::never<Never>...) noexcept {
  return reverse_iterator<const T *>(list.end());
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
rend(C &c, detail::never<Never>...) noexcept(noexcept(c.rend()))
    -> decltype(c.rend()) {
  return c.rend();
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
rend(const C &c, detail::never<Never>...) noexcept(noexcept(c.rend()))
    -> decltype(c.rend()) {
  return c.rend();
}
template <class T, size_t N, class... Never>
[[nodiscard]] constexpr reverse_iterator<T *>
rend(T (&array)[N], detail::never<Never>...) noexcept {
  return reverse_iterator<T *>(array);
}
template <class T, class... Never>
[[nodiscard]] constexpr reverse_iterator<const T *>
rend(std::initializer_list<T> list, detail::never<Never>...) noexcept {
  return reverse_iterator<const T *>(list.begin());
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
crbegin(const C &c,
        detail::never<Never>...) noexcept(noexcept(headstart::rbegin(c)))
    -> decltype(headstart::rbegin(c)) {
  return headstart::rbegin(c);
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
crend(const C &c,
      detail::never<Never>...) noexcept(noexcept(headstart::rend(c)))
    -> decltype(headstart::rend(c)) {
  return headstart::rend(c);
}

/// How many elements a container or an array has.
template <class C, class... Never>
[[nodiscard]] constexpr auto
size(const C &c, detail::never<Never>...) noexcept(noexcept(c.size()))
    -> decltype(c.size()) {
  return c.size();
}
template <class T, size_t N, class... Never>
[[nodiscard]] constexpr size_t size(const T (&)[N],
                                    detail::never<Never>...) noexcept {
  return N;
}
namespace detail {
/// The type of a size with a sign, or of a distance if that has more bits.
template <class Size>
using signed_size =
    decltype(true ? ptrdiff_t() : typename sign_pair<Size>::with_sign());
} // namespace detail
/// The same with a sign, so that it can be compared with an int.
template <class C, class... Never>
[[nodiscard]] constexpr auto
ssize(const C &c, detail::never<Never>...) noexcept(noexcept(c.size()))
    -> detail::signed_size<decltype(c.size())> {
  return static_cast<detail::signed_size<decltype(c.size())>>(c.size());
}
template <class T, size_t N, class... Never>
[[nodiscard]] constexpr ptrdiff_t ssize(const T (&)[N],
                                        detail::never<Never>...) noexcept {
  return static_cast<ptrdiff_t>(N);
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
empty(const C &c, detail::never<Never>...) noexcept(noexcept(c.empty()))
    -> decltype(c.empty()) {
  return c.empty();
}
template <class T, size_t N, class... Never>
[[nodiscard]] constexpr bool empty(const T (&)[N],
                                   detail::never<Never>...) noexcept {
  return false;
}
template <class T, class... Never>
[[nodiscard]] constexpr bool empty(std::initializer_list<T> list,
                                   detail::never<Never>...) noexcept {
  return list.size() == 0;
}

/// Where the elements are in memory, if they are side by side.
template <class C, class... Never>
[[nodiscard]] constexpr auto
data(C &c, detail::never<Never>...) noexcept(noexcept(c.data()))
    -> decltype(c.data()) {
  return c.data();
}
template <class C, class... Never>
[[nodiscard]] constexpr auto
data(const C &c, detail::never<Never>...) noexcept(noexcept(c.data()))
    -> decltype(c.data()) {
  return c.data();
}
template <class T, size_t N, class... Never>
[[nodiscard]] constexpr T *data(T (&array)[N],
                                detail::never<Never>...) noexcept {
  return array;
}
template <class T, class... Never>
[[nodiscard]] constexpr const T *data(std::initializer_list<T> list,
                                      detail::never<Never>...) noexcept {
  return list.begin();
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
