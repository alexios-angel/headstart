// The concepts of iterators have to give the same answers as those of std.
// needs: c++20
#include "../../algorithms/kinds.hpp"
#include "../concepts_of.hpp"

#include <headstart/iterator.hpp>

#include <deque>
#include <forward_list>
#include <iterator>
#include <list>
#include <memory>
#include <optional>
#include <type_traits>
#include <vector>

namespace hs = headstart;

// The types below have only declarations, as nothing here runs. So they can't
// be in a namespace without a name.
namespace asked {
using concepts_of::ours;
using concepts_of::theirs;
template <class It, class Tag> using kind = kinds::walker<It, Tag>;

/// The types that belong to T, or void where there are none.
template <class T> struct our_types {
  template <class U>
  static auto value(int) -> hs::type_identity<hs::iter_value_t<U>>;
  template <class U> static auto value(...) -> hs::type_identity<void>;
  template <class U>
  static auto step(int) -> hs::type_identity<hs::iter_difference_t<U>>;
  template <class U> static auto step(...) -> hs::type_identity<void>;
  template <class U>
  static auto element(int) -> hs::type_identity<hs::iter_reference_t<U>>;
  template <class U> static auto element(...) -> hs::type_identity<void>;
  template <class U>
  static auto moved(int) -> hs::type_identity<hs::iter_rvalue_reference_t<U>>;
  template <class U> static auto moved(...) -> hs::type_identity<void>;
  template <class U>
  static auto common(int) -> hs::type_identity<hs::iter_common_reference_t<U>>;
  template <class U> static auto common(...) -> hs::type_identity<void>;
};
template <class T> struct their_types {
  template <class U>
  static auto value(int) -> hs::type_identity<std::iter_value_t<U>>;
  template <class U> static auto value(...) -> hs::type_identity<void>;
  template <class U>
  static auto step(int) -> hs::type_identity<std::iter_difference_t<U>>;
  template <class U> static auto step(...) -> hs::type_identity<void>;
  template <class U>
  static auto element(int) -> hs::type_identity<std::iter_reference_t<U>>;
  template <class U> static auto element(...) -> hs::type_identity<void>;
  template <class U>
  static auto moved(int) -> hs::type_identity<std::iter_rvalue_reference_t<U>>;
  template <class U> static auto moved(...) -> hs::type_identity<void>;
  template <class U>
  static auto common(int) -> hs::type_identity<std::iter_common_reference_t<U>>;
  template <class U> static auto common(...) -> hs::type_identity<void>;
};
template <class T> consteval bool has_same_types() {
  using a = our_types<T>;
  using b = their_types<T>;
  return std::is_same_v<decltype(a::template value<T>(0)),
                        decltype(b::template value<T>(0))> &&
         std::is_same_v<decltype(a::template step<T>(0)),
                        decltype(b::template step<T>(0))> &&
         std::is_same_v<decltype(a::template element<T>(0)),
                        decltype(b::template element<T>(0))> &&
         std::is_same_v<decltype(a::template moved<T>(0)),
                        decltype(b::template moved<T>(0))> &&
         std::is_same_v<decltype(a::template common<T>(0)),
                        decltype(b::template common<T>(0))>;
}
/// It is a class of its own so that an error names the type, and both numbers.
template <class T> struct like_std {
  static_assert(ours<T>() == theirs<T>());
  static_assert(has_same_types<T>());
  static constexpr bool value = true;
};
template <class... T>
inline constexpr bool all_like_std = (like_std<T>::value && ...);

struct incomplete;
static_assert(hs::indirectly_readable<incomplete *>);
static_assert(!hs::random_access_iterator<incomplete *>);
enum class color { red };
struct node {
  int value;
};
/// Such as the elements of a map: nothing can be assigned to it.
struct entry {
  const int key;
  int value;
};
/// Only what a C++20 iterator needs that reads each element once.
struct reads_once {
  using value_type = int;
  using difference_type = long;
  int operator*() const;
  reads_once &operator++();
  void operator++(int);
};
/// The same, and it can't be copied.
struct only_moves : reads_once {
  only_moves(only_moves &&) = default;
  only_moves &operator=(only_moves &&) = default;
  only_moves &operator++();
  void operator++(int);
};
/// Without a tag in one of its bases, it is what its operators can do.
template <class Value, class... Names> struct jumps : Names... {
  using value_type = Value;
  using difference_type = long;
  int &operator*() const;
  int &operator[](long) const;
  jumps &operator++();
  jumps operator++(int);
  jumps &operator--();
  jumps operator--(int);
  jumps &operator+=(long);
  jumps &operator-=(long);
  jumps operator+(long) const;
  jumps operator-(long) const;
  long operator-(const jumps &) const;
  friend jumps operator+(long, const jumps &it) { return it; }
  auto operator<=>(const jumps &) const = default;
};
struct side_by_side {
  using iterator_concept = std::contiguous_iterator_tag;
  auto operator<=>(const side_by_side &) const = default;
};
struct with_an_address : side_by_side {
  int *operator->() const;
};
/// Gives values, but says that it can do more than read them once.
struct gives_values {
  using iterator_category = std::input_iterator_tag;
  using iterator_concept = std::random_access_iterator_tag;
  using value_type = int;
  using difference_type = int;
  int operator*() const;
  gives_values &operator++();
  gives_values operator++(int);
  gives_values &operator--();
  gives_values operator--(int);
  bool operator==(const gives_values &) const;
};
struct with_element_type {
  using element_type = const int;
  const int &operator*() const;
};
struct with_two_names : with_element_type {
  using value_type = int;
};
struct with_two_types : with_element_type {
  using value_type = long;
};
struct counts_without_a_name {
  friend unsigned operator-(counts_without_a_name, counts_without_a_name);
};
/// Its difference has no sign.
struct counts_up : reads_once {
  using difference_type = unsigned;
  counts_up &operator++();
  void operator++(int);
};
struct has_own_move {
  using value_type = int;
  using difference_type = int;
  int &operator*() const;
  has_own_move &operator++();
  has_own_move operator++(int);
  bool operator==(const has_own_move &) const;
  friend int iter_move(const has_own_move &) { return 7; }
};

static_assert(
    all_like_std<int *, const int *, volatile int *, const volatile int *,
                 int *const, int **, const int **, int (*)[3], node *,
                 const node *, entry *>);
static_assert(all_like_std<int, const int, unsigned, unsigned char, long long,
                           bool, char, double, color, node, int &, int *&,
                           int[3], const int[3], void>);
// There is nothing behind a pointer to void. Clang before 16 has only a warning
// for it.
template <class T>
concept has_an_element = requires(T it) { hs::ranges::iter_move(it); };
static_assert(has_an_element<int *> && !has_an_element<void *> &&
              !has_an_element<const void *const>);
static_assert(ours<void *>() == theirs<void *>());
static_assert(ours<const void *>() == theirs<const void *>());
// libstdc++ has another iter_rvalue_reference_t for functions, which are no
// elements anyway.
static_assert(ours<int (*)()>() == theirs<int (*)()>());
static_assert(ours<int()>() == theirs<int()>());
static_assert(all_like_std<
              std::vector<int>::iterator, std::vector<int>::const_iterator,
              std::vector<node>::iterator, std::deque<int>::iterator,
              std::list<int>::iterator, std::forward_list<int>::const_iterator,
              std::vector<bool>::iterator>);
static_assert(
    all_like_std<std::istream_iterator<int>, std::ostream_iterator<int>,
                 std::back_insert_iterator<std::vector<int>>,
                 std::insert_iterator<std::list<int>>>);
static_assert(all_like_std<std::unique_ptr<int>, const std::unique_ptr<int>,
                           std::shared_ptr<const int>, std::optional<int>>);
static_assert(all_like_std<reads_once, only_moves, jumps<int>, gives_values,
                           with_element_type, with_two_names, with_two_types,
                           counts_without_a_name, counts_up, has_own_move>);
// It can't be contiguous when nobody can say where its elements are, or when
// they are something else than their values.
static_assert(all_like_std<jumps<int, with_an_address>>);
static_assert(hs::contiguous_iterator<jumps<int, with_an_address>>);
static_assert(all_like_std<jumps<long, with_an_address>>);
static_assert(!hs::contiguous_iterator<jumps<long, with_an_address>>);
static_assert(hs::random_access_iterator<jumps<int, side_by_side>>);
static_assert(!hs::contiguous_iterator<jumps<int, side_by_side>>);
static_assert(all_like_std<kind<int, std::input_iterator_tag>,
                           kind<int, std::forward_iterator_tag>,
                           kind<const int, std::bidirectional_iterator_tag>,
                           kind<int, std::random_access_iterator_tag>>);
#if __cplusplus > 202002L && !(defined(__clang__) && __clang_major__ < 16)
static_assert(
    all_like_std<std::move_iterator<int *>, std::reverse_iterator<const int *>,
                 std::counted_iterator<std::list<int>::iterator>>);
#endif

// The functions that take elements.
template <class F, class It> consteval unsigned our_calls() {
  unsigned bits = 0;
  bits |= hs::indirectly_unary_invocable<F, It> ? 1U : 0U;
  bits |= hs::indirectly_regular_unary_invocable<F, It> ? 2U : 0U;
  bits |= hs::indirect_unary_predicate<F, It> ? 4U : 0U;
  bits |= hs::indirect_binary_predicate<F, It, It> ? 8U : 0U;
  bits |= hs::indirect_equivalence_relation<F, It> ? 0x10U : 0U;
  bits |= hs::indirect_strict_weak_order<F, It> ? 0x20U : 0U;
  bits |= hs::indirectly_comparable<It, It, F> ? 0x40U : 0U;
  bits |= hs::sortable<It, F> ? 0x80U : 0U;
  return bits;
}
template <class F, class It> consteval unsigned their_calls() {
  unsigned bits = 0;
  bits |= std::indirectly_unary_invocable<F, It> ? 1U : 0U;
  bits |= std::indirectly_regular_unary_invocable<F, It> ? 2U : 0U;
  bits |= std::indirect_unary_predicate<F, It> ? 4U : 0U;
  bits |= std::indirect_binary_predicate<F, It, It> ? 8U : 0U;
  bits |= std::indirect_equivalence_relation<F, It> ? 0x10U : 0U;
  bits |= std::indirect_strict_weak_order<F, It> ? 0x20U : 0U;
  bits |= std::indirectly_comparable<It, It, F> ? 0x40U : 0U;
  bits |= std::sortable<It, F> ? 0x80U : 0U;
  return bits;
}
template <class It, class... F> consteval bool calls_like_std() {
  return ((our_calls<F, It>() == their_calls<F, It>()) && ...);
}
using is_even = bool (*)(int);
using changes = bool (*)(int &);
using takes_two = bool (*)(int, int);
using takes_long = kinds::answer (*)(const long &);
using gives_nothing = void (*)(int);
/// Takes the elements of a const int *, but not an int of its own.
struct only_reads {
  bool operator()(const int &) const;
  bool operator()(const int &, const int &) const;
  bool operator()(int &) const = delete;
  bool operator()(const int &, int &) const = delete;
};
static_assert(calls_like_std<int *, is_even, changes, takes_two, takes_long,
                             gives_nothing, int, hs::ranges::less>());
static_assert(
    calls_like_std<const int *, is_even, changes, takes_two, takes_long,
                   gives_nothing, only_reads, hs::ranges::less>());
static_assert(calls_like_std<std::vector<bool>::iterator, is_even, changes,
                             takes_two, hs::ranges::less>());
static_assert(calls_like_std<reads_once, is_even, changes, takes_two>());

/// The end of a const int *. Its - doesn't count steps if Size says so.
enum class counts { yes, no };
template <counts Size> struct far_away {
  friend hs::ptrdiff_t operator-(const int *, far_away) { return 0; }
  friend hs::ptrdiff_t operator-(far_away, const int *) { return 0; }
  friend bool operator==(const int *, far_away) { return true; }
};
} // namespace asked
template <>
inline constexpr bool hs::disable_sized_sentinel_for<
    asked::far_away<asked::counts::no>, const int *> = true;
namespace asked {
static_assert(hs::sized_sentinel_for<far_away<counts::yes>, const int *>);
static_assert(hs::sentinel_for<far_away<counts::no>, const int *>);
static_assert(!hs::sized_sentinel_for<far_away<counts::no>, const int *>);

static_assert(
    std::is_same_v<hs::indirect_result_t<takes_two, int *, long *>, bool>);
using by_value = hs::projected<node *, int node::*>;
static_assert(std::is_same_v<hs::iter_value_t<by_value>, int>);
static_assert(std::is_same_v<hs::iter_reference_t<by_value>, int &>);
static_assert(std::is_same_v<hs::iter_difference_t<by_value>, hs::ptrdiff_t>);
static_assert(hs::sortable<node *, hs::ranges::less, int node::*>);
static_assert(!hs::sortable<node *>);
static_assert(!hs::sortable<const node *, hs::ranges::less, int node::*>);
} // namespace asked

TEST(iterator, concepts_are_asked_only_while_compiling) {}
