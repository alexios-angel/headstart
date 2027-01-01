#ifndef HEADSTART_DEQUE_HPP
#define HEADSTART_DEQUE_HPP

#include "detail/allocator_rows.hpp"
#include "detail/container_layers.hpp"
#include "detail/copy.hpp"
#include "detail/fill.hpp"
#include "detail/from_range.hpp"
#include "detail/page_iterator.hpp"
#include "detail/pmr.hpp"
#include "detail/rotate.hpp"
#include "stdexcept.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The header <deque>: elements in a row that grows at both ends.

namespace headstart {
inline namespace HEADSTART_ABI {

namespace detail {

/// What is special about a deque: where its elements are, and how they come and
/// go. container_layers.hpp adds what all sequences have.
template <class T, class Alloc> class deque_elements {
  using traits = allocator_traits<Alloc>;
  using slot_alloc = typename traits::template rebind_alloc<T *>;
  using slot_traits = allocator_traits<slot_alloc>;
  static_assert(is_same_v<typename traits::value_type, T>,
                "the allocator of a deque<T> is one for T");

public:
  using value_type = T;
  using reference = T &;
  using const_reference = const T &;
  using iterator = page_iterator<T>;
  using const_iterator = page_iterator<const T>;
  using reverse_iterator = headstart::reverse_iterator<iterator>;
  using const_reverse_iterator = headstart::reverse_iterator<const_iterator>;
  using allocator_type = Alloc;
  using size_type = typename traits::size_type;
  using difference_type = typename traits::difference_type;
  using pointer = typename traits::pointer;
  using const_pointer = typename traits::const_pointer;

  template <class A = Alloc, if_begin<A> = 0>
  HEADSTART_CONSTEXPR20
  deque_elements() noexcept(is_nothrow_constructible_v<Alloc>)
      : alloc_() {}
  HEADSTART_CONSTEXPR20 deque_elements(const Alloc &alloc) noexcept
      : alloc_(alloc) {}
  HEADSTART_CONSTEXPR20 deque_elements(deque_elements &&other) noexcept
      : first_(other.first_), end_(other.end_), slots_(other.slots_),
        slot_count_(other.slot_count_),
        alloc_(static_cast<Alloc &&>(other.alloc_)) {
    other.forget();
  }
  deque_elements(const deque_elements &) = delete;
  deque_elements &operator=(const deque_elements &) = delete;

  /// Takes this many copies of a value in place of the old elements.
  HEADSTART_CONSTEXPR20 void assign(size_type count, const T &value) {
    const size_type kept = count < size() ? count : size();
    detail::each_row(first_, static_cast<ptrdiff_t>(kept), first_,
                     [&](T *first, T *last, T * /*to*/) {
                       headstart::fill(first, last, value);
                     });
    cut(size() - kept);
    append(count - kept, deque_elements::same(value));
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator begin() noexcept {
    return iterator(first_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator begin() const noexcept {
    return const_iterator(first_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 iterator end() noexcept {
    return iterator(end_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const_iterator end() const noexcept {
    return const_iterator(end_);
  }

  /// How many elements there are.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type size() const noexcept {
    return static_cast<size_type>(end_.behind(first_));
  }
  /// Gives back the memory that no element needs.
  HEADSTART_CONSTEXPR20 void shrink_to_fit() noexcept {
    if (begin() == end()) {
      give_back();
    } else {
      free_spare_pages(0);
    }
  }
  /// Cuts elements off at the end, or adds some that are made of nothing.
  HEADSTART_CONSTEXPR20 void resize(size_type count) {
    if (count <= size()) {
      cut(size() - count);
    } else {
      append(count - size(), deque_elements::same());
    }
  }
  /// Cuts elements off at the end, or adds copies of a value.
  HEADSTART_CONSTEXPR20 void resize(size_type count, const T &value) {
    if (count <= size()) {
      cut(size() - count);
    } else {
      append(count - size(), deque_elements::same(value));
    }
  }

  /// The element with this number, which has to be there.
  [[nodiscard]] HEADSTART_CONSTEXPR20 T &operator[](size_type i) noexcept {
    HEADSTART_EXPECT(i < size(), "a deque has no element with this number");
    return element(i);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const T &
  operator[](size_type i) const noexcept {
    HEADSTART_EXPECT(i < size(), "a deque has no element with this number");
    return element(i);
  }
  /// The same, but throws out_of_range when it isn't there.
  [[nodiscard]] HEADSTART_CONSTEXPR20 T &at(size_type i) {
    check_number(i);
    return element(i);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const T &at(size_type i) const {
    check_number(i);
    return element(i);
  }

  /// Makes an element of these arguments behind the last one.
  template <class... Args>
  HEADSTART_CONSTEXPR20 T &emplace_back(Args &&...args) {
    T *made = end_.at;
    const bool ends_page = end_.limit - made <= 1;
    if (HEADSTART_RARELY(ends_page)) {
      make_room_behind(1);
      made = end_.at;
    }
    traits::construct(alloc_, made, static_cast<Args &&>(args)...);
    if (ends_page) {
      end_.pass(1);
    } else {
      end_.at = made + 1;
    }
    return *made;
  }
  /// Makes an element of these arguments in front of the first one.
  template <class... Args>
  HEADSTART_CONSTEXPR20 T &emplace_front(Args &&...args) {
    const bool begins_page = room_in_front() == 0;
    if (HEADSTART_RARELY(begins_page)) {
      make_room_in_front(1);
    }
    T *const made = begins_page ? first_.away(-1).at : first_.at - 1;
    traits::construct(alloc_, made, static_cast<Args &&>(args)...);
    if (begins_page) {
      first_.step_back();
    } else {
      --first_.at;
    }
    return *made;
  }
  HEADSTART_CONSTEXPR20 void push_front(const T &value) {
    emplace_front(value);
  }
  HEADSTART_CONSTEXPR20 void push_front(T &&value) {
    emplace_front(static_cast<T &&>(value));
  }
  /// Adds the elements of a range in front of the first one, in their order.
  template <class Range, if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 void prepend_range(Range &&range) {
    insert_from(begin(), headstart::begin(range), headstart::end(range));
  }
  /// Takes the last element away.
  HEADSTART_CONSTEXPR20 void pop_back() noexcept {
    HEADSTART_EXPECT(begin() != end(), "pop_back() of an empty deque");
    if (end_.at == end_.limit - page_length()) {
      leave_last_page();
    }
    --end_.at;
    traits::destroy(alloc_, end_.at);
  }
  /// Takes the first element away.
  HEADSTART_CONSTEXPR20 void pop_front() noexcept {
    HEADSTART_EXPECT(begin() != end(), "pop_front() of an empty deque");
    traits::destroy(alloc_, first_.at);
    ++first_.at;
    if (first_.at == first_.limit) {
      leave_first_page();
    }
  }

  // An iterator has three words, so it would go to another function through
  // memory. That is slow, and a number of elements isn't.

  /// Makes an element of these arguments in front of the one at `where`.
  template <class... Args>
  HEADSTART_CONSTEXPR20 iterator emplace(const_iterator where, Args &&...args) {
    const auto before = where - begin();
    emplace_behind(before, static_cast<Args &&>(args)...);
    return begin() + before;
  }
  /// Adds this many copies of a value in front of the element at `where`.
  HEADSTART_CONSTEXPR20 iterator insert(const_iterator where, size_type count,
                                        const T &value) {
    const auto before = where - begin();
    insert_same(before, count, value);
    return begin() + before;
  }

  /// Takes these elements away, and gives the place of the one behind them.
  HEADSTART_CONSTEXPR20 iterator erase(const_iterator first,
                                       const_iterator last) {
    const auto before = first - begin();
    if (const auto count = last - first; count != 0) {
      erase_behind(before, count);
    }
    return begin() + before;
  }
  /// Takes all elements away and keeps a page.
  HEADSTART_CONSTEXPR20 void clear() noexcept { cut(size()); }

protected:
  using row = growing_row<Alloc, T>;
  using spot = page_place<T>;

  // Functions, because Visual Studio asks for a constant before T is complete.
  static constexpr size_type page_length() noexcept {
    return detail::page_length<T>;
  }
  /// Whether elements can go to another place, and nothing can go wrong then.
  static constexpr bool makes_way() noexcept {
    return detail::relocates_quietly<Alloc, T> && is_constructible_v<T, T>;
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 T &element(size_type i) const noexcept {
    const size_type number =
        i + static_cast<size_type>(first_.at - *first_.page);
    return first_
        .page[number >> detail::page_bits<T>][number & (page_length() - 1)];
  }
  HEADSTART_CONSTEXPR20 void check_number(size_type i) const {
    if (i >= size()) {
      detail::raise<out_of_range>("deque::at");
    }
  }

  // For the layers above.
  HEADSTART_CONSTEXPR20 void give_back() noexcept {
    if (slots_ != nullptr) {
      end_elements(first_, end_.behind(first_));
      const page_range all = pages();
      for (T **page = all.first; page != all.last; ++page) {
        free_page(*page);
      }
      free_slots();
      forget();
    }
  }
  /// What it has belongs to somebody else now, or to nobody.
  HEADSTART_CONSTEXPR20 void forget() noexcept {
    first_ = {};
    end_ = {};
    slots_ = nullptr;
    slot_count_ = 0;
  }
  HEADSTART_CONSTEXPR20 void swap_elements(deque_elements &other) noexcept {
    detail::swap_values(first_, other.first_);
    detail::swap_values(end_, other.end_);
    detail::swap_values(slots_, other.slots_);
    detail::swap_values(slot_count_, other.slot_count_);
  }
  HEADSTART_CONSTEXPR20 void copy_elements(const deque_elements &other) {
    assign_from(other.begin(), other.end());
  }
  HEADSTART_CONSTEXPR20 void move_elements(deque_elements &other) {
    clear();
    for (T &value : other) {
      emplace_back(static_cast<T &&>(value));
    }
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void append_from(From first, End last) {
    if constexpr (detail::level_of<From> >= detail::level::forward) {
      append(detail::count_between(first, last),
             deque_elements::next_of(first));
    } else {
      for (; first != last; ++first) {
        emplace_back(*first);
      }
    }
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 iterator insert_from(const_iterator where, From first,
                                             End last) {
    const auto before = where - begin();
    insert_behind(before, first, last);
    return begin() + before;
  }
  /// Adds the elements of a range behind so many others.
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void insert_behind(ptrdiff_t before, From first,
                                           End last) {
    if constexpr (detail::level_of<From> >= detail::level::forward) {
      insert_made(before, detail::count_between(first, last),
                  deque_elements::next_of(first));
    } else {
      const auto old = end() - begin();
      append_from(first, last);
      headstart::rotate(begin() + before, begin() + old, end());
    }
  }
  /// Overwrites this many elements with the next ones of a range.
  template <class From>
  HEADSTART_CONSTEXPR20 void overwrite(From &from, size_type count) {
    detail::each_row(first_, static_cast<ptrdiff_t>(count), first_,
                     [&](T *to, T *end, T * /*to*/) {
                       deque_elements::each_piece(
                           from, static_cast<size_type>(end - to),
                           [&](auto first, auto last) {
                             to = headstart::copy(first, last, to);
                           });
                     });
  }
  template <class From, class End>
  HEADSTART_CONSTEXPR20 void assign_from(From first, End last) {
    if constexpr (detail::level_of<From> >= detail::level::forward) {
      const size_type count = detail::count_between(first, last);
      const size_type kept = count < size() ? count : size();
      overwrite(first, kept);
      cut(size() - kept);
    } else {
      iterator place = begin();
      for (; first != last && place != end(); ++first) {
        *place = *first;
        ++place;
      }
      cut(static_cast<size_type>(end() - place));
    }
    append_from(first, last);
  }
  /// Calls step(first, last) for the next elements of a range, as pointers if
  /// they are on pages.
  template <class From, class Step>
  static HEADSTART_CONSTEXPR20 void each_piece(From &from, size_type count,
                                               Step step) {
    if constexpr (is_same_v<From, iterator> ||
                  is_same_v<From, const_iterator>) {
      auto left = static_cast<ptrdiff_t>(count);
      while (left != 0) {
        const ptrdiff_t now = from.spot().row(left);
        const auto first = from.operator->();
        step(first, first + now);
        from += now;
        left -= now;
      }
    } else {
      const From end = headstart::next(from, static_cast<ptrdiff_t>(count));
      step(from, end);
      from = end;
    }
  }

  /// Ends this many elements from a place on.
  HEADSTART_CONSTEXPR20 void end_elements(const spot &from,
                                          ptrdiff_t count) noexcept {
    if constexpr (!detail::ends_as_bytes<T> ||
                  !detail::leaves_ending<Alloc, T>) {
      detail::each_row(from, count, from, [&](T *first, T *last, T * /*to*/) {
        detail::end_row(alloc_, first, last);
      });
    }
  }
  /// Ends this many elements at the end.
  HEADSTART_CONSTEXPR20 void cut(size_type count) noexcept {
    T **const old = end_.page;
    end_.go(-static_cast<ptrdiff_t>(count));
    end_elements(end_, static_cast<ptrdiff_t>(count));
    if (end_.page != old) {
      free_spare_pages(1);
    }
  }
  /// The same at the front.
  HEADSTART_CONSTEXPR20 void cut_front(size_type count) noexcept {
    const spot old = first_;
    first_.go(static_cast<ptrdiff_t>(count));
    end_elements(old, static_cast<ptrdiff_t>(count));
    if (first_.page != old.page) {
      free_spare_pages(1);
    }
  }

  template <class... Args>
  HEADSTART_CONSTEXPR20 void emplace_behind(ptrdiff_t before, Args &&...args) {
    if (before == 0) {
      emplace_front(static_cast<Args &&>(args)...);
    } else if (before == end() - begin()) {
      emplace_back(static_cast<Args &&>(args)...);
    } else {
      // The arguments may be parts of elements that are about to move.
      detail::temporary<Alloc, T> value(alloc_, static_cast<Args &&>(args)...);
      insert_made(before, 1, [&](row &made, size_type /*one*/) {
        made.add(static_cast<T &&>(value.value));
      });
    }
  }
  HEADSTART_CONSTEXPR20 void insert_same(ptrdiff_t before, size_type count,
                                         const T &value) {
    if (before == end() - begin()) {
      append(count, deque_elements::same(value));
    } else {
      const detail::temporary<Alloc, T> copy(alloc_, value);
      insert_made(before, count, deque_elements::same(copy.value));
    }
  }
  /// Those on the shorter side close the gap.
  HEADSTART_CONSTEXPR20 void erase_behind(ptrdiff_t before, ptrdiff_t count) {
    const spot first = first_.away(before);
    const spot last = first_.away(before + count);
    const ptrdiff_t behind = end_.behind(last);
    if (before < behind) {
      detail::each_row_back(first, before, last, [](T *from, T *end, T *to) {
        headstart::move_backward(from, end, to + (end - from));
      });
      cut_front(static_cast<size_type>(count));
    } else {
      detail::each_row(last, behind, first, [](T *from, T *end, T *to) {
        headstart::move(from, end, to);
      });
      cut(static_cast<size_type>(count));
    }
  }

  // What makes new elements, some at a time: it gets a row and a number.

  /// Each is made of the same arguments. The loop for a whole page is faster,
  /// because the compiler knows how long it is.
  template <class... Args>
  static HEADSTART_CONSTEXPR20 auto same(const Args &...args) {
    return [&](row &made, size_type count) {
      if (count == page_length()) {
        made.add_same(page_length(), args...);
      } else {
        made.add_same(count, args...);
      }
    };
  }
  /// They are copies of the next elements of a range.
  template <class From> static HEADSTART_CONSTEXPR20 auto next_of(From &first) {
    return [&](row &made, size_type count) {
      deque_elements::each_piece(
          first, count, [&](auto from, auto end) { made.add_from(from, end); });
    };
  }
  /// Adds elements at the end.
  template <class Fill>
  HEADSTART_CONSTEXPR20 void append(size_type count, Fill fill) {
    if (count != 0) {
      hole(*this, false, 0, static_cast<ptrdiff_t>(count)).add(fill);
    }
  }
  /// Adds elements behind so many others.
  template <class Fill>
  HEADSTART_CONSTEXPR20 void insert_made(ptrdiff_t before, size_type count,
                                         Fill fill) {
    const auto behind = end_.behind(first_) - before;
    const auto more = static_cast<ptrdiff_t>(count);
    const bool is_in_front = before < behind;
    if (count == 0) {
      return;
    }
    if constexpr (makes_way()) {
      hole(*this, is_in_front, is_in_front ? before : behind, more).add(fill);
    } else {
      hole(*this, is_in_front, 0, more).add(fill);
      if (is_in_front) {
        headstart::rotate(begin(), begin() + more, begin() + more + before);
      } else {
        headstart::rotate(begin() + before, end() - more, end());
      }
    }
  }

  /// Raw memory between two elements, for new ones. If it isn't full of them
  /// when it goes, those that made way move back.
  struct hole {
    deque_elements &owner;
    bool is_in_front; ///< Whether those before it made way.
    ptrdiff_t moved;
    ptrdiff_t count;
    ptrdiff_t made = 0;

    HEADSTART_CONSTEXPR20 hole(deque_elements &in, bool in_front, ptrdiff_t way,
                               ptrdiff_t room)
        : owner(in), is_in_front(in_front), moved(way), count(room) {
      const auto needed = static_cast<size_type>(count);
      if (is_in_front) {
        if (in.room_in_front() < needed) {
          in.make_room_in_front(needed);
        }
        move_down(in.first_, in.first_.away(-count));
      } else {
        if (left_on_page(in.end_) <= needed) {
          in.make_room_behind(needed);
        }
        move_up(in.end_, in.end_.away(count));
      }
    }
    hole(const hole &) = delete;
    hole &operator=(const hole &) = delete;
    HEADSTART_CONSTEXPR20 ~hole() {
      if (made != count) {
        close();
      } else if (is_in_front) {
        owner.first_.go(-count);
      } else {
        owner.end_.go(count);
      }
    }

    template <class Fill> HEADSTART_CONSTEXPR20 void add(Fill &fill) {
      spot place = begin();
      while (made != count) {
        const ptrdiff_t now = place.row(count - made);
        row fresh(owner.alloc_, place.at);
        fill(fresh, static_cast<size_type>(now));
        fresh.take();
        place.pass(now);
        made += now;
      }
    }

  private:
    [[nodiscard]] HEADSTART_CONSTEXPR20 spot begin() const noexcept {
      return is_in_front ? owner.first_.away(moved - count)
                         : owner.end_.away(-moved);
    }
    HEADSTART_COLD HEADSTART_CONSTEXPR20 void close() noexcept {
      const spot first = begin();
      owner.end_elements(first, made);
      if (is_in_front) {
        move_up(first, first.away(count));
      } else {
        move_down(first.away(count), first);
      }
    }
    /// Moves the elements that made way from one place to another one. They
    /// begin there, or end there.
    HEADSTART_CONSTEXPR20 void move_down(const spot &from, const spot &to) {
      if constexpr (makes_way()) {
        detail::each_row(from, moved, to, [&](T *first, T *last, T *other) {
          detail::relocate(owner.alloc_, first, last, other);
        });
      }
    }
    HEADSTART_CONSTEXPR20 void move_up(const spot &from, const spot &to) {
      if constexpr (makes_way()) {
        detail::each_row_back(
            from, moved, to, [&](T *first, T *last, T *other) {
              detail::relocate_backward(owner.alloc_, first, last,
                                        other + (last - first));
            });
      }
    }
  };

  // Pages. A slot has one or is null, and those that have one are side by side.
  // There may be some in front of the first element and behind the end, for
  // elements to come.

  struct page_range {
    T **first;
    T **last;
  };
  [[nodiscard]] HEADSTART_CONSTEXPR20 page_range pages() const noexcept {
    page_range all{first_.page, end_.page + 1};
    while (all.first != slots_ && all.first[-1] != nullptr) {
      --all.first;
    }
    while (all.last != slots_ + slot_count_ && *all.last != nullptr) {
      ++all.last;
    }
    return all;
  }
  HEADSTART_CONSTEXPR20 void free_page(T *&page) noexcept {
    if (page == nullptr) {
      return;
    }
    if constexpr (is_same_v<pointer, T *>) {
      traits::deallocate(alloc_, page, page_length());
    } else {
      traits::deallocate(alloc_, pointer_traits<pointer>::pointer_to(*page),
                         page_length());
    }
    page = nullptr;
  }
  /// Frees all pages without elements but so many at each end.
  HEADSTART_CONSTEXPR20 void free_spare_pages(ptrdiff_t kept) noexcept {
    page_range all = pages();
    for (; first_.page - all.first > kept; ++all.first) {
      free_page(*all.first);
    }
    for (; all.last - end_.page > kept + 1; --all.last) {
      free_page(all.last[-1]);
    }
  }
  HEADSTART_COLD HEADSTART_CONSTEXPR20 void leave_first_page() noexcept {
    first_.turn_to(first_.page + 1);
    free_spare_pages(1);
  }
  HEADSTART_COLD HEADSTART_CONSTEXPR20 void leave_last_page() noexcept {
    end_.turn_to(end_.page - 1);
    end_.at = end_.limit;
    free_spare_pages(1);
  }

  /// Gets memory for so many more elements in front of the first one. A page
  /// that is spare at the other end is as good as a new one.
  HEADSTART_NEVER_INLINE HEADSTART_CONSTEXPR20 void
  make_room_in_front(size_type count) {
    begin_pages(count, page_length() / 2);
    const size_type here = page_length() - left_on_page(first_);
    if (count <= here) {
      return;
    }
    const size_type more = ((count - here - 1) / page_length()) + 1;
    if (static_cast<size_type>(first_.page - slots_) < more) {
      get_slots(more, 0);
    }
    page_range all = pages();
    while (all.first > first_.page - more) {
      --all.first;
      if (all.last - 1 != end_.page) {
        --all.last;
        detail::swap_values(*all.first, *all.last);
      } else {
        *all.first = new_page();
      }
    }
  }
  /// The same behind the last one. There is a place for the end, too.
  HEADSTART_NEVER_INLINE HEADSTART_CONSTEXPR20 void
  make_room_behind(size_type count) {
    begin_pages(count, 0);
    const size_type here = left_on_page(end_);
    if (count < here) {
      return;
    }
    const size_type more = ((count - here) / page_length()) + 1;
    if (static_cast<size_type>(slots_ + slot_count_ - end_.page) <= more) {
      get_slots(0, more);
    }
    page_range all = pages();
    for (; all.last <= end_.page + more; ++all.last) {
      if (all.first != first_.page) {
        detail::swap_values(*all.first, *all.last);
        ++all.first;
      } else {
        *all.last = new_page();
      }
    }
  }
  /// Gets the first page if there is none. The elements begin at this place.
  HEADSTART_CONSTEXPR20 void begin_pages(size_type count, size_type at) {
    if (count > detail::most_elements(alloc_) - size()) {
      detail::raise<length_error>("deque");
    }
    if (slots_ == nullptr) {
      slots_ = new_slots(8);
      slot_count_ = 8;
      first_.page = slots_ + 4;
      end_.page = first_.page;
    }
    if (first_.at == nullptr) {
      *first_.page = new_page();
      spot place;
      place.turn_to(first_.page);
      place.at += at;
      first_ = place;
      end_ = place;
    }
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 T *new_page() {
    return headstart::to_address(traits::allocate(alloc_, page_length()));
  }
  /// How many places there are from this one to the end of its page. It is 0
  /// if there is no page.
  [[nodiscard]] static HEADSTART_CONSTEXPR20 size_type
  left_on_page(const spot &from) noexcept {
    return static_cast<size_type>(from.limit - from.at);
  }
  /// How many elements can come in front of the first one on its page.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_type room_in_front() const noexcept {
    return (page_length() - left_on_page(first_)) % page_length();
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 T **new_slots(size_type count) {
    slot_alloc from(alloc_);
    T **const made = headstart::to_address(slot_traits::allocate(from, count));
    for (size_type i = 0; i < count; ++i) {
      detail::make(made + i);
    }
    return made;
  }
  HEADSTART_CONSTEXPR20 void free_slots() noexcept {
    using slot_pointer = typename slot_traits::pointer;
    slot_alloc from(alloc_);
    slot_traits::deallocate(
        from, pointer_traits<slot_pointer>::pointer_to(*slots_), slot_count_);
  }
  /// Gets so many empty slots in front of the pages and behind them. If most
  /// slots are empty, those with a page only move to the middle.
  HEADSTART_CONSTEXPR20 void get_slots(size_type front, size_type behind) {
    const page_range all = pages();
    const ptrdiff_t have = all.last - all.first;
    const size_type needed = front + static_cast<size_type>(have) + behind;
    const bool is_enough = 2 * needed <= slot_count_;
    const size_type count = is_enough    ? slot_count_
                            : needed < 4 ? 8
                                         : 2 * needed;
    T **const made = is_enough ? slots_ : new_slots(count);
    T **const to = made + front + ((count - needed) / 2);
    if (!is_enough) {
      headstart::copy(all.first, all.last, to);
    } else if (to < all.first) {
      headstart::rotate(to, all.first, all.last);
    } else {
      headstart::rotate(all.first, all.last, to + have);
    }
    first_.page = to + (first_.page - all.first);
    end_.page = to + (end_.page - all.first);
    if (!is_enough) {
      free_slots();
      slots_ = made;
      slot_count_ = count;
    }
  }

  spot first_;
  spot end_; ///< On a page, too, so there is one more place than elements.
  T **slots_ = nullptr;
  size_type slot_count_ = 0;
  HEADSTART_NO_UNIQUE_ADDRESS Alloc alloc_;
};

} // namespace detail

/// Elements in a row that grows at both ends.
///
///     hs::deque<int> line{2, 3};
///     line.push_front(1);
///     line.push_back(4);
///
/// They are on pages, see page_iterator.hpp. An element that comes to an end
/// moves no other one, so a pointer to an element stays right. If it comes
/// between others, those on the shorter side make way.
template <class T, class Alloc = allocator<T>>
class deque
    : public detail::sequence_functions<detail::deque_elements<T, Alloc>> {
  using elements = detail::deque_elements<T, Alloc>;
  using base = detail::sequence_functions<elements>;
  using traits = allocator_traits<Alloc>;

public:
  using typename base::size_type;
  /// Nothing points into the deque itself, so its bytes can go elsewhere.
  using headstart_moves_as_bytes =
      conditional_t<__is_trivially_copyable(Alloc), deque, void>;

  /// An empty deque has no memory.
  template <class A = Alloc, detail::if_begin<A> = 0>
  HEADSTART_CONSTEXPR20 deque() noexcept(is_nothrow_constructible_v<Alloc>)
      : base{} {}
  explicit HEADSTART_CONSTEXPR20 deque(const Alloc &alloc) noexcept
      : base{{{alloc}}} {}
  /// This many elements, made of nothing. Numbers are 0.
  explicit HEADSTART_CONSTEXPR20 deque(size_type count,
                                       const Alloc &alloc = Alloc())
      : deque(alloc) {
    this->resize(count);
  }
  /// This many copies of one value.
  // The count isn't a size_type for the same reason as in a vector.
  HEADSTART_CONSTEXPR20 deque(size_t count, const T &value,
                              const Alloc &alloc = Alloc())
      : deque(alloc) {
    this->resize(count, value);
  }
  /// Copies of the elements from the first to the last.
  template <class From, detail::if_reads<From> = 0>
  HEADSTART_CONSTEXPR20 deque(From first, From last,
                              const Alloc &alloc = Alloc())
      : deque(alloc) {
    this->append_from(first, last);
  }
  HEADSTART_CONSTEXPR20 deque(std::initializer_list<T> list,
                              const Alloc &alloc = Alloc())
      : deque(list.begin(), list.end(), alloc) {}
  /// Copies of the elements of a range.
  template <class Range, detail::if_range_of<Range, T> = 0>
  HEADSTART_CONSTEXPR20 deque(from_range_t /*tag*/, Range &&range,
                              const Alloc &alloc = Alloc())
      : deque(alloc) {
    this->append_from(headstart::begin(range), headstart::end(range));
  }

  HEADSTART_CONSTEXPR20 deque(const deque &other)
      : deque(other.begin(), other.end(),
              traits::select_on_container_copy_construction(other.alloc_)) {}
  HEADSTART_CONSTEXPR20 deque(const deque &other,
                              const type_identity_t<Alloc> &alloc)
      : deque(other.begin(), other.end(), alloc) {}
  /// The other deque is empty afterwards.
  HEADSTART_CONSTEXPR20 deque(deque &&other) noexcept
      : base{{{static_cast<elements &&>(other)}}} {}
  HEADSTART_CONSTEXPR20 deque(deque &&other,
                              const type_identity_t<Alloc> &alloc)
      : deque(alloc) {
    if (detail::share_memory(this->alloc_, other.alloc_)) {
      this->swap_elements(other);
    } else {
      this->move_elements(other);
    }
  }
  HEADSTART_CONSTEXPR20 ~deque() { this->give_back(); }

  // NOLINTNEXTLINE(bugprone-unhandled-self-assignment): assign_copy() sees it.
  HEADSTART_CONSTEXPR20 deque &operator=(const deque &other) {
    this->assign_copy(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 deque &
  operator=(deque &&other) noexcept(traits::is_always_equal::value) {
    this->assign_moved(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 deque &operator=(std::initializer_list<T> list) {
    this->assign_from(list.begin(), list.end());
    return *this;
  }

  // A row at a time is faster than what the layers below do.
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool operator==(const deque &a,
                                                             const deque &b) {
    const ptrdiff_t count = a.end_.behind(a.first_);
    bool is_same = count == b.end_.behind(b.first_);
    if (is_same) {
      detail::each_row(a.first_, count, b.first_,
                       [&](const T *first, const T *last, const T *other) {
                         is_same =
                             is_same && headstart::equal(first, last, other);
                       });
    }
    return is_same;
  }
};

template <class From, class Alloc = allocator<detail::iter_value<From>>,
          detail::if_reads<From> = 0, detail::if_allocator<Alloc> = 0>
deque(From, From, Alloc = Alloc()) -> deque<detail::iter_value<From>, Alloc>;
template <class Range, class Alloc = allocator<detail::range_value<Range>>,
          detail::if_allocator<Alloc> = 0>
deque(from_range_t, Range &&, Alloc = Alloc())
    -> deque<detail::range_value<Range>, Alloc>;

/// Exchanges the elements of two deques without a move of any of them.
template <class T, class Alloc>
HEADSTART_CONSTEXPR20 void
swap(deque<T, Alloc> &a, deque<T, Alloc> &b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

namespace pmr {
/// The same with memory from a memory_resource, see memory_resource.hpp.
template <class T> using deque = headstart::deque<T, polymorphic_allocator<T>>;
} // namespace pmr

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
