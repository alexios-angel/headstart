#ifndef HEADSTART_DETAIL_FLAT_HPP
#define HEADSTART_DETAIL_FLAT_HPP

#include "bounds.hpp"
#include "container_layers.hpp"
#include "from_range.hpp"
#include "keyed_functions.hpp"
#include "operations.hpp"
#include "stable_sort.hpp"
#include "uses_allocator.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// What all flat containers have in common. Their elements are in other
/// containers such as a vector, sorted by their keys.
///
/// Those are the rows: one of keys, and for a map another one of values. A
/// class of rows is all that a new kind of flat container needs. It names its
/// types, and has:
///
///     keys                        the container of the keys
///     each(step, others...)       calls step(container, its others...) for
///                                 each container
///     place(number)               an iterator to an element. They are counted
///                                 from 0
///     append(first, last)         adds elements at the end, in any order
///     insert(number, parts...)    adds one in front of another one
///     take_back(number)           what is to do if insert() has failed
///     sort_in(sorted, less)       puts all in order, if so many are already.
///                                 False if it has no memory for that
///     none(alloc...)              rows without elements
///     made_of(rows, alloc...)     the same elements, with an allocator
///     stays_whole()               whether nothing else has changed then
///     max_size(), takes<Alloc>, begins_quietly(), swaps_quietly()

namespace headstart {
inline namespace HEADSTART_ABI {

/// Says that what comes next is sorted, and no key is there twice, so that a
/// flat container needn't look: `flat_set<int> s(sorted_unique, {1, 2, 3});`.
struct sorted_unique_t {
  explicit sorted_unique_t() = default;
};
inline constexpr sorted_unique_t sorted_unique{};
/// Says that what comes next is sorted, where many may have the same key.
struct sorted_equivalent_t {
  explicit sorted_equivalent_t() = default;
};
inline constexpr sorted_equivalent_t sorted_equivalent{};

template <class, class> class vector;
template <class, class> class deque;

namespace detail {

/// Watches over a flat container while its elements are out of order. If an
/// exception ends the function, it calls repair(number).
template <class Flat> class order_guard {
public:
  explicit constexpr order_guard(Flat &watched, ptrdiff_t number = -1) noexcept
      : watched_(__builtin_addressof(watched)), number_(number) {}
  order_guard(const order_guard &) = delete;
  order_guard &operator=(const order_guard &) = delete;
  HEADSTART_CONSTEXPR20 ~order_guard() {
    if (watched_ != nullptr) {
      watched_->repair(number_);
    }
  }
  /// All is in order again.
  constexpr void leave() noexcept { watched_ = nullptr; }

private:
  Flat *watched_;
  ptrdiff_t number_;
};

// Whether a container is as before if an element can't be inserted, as long as
// moves can't fail. Nobody knows it about the containers of others.
template <class> inline constexpr bool stays_whole = false;
template <class T, class Alloc>
inline constexpr bool stays_whole<vector<T, Alloc>> = true;
template <class T, class Alloc>
inline constexpr bool stays_whole<deque<T, Alloc>> = true;

/// Moves an element of a row to the place of another one.
template <class Row>
constexpr void move_over(Row &row, ptrdiff_t from, ptrdiff_t to) {
  const auto first = row.begin();
  first[to] = static_cast<typename Row::value_type &&>(first[from]);
}
/// Moves an element forward to another place, and all between them one back.
template <class Row>
constexpr void move_forward(Row &row, ptrdiff_t from, ptrdiff_t to) {
  using value = typename Row::value_type;
  const auto first = row.begin();
  value moved(static_cast<value &&>(first[from]));
  headstart::move_backward(first + to, first + from, first + (from + 1));
  first[to] = static_cast<value &&>(moved);
}

/// The elements of a flat container, and what finds, adds and takes them away.
/// `Many` says whether several of them may have the same key.
///
/// If a function fails, the elements are as before when only one was to be
/// added to a vector or a deque, and moves can't fail. Otherwise there are none
/// afterwards, as the standard allows, because nobody knows their order.
template <class Rows, class Less, class Many> class flat_elements {
  template <class> friend class order_guard;

  /// Where an element with some key is, or where it belongs.
  struct spot {
    ptrdiff_t number;
    bool is_taken;
  };

  static_assert(is_same_v<iter_reference<typename Rows::const_iterator>,
                          typename Rows::const_reference>,
                "vector<bool> can't be a container here, as its elements have "
                "no addresses");

public:
  using value_type = typename Rows::value_type;
  using key_type = typename Rows::key_type;

protected:
  static constexpr bool is_set = is_same_v<key_type, value_type>;
  static constexpr bool is_unique = !Many::value;
  static constexpr bool swaps_quietly() noexcept {
    return Rows::swaps_quietly() && is_nothrow_swappable_v<Less>;
  }
  /// Whether the constructor without arguments never throws. The containers
  /// say so, too, because Visual Studio 2019 doesn't always find it out.
  [[nodiscard]] static constexpr bool begins_quietly() noexcept {
    return Rows::begins_quietly() && is_nothrow_constructible_v<Less>;
  }
  using rows = Rows;
  using in_order =
      conditional_t<is_unique, sorted_unique_t, sorted_equivalent_t>;
  template <class K>
  using key_arg =
      typename key_argument<is_transparent<Less>>::template type<K, key_type>;
  /// Keeps a constructor out if the containers don't take this allocator. It is
  /// also there without one.
  template <class... A>
  static constexpr bool fits =
      sizeof...(A) < 2 && (Rows::template takes<A> && ...);
  template <class... A> using if_fits = enable_if_t<fits<A...>, int>;
  /// Keeps a function out that needs a U of these arguments if there can't be
  /// one.
  template <class U, class... Args>
  using if_makes = enable_if_t<is_constructible_v<U, Args...>, int>;

public:
  using iterator = typename Rows::iterator;
  using const_iterator = typename Rows::const_iterator;
  using reverse_iterator = headstart::reverse_iterator<iterator>;
  using const_reverse_iterator = headstart::reverse_iterator<const_iterator>;
  using reference = typename Rows::reference;
  using const_reference = typename Rows::const_reference;
  using size_type = typename Rows::size_type;
  using difference_type = typename Rows::difference_type;
  using key_compare = Less;
  using value_compare =
      conditional_t<is_set, Less, pair_compare<const_reference, Less>>;

  template <class R = Rows, if_begin<R, Less> = 0>
  HEADSTART_CONSTEXPR20 flat_elements() noexcept(begins_quietly())
      : rows_(), less_() {}
  HEADSTART_CONSTEXPR20 flat_elements(const Less &less)
      : rows_(), less_(less) {}
  template <class A>
  HEADSTART_CONSTEXPR20 flat_elements(const Less &less, const A &alloc)
      : rows_(Rows::none(alloc)), less_(less) {}
  /// Takes the containers themselves.
  HEADSTART_CONSTEXPR20 flat_elements(Rows &&from, const Less &less,
                                      bool is_sorted)
      : rows_(static_cast<Rows &&>(from)), less_(less) {
    if (!is_sorted) {
      settle(0);
    }
  }
  flat_elements(const flat_elements &) = default;
  template <class A>
  HEADSTART_CONSTEXPR20 flat_elements(const flat_elements &other,
                                      const A &alloc)
      : rows_(Rows::made_of(other.rows_, alloc)), less_(other.less_) {}
  /// The other one is empty afterwards.
  HEADSTART_CONSTEXPR20 flat_elements(flat_elements &&other) noexcept(
      is_nothrow_constructible_v<Rows, Rows> &&
      is_nothrow_constructible_v<Less, const Less &>)
      : rows_(take_rows(other)), less_(other.less_) {}
  template <class A>
  HEADSTART_CONSTEXPR20 flat_elements(flat_elements &&other, const A &alloc)
      : rows_(take_rows(other, alloc)), less_(other.less_) {}
  ~flat_elements() = default;

  HEADSTART_CONSTEXPR20 flat_elements &operator=(const flat_elements &other) {
    order_guard<flat_elements> guard(*this);
    rows_ = other.rows_;
    less_ = other.less_;
    guard.leave();
    return *this;
  }
  HEADSTART_CONSTEXPR20 flat_elements &
  operator=(flat_elements &&other) noexcept(
      detail::assigns_quietly<Rows &, Rows> &&
      detail::assigns_quietly<Less &, const Less &>) {
    const order_guard<flat_elements> emptied(other);
    order_guard<flat_elements> guard(*this);
    rows_ = static_cast<Rows &&>(other.rows_);
    less_ = other.less_;
    guard.leave();
    return *this;
  }
  HEADSTART_CONSTEXPR20 void
  swap_elements(flat_elements &other) noexcept(swaps_quietly()) {
    order_guard<flat_elements> guard(*this);
    order_guard<flat_elements> other_guard(other);
    rows_.each([](auto &a, auto &b) { detail::swap_values(a, b); },
               other.rows_);
    detail::swap_values(less_, other.less_);
    guard.leave();
    other_guard.leave();
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator begin() noexcept {
    return rows_.place(0);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator begin() const noexcept {
    return rows_.place(0);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator end() noexcept {
    return rows_.place(count_all());
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator end() const noexcept {
    return rows_.place(count_all());
  }
  /// How many elements there are.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type size() const noexcept {
    return rows_.keys.size();
  }
  /// Takes all elements away.
  HEADSTART_CONSTEXPR20 void clear() noexcept {
    rows_.each([](auto &row) { row.clear(); });
  }

  /// What compares two keys, and what compares two elements by their keys.
  [[nodiscard]] HEADSTART_CONSTEXPR20 key_compare key_comp() const {
    return less_;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 value_compare value_comp() const {
    return value_compare(less_);
  }

  /// How many elements have this key.
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type
  count(const key_arg<K> &key) const {
    const auto numbers = numbers_of(key);
    return static_cast<size_type>(numbers.second - numbers.first);
  }
  /// The first element whose key isn't smaller than this one.
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator
  lower_bound(const key_arg<K> &key) {
    return rows_.place(lower(key));
  }
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator
  lower_bound(const key_arg<K> &key) const {
    return rows_.place(lower(key));
  }
  /// The first element whose key is greater than this one.
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator
  upper_bound(const key_arg<K> &key) {
    return rows_.place(upper(key, count_all()));
  }
  template <class K = key_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator
  upper_bound(const key_arg<K> &key) const {
    return rows_.place(upper(key, count_all()));
  }

protected:
  [[nodiscard]] constexpr const Rows &get_rows() const noexcept {
    return rows_;
  }
  /// The rows of another container, which has none afterwards.
  template <class... A>
  [[nodiscard]] static HEADSTART_CONSTEXPR20 Rows
  take_rows(flat_elements &other, const A &...alloc) {
    const order_guard<flat_elements> emptied(other);
    return Rows::made_of(static_cast<Rows &&>(other.rows_), alloc...);
  }
  /// Takes these in place of the old ones. They have to be sorted.
  HEADSTART_CONSTEXPR20 void set_rows(Rows &&sorted) {
    order_guard<flat_elements> guard(*this);
    rows_ = static_cast<Rows &&>(sorted);
    guard.leave();
  }

  /// For the layers above: the places of elements with a key.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator find_place(const K &key) {
    return rows_.place(number_of(key));
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator
  find_place(const K &key) const {
    return rows_.place(number_of(key));
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 pair<iterator, iterator>
  places_of(const K &key) {
    const auto numbers = numbers_of(key);
    return {rows_.place(numbers.first), rows_.place(numbers.second)};
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 pair<const_iterator, const_iterator>
  places_of(const K &key) const {
    const auto numbers = numbers_of(key);
    return {rows_.place(numbers.first), rows_.place(numbers.second)};
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 ptrdiff_t
  place_of(const_iterator where) const noexcept {
    return where - begin();
  }

  /// Where a new element with this key belongs: behind all with the same key.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot find_spot(const K &key) const {
    const ptrdiff_t all = count_all();
    if (all == 0 || follow(key_at(all - 1), key)) {
      return {all, false}; // Keys often come in order.
    }
    if constexpr (is_unique) {
      return find_equal(key);
    } else {
      return {upper(key, all), false};
    }
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot find_spot(decltype(nullptr),
                                                     const K &key) const {
    return find_spot(key);
  }
  /// The same as near to an element as possible.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot find_spot(ptrdiff_t near,
                                                     const K &key) const {
    const bool is_behind = near == 0 || follow(key_at(near - 1), key);
    const bool is_before = near == count_all() || follow(key, key_at(near));
    if (is_behind && is_before) {
      return {near, false};
    }
    return is_unique || !is_behind ? find_spot(key) : spot{lower(key), false};
  }

  /// Puts an element of these parts there, unless another one is in the way.
  template <class... Parts>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> put(const spot &at,
                                                 Parts &&...parts) {
    if (!at.is_taken) {
      order_guard<flat_elements> guard(*this, at.number);
      rows_.insert(at.number, static_cast<Parts &&>(parts)...);
      guard.leave();
    }
    return {rows_.place(at.number), !at.is_taken};
  }
  /// The same with an element of these arguments. It is made before any other
  /// one moves, because they may be parts of others.
  template <class... Args>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> emplace_at(const spot &at,
                                                        Args &&...args) {
    if (at.is_taken) {
      return {rows_.place(at.number), false};
    }
    value_type made(static_cast<Args &&>(args)...);
    return put(at, static_cast<value_type &&>(made));
  }
  /// Looks for the key first if it is among the arguments. Otherwise there has
  /// to be an element before there is a key.
  template <class Near, class... Args>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> add(Near near, Args &&...args) {
    using key = key_among<is_set, key_type, remove_cvref_t<Args>...>;
    if constexpr (key::is_there) {
      return emplace_at(find_spot(near, key::of(args...)),
                        static_cast<Args &&>(args)...);
    } else {
      value_type made(static_cast<Args &&>(args)...);
      using key_in = conditional_t<is_set, first_is_key, first_of_pair_is_key>;
      return put(find_spot(near, key_in::of(made)),
                 static_cast<value_type &&>(made));
    }
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void add_from(From first, End last) {
    order_guard<flat_elements> guard(*this);
    const ptrdiff_t old = count_all();
    rows_.append(first, last);
    settle(old);
    guard.leave();
  }

  /// Takes the elements from one number up to another one away.
  HEADSTART_CONSTEXPR20 void cut(ptrdiff_t from, ptrdiff_t to) {
    order_guard<flat_elements> guard(*this);
    rows_.each(
        [&](auto &row) { row.erase(row.begin() + from, row.begin() + to); });
    guard.leave();
  }
  /// The same for one element or for all between two places.
  HEADSTART_CONSTEXPR20 void drop(const_iterator one) { drop(one, one + 1); }
  HEADSTART_CONSTEXPR20 void drop(const_iterator first, const_iterator last) {
    cut(place_of(first), place_of(last));
  }
  /// Takes all elements away but those for which passes(number, kept) holds,
  /// and says how many there were. `kept` is how many have passed before.
  template <class Test> HEADSTART_CONSTEXPR20 size_type keep_if(Test passes) {
    order_guard<flat_elements> guard(*this);
    const ptrdiff_t all = count_all();
    ptrdiff_t kept = 0;
    while (kept != all && passes(kept, kept)) {
      ++kept; // These stay where they are.
    }
    ptrdiff_t i = kept + 1;
    const auto move = [&](auto &row) { detail::move_over(row, i, kept); };
    for (; i < all; ++i) {
      if (passes(i, kept)) {
        rows_.each(move);
        ++kept;
      }
    }
    guard.leave();
    cut(kept, all);
    return static_cast<size_type>(all - kept);
  }

private:
  [[nodiscard]] HEADSTART_CONSTEXPR20 ptrdiff_t count_all() const noexcept {
    return static_cast<ptrdiff_t>(rows_.keys.size());
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const key_type &
  key_at(ptrdiff_t number) const {
    return rows_.keys.begin()[number];
  }
  /// Whether an element with the second key may come right behind one with the
  /// first key.
  template <class A, class B>
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool follow(const A &a,
                                                  const B &b) const {
    return is_unique ? detail::truth(less_(a, b)) : !detail::truth(less_(b, a));
  }

  /// The number of the first element whose key isn't smaller, and of the first
  /// one of the first `count` whose key is greater.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 ptrdiff_t lower(const K &key) const {
    const auto first = rows_.keys.begin();
    return detail::find_lower(first, count_all(), key, less_) - first;
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 ptrdiff_t upper(const K &key,
                                                      ptrdiff_t count) const {
    const auto first = rows_.keys.begin();
    return detail::find_upper(first, count, key, less_) - first;
  }
  /// The first element with this key, or the place in front of which it would
  /// be.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot find_equal(const K &key) const {
    const ptrdiff_t at = lower(key);
    return {at, at != count_all() && !detail::truth(less_(key, key_at(at)))};
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 ptrdiff_t number_of(const K &key) const {
    const spot at = find_equal(key);
    return at.is_taken ? at.number : count_all();
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 pair<ptrdiff_t, ptrdiff_t>
  numbers_of(const K &key) const {
    if constexpr (is_unique && is_same_v<K, key_type>) {
      const spot at = find_equal(key);
      return {at.number, at.number + (at.is_taken ? 1 : 0)};
    } else {
      // With a comparison that is no order, such as <=, the second search may
      // end before the first one. Then there is nothing to find.
      const ptrdiff_t first = lower(key);
      const ptrdiff_t last = upper(key, count_all());
      return {first, last < first ? first : last};
    }
  }

  /// Puts all elements in order, of which the first `sorted` are already. Of
  /// those with the same key only the first one stays, if there is to be one.
  HEADSTART_CONSTEXPR20 void settle(ptrdiff_t sorted) {
    const ptrdiff_t all = count_all();
    while (sorted != all &&
           (sorted == 0 || follow(key_at(sorted - 1), key_at(sorted)))) {
      ++sorted; // Often this is all there is to do.
    }
    if (sorted == all) {
      return;
    }
    if (all - sorted <= 8 || !rows_.sort_in(sorted, less_)) {
      cut(add_one_by_one(sorted), all);
    } else if constexpr (is_unique) {
      keep_if([this](ptrdiff_t i, ptrdiff_t kept) {
        return kept == 0 || follow(key_at(kept - 1), key_at(i));
      });
    }
  }
  /// Puts one element after the other in its place among the first `sorted`.
  /// That needs no memory, and is the quickest way for a few. One whose key is
  /// there already stays behind. Gives the number of the others.
  HEADSTART_CONSTEXPR20 ptrdiff_t add_one_by_one(ptrdiff_t sorted) {
    for (ptrdiff_t i = sorted; i != count_all(); ++i) {
      const ptrdiff_t to = upper(key_at(i), sorted);
      if (to != 0 && !follow(key_at(to - 1), key_at(i))) {
        continue;
      }
      rows_.each([&](auto &row) { detail::move_forward(row, i, to); });
      ++sorted;
    }
    return sorted;
  }

  /// For an order_guard. The number is the one of an element that couldn't be
  /// inserted, or -1 if something else has failed.
  HEADSTART_CONSTEXPR20 void repair(ptrdiff_t number) noexcept {
    if constexpr (Rows::stays_whole()) {
      if (number >= 0) {
        rows_.take_back(number);
        return;
      }
    }
    clear();
  }

protected:
  Rows rows_;
  HEADSTART_NO_UNIQUE_ADDRESS Less less_;
};

/// The layer above container_functions for flat containers: they come and go.
template <class Self, class Rows, class Less, class Many>
class flat : public container_functions<flat_elements<Rows, Less, Many>, true> {
  using elements = flat_elements<Rows, Less, Many>;
  using layers = container_functions<elements, true>;

protected:
  using typename layers::in_order;
  template <class... A> using if_fits = typename layers::template if_fits<A...>;

public:
  using typename layers::size_type;
  using typename layers::value_type;

  flat() = default;
  explicit HEADSTART_CONSTEXPR20 flat(const Less &less) : layers{{less}} {}
  template <class A, if_fits<A> = 0>
  explicit HEADSTART_CONSTEXPR20 flat(const A &alloc)
      : layers{{Less(), alloc}} {}
  template <class A, if_fits<A> = 0>
  HEADSTART_CONSTEXPR20 flat(const Less &less, const A &alloc)
      : layers{{less, alloc}} {}
  /// Copies of the elements from the first to the last, in any order.
  template <class From, class... A, if_reads<From> = 0, if_fits<A...> = 0>
  HEADSTART_CONSTEXPR20 flat(From first, From last, const Less &less,
                             const A &...alloc)
      : flat(less, alloc...) {
    this->add_from(first, last);
  }
  template <class From, class... A, if_reads<From> = 0, if_fits<A...> = 0>
  HEADSTART_CONSTEXPR20 flat(From first, From last, const A &...alloc)
      : flat(first, last, Less(), alloc...) {}
  /// The same for elements that are sorted. Nothing is compared then.
  template <class From, class... A, if_reads<From> = 0, if_fits<A...> = 0>
  HEADSTART_CONSTEXPR20 flat(in_order /*tag*/, From first, From last,
                             const Less &less, const A &...alloc)
      : flat(less, alloc...) {
    this->rows_.append(first, last);
  }
  template <class From, class... A, if_reads<From> = 0, if_fits<A...> = 0>
  HEADSTART_CONSTEXPR20 flat(in_order tag, From first, From last,
                             const A &...alloc)
      : flat(tag, first, last, Less(), alloc...) {}
  /// Copies of the elements of a range.
  template <class Range, class... A, if_range_of<Range, value_type> = 0,
            if_fits<A...> = 0>
  HEADSTART_CONSTEXPR20 flat(from_range_t /*tag*/, Range &&range,
                             const Less &less, const A &...alloc)
      : flat(less, alloc...) {
    this->add_from(headstart::begin(range), headstart::end(range));
  }
  template <class Range, class... A, if_range_of<Range, value_type> = 0,
            if_fits<A...> = 0>
  HEADSTART_CONSTEXPR20 flat(from_range_t tag, Range &&range, const A &...alloc)
      : flat(tag, static_cast<Range &&>(range), Less(), alloc...) {}
  // `{1, 2, 3}` finds no constructor with a list and a pack.
  HEADSTART_CONSTEXPR20 flat(std::initializer_list<value_type> values,
                             const Less &less = Less())
      : flat(values.begin(), values.end(), less) {}
  template <class A, if_fits<A> = 0>
  HEADSTART_CONSTEXPR20 flat(std::initializer_list<value_type> values,
                             const Less &less, const A &alloc)
      : flat(values.begin(), values.end(), less, alloc) {}
  template <class A, if_fits<A> = 0>
  HEADSTART_CONSTEXPR20 flat(std::initializer_list<value_type> values,
                             const A &alloc)
      : flat(values.begin(), values.end(), Less(), alloc) {}
  template <class... A, if_fits<A...> = 0>
  HEADSTART_CONSTEXPR20 flat(in_order tag,
                             std::initializer_list<value_type> values,
                             const Less &less, const A &...alloc)
      : flat(tag, values.begin(), values.end(), less, alloc...) {}
  template <class... A, if_fits<A...> = 0>
  HEADSTART_CONSTEXPR20 flat(in_order tag,
                             std::initializer_list<value_type> values,
                             const A &...alloc)
      : flat(tag, values.begin(), values.end(), Less(), alloc...) {}

  flat(const flat &) = default;
  template <class A, if_fits<A> = 0>
  HEADSTART_CONSTEXPR20 flat(const flat &other, const A &alloc)
      : layers{{static_cast<const elements &>(other), alloc}} {}
  flat(flat &&) = default;
  template <class A, if_fits<A> = 0>
  HEADSTART_CONSTEXPR20 flat(flat &&other, const A &alloc)
      : layers{{static_cast<elements &&>(other), alloc}} {}
  ~flat() = default;
  flat &operator=(const flat &) = default;
  flat &operator=(flat &&) = default;

  HEADSTART_CONSTEXPR20 void
  swap(Self &other) noexcept(elements::swaps_quietly()) {
    this->swap_elements(other);
  }
  friend HEADSTART_CONSTEXPR20 void
  swap(Self &a, Self &b) noexcept(elements::swaps_quietly()) {
    a.swap(b);
  }
  /// How many elements the containers could hold.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type max_size() const noexcept {
    return this->rows_.max_size();
  }

protected:
  /// For the constructors that take the containers themselves.
  HEADSTART_CONSTEXPR20 flat(Rows &&from, const Less &less, bool is_sorted)
      : layers{{static_cast<Rows &&>(from), less, is_sorted}} {}
};

/// The layer above keyed_functions for flat containers.
template <class Base> class flat_functions : public keyed_functions<Base> {
  using layers = keyed_functions<Base>;

protected:
  using layers::is_set;
  using typename layers::in_order;

public:
  using layers::erase;
  using layers::insert;
  using layers::insert_range;
  using layers::layers;
  using typename layers::const_iterator;
  using typename layers::iterator;
  using typename layers::size_type;
  using typename layers::value_type;

  /// Adds elements that are sorted.
  template <class From, if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 void insert(in_order /*tag*/, From first, From last) {
    this->add_from(first, last);
  }
  HEADSTART_CONSTEXPR20 void insert(in_order /*tag*/,
                                    std::initializer_list<value_type> values) {
    this->add_from(values.begin(), values.end());
  }
  template <class Range, if_range_of<Range, value_type> = 0>
  HEADSTART_CONSTEXPR20 void insert_range(in_order /*tag*/, Range &&range) {
    this->add_from(headstart::begin(range), headstart::end(range));
  }

  /// For a map, where a key could be made of an iterator.
  template <class It, enable_if_t<is_same_v<It, iterator> && !is_set, int> = 0>
  HEADSTART_CONSTEXPR20 iterator erase(It where) {
    return erase(const_iterator(where));
  }
  /// Takes one element away, and gives the place of the next one.
  HEADSTART_CONSTEXPR20 iterator erase(const_iterator where) {
    HEADSTART_EXPECT(where != this->end(), "there is no element to erase here");
    return erase(where, where + 1);
  }
  /// Takes these elements away, and gives the place of the one behind them.
  HEADSTART_CONSTEXPR20 iterator erase(const_iterator first,
                                       const_iterator last) {
    const ptrdiff_t from = this->place_of(first);
    this->drop(first, last);
    return this->begin() + from;
  }

  /// What erase_if() does.
  template <class Predicate>
  HEADSTART_CONSTEXPR20 size_type take_away(Predicate &passes) {
    return this->keep_if([&](ptrdiff_t i, ptrdiff_t /*kept*/) {
      return !detail::truth(passes(this->cbegin()[i]));
    });
  }
};

// For deduction guides: the comparison among the last arguments of a
// constructor that takes a container. An allocator for the container may be
// behind it, or there alone.
template <class Less, class Key>
using if_compares = enable_if_t<
    is_convertible_v<decltype(declval<const Less &>()(declval<const Key &>(),
                                                      declval<const Key &>())),
                     bool>,
    int>;
template <class Keys>
type_identity<less<typename Keys::value_type>> find_order();
template <
    class Keys, class Less, class... Alloc,
    if_compares<Less, typename Keys::value_type> = 0,
    enable_if_t<sizeof...(Alloc) < 2 && (uses_allocator_v<Keys, Alloc> && ...),
                int> = 0>
type_identity<Less> find_order();
template <class Keys, class Alloc,
          enable_if_t<uses_allocator_v<Keys, Alloc>, int> = 0>
type_identity<less<typename Keys::value_type>> find_order();
template <class Keys, class... Rest>
using order_among =
    typename enable_if_t<!is_allocator<Keys>,
                         decltype(detail::find_order<Keys, Rest...>())>::type;
/// The allocator of the same kind for such elements.
template <class Alloc, class T>
using alloc_for = typename allocator_traits<Alloc>::template rebind_alloc<T>;

} // namespace detail

/// Takes away all elements that pass a test, and says how many there were. If
/// the test throws, all of them are gone.
template <class Base, class Predicate>
HEADSTART_CONSTEXPR20 typename Base::size_type
erase_if(detail::flat_functions<Base> &from, Predicate passes) {
  return from.take_away(passes);
}

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
