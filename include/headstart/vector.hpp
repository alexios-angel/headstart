#ifndef HEADSTART_VECTOR_HPP
#define HEADSTART_VECTOR_HPP

#include "detail/allocator_rows.hpp"
#include "detail/container_layers.hpp"
#include "detail/copy.hpp"
#include "detail/fill.hpp"
#include "detail/from_range.hpp"
#include "detail/pmr.hpp"
#include "detail/rotate.hpp"
#include "detail/stdexcept.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <vector>: elements side by side in memory that grows.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// What is special about a vector: how it makes, moves and ends its elements,
/// and where they are. container_layers.hpp adds what all sequences have.
template <class T, class Alloc> class vector_elements {
  using traits = allocator_traits<Alloc>;
  static_assert(is_same_v<typename traits::value_type, T>,
                "the allocator of a vector<T> is one for T");

public:
  using value_type = T;
  using reference = T &;
  using const_reference = const T &;
  using iterator = T *;
  using const_iterator = const T *;
  using reverse_iterator = headstart::reverse_iterator<iterator>;
  using const_reverse_iterator = headstart::reverse_iterator<const_iterator>;
  using allocator_type = Alloc;
  using size_type = typename traits::size_type;
  using difference_type = typename traits::difference_type;
  using pointer = typename traits::pointer;
  using const_pointer = typename traits::const_pointer;

  template <class A = Alloc, if_begin<A> = 0>
  HEADSTART_CONSTEXPR20
  vector_elements() noexcept(is_nothrow_constructible_v<Alloc>)
      : alloc_() {}
  HEADSTART_CONSTEXPR20 vector_elements(const Alloc &alloc) noexcept
      : alloc_(alloc) {}
  HEADSTART_CONSTEXPR20 vector_elements(vector_elements &&other) noexcept
      : begin_(other.begin_), end_(other.end_), limit_(other.limit_),
        alloc_(static_cast<Alloc &&>(other.alloc_)) {
    other.begin_ = nullptr;
    other.end_ = nullptr;
    other.limit_ = nullptr;
  }
  vector_elements(const vector_elements &) = delete;
  vector_elements &operator=(const vector_elements &) = delete;

  /// Takes this many copies of a value in place of the old elements.
  HEADSTART_CONSTEXPR20 void assign(size_type count, const T &value) {
    if (count > capacity()) {
      owning<vector_elements> fresh(alloc_);
      fresh.start(count, [&](row &made) { made.add_same(count, value); });
      swap_elements(fresh);
      return;
    }
    const size_type kept = count < size() ? count : size();
    cut(headstart::fill_n(begin(), kept, value));
    append(count - kept,
           [&](row &made) { made.add_same(count - kept, value); });
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator begin() noexcept {
    return raw(begin_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator begin() const noexcept {
    return raw(begin_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator end() noexcept {
    return raw(end_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator end() const noexcept {
    return raw(end_);
  }
  /// The elements as an array.
  [[nodiscard]] HEADSTART_CONSTEXPR20 T *data() noexcept { return begin(); }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const T *data() const noexcept {
    return begin();
  }

  /// How many elements there are.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type size() const noexcept {
    return static_cast<size_type>(end_ - begin_);
  }
  /// How many there can be before the vector needs a new block of memory.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type capacity() const noexcept {
    return static_cast<size_type>(limit_ - begin_);
  }
  /// Gets memory for this many elements at once, if there isn't enough.
  HEADSTART_CONSTEXPR20 void reserve(size_type count) {
    if (count > detail::most_elements(alloc_)) {
      detail::raise<length_error>("vector::reserve");
    }
    if (count > capacity()) {
      move_to_block_of(count);
    }
  }
  /// Gives back the memory that no element needs.
  HEADSTART_CONSTEXPR20 void shrink_to_fit() {
    if (begin_ == end_) {
      give_back();
    } else if (end_ != limit_) {
      move_to_block_of(size());
    }
  }
  /// Cuts elements off at the end, or adds some that are made of nothing.
  HEADSTART_CONSTEXPR20 void resize(size_type count) {
    if (count <= size()) {
      cut(begin() + count);
    } else {
      const size_type more = count - size();
      append(more, [&](row &made) { made.add_same(more); });
    }
  }
  /// Cuts elements off at the end, or adds copies of a value.
  HEADSTART_CONSTEXPR20 void resize(size_type count, const T &value) {
    if (count <= size()) {
      cut(begin() + count);
    } else {
      const size_type more = count - size();
      append(more, [&](row &made) { made.add_same(more, value); });
    }
  }

  /// The element with this number, which has to be there.
  [[nodiscard]] HEADSTART_CONSTEXPR20 T &operator[](size_type i) noexcept {
    HEADSTART_EXPECT(i < size(), "a vector has no element with this number");
    return begin()[i];
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const T &
  operator[](size_type i) const noexcept {
    HEADSTART_EXPECT(i < size(), "a vector has no element with this number");
    return begin()[i];
  }
  /// The same, but throws out_of_range when it isn't there.
  [[nodiscard]] HEADSTART_CONSTEXPR20 T &at(size_type i) {
    check_number(i);
    return begin()[i];
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const T &at(size_type i) const {
    check_number(i);
    return begin()[i];
  }

  /// Makes an element of these arguments behind the last one.
  template <class... Args>
  HEADSTART_CONSTEXPR20 T &emplace_back(Args &&...args) {
    // Read only once, as each look at a member costs something in a constant.
    pointer last = end_;
    if constexpr (is_small() && detail::leaves_making<Alloc, T, Args...>) {
      // Made first, because it may be a copy of an element.
      const T value(static_cast<Args &&>(args)...);
      if (last == limit_) {
        const block larger = enlarge({begin_, last, limit_}, room_for(1));
        begin_ = larger.begin;
        last = larger.end;
        limit_ = larger.limit;
      }
      T *const place = raw(last);
      traits::construct(alloc_, place, value);
      end_ = last + 1;
      return *place;
    } else {
      if (last == limit_) {
        return emplace_in_larger(static_cast<Args &&>(args)...);
      }
      T *const place = raw(last);
      traits::construct(alloc_, place, static_cast<Args &&>(args)...);
      end_ = last + 1;
      return *place;
    }
  }
  /// Takes the last element away.
  HEADSTART_CONSTEXPR20 void pop_back() noexcept {
    HEADSTART_EXPECT(begin_ != end_, "pop_back() of an empty vector");
    --end_;
    traits::destroy(alloc_, raw(end_));
  }

  /// Makes an element of these arguments in front of the one at `where`.
  template <class... Args>
  HEADSTART_CONSTEXPR20 iterator emplace(const_iterator where, Args &&...args) {
    if (where == end()) {
      emplace_back(static_cast<Args &&>(args)...);
      return end() - 1;
    }
    return emplace_before(where, static_cast<Args &&>(args)...);
  }
  /// Adds this many copies of a value in front of the element at `where`.
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where, size_type count,
                                        const T &value) {
    if (where == end() || count > static_cast<size_type>(limit_ - end_)) {
      return insert_made(where, count,
                         [&](row &made) { made.add_same(count, value); });
    }
    const detail::temporary<Alloc, T> copy(alloc_, value);
    return insert_made(where, count,
                       [&](row &made) { made.add_same(count, copy.value); });
  }

  /// Takes these elements away, and gives the place of the one behind them.
  HEADSTART_CONSTEXPR20 iterator erase(const_iterator first,
                                       const_iterator last) {
    T *const gap = begin() + (first - begin());
    T *const tail = begin() + (last - begin());
    if (gap == tail) {
      return gap;
    }
    if constexpr (detail::relocates_as_bytes<Alloc, T> &&
                  !__is_trivially_copyable(T)) {
      detail::end_row(alloc_, gap, tail);
      set_end(detail::relocate(alloc_, tail, end(), gap));
    } else {
      cut(headstart::move(tail, end(), gap));
    }
    return gap;
  }
  /// Takes all elements away and keeps the memory.
  HEADSTART_CONSTEXPR20 void clear() noexcept { cut(begin()); }

protected:
  using row = growing_row<Alloc, T>;

  /// Where an element is. clang looks at several of them at once only if it is
  /// told that none begins in the middle of another one.
  static HEADSTART_ALWAYS_INLINE constexpr T *
  raw(const pointer &place) noexcept {
    return headstart::assume_aligned<alignof(T)>(headstart::to_address(place));
  }
  HEADSTART_CONSTEXPR20 void set_end(T *last) noexcept {
    end_ = begin_ + (last - raw(begin_));
  }
  /// Ends all elements from this one on.
  HEADSTART_CONSTEXPR20 void cut(T *first) noexcept {
    detail::end_row(alloc_, first, end());
    set_end(first);
  }

  // For the layers above.
  HEADSTART_CONSTEXPR20 void give_back() noexcept {
    if (begin_ != nullptr) {
      detail::end_row(alloc_, begin(), end());
      traits::deallocate(alloc_, begin_, capacity());
      begin_ = nullptr;
      end_ = nullptr;
      limit_ = nullptr;
    }
  }
  HEADSTART_CONSTEXPR20 void swap_elements(vector_elements &other) noexcept {
    // In a constant a call for each of them costs much more.
    const block mine{begin_, end_, limit_};
    begin_ = other.begin_;
    end_ = other.end_;
    limit_ = other.limit_;
    other.begin_ = mine.begin;
    other.end_ = mine.end;
    other.limit_ = mine.limit;
  }
  HEADSTART_CONSTEXPR20 void copy_elements(const vector_elements &other) {
    assign_from(other.begin(), other.end());
  }
  HEADSTART_CONSTEXPR20 void move_elements(vector_elements &other) {
    clear();
    for (T &value : other) {
      emplace_back(static_cast<T &&>(value));
    }
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void append_from(From first, End last) {
    if constexpr (detail::level_of<From> >= detail::level::forward) {
      append(detail::count_between(first, last),
             [&](row &made) { made.add_from(first, last); });
    } else {
      for (; first != last; ++first) {
        emplace_back(*first);
      }
    }
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 iterator insert_from(const_iterator where, From first,
                                             End last) {
    if constexpr (detail::level_of<From> >= detail::level::forward) {
      return insert_made(where, detail::count_between(first, last),
                         [&](row &made) { made.add_from(first, last); });
    } else {
      const auto before = where - begin();
      const size_type old = size();
      append_from(first, last);
      headstart::rotate(begin() + before, begin() + old, end());
      return begin() + before;
    }
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void assign_from(From first, End last) {
    if constexpr (detail::level_of<From> >= detail::level::forward) {
      if (detail::count_between(first, last) > capacity()) {
        owning<vector_elements> fresh(alloc_);
        fresh.append_from(first, last);
        swap_elements(fresh);
        return;
      }
    }
    T *place = begin();
    for (; first != last && place != end(); ++first) {
      *place = *first;
      ++place;
    }
    cut(place);
    append_from(first, last);
  }

  HEADSTART_CONSTEXPR20 void check_number(size_type i) const {
    if (i >= size()) {
      detail::raise<out_of_range>("vector::at");
    }
  }
  /// The size of a new block that has room for so many more elements.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type room_for(size_type more) const {
    const size_type most = detail::most_elements(alloc_);
    if (more > most - size()) {
      detail::raise<length_error>("vector");
    }
    // Memory comes in pieces of at least 24 bytes.
    const size_type usual = capacity() != 0 ? 2 * capacity() : 24 / sizeof(T);
    const size_type needed = size() + more;
    return needed > usual ? needed : usual > most ? most : usual;
  }

  /// Makes the first elements of a new vector. append() could do that, too, but
  /// it is so long that compilers call it instead of putting it in its place.
  template <class Fill>
  HEADSTART_CONSTEXPR20 void start(size_type count, Fill fill) {
    if (count != 0) {
      allocate(room_for(count));
      row made(alloc_, begin());
      fill(made);
      set_end(made.take());
    }
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void start_from(From first, End last) {
    if constexpr (detail::level_of<From> >= detail::level::forward) {
      start(detail::count_between(first, last),
            [&](row &made) { made.add_from(first, last); });
    } else {
      append_from(first, last);
    }
  }
  /// Adds elements at the end. `fill` makes them, in a row that it is given.
  template <class Fill>
  HEADSTART_CONSTEXPR20 T *append(size_type count, Fill fill) {
    if (count > static_cast<size_type>(limit_ - end_)) {
      return move_apart(end(), count, room_for(count), fill);
    }
    row made(alloc_, end());
    fill(made);
    T *const first = end();
    set_end(made.take());
    return first;
  }
  /// What emplace() does in front of another element. It is a function of its
  /// own so that compilers put the one above where it is called.
  template <class... Args>
  HEADSTART_NEVER_INLINE HEADSTART_CONSTEXPR20 T *
  emplace_before(const_iterator where, Args &&...args) {
    if (end_ == limit_) {
      return insert_made(where, 1, [&](row &made) {
        made.add(static_cast<Args &&>(args)...);
      });
    }
    // The arguments may be parts of elements that are about to move.
    detail::temporary<Alloc, T> value(alloc_, static_cast<Args &&>(args)...);
    return insert_made(
        where, 1, [&](row &made) { made.add(static_cast<T &&>(value.value)); });
  }
  /// Adds elements in front of the one at `where`.
  template <class Fill>
  HEADSTART_CONSTEXPR20 T *insert_made(const_iterator where, size_type count,
                                       Fill fill) {
    T *const place = begin() + (where - begin());
    if (count == 0) {
      return place;
    }
    if (count > static_cast<size_type>(limit_ - end_)) {
      return move_apart(place, count, room_for(count), fill);
    }
    if (place == end()) {
      return append(count, fill);
    }
    if constexpr (detail::relocates_quietly<Alloc, T>) {
      hole open(*this, place, count);
      fill(open.made);
    } else {
      T *const old_end = end();
      append(count, fill);
      headstart::rotate(place, old_end, end());
    }
    return place;
  }

  /// Raw memory between two elements. If it isn't full of new ones when it
  /// goes, what is behind it moves back to its old place.
  struct hole {
    vector_elements &owner;
    row made;
    T *tail;
    T *last;

    HEADSTART_CONSTEXPR20 hole(vector_elements &in, T *where, size_type count)
        : owner(in), made(in.alloc_, where), tail(where + count),
          last(in.end() + count) {
      detail::relocate_backward(in.alloc_, where, in.end(), last);
      in.set_end(where);
    }
    hole(const hole &) = delete;
    hole &operator=(const hole &) = delete;
    HEADSTART_CONSTEXPR20 ~hole() {
      if (made.last != tail) {
        detail::end_row(made.alloc, made.first, made.last);
        last = detail::relocate(made.alloc, tail, last, made.first);
      }
      made.take();
      owner.set_end(last);
    }
  };

  /// Moves all elements to a new block, with new ones in front of `where`.
  template <class Fill>
  HEADSTART_NEVER_INLINE HEADSTART_CONSTEXPR20 T *
  move_apart(T *where, size_type count, size_type capacity, Fill fill) {
    owning<vector_elements> bigger(alloc_);
    bigger.allocate(capacity);
    row made(bigger.alloc_, bigger.begin() + (where - begin()));
    // They come first, because they may be made of old ones.
    if (count != 0) {
      fill(made);
    }
    T *const result = made.first;
    if constexpr (detail::relocates_quietly<Alloc, T>) {
      made.last = detail::relocate(alloc_, where, end(), made.last);
      detail::relocate(alloc_, begin(), where, bigger.begin());
      end_ = begin_;
    } else {
      made.add_copies(where, end());
      row before(bigger.alloc_, bigger.begin());
      before.add_copies(begin(), where);
      before.take();
    }
    bigger.set_end(made.take());
    swap_elements(bigger);
    return result;
  }
  /// Numbers and other small objects that are nothing but bytes. It is a
  /// function so that nobody asks before T is complete, as Visual Studio does
  /// for a constant.
  static constexpr bool is_small() noexcept {
    return __is_trivially_copyable(T) &&
           __is_trivially_constructible(T, const T &) && sizeof(T) <= 16 &&
           detail::leaves_ending<Alloc, T> && __is_empty(Alloc) &&
           is_constructible_v<Alloc>;
  }
  struct block {
    pointer begin;
    pointer end;
    pointer limit;
  };
  /// Moves small elements to a larger block. It isn't told where the vector is,
  /// so a loop of push_back() can keep the three pointers in registers.
  static HEADSTART_NEVER_INLINE HEADSTART_CONSTEXPR20 block
  enlarge(block old, size_type capacity) {
    owning<vector_elements> bigger{Alloc()};
    bigger.allocate(capacity);
    T *const end = detail::relocate(bigger.alloc_, raw(old.begin), raw(old.end),
                                    bigger.begin());
    bigger.set_end(end);
    const block result{bigger.begin_, bigger.end_, bigger.limit_};
    bigger.begin_ = old.begin;
    bigger.end_ = old.begin;
    bigger.limit_ = old.limit;
    return result;
  }
  /// The rare part of emplace_back(). It stays outside, so that the other part
  /// is short enough to go into the loop of a caller.
  template <class... Args>
  HEADSTART_NEVER_INLINE HEADSTART_CONSTEXPR20 T &
  emplace_in_larger(Args &&...args) {
    return *move_apart(end(), 1, room_for(1), [&](row &made) {
      made.add(static_cast<Args &&>(args)...);
    });
  }
  HEADSTART_CONSTEXPR20 void move_to_block_of(size_type capacity) {
    move_apart(end(), 0, capacity, [](row &) {});
  }
  HEADSTART_CONSTEXPR20 void allocate(size_type count) {
    const auto got = traits::allocate_at_least(alloc_, count);
    begin_ = got.ptr;
    end_ = begin_;
    limit_ = begin_ + got.count;
  }

  pointer begin_ = nullptr;
  pointer end_ = nullptr;
  pointer limit_ = nullptr;
  HEADSTART_NO_UNIQUE_ADDRESS Alloc alloc_;
};

} // namespace detail

/// Elements side by side, in a block of memory that grows with them.
///
///     hs::vector<int> primes{2, 3, 5};
///     primes.push_back(7);
///
/// An element stays where it is until the block is full or one before it comes
/// or goes. If an element can't be made, the vector is as before.
template <class T, class Alloc = allocator<T>>
class vector
    : public detail::sequence_functions<detail::vector_elements<T, Alloc>> {
  using elements = detail::vector_elements<T, Alloc>;
  using base = detail::sequence_functions<elements>;
  using traits = allocator_traits<Alloc>;
  using typename base::row;

public:
  using typename base::pointer;
  using typename base::size_type;
  /// Nothing points into the vector itself, so its bytes can go elsewhere.
  using headstart_moves_as_bytes =
      conditional_t<__is_trivially_copyable(Alloc) &&
                        __is_trivially_copyable(pointer),
                    vector, void>;

  /// An empty vector has no memory.
  template <class A = Alloc, detail::if_begin<A> = 0>
  HEADSTART_CONSTEXPR20 vector() noexcept(is_nothrow_constructible_v<Alloc>)
      : base{} {}
  explicit HEADSTART_CONSTEXPR20 vector(const Alloc &alloc) noexcept
      : base{{{alloc}}} {}
  /// This many elements, made of nothing. Numbers are 0.
  explicit HEADSTART_CONSTEXPR20 vector(size_type count,
                                        const Alloc &alloc = Alloc())
      : vector(alloc) {
    this->start(count, [&](row &made) { made.add_same(count); });
  }
  /// This many copies of one value.
  // The count isn't a size_type, because a compiler that finds T for two
  // pointers and an allocator would ask a vector of pointers for it, which
  // can't be.
  HEADSTART_CONSTEXPR20 vector(size_t count, const T &value,
                               const Alloc &alloc = Alloc())
      : vector(alloc) {
    this->start(count, [&](row &made) { made.add_same(count, value); });
  }
  /// Copies of the elements from the first to the last.
  template <class From, detail::if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 vector(From first, From last,
                               const Alloc &alloc = Alloc())
      : vector(alloc) {
    this->start_from(first, last);
  }
  HEADSTART_CONSTEXPR20 vector(std::initializer_list<T> list,
                               const Alloc &alloc = Alloc())
      : vector(list.begin(), list.end(), alloc) {}
  /// Copies of the elements of a range.
  template <class Range, detail::if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 vector(from_range_t /*tag*/, Range &&range,
                               const Alloc &alloc = Alloc())
      : vector(alloc) {
    this->start_from(headstart::begin(range), headstart::end(range));
  }

  HEADSTART_CONSTEXPR20 vector(const vector &other)
      : vector(other.begin(), other.end(),
               traits::select_on_container_copy_construction(other.alloc_)) {}
  HEADSTART_CONSTEXPR20 vector(const vector &other,
                               const type_identity_t<Alloc> &alloc)
      : vector(other.begin(), other.end(), alloc) {}
  /// The other vector is empty afterwards.
  HEADSTART_CONSTEXPR20 vector(vector &&other) noexcept
      : base{{{static_cast<elements &&>(other)}}} {}
  HEADSTART_CONSTEXPR20 vector(vector &&other,
                               const type_identity_t<Alloc> &alloc)
      : vector(alloc) {
    if (detail::share_memory(this->alloc_, other.alloc_)) {
      this->swap_elements(other);
    } else {
      this->move_elements(other);
    }
  }
  HEADSTART_CONSTEXPR20 ~vector() { this->give_back(); }

  // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): assign_copy() sees it.
  HEADSTART_CONSTEXPR20 vector &operator=(const vector &other) {
    this->assign_copy(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 vector &operator=(vector &&other) noexcept(
      traits::propagate_on_container_move_assignment::value ||
      traits::is_always_equal::value) {
    this->assign_moved(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 vector &operator=(std::initializer_list<T> list) {
    this->assign_from(list.begin(), list.end());
    return *this;
  }
};

template <class It, class Alloc = allocator<detail::iter_value<It>>,
          detail::if_reads<It> = 0, detail::if_allocator<Alloc> = 0>
vector(It, It, Alloc = Alloc()) -> vector<detail::iter_value<It>, Alloc>;
template <class Range, class Alloc = allocator<detail::range_value<Range>>,
          detail::if_allocator<Alloc> = 0>
vector(from_range_t, Range &&, Alloc = Alloc())
    -> vector<detail::range_value<Range>, Alloc>;

template <class T, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(vector<T, Alloc> &a, vector<T, Alloc> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

namespace pmr {
/// The same with memory from a memory_resource, see memory_resource.hpp.
template <class T>
using vector = headstart::vector<T, polymorphic_allocator<T>>;
} // namespace pmr

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
