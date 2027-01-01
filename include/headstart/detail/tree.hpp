#ifndef HEADSTART_DETAIL_TREE_HPP
#define HEADSTART_DETAIL_TREE_HPP

#include "allocator.hpp"
#include "arithmetic.hpp"
#include "container_layers.hpp"
#include "from_range.hpp"
#include "keys.hpp"
#include "node_handle.hpp"
#include "operations.hpp"
#include "tree_links.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether a comparison of numbers or pointers is one of `<` or `>`. Its answer
/// comes sooner than a processor recovers from a wrong guess of it.
template <class Less, class T, class U>
inline constexpr bool compares_at_once = false;
template <class T>
inline constexpr bool compares_at_once<less<T>, T, T> = is_simple<T>;
template <class T>
inline constexpr bool compares_at_once<greater<T>, T, T> = is_simple<T>;
template <class T, class U>
inline constexpr bool compares_at_once<less<void>, T, U> =
    is_simple<T> && is_simple<U>;
template <class T, class U>
inline constexpr bool compares_at_once<greater<void>, T, U> =
    is_simple<T> && is_simple<U>;

/// What map, multimap, set and multiset stand on: elements in nodes that are
/// sorted by their keys. node_functions.hpp has the rest. T is Key itself, or
/// pair<const Key, M> for something that is found by it. `Many` says whether
/// several elements may have the same key.
///
/// An element never moves. If one can't be made, or a comparison throws, no
/// element is added or lost.
template <class Key, class T, class Less, class Alloc, class Many>
class tree_elements {
  using links = tree_links;
  using node = detail::node<links, T>;
  using traits = allocator_traits<Alloc>;
  using node_alloc = typename traits::template rebind_alloc<node>;
  template <class, class, class, class, class> friend class tree_elements;
  static_assert(is_same_v<typename traits::value_type, T>,
                "the allocator is one for another type of element");

  /// A place for a new element: below `up`, on this side.
  struct spot {
    links *up;
    int side;
    /// The element that is in the way, because it has the same key.
    links *equal = nullptr;
  };

protected:
  static constexpr bool is_set = is_same_v<Key, T>;
  static constexpr bool is_unique = !Many::value;
  /// Keeps a function out that needs a U of these arguments if there can't be
  /// one. Here nobody knows, because an allocator may add some of its own.
  template <class /*U*/, class... /*Args*/> using if_makes = int;
  /// Whether the constructor without arguments never throws. The containers
  /// say so, too, because Visual Studio 2019 doesn't always find it out.
  [[nodiscard]] static constexpr bool begins_quietly() noexcept {
    return is_nothrow_constructible_v<Less> &&
           is_nothrow_constructible_v<Alloc>;
  }
  template <class K>
  using key_arg =
      typename key_argument<is_transparent<Less>>::template type<K, Key>;

public:
  using value_type = T;
  using reference = T &;
  using const_reference = const T &;
  using iterator = node_iterator<links, conditional_t<is_set, const T, T>>;
  using const_iterator = node_iterator<links, const T>;
  using reverse_iterator = headstart::reverse_iterator<iterator>;
  using const_reverse_iterator = headstart::reverse_iterator<const_iterator>;
  using allocator_type = Alloc;
  using size_type = typename traits::size_type;
  using difference_type = typename traits::difference_type;
  using pointer = typename traits::pointer;
  using const_pointer = typename traits::const_pointer;
  using key_type = Key;
  using key_compare = Less;
  using value_compare = conditional_t<is_set, Less, pair_compare<T, Less>>;
  using node_type = conditional_t<is_set, set_node<links, T, Alloc>,
                                  map_node<links, T, Alloc>>;

  template <class A = Alloc, if_begin<Less, A> = 0>
  HEADSTART_CONSTEXPR20 tree_elements() noexcept(begins_quietly())
      : alloc_(Alloc()), less_() {}
  HEADSTART_CONSTEXPR20 tree_elements(const Less &less, const Alloc &alloc)
      : alloc_(alloc), less_(less) {}
  /// The other one is empty afterwards.
  HEADSTART_CONSTEXPR20 tree_elements(tree_elements &&other) noexcept(
      is_nothrow_constructible_v<Less, const Less &>)
      : alloc_(static_cast<node_alloc &&>(other.alloc_)), less_(other.less_) {
    swap_nodes(other);
  }
  tree_elements(const tree_elements &) = delete;
  tree_elements &operator=(const tree_elements &) = delete;

  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator begin() noexcept {
    return iterator(end_place()->child[1]);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator begin() const noexcept {
    return const_iterator(end_place()->child[1]);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator end() noexcept {
    return iterator(end_place());
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator end() const noexcept {
    return const_iterator(end_place());
  }
  /// How many elements there are.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type size() const noexcept {
    return size_;
  }

  /// What compares two keys, and what compares two elements by their keys.
  [[nodiscard]] HEADSTART_CONSTEXPR20 key_compare key_comp() const {
    return less_;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 value_compare value_comp() const {
    return value_compare(less_);
  }

  /// How many elements have this key.
  template <class K = Key>
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type
  count(const key_arg<K> &key) const {
    if constexpr (is_unique && is_same_v<key_arg<K>, Key>) {
      return find_equal(key).equal != nullptr ? 1 : 0;
    } else {
      size_type sum = 0;
      for (const links *at = lower_place(key); is_equal(at, key);
           at = at->step_forward()) {
        ++sum;
      }
      return sum;
    }
  }
  /// The first element whose key isn't smaller than this one.
  template <class K = Key>
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator
  lower_bound(const key_arg<K> &key) {
    return iterator(lower_place(key));
  }
  template <class K = Key>
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator
  lower_bound(const key_arg<K> &key) const {
    return const_iterator(lower_place(key));
  }
  /// The first element whose key is greater than this one.
  template <class K = Key>
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator
  upper_bound(const key_arg<K> &key) {
    return iterator(upper_place(key));
  }
  template <class K = Key>
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator
  upper_bound(const key_arg<K> &key) const {
    return const_iterator(upper_place(key));
  }
  /// Moves all elements here from another container, but those whose key is
  /// here already.
  template <class L, class M>
  HEADSTART_CONSTEXPR20 void merge(tree_elements<Key, T, L, Alloc, M> &other) {
    HEADSTART_EXPECT(alloc_ == other.alloc_,
                     "merge() of containers with different allocators");
    if (&other.end_ == &end_) {
      return;
    }
    const links *const end = other.end_place();
    for (links *at = end->child[1]; at != end;) {
      links *const one = at;
      at = at->step_forward();
      const spot place = find_spot(key_of(one));
      if (place.equal == nullptr) {
        put(place, other.take_out(one));
      }
    }
  }
  template <class L, class M>
  HEADSTART_CONSTEXPR20 void merge(tree_elements<Key, T, L, Alloc, M> &&other) {
    merge(other);
  }

  /// Takes all elements away.
  HEADSTART_CONSTEXPR20 void clear() noexcept {
    links *const end = end_place();
    for (links *at = end->child[1]; at != end;) {
      links *const gone = at;
      at = at->step_forward();
      detail::free_node(alloc_, static_cast<node *>(gone));
    }
    detail::close_tree(*end);
    size_ = 0;
  }

protected:
  [[nodiscard]] static constexpr links *
  place_of(const_iterator where) noexcept {
    return where.place();
  }
  /// Where a new element with this key belongs: behind all with the same key.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot find_spot(const K &key) const {
    if constexpr (is_quick<K>) {
      // Keys often come in order, and here it costs next to nothing to see it.
      const links *const end = end_place();
      if (fits_behind(end->child[0], key)) {
        return {end->child[0], 1};
      }
      if (detail::truth(less_(key, key_of(end->child[1])))) {
        return {end->child[1], 0};
      }
    }
    if constexpr (is_unique) {
      return find_equal(key);
    } else {
      return descend<true>(key);
    }
  }
  /// The same as near to `where` as possible, if there is such a place.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot find_spot(links *where,
                                                     const K &key) const {
    if (where == nullptr) {
      return find_spot(key);
    }
    const bool before = fits_before(where, key);
    if (!before && !fits_behind(where, key)) {
      return {where, 0, where};
    }
    links *const smaller = before ? where->step_back() : where;
    links *const greater = before ? where : where->step_forward();
    if (before ? fits_behind(smaller, key) : fits_before(greater, key)) {
      // One of two neighbors has no child on the side of the other one.
      return smaller->thread[1] ? spot{smaller, 1} : spot{greater, 0};
    }
    return is_unique || before ? find_spot(key) : descend<false>(key);
  }

  /// Makes an element there, unless another one is in the way.
  template <class... Args>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> emplace_at(const spot &at,
                                                        Args &&...args) {
    if (at.equal != nullptr) {
      return {iterator(at.equal), false};
    }
    links *const made =
        detail::make_node(alloc_, static_cast<Args &&>(args)...);
    return {iterator(put(at, made)), true};
  }

  /// The end as a place, also for a function that only reads. Nobody gets a way
  /// to change it: an iterator that reads has no other.
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *end_place() const noexcept {
    auto *const end = const_cast<links *>(&end_);
    // In a constant, GCC gives an object another address when a function
    // returns it, and before GCC 13 also when it is a parameter. No pointer in
    // other memory follows, so the nodes hear of it here. Visual Studio can't
    // even read through such a pointer, if a function has made this by new.
    if (headstart::is_constant_evaluated() &&
        ((HEADSTART_MSVC && end->parent == nullptr) ||
         end->child[0]->child[1] != end)) {
      detail::settle_tree(*end);
    }
    return end;
  }
  [[nodiscard]] static constexpr const Key &key_of(const T &value) noexcept {
    if constexpr (is_set) {
      return value;
    } else {
      return value.first;
    }
  }
  [[nodiscard]] static constexpr const Key &key_of(const links *at) noexcept {
    return key_of(static_cast<const node *>(at)->value);
  }

  /// Whether a wrong guess of a comparison with this type of key takes longer
  /// than the comparison.
  template <class K>
  static constexpr bool is_quick = compares_at_once<Less, Key, K>;

  /// On which side of a node a place is that is in front of all elements with
  /// this key, or behind them.
  template <bool Behind, class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 int side_for(const links *at,
                                                   const K &key) const {
    if constexpr (Behind) {
      return detail::truth(less_(key, key_of(at))) ? 0 : 1;
    } else {
      return detail::truth(less_(key_of(at), key)) ? 1 : 0;
    }
  }
  /// Goes to a child, and says whether it is there.
  [[nodiscard]] static constexpr bool goes_down(links *&at, int side) noexcept {
    if (at->thread[side]) {
      return false;
    }
    at = at->child[side];
    return true;
  }
  /// Goes down to where a child is missing. That is the place in front of all
  /// elements that aren't smaller than the key, or the one behind all that
  /// aren't greater.
  template <bool Behind, class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot descend(const K &key) const {
    links *const end = end_place();
    links *at = end->parent;
    if (at == nullptr) {
      return {end, 0};
    }
    int side = side_for<Behind>(at, key);
    if constexpr (is_quick<K>) {
      while (!at->thread[side]) {
        at = at->child_unforeseen(side);
        side = side_for<Behind>(at, key);
      }
    } else {
      // A guess lets the next comparison begin before this one has ended.
      while (side != 0 ? goes_down(at, 1) : goes_down(at, 0)) {
        side = side_for<Behind>(at, key);
      }
    }
    return {at, side};
  }
  /// The same as descend<false>() for a key that is there only once and can be
  /// compared with ==. It ends at the element with this key, which is above the
  /// lowest ones more often than not.
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot seek(Key key) const {
    links *const end = end_place();
    links *at = end->parent;
    if (at == nullptr) {
      return {end, 0};
    }
    const Key same = detail::hidden(key);
    while (true) {
      const int side = detail::truth(less_(key_of(at), key)) ? 1 : 0;
      if (key_of(at) == same) {
        return {at, 0, at};
      }
      if (at->thread[side]) {
        return {at, side};
      }
      at = at->child_unforeseen(side);
    }
  }
  template <class K>
  static constexpr bool can_seek =
      is_unique && is_quick<K> && is_same_v<K, Key> && !is_float<Key> &&
      sizeof(Key) <= sizeof(void *);
  /// The first element behind such a place.
  [[nodiscard]] static HEADSTART_CONSTEXPR20 links *
  behind(const spot &at) noexcept {
    return detail::unforeseen(at.side != 0, detail::load_now(at.up->child[1]),
                              at.up);
  }
  /// The place in front of all elements that aren't smaller than the key, and
  /// the first one of those with this key.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot find_equal(const K &key) const {
    if constexpr (can_seek<K>) {
      return seek(key);
    } else {
      spot at = descend<false>(key);
      links *const first = behind(at);
      at.equal = is_equal(first, key) ? first : nullptr;
      return at;
    }
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *lower_place(const K &key) const {
    if constexpr (can_seek<K>) {
      const spot at = seek(key);
      return at.equal != nullptr ? at.equal : behind(at);
    } else {
      return behind(descend<false>(key));
    }
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *upper_place(const K &key) const {
    return behind(descend<true>(key));
  }
  /// Whether this is an element whose key isn't greater. For one that isn't
  /// smaller either, that means equal.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool is_equal(const links *at,
                                                    const K &key) const {
    return at != &end_ && !detail::truth(less_(key, key_of(at)));
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *find_place(const K &key) const {
    links *const equal = find_equal(key).equal;
    return equal != nullptr ? equal : end_place();
  }
  /// The first element below `at` that isn't smaller than the key, all of them
  /// to the left of it, or the first greater one to the right. If there is none
  /// it is `found`.
  template <bool Behind, class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *find_edge(links *at, links *found,
                                                       const K &key) const {
    int side = Behind ? 1 : 0;
    while (goes_down(at, side)) {
      side = side_for<Behind>(at, key);
      found = side == 0 ? at : found;
    }
    return found;
  }
  /// Searches both ends below one element with this key, each on its own side.
  /// So the second one never comes before the first one, not even with a
  /// comparison that is no order, such as <=.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 pair<links *, links *>
  find_edges(const K &key) const {
    links *greater = end_place();
    links *at = greater->parent;
    while (at != nullptr) {
      const int side = side_for<false>(at, key);
      if (side == 0 && side_for<true>(at, key) != 0) {
        return {
            find_edge<false>(at, at, key),
            find_edge<true>(at, greater, key),
        };
      }
      greater = side == 0 ? at : greater;
      at = at->thread[side] ? nullptr : at->child[side];
    }
    return {greater, greater};
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 pair<links *, links *>
  places_of(const K &key) const {
    if constexpr (is_unique && is_same_v<K, Key>) {
      links *const first = lower_place(key);
      return {first, is_equal(first, key) ? first->step_forward() : first};
    } else if constexpr (is_quick<K>) {
      // Of two numbers never each is less than the other, with NaN neither, so
      // these ends are in order. A processor looks for both at the same time.
      return {lower_place(key), upper_place(key)};
    } else {
      return find_edges(key);
    }
  }

  /// Whether a new element with this key can be in front of another one, or
  /// behind it.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool fits_before(const links *at,
                                                       const K &key) const {
    return at == &end_ || (is_unique ? detail::truth(less_(key, key_of(at)))
                                     : !detail::truth(less_(key_of(at), key)));
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool fits_behind(const links *at,
                                                       const K &key) const {
    return at == &end_ || (is_unique ? detail::truth(less_(key_of(at), key))
                                     : !detail::truth(less_(key, key_of(at))));
  }
  HEADSTART_CONSTEXPR20 links *put(const spot &at, links *made) noexcept {
    detail::link_node(end_, at.up, at.side, made);
    ++size_;
    return made;
  }
  HEADSTART_CONSTEXPR20 node *take_out(links *one) noexcept {
    detail::unlink_node(end_, one);
    --size_;
    return static_cast<node *>(one);
  }
  /// Ends an element and gives the place of the next one, or ends all between
  /// two places.
  HEADSTART_CONSTEXPR20 iterator drop(const_iterator one) {
    links *const next = one.place()->step_forward();
    detail::free_node(alloc_, take_out(one.place()));
    return iterator(next);
  }
  HEADSTART_CONSTEXPR20 void drop(const_iterator first, const_iterator last) {
    while (first != last) {
      first = drop(first);
    }
  }
  /// Puts a node there, or leaves it to its owner if another one is in the way.
  HEADSTART_CONSTEXPR20 pair<iterator, bool> link(const spot &at,
                                                  node_type &made) noexcept {
    if (at.equal != nullptr) {
      return {iterator(at.equal), false};
    }
    return {iterator(put(at, made.take())), true};
  }
  /// Looks for the key first if it is among the arguments. Otherwise there has
  /// to be an element before there is a key.
  template <class... Args>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> add(links *near, Args &&...args) {
    using key = key_among<is_set, Key, remove_cvref_t<Args>...>;
    if constexpr (key::is_there) {
      return emplace_at(find_spot(near, key::of(args...)),
                        static_cast<Args &&>(args)...);
    } else {
      node_type made(detail::make_node(alloc_, static_cast<Args &&>(args)...),
                     alloc_);
      return link(find_spot(near, key_of(made.element())), made);
    }
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void add_from(From first, End last) {
    for (; first != last; ++first) {
      add(end_place(), *first);
    }
  }

  // For the layers above.
  HEADSTART_CONSTEXPR20 void give_back() noexcept { clear(); }
  HEADSTART_CONSTEXPR20 void swap_nodes(tree_elements &other) noexcept {
    detail::swap_trees(*end_place(), *other.end_place());
    detail::swap_values(size_, other.size_);
  }
  HEADSTART_CONSTEXPR20 void swap_elements(tree_elements &other) {
    detail::swap_values(less_, other.less_);
    swap_nodes(other);
  }
  HEADSTART_CONSTEXPR20 void copy_elements(const tree_elements &other) {
    owning<tree_elements> made(other.less_, Alloc(alloc_));
    made.copy_nodes(other);
    swap_elements(made);
  }
  HEADSTART_CONSTEXPR20 void move_elements(tree_elements &other) {
    owning<tree_elements> made(other.less_, Alloc(alloc_));
    made.add_copies(other, [&](T &value) {
      if constexpr (is_set || __is_constructible(T, T)) {
        return detail::make_node(alloc_, static_cast<T &&>(value));
      } else {
        // The key can only be moved, and its element ends at once.
        return detail::make_node(
            alloc_, const_cast<Key &&>(value.first),
            static_cast<typename T::second_type &&>(value.second));
      }
    });
    other.clear();
    swap_elements(made);
  }
  /// Fills this container, which is empty, with copies of another one.
  HEADSTART_CONSTEXPR20 void copy_nodes(const tree_elements &other) {
    add_copies(other, [&](const T &value) {
      return detail::make_node(alloc_, value);
    });
  }
  /// Fills this container, which is empty, with a node for each one of another,
  /// in the same place. So there is nothing to compare. `make` makes a node.
  template <class Other, class Make>
  HEADSTART_CONSTEXPR20 void add_copies(Other &other, Make make) {
    links *from = other.end_place()->parent;
    links *up = end_place();
    int side = 0;
    for (; size_ < other.size_; ++size_) {
      links *const made = make(static_cast<node *>(from)->value);
      detail::hang(end_, up, side, made);
      made->red = from->red;
      up = made;
      side = from->thread[0] ? 1 : 0;
      while (from->thread[side]) {
        // Nothing is below it any more. The threads lead up, in both alike.
        from = from->child[1];
        up = up->child[1];
      }
      from = from->child[side];
    }
  }

  links end_{{{&end_, &end_}, nullptr}, {true, false}, false};
  size_type size_ = 0;
  HEADSTART_NO_UNIQUE_ADDRESS node_alloc alloc_;
  HEADSTART_NO_UNIQUE_ADDRESS Less less_;
};

/// The layer above container_functions for them: they come and go.
template <class Key, class T, class Less, class Alloc, class Many>
class tree
    : public container_functions<tree_elements<Key, T, Less, Alloc, Many>,
                                 true> {
  using elements = tree_elements<Key, T, Less, Alloc, Many>;
  using base = container_functions<elements, true>;
  using traits = allocator_traits<Alloc>;

public:
  /// An empty container has no memory.
  template <class A = Alloc, if_begin<Less, A> = 0>
  HEADSTART_CONSTEXPR20 tree() noexcept(base::begins_quietly()) : base{} {}
  explicit HEADSTART_CONSTEXPR20 tree(const Less &less,
                                      const Alloc &alloc = Alloc())
      : base{{less, alloc}} {}
  explicit HEADSTART_CONSTEXPR20 tree(const Alloc &alloc)
      : base{{Less(), alloc}} {}
  /// Copies of the elements from the first to the last. They may be in any
  /// order, but it is quickest if they are sorted.
  template <class From, if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 tree(From first, From last, const Less &less = Less(),
                             const Alloc &alloc = Alloc())
      : tree(less, alloc) {
    this->add_from(first, last);
  }
  template <class From, if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 tree(From first, From last, const Alloc &alloc)
      : tree(first, last, Less(), alloc) {}
  HEADSTART_CONSTEXPR20 tree(std::initializer_list<T> values,
                             const Less &less = Less(),
                             const Alloc &alloc = Alloc())
      : tree(values.begin(), values.end(), less, alloc) {}
  HEADSTART_CONSTEXPR20 tree(std::initializer_list<T> values,
                             const Alloc &alloc)
      : tree(values.begin(), values.end(), Less(), alloc) {}
  /// Copies of the elements of a range.
  template <class Range, if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 tree(from_range_t /*tag*/, Range &&range,
                             const Less &less = Less(),
                             const Alloc &alloc = Alloc())
      : tree(less, alloc) {
    this->add_from(headstart::begin(range), headstart::end(range));
  }
  template <class Range, if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 tree(from_range_t /*tag*/, Range &&range,
                             const Alloc &alloc)
      : tree(alloc) {
    this->add_from(headstart::begin(range), headstart::end(range));
  }

  HEADSTART_CONSTEXPR20 tree(const tree &other)
      : tree(other, traits::select_on_container_copy_construction(
                        other.get_allocator())) {}
  HEADSTART_CONSTEXPR20 tree(const tree &other,
                             const type_identity_t<Alloc> &alloc)
      : tree(other.less_, alloc) {
    this->copy_nodes(other);
  }
  /// The other container is empty afterwards.
  HEADSTART_CONSTEXPR20
  tree(tree &&other) noexcept(is_nothrow_constructible_v<Less, const Less &>)
      : base{{static_cast<elements &&>(other)}} {}
  HEADSTART_CONSTEXPR20 tree(tree &&other, const type_identity_t<Alloc> &alloc)
      : tree(other.less_, alloc) {
    if (detail::share_memory(this->alloc_, other.alloc_)) {
      this->swap_nodes(other);
    } else {
      this->move_elements(other);
    }
  }
  HEADSTART_CONSTEXPR20 ~tree() { this->clear(); }

  // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): assign_copy() sees it.
  HEADSTART_CONSTEXPR20 tree &operator=(const tree &other) {
    this->assign_copy(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 tree &
  operator=(tree &&other) noexcept(traits::is_always_equal::value &&
                                   detail::assigns_quietly<Less &, Less>) {
    this->assign_moved(other);
    return *this;
  }
  /// Exchanges the elements of two containers without a move of any of them.
  HEADSTART_CONSTEXPR20 void
  swap(tree &other) noexcept(traits::is_always_equal::value &&
                             is_nothrow_swappable_v<Less>) {
    base::swap(other);
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
