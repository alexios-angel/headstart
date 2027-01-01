#ifndef HEADSTART_DETAIL_TABLE_HPP
#define HEADSTART_DETAIL_TABLE_HPP

#include "advance.hpp"
#include "allocator.hpp"
#include "container_layers.hpp"
#include "from_range.hpp"
#include "keys.hpp"
#include "node_handle.hpp"
#include "operations.hpp"
#include "table_index.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

struct hash_is_quick {};
struct hash_is_kept {
  mixed_hash hash;
};
/// The links of a table. All its elements are one chain, in the order in which
/// they came, but those with the same key are side by side. A null is at both
/// ends, so no node leads to its container.
template <class Hash> struct table_links : Hash {
  table_links *before;
  table_links *after;

  // The name that an iterator knows, see node.hpp.
  [[nodiscard]] constexpr table_links *step_forward() const noexcept {
    return after;
  }
};
/// It depends on nothing but the key whether a node keeps its hash. So it fits
/// into every container with such elements, whatever hashes them there.
template <class Key>
using links_for_key =
    table_links<conditional_t<is_simple<Key>, hash_is_quick, hash_is_kept>>;

/// The place of an element, for a walk over all in its bucket. Each step looks
/// at the bucket from its start, where one or two elements are, unless the hash
/// is a bad one.
template <class Table, class T> class bucket_iterator {
  using links = typename Table::links;

public:
  using iterator_category = std_tag<level::forward>;
  using value_type = remove_cv_t<T>;
  using difference_type = ptrdiff_t;
  using pointer = T *;
  using reference = T &;

  constexpr bucket_iterator() noexcept : table_(nullptr), place_(nullptr) {}
  constexpr bucket_iterator(const Table *table, links *place) noexcept
      : table_(table), place_(place) {}
  /// One that only reads can be made of one that also writes.
  constexpr bucket_iterator(
      const conditional_t<is_const_v<T>, bucket_iterator<Table, value_type>,
                          no_iterator> &other) noexcept
      : table_(other.table_), place_(other.place_) {}

  [[nodiscard]] constexpr T &operator*() const noexcept {
    return static_cast<typename Table::node *>(place_)->value;
  }
  [[nodiscard]] constexpr T *operator->() const noexcept {
    return __builtin_addressof(**this);
  }
  constexpr bucket_iterator &operator++() {
    place_ = table_->next_in_bucket(place_);
    return *this;
  }
  constexpr bucket_iterator operator++(int) {
    const bucket_iterator old = *this;
    ++*this;
    return old;
  }
  [[nodiscard]] friend constexpr bool
  operator==(const bucket_iterator &a, const bucket_iterator &b) noexcept {
    return a.place_ == b.place_;
  }
  [[nodiscard]] friend constexpr bool
  operator!=(const bucket_iterator &a, const bucket_iterator &b) noexcept {
    return a.place_ != b.place_;
  }

private:
  template <class, class> friend class bucket_iterator;
  const Table *table_;
  links *place_;
};

/// What the unordered containers stand on: a chain of nodes, and beside it an
/// index that finds the first one with a key. node_functions.hpp has the rest.
/// T is Key itself, or pair<const Key, M> for something that is found by it.
/// `Many` says whether several elements may have the same key.
///
/// An element never moves. If one can't be made, or if a hash or a comparison
/// throws, no element is added or lost.
template <class Key, class T, class Hash, class Equal, class Alloc, class Many>
class table_elements {
  using links = links_for_key<Key>;
  using node = detail::node<links, T>;
  using traits = allocator_traits<Alloc>;
  using node_alloc = typename traits::template rebind_alloc<node>;
  using index = table_index<links>;
  using group = typename index::group;
  using group_alloc = typename traits::template rebind_alloc<group>;
  using group_traits = allocator_traits<group_alloc>;
  static constexpr bool keeps_hash = !is_simple<Key>;
  template <class, class> friend class bucket_iterator;
  template <class, class, class, class, class, class>
  friend class table_elements;
  static_assert(is_same_v<typename traits::value_type, T>,
                "the allocator is one for another type of element");

  /// What a search found, and what an insertion needs.
  struct spot {
    links *equal; ///< The first element with this key, or null.
    mixed_hash hash;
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
    return is_nothrow_constructible_v<Hash> &&
           is_nothrow_constructible_v<Hash, const Hash &> &&
           is_nothrow_constructible_v<Equal> &&
           is_nothrow_constructible_v<Equal, const Equal &> &&
           is_nothrow_constructible_v<Alloc>;
  }
  template <class K>
  using key_arg =
      typename key_argument<is_transparent<Hash> &&
                            is_transparent<Equal>>::template type<K, Key>;

public:
  using value_type = T;
  using reference = T &;
  using const_reference = const T &;
  using iterator = node_iterator<links, conditional_t<is_set, const T, T>>;
  using const_iterator = node_iterator<links, const T>;
  using allocator_type = Alloc;
  using size_type = typename traits::size_type;
  using difference_type = typename traits::difference_type;
  using pointer = typename traits::pointer;
  using const_pointer = typename traits::const_pointer;
  using key_type = Key;
  using hasher = Hash;
  using key_equal = Equal;
  using node_type = conditional_t<is_set, set_node<links, T, Alloc>,
                                  map_node<links, T, Alloc>>;
  using local_iterator =
      bucket_iterator<table_elements, conditional_t<is_set, const T, T>>;
  using const_local_iterator = bucket_iterator<table_elements, const T>;

  /// It makes a new index when there are more than `most` elements for each
  /// bucket.
  HEADSTART_CONSTEXPR20 table_elements(const Hash &hash, const Equal &equal,
                                       const Alloc &alloc, float most)
      : max_load_(most), alloc_(alloc), hash_(hash), equal_(equal) {}
  /// The other one is empty afterwards.
  HEADSTART_CONSTEXPR20 table_elements(table_elements &&other) noexcept(
      is_nothrow_constructible_v<Hash, const Hash &> &&
      is_nothrow_constructible_v<Equal, const Equal &>)
      : max_load_(other.max_load_),
        alloc_(static_cast<node_alloc &&>(other.alloc_)), hash_(other.hash_),
        equal_(other.equal_) {
    swap_nodes(other);
  }
  table_elements(const table_elements &) = delete;
  table_elements &operator=(const table_elements &) = delete;

  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator begin() noexcept {
    return iterator(first_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator begin() const noexcept {
    return const_iterator(first_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator end() noexcept {
    return iterator();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator end() const noexcept {
    return const_iterator();
  }
  /// How many elements there are.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type size() const noexcept {
    return size_;
  }

  /// What makes a number of a key, and what says whether two are the same.
  [[nodiscard]] HEADSTART_CONSTEXPR20 hasher hash_function() const {
    return hash_;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 key_equal key_eq() const {
    return equal_;
  }

  /// How many elements have this key.
  template <class K = Key>
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type
  count(const key_arg<K> &key) const {
    const auto places = places_of(key);
    size_type sum = 0;
    for (const links *at = places.first; at != places.second; at = at->after) {
      ++sum;
    }
    return sum;
  }

  /// Moves all elements here from another container, but those whose key is
  /// here already.
  template <class H, class E, class M>
  HEADSTART_CONSTEXPR20 void
  merge(table_elements<Key, T, H, E, Alloc, M> &other) {
    HEADSTART_EXPECT(alloc_ == other.alloc_,
                     "merge() of containers with different allocators");
    if (static_cast<const void *>(&other) == static_cast<const void *>(this)) {
      return;
    }
    for (links *at = other.first_; at != nullptr;) {
      links *const one = at;
      at = at->after;
      const spot place = find_spot(key_of(one));
      bool is_welcome = !is_unique || place.equal == nullptr;
      if (is_welcome) {
        make_room();
        put(place, other.take_out(one));
      }
    }
  }
  template <class H, class E, class M>
  HEADSTART_CONSTEXPR20 void
  merge(table_elements<Key, T, H, E, Alloc, M> &&other) {
    merge(other);
  }

  /// Takes all elements away. The buckets stay.
  HEADSTART_CONSTEXPR20 void clear() noexcept {
    free_nodes();
    if (index_.groups != nullptr) {
      for (size_type i = 0; i <= index_.last; ++i) {
        index_.groups[i] = group();
      }
      left_ = room_in(index_.last + 1);
    }
  }

  /// Elements whose hashes are alike are in the same bucket. There are eight
  /// for each group of the index, one for each kind of hash.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type bucket_count() const noexcept {
    return index_.groups == nullptr ? 0 : (index_.last + 1) * kinds;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type
  max_bucket_count() const noexcept {
    return group_traits::max_size(group_alloc(alloc_)) * kinds;
  }
  /// The bucket for this key, if there are any.
  template <class K = Key>
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type
  bucket(const key_arg<K> &key) const {
    return bucket_for(mixed_hash(static_cast<size_t>(hash_(key))));
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type
  bucket_size(size_type number) const {
    size_type sum = 0;
    for (auto at = begin(number); at != end(number); ++at) {
      ++sum;
    }
    return sum;
  }
  /// The first element of a bucket, and the place behind its last one.
  [[nodiscard]] HEADSTART_CONSTEXPR20 local_iterator begin(size_type number) {
    return local_iterator(this, entry_behind(nullptr, number));
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_local_iterator
  begin(size_type number) const {
    return const_local_iterator(this, entry_behind(nullptr, number));
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 local_iterator end(size_type /*n*/) {
    return local_iterator(this, nullptr);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_local_iterator
  end(size_type /*number*/) const {
    return const_local_iterator(this, nullptr);
  }
  /// How many elements there are for each bucket.
  [[nodiscard]] HEADSTART_CONSTEXPR20 float load_factor() const noexcept {
    return size_ == 0
               ? 0
               : static_cast<float>(size_) / static_cast<float>(bucket_count());
  }
  /// The most that there may be. It is always less than 1 here, so a greater
  /// number changes nothing.
  [[nodiscard]] HEADSTART_CONSTEXPR20 float max_load_factor() const noexcept {
    return max_load_;
  }
  HEADSTART_CONSTEXPR20 void max_load_factor(float most) {
    HEADSTART_EXPECT(most > 0, "no bucket could have an element");
    if (index_.groups != nullptr) {
      left_ -= room_in(index_.last + 1);
      max_load_ = most;
      left_ += room_in(index_.last + 1);
    }
    max_load_ = most;
  }
  /// Makes at least this many buckets, and no more than the elements need.
  HEADSTART_CONSTEXPR20 void rehash(size_type count) {
    if (size_ != 0 || count != 0) {
      rebuild(size_, count);
    } else {
      give_back();
    }
  }
  /// Makes buckets for this many elements, so that none has to be made before
  /// there are more.
  HEADSTART_CONSTEXPR20 void reserve(size_type count) {
    if (count > size_ && static_cast<difference_type>(count - size_) > left_) {
      rebuild(count, 0);
    }
  }

  /// Whether two containers have the same elements, in any order.
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool
  operator==(const table_elements &a, const table_elements &b) {
    if (a.size_ != b.size_) {
      return false;
    }
    for (row here{a.first_, nullptr}; here.first != nullptr;
         here.first = here.second) {
      here.second = a.behind_equal(here.first);
      if (!table_elements::has_same(here, b.places_of(key_of(here.first)))) {
        return false;
      }
    }
    return true;
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool
  operator!=(const table_elements &a, const table_elements &b) {
    return !(a == b);
  }

protected:
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot find_spot(const K &key) const {
    const mixed_hash hash(static_cast<size_t>(hash_(key)));
    return {find_node(key, hash), hash};
  }
  [[nodiscard]] static constexpr links *
  place_of(const_iterator where) noexcept {
    return where.place();
  }
  /// It doesn't help to know a node that is near: the hash says it all.
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 spot find_spot(links * /*near*/,
                                                     const K &key) const {
    return find_spot(key);
  }
  /// Makes an element there, unless another one is in the way.
  template <class... Args>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> emplace_at(spot at,
                                                        Args &&...args) {
    if constexpr (is_unique) {
      if (at.equal != nullptr) {
        return {iterator(at.equal), false};
      }
    }
    make_room();
    links *const made =
        detail::make_node(alloc_, static_cast<Args &&>(args)...);
    return {iterator(put(at, made)), true};
  }

  static constexpr size_type kinds = 8;
  /// Neighbors in the chain: the first one, and the one behind the last.
  using row = pair<links *, links *>;

  [[nodiscard]] static constexpr const Key &key_of(const T &value) noexcept {
    if constexpr (is_set) {
      return value;
    } else {
      return value.first;
    }
  }
  [[nodiscard]] static constexpr const T &value_of(const links *at) noexcept {
    return static_cast<const node *>(at)->value;
  }
  [[nodiscard]] static constexpr const Key &key_of(const links *at) noexcept {
    return key_of(value_of(at));
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 mixed_hash
  hash_of(const links *at) const {
    if constexpr (keeps_hash) {
      return at->hash;
    } else {
      return mixed_hash(static_cast<size_t>(hash_(key_of(at))));
    }
  }
  /// Whether an element is the first one with its key. Only that one is in the
  /// index.
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool
  is_first([[maybe_unused]] const links *at) const {
    if constexpr (is_unique) {
      return true;
    } else {
      return at->before == nullptr || !have_same_key(at->before, at);
    }
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool have_same_key(const links *a,
                                                         const links *b) const {
    if constexpr (keeps_hash) {
      if (a->hash.bits != b->hash.bits) {
        return false;
      }
    }
    return detail::truth(equal_(key_of(a), key_of(b)));
  }
  /// The element behind all with the same key. This one is the first of them.
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *behind_equal(links *at) const {
    do {
      at = at->after;
    } while (at != nullptr && !is_first(at));
    return at;
  }

  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *find_node(const K &key,
                                                       mixed_hash hash) const {
    const auto found = index_.look(hash, [&](const links *at) {
      return detail::truth(equal_(key, key_of(at)));
    });
    return found.in != nullptr ? found.in->place[found.at] : nullptr;
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *find_place(const K &key) const {
    return find_spot(key).equal;
  }
  template <class K>
  [[nodiscard]] HEADSTART_CONSTEXPR20 row places_of(const K &key) const {
    links *const first = find_place(key);
    return {first, first != nullptr ? behind_equal(first) : nullptr};
  }

  /// How many elements this many groups are for. A group that is full sends
  /// others away, so there should be few.
  [[nodiscard]] HEADSTART_CONSTEXPR20 difference_type
  room_in(size_type groups) const noexcept {
    const auto most =
        static_cast<difference_type>(groups == 1 ? 7 : groups * 6);
    const float wanted = max_load_ * static_cast<float>(groups * kinds);
    return wanted < static_cast<float>(most)
               ? static_cast<difference_type>(wanted)
               : most;
  }
  /// A new index. It has an owner until it is the one of the table, and then
  /// this one owns the old one.
  struct new_index : index {
    node_alloc &alloc;
    HEADSTART_CONSTEXPR20 new_index(node_alloc &with, size_type count)
        : alloc(with) {
      group_alloc from(with);
      this->groups = headstart::to_address(group_traits::allocate(from, count));
      this->last = count - 1;
      for (size_type i = 0; i < count; ++i) {
        detail::make(this->groups + i);
      }
    }
    new_index(const new_index &) = delete;
    new_index &operator=(const new_index &) = delete;
    HEADSTART_CONSTEXPR20 ~new_index() {
      table_elements::free_index(alloc, *this);
    }
  };
  static HEADSTART_CONSTEXPR20 void free_index(node_alloc &alloc,
                                               const index &old) noexcept {
    if (old.groups != nullptr) {
      using place = typename group_traits::pointer;
      group_alloc from(alloc);
      group_traits::deallocate(
          from, pointer_traits<place>::pointer_to(*old.groups), old.last + 1);
    }
  }
  /// Makes a new index with places for this many elements, and with at least
  /// this many buckets.
  HEADSTART_CONSTEXPR20 void rebuild(size_type elements, size_type buckets) {
    const size_type most = group_traits::max_size(group_alloc(alloc_));
    size_type count = 1;
    while (count <= most &&
           (count * kinds < buckets ||
            static_cast<size_type>(room_in(count)) < elements)) {
      count *= 2;
    }
    new_index made(alloc_, count);
    for (links *at = first_; at != nullptr; at = at->after) {
      if (is_first(at)) {
        made.enter(hash_of(at), at);
      }
    }
    detail::swap_values(static_cast<index &>(made), index_);
    left_ = room_in(count) - static_cast<difference_type>(size_);
  }
  /// Makes sure that one more element can come. If many have gone, the index
  /// has marks that nobody needs, and a new one of the same size will do. One
  /// that is small takes little memory, so it grows faster.
  HEADSTART_CONSTEXPR20 void make_room() {
    if (left_ <= 0) {
      rebuild((size_ < 100 ? size_ * 3 : size_ + (size_ / 3)) + 1, 0);
    }
  }

  /// Puts a node behind the first one with its key, or at the end of the chain.
  HEADSTART_CONSTEXPR20 links *put(spot at, links *made) noexcept {
    if constexpr (keeps_hash) {
      made->hash = at.hash;
    }
    const bool joins_equal = !is_unique && at.equal != nullptr;
    links *const before = joins_equal ? at.equal : last_;
    links *const after = joins_equal ? before->after : nullptr;
    made->before = before;
    made->after = after;
    (before != nullptr ? before->after : first_) = made;
    (after != nullptr ? after->before : last_) = made;
    if (!joins_equal) {
      index_.enter(at.hash, made);
    }
    ++size_;
    --left_;
    return made;
  }
  /// Takes a node out of the chain. If the index leads to it, it leads to the
  /// next one with the same key afterwards, if there is one.
  HEADSTART_CONSTEXPR20 node *take_out(links *one) {
    const auto entry =
        index_.look(hash_of(one), [&](const links *at) { return at == one; });
    links *const next = one->after;
    bool is_free = true;
    if (entry.in != nullptr) {
      if (next != nullptr && !is_first(next)) {
        entry.in->place[entry.at] = next;
      } else {
        is_free = index::leave(entry);
      }
    }
    left_ += is_free ? 1 : 0;
    --size_;
    (one->before != nullptr ? one->before->after : first_) = next;
    (next != nullptr ? next->before : last_) = one->before;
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
  HEADSTART_CONSTEXPR20 pair<iterator, bool> link(spot at, node_type &made) {
    if constexpr (is_unique) {
      if (at.equal != nullptr) {
        return {iterator(at.equal), false};
      }
    }
    make_room();
    return {iterator(put(at, made.take())), true};
  }
  /// Looks for the key first if it is among the arguments. Otherwise there has
  /// to be an element before there is a key.
  template <class... Args>
  HEADSTART_CONSTEXPR20 pair<iterator, bool> add(links * /*near*/,
                                                 Args &&...args) {
    using key = key_among<is_set, Key, remove_cvref_t<Args>...>;
    if constexpr (key::is_there) {
      return emplace_at(find_spot(key::of(args...)),
                        static_cast<Args &&>(args)...);
    } else {
      node_type made(detail::make_node(alloc_, static_cast<Args &&>(args)...),
                     alloc_);
      return link(find_spot(key_of(made.element())), made);
    }
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void add_from(From first, End last) {
    if constexpr (level_of<From> >= level::forward && is_same_v<From, End>) {
      if (size_ == 0) {
        reserve(static_cast<size_type>(headstart::distance(first, last)));
      }
    }
    for (; first != last; ++first) {
      add(nullptr, *first);
    }
  }

  /// The bucket of all hashes that belong in the same group and are of the same
  /// kind. A search for one of them looks at the same groups as one for
  /// another.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type
  bucket_for(mixed_hash hash) const noexcept {
    return (hash.group(index_.last) * kinds) + hash.kind();
  }
  /// The next element of a bucket that the index leads to, or null.
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *
  entry_behind(const links *one, size_type bucket) const {
    size_type at = bucket / kinds;
    links *found = nullptr;
    for (size_type step = 1; index_.groups != nullptr; ++step) {
      const group &here = index_.groups[at];
      found = entry_in(here, one, bucket);
      if (found != nullptr || (here.tags >> (56 + (bucket % kinds)) & 1) == 0) {
        break;
      }
      at = (at + step) & index_.last;
    }
    return found;
  }
  /// The same in one group. `one` is null after it was there.
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *
  entry_in(const group &here, const links *&one, size_type bucket) const {
    for (links *const at : here.place) {
      if (at == nullptr || bucket_for(hash_of(at)) != bucket) {
        continue;
      }
      if (one == nullptr) {
        return at;
      }
      if (at == one) {
        one = nullptr;
      }
    }
    return nullptr;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 links *next_in_bucket(links *one) const {
    if (one->after != nullptr && !is_first(one->after)) {
      return one->after;
    }
    while (!is_first(one)) {
      one = one->before;
    }
    return entry_behind(one, bucket_for(hash_of(one)));
  }

  /// Whether each element of a row is as often in another one. All elements of
  /// two containers are looked at, so nothing has to say that the other row has
  /// no more. A NaN isn't equal to itself, so it is in no row.
  [[nodiscard]] static HEADSTART_CONSTEXPR20 bool has_same(row a, row b) {
    while (a.first != a.second && b.first != b.second &&
           detail::truth(value_of(a.first) == value_of(b.first))) {
      a.first = a.first->after;
      b.first = b.first->after;
    }
    for (const links *at = a.first; at != a.second; at = at->after) {
      const size_type wanted = table_elements::count_in(b, value_of(at));
      if (wanted == 0 || table_elements::count_in(a, value_of(at)) != wanted) {
        return false;
      }
    }
    return true;
  }
  [[nodiscard]] static HEADSTART_CONSTEXPR20 size_type
  count_in(const row &all, const T &value) {
    size_type sum = 0;
    for (const links *at = all.first; at != all.second; at = at->after) {
      sum += detail::truth(value_of(at) == value) ? 1 : 0;
    }
    return sum;
  }

  HEADSTART_CONSTEXPR20 void free_nodes() noexcept {
    while (first_ != nullptr) {
      links *const gone = first_;
      first_ = first_->after;
      detail::free_node(alloc_, static_cast<node *>(gone));
    }
    last_ = nullptr;
    size_ = 0;
  }

  // For the layers above.
  HEADSTART_CONSTEXPR20 void give_back() noexcept {
    free_nodes();
    table_elements::free_index(alloc_, index_);
    index_ = index();
    left_ = 0;
  }
  HEADSTART_CONSTEXPR20 void swap_nodes(table_elements &other) noexcept {
    detail::swap_values(first_, other.first_);
    detail::swap_values(last_, other.last_);
    detail::swap_values(index_, other.index_);
    detail::swap_values(size_, other.size_);
    detail::swap_values(left_, other.left_);
  }
  HEADSTART_CONSTEXPR20 void swap_elements(table_elements &other) {
    detail::swap_values(hash_, other.hash_);
    detail::swap_values(equal_, other.equal_);
    detail::swap_values(max_load_, other.max_load_);
    swap_nodes(other);
  }
  HEADSTART_CONSTEXPR20 void copy_elements(const table_elements &other) {
    owning<table_elements> made(other.hash_, other.equal_, Alloc(alloc_),
                                other.max_load_);
    made.copy_nodes(other);
    swap_elements(made);
  }
  HEADSTART_CONSTEXPR20 void move_elements(table_elements &other) {
    owning<table_elements> made(other.hash_, other.equal_, Alloc(alloc_),
                                other.max_load_);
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
  HEADSTART_CONSTEXPR20 void copy_nodes(const table_elements &other) {
    add_copies(other, [&](const T &value) {
      return detail::make_node(alloc_, value);
    });
  }
  /// Fills this container, which is empty, with a node for each one of another,
  /// in the same order. So there is nothing to compare. `make` makes a node.
  template <class Other, class Make>
  HEADSTART_CONSTEXPR20 void add_copies(Other &other, Make make) {
    reserve(other.size_);
    links *equal = nullptr;
    for (links *from = other.first_; from != nullptr; from = from->after) {
      const mixed_hash hash = other.hash_of(from);
      // `make` may move the key away, so the next one is compared with it now.
      const bool goes_on =
          from->after != nullptr && !other.is_first(from->after);
      links *const made =
          put({equal, hash}, make(static_cast<node *>(from)->value));
      equal = goes_on ? made : nullptr;
    }
  }

  links *first_ = nullptr;
  links *last_ = nullptr;
  index index_;
  size_type size_ = 0;
  /// How many more elements can come before a new index is due. It is less than
  /// 0 if max_load_factor() has made room for fewer than there are.
  difference_type left_ = 0;
  float max_load_ = 1;
  HEADSTART_NO_UNIQUE_ADDRESS node_alloc alloc_;
  HEADSTART_NO_UNIQUE_ADDRESS Hash hash_;
  HEADSTART_NO_UNIQUE_ADDRESS Equal equal_;
};

/// The layer above container_functions for them: they come and go.
template <class Key, class T, class Hash, class Equal, class Alloc, class Many>
class table : public container_functions<
                  table_elements<Key, T, Hash, Equal, Alloc, Many>, false> {
  using elements = table_elements<Key, T, Hash, Equal, Alloc, Many>;
  using base = container_functions<elements, false>;
  using traits = allocator_traits<Alloc>;

public:
  using typename base::const_local_iterator;
  using typename base::size_type;

  /// An empty container has no memory, and no buckets.
  template <class A = Alloc, if_begin<Hash, Equal, A> = 0>
  HEADSTART_CONSTEXPR20 table() noexcept(base::begins_quietly())
      : table(Alloc()) {}
  /// One with at least this many buckets.
  explicit HEADSTART_CONSTEXPR20
  table(size_type count, const Hash &hash = Hash(),
        const Equal &equal = Equal(), const Alloc &alloc = Alloc())
      : table(hash, equal, alloc, 1) {
    this->rehash(count);
  }
  // With hash_() instead of a copy, GCC 12 forgets the rest in a constant.
  explicit HEADSTART_CONSTEXPR20 table(const Alloc &alloc)
      : table(Hash(), Equal(), alloc, 1) {}
  HEADSTART_CONSTEXPR20 table(size_type count, const Alloc &alloc)
      : table(count, Hash(), Equal(), alloc) {}
  HEADSTART_CONSTEXPR20 table(size_type count, const Hash &hash,
                              const Alloc &alloc)
      : table(count, hash, Equal(), alloc) {}

  /// Copies of the elements from the first to the last.
  template <class From, if_reads<From> = 0>
  HEADSTART_CONSTEXPR20
  table(From first, From last, size_type count = 0, const Hash &hash = Hash(),
        const Equal &equal = Equal(), const Alloc &alloc = Alloc())
      : table(count, hash, equal, alloc) {
    this->add_from(first, last);
  }
  template <class From, if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 table(From first, From last, const Alloc &alloc)
      : table(first, last, 0, Hash(), Equal(), alloc) {}
  template <class From, if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 table(From first, From last, size_type count,
                              const Alloc &alloc)
      : table(first, last, count, Hash(), Equal(), alloc) {}
  template <class From, if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 table(From first, From last, size_type count,
                              const Hash &hash, const Alloc &alloc)
      : table(first, last, count, hash, Equal(), alloc) {}

  HEADSTART_CONSTEXPR20 table(std::initializer_list<T> values,
                              size_type count = 0, const Hash &hash = Hash(),
                              const Equal &equal = Equal(),
                              const Alloc &alloc = Alloc())
      : table(values.begin(), values.end(), count, hash, equal, alloc) {}
  HEADSTART_CONSTEXPR20 table(std::initializer_list<T> values,
                              const Alloc &alloc)
      : table(values, 0, Hash(), Equal(), alloc) {}
  HEADSTART_CONSTEXPR20 table(std::initializer_list<T> values, size_type count,
                              const Alloc &alloc)
      : table(values, count, Hash(), Equal(), alloc) {}
  HEADSTART_CONSTEXPR20 table(std::initializer_list<T> values, size_type count,
                              const Hash &hash, const Alloc &alloc)
      : table(values, count, hash, Equal(), alloc) {}

  /// Copies of the elements of a range.
  template <class Range, if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 table(from_range_t /*tag*/, Range &&range,
                              size_type count = 0, const Hash &hash = Hash(),
                              const Equal &equal = Equal(),
                              const Alloc &alloc = Alloc())
      : table(count, hash, equal, alloc) {
    this->add_from(headstart::begin(range), headstart::end(range));
  }
  template <class Range, if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 table(from_range_t tag, Range &&range,
                              const Alloc &alloc)
      : table(tag, range, 0, Hash(), Equal(), alloc) {}
  template <class Range, if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 table(from_range_t tag, Range &&range, size_type count,
                              const Alloc &alloc)
      : table(tag, range, count, Hash(), Equal(), alloc) {}
  template <class Range, if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 table(from_range_t tag, Range &&range, size_type count,
                              const Hash &hash, const Alloc &alloc)
      : table(tag, range, count, hash, Equal(), alloc) {}

  HEADSTART_CONSTEXPR20 table(const table &other)
      : table(other, traits::select_on_container_copy_construction(
                         other.get_allocator())) {}
  HEADSTART_CONSTEXPR20 table(const table &other,
                              const type_identity_t<Alloc> &alloc)
      : table(other.hash_, other.equal_, alloc, other.max_load_) {
    this->copy_nodes(other);
  }
  /// The other container is empty afterwards.
  HEADSTART_CONSTEXPR20 table(table &&other) noexcept(
      is_nothrow_constructible_v<Hash, const Hash &> &&
      is_nothrow_constructible_v<Equal, const Equal &>)
      : base{{static_cast<elements &&>(other)}} {}
  HEADSTART_CONSTEXPR20 table(table &&other,
                              const type_identity_t<Alloc> &alloc)
      : table(other.hash_, other.equal_, alloc, other.max_load_) {
    if (detail::share_memory(this->alloc_, other.alloc_)) {
      this->swap_nodes(other);
    } else {
      this->move_elements(other);
    }
  }
  HEADSTART_CONSTEXPR20 ~table() { this->give_back(); }

  // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): assign_copy() sees it.
  HEADSTART_CONSTEXPR20 table &operator=(const table &other) {
    this->assign_copy(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 table &
  operator=(table &&other) noexcept(traits::is_always_equal::value &&
                                    detail::assigns_quietly<Hash &, Hash> &&
                                    detail::assigns_quietly<Equal &, Equal>) {
    this->assign_moved(other);
    return *this;
  }
  /// Exchanges the elements of two containers without a move of any of them.
  HEADSTART_CONSTEXPR20 void
  swap(table &other) noexcept(traits::is_always_equal::value &&
                              is_nothrow_swappable_v<Hash> &&
                              is_nothrow_swappable_v<Equal>) {
    base::swap(other);
  }

  using base::cbegin;
  using base::cend;
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_local_iterator
  cbegin(size_type number) const {
    return this->begin(number);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_local_iterator
  cend(size_type number) const {
    return this->end(number);
  }

private:
  /// Without elements, for the constructors above.
  HEADSTART_CONSTEXPR20 table(const Hash &hash, const Equal &equal,
                              const Alloc &alloc, float most)
      : base{{hash, equal, alloc, most}} {}
};

/// What a table hashes, compares and allocates with, for deduction guides.
template <class Hash, class Equal, class Alloc> struct table_parts {
  using hash = Hash;
  using equal = Equal;
  using alloc = Alloc;
};
template <class F>
using if_hash = enable_if_t<!is_allocator<F> && !is_integer<F>, int>;
// These find it among the arguments behind the elements.
template <class Key, class T, class Hash = hash<Key>,
          class Equal = equal_to<Key>, class Alloc = allocator<T>,
          if_hash<Hash> = 0, if_no_allocator<Equal> = 0,
          if_allocator<Alloc> = 0>
table_parts<Hash, Equal, Alloc> find_parts(size_t = 0, Hash = Hash(),
                                           Equal = Equal(), Alloc = Alloc());
template <class Key, class T, class Alloc, if_allocator<Alloc> = 0>
table_parts<hash<Key>, equal_to<Key>, Alloc> find_parts(Alloc);
template <class Key, class T, class Alloc, if_allocator<Alloc> = 0>
table_parts<hash<Key>, equal_to<Key>, Alloc> find_parts(size_t, Alloc);
template <class Key, class T, class Hash, class Alloc, if_hash<Hash> = 0,
          if_allocator<Alloc> = 0>
table_parts<Hash, equal_to<Key>, Alloc> find_parts(size_t, Hash, Alloc);
template <class Key, class T, class... Args>
using parts_among = decltype(detail::find_parts<Key, T>(declval<Args>()...));

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
