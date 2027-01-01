#ifndef HEADSTART_DETAIL_SHARED_COUNT_HPP
#define HEADSTART_DETAIL_SHARED_COUNT_HPP

#include "allocator_traits.hpp"
#include "array_types.hpp"
#include "count.hpp"
#include "unique_ptr.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Counts for objects with several owners. Every shared object has one, a class
/// of its own for each kind of deleter and allocator.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Stands for a type. Only its address says something.
template <class T> HEADSTART_ONE_PER_PROGRAM inline constexpr char mark_of = 0;

class shared_count;
/// What a kind of count does at the end. This is a table and no virtual
/// functions, because Visual Studio can't end an object in one of its own
/// virtual functions in a constant.
struct count_ways {
  /// Ends the count as well if nobody watches it.
  void (*end_object)(shared_count &, bool is_watched) noexcept;
  void (*end_count)(shared_count &) noexcept;
  /// The mark of the deleter's type, if there is a deleter.
  const char *deleter;
};

/// Counts the owners of an object, and who only watches it. All owners
/// together count as one who watches.
class shared_count {
public:
  shared_count(const shared_count &) = delete;
  shared_count &operator=(const shared_count &) = delete;

  HEADSTART_CONSTEXPR20 void add_owner() noexcept { detail::count_up(owners_); }
  /// Adds one unless the object has ended.
  HEADSTART_CONSTEXPR20 bool try_add_owner() noexcept {
    return detail::count_up_if_used(owners_);
  }
  HEADSTART_CONSTEXPR20 void remove_owner() noexcept {
    if (detail::count_down(owners_) == 0) {
      // All owners together count as one who watches. If nobody else does, then
      // nobody can begin to, and the count ends in the same call.
      const bool is_watched = !detail::is_only_one(watchers_);
      ways_->end_object(*this, is_watched);
      if (is_watched) {
        remove_watcher();
      }
    }
  }
  HEADSTART_CONSTEXPR20 void add_watcher() noexcept {
    detail::count_up(watchers_);
  }
  HEADSTART_CONSTEXPR20 void remove_watcher() noexcept {
    if (detail::count_down(watchers_) == 0) {
      ways_->end_count(*this);
    }
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 int owners() const noexcept {
    return detail::count_of(owners_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  deleter_mark() const noexcept {
    return ways_->deleter;
  }

protected:
  HEADSTART_CONSTEXPR20 explicit shared_count(const count_ways &ways) noexcept
      : ways_(&ways) {}
  ~shared_count() = default;

private:
  const count_ways *ways_;
  int owners_ = 1;
  int watchers_ = 1;
};

/// Whether an allocator is one of ours. It isn't asked for the memory of a
/// count: in a constant it has none for a class without a default constructor.
template <class Alloc> inline constexpr bool is_own_allocator = false;
template <class T> inline constexpr bool is_own_allocator<allocator<T>> = true;

// The counts below begin with members that have a size, and their allocators
// come last. Behind an empty member without an address of its own, Visual
// Studio 2022 puts the next one to the beginning of the object, over the base.

/// Gives memory back to its allocator.
template <class Alloc> struct returns_memory {
  using pointer = typename allocator_traits<Alloc>::pointer;
  Alloc alloc;
  size_t count;
  HEADSTART_CONSTEXPR20 void operator()(pointer place) noexcept {
    allocator_traits<Alloc>::deallocate(alloc, place, count);
  }
};
/// Makes a count in memory of this allocator, which is its first argument, too.
template <class Count, class Alloc, class... Args>
[[nodiscard]] HEADSTART_CONSTEXPR20 Count *make_count(const Alloc &alloc,
                                                      Args &&...args) {
  // An allocator may want to know the size of a count, and a count wants to
  // know all about its allocator. The count is ready first.
  static_assert(sizeof(Count) != 0);
  if constexpr (is_own_allocator<Alloc>) {
    return new Count(alloc, static_cast<Args &&>(args)...);
  } else {
    using own = typename allocator_traits<Alloc>::template rebind_alloc<Count>;
    own counts(alloc);
    unique_ptr<Count, returns_memory<own>> memory(
        allocator_traits<own>::allocate(counts, 1),
        returns_memory<own>{counts, 1});
    Count *count = detail::make(headstart::to_address(memory.get()), alloc,
                                static_cast<Args &&>(args)...);
    static_cast<void>(memory.release());
    return count;
  }
}
template <class Count, class Alloc>
HEADSTART_CONSTEXPR20 void end_count_with(Count *count,
                                          [[maybe_unused]] Alloc alloc) {
  if constexpr (is_own_allocator<Alloc>) {
    delete count;
  } else {
    using own = typename allocator_traits<Alloc>::template rebind_alloc<Count>;
    using pointer = typename allocator_traits<own>::pointer;
    own counts(alloc);
    detail::unmake(*count);
    allocator_traits<own>::deallocate(
        counts, pointer_traits<pointer>::pointer_to(*count), 1);
  }
}

/// A count that knows how its object ends.
template <class D> class count_with_deleter : public shared_count {
public:
  [[nodiscard]] HEADSTART_CONSTEXPR20 D &deleter() noexcept { return deleter_; }

protected:
  HEADSTART_CONSTEXPR20 count_with_deleter(const count_ways &ways, D &deleter)
      : shared_count(ways), deleter_(static_cast<D &&>(deleter)) {}
  ~count_with_deleter() = default;

private:
  HEADSTART_NO_UNIQUE_ADDRESS D deleter_;
};

/// The count of an object that was there before.
template <class Pointer, class D, class Alloc>
class count_beside final : public count_with_deleter<D> {
public:
  HEADSTART_CONSTEXPR20 count_beside(const Alloc &alloc, Pointer object,
                                     D &deleter)
      : count_with_deleter<D>(ways, deleter), object_(object), alloc_(alloc) {}

private:
  static HEADSTART_CONSTEXPR20 void end_object(shared_count &count,
                                               bool is_watched) noexcept {
    auto &self = static_cast<count_beside &>(count);
    self.deleter()(self.object_);
    if (!is_watched) {
      detail::end_count_with(&self, self.alloc_);
    }
  }
  static HEADSTART_CONSTEXPR20 void end_count(shared_count &count) noexcept {
    auto &self = static_cast<count_beside &>(count);
    detail::end_count_with(&self, self.alloc_);
  }
  static constexpr count_ways ways = {end_object, end_count, &mark_of<D>};

  Pointer object_;
  HEADSTART_NO_UNIQUE_ADDRESS Alloc alloc_;
};

/// Stands for the value of an object that begins without one.
struct left_empty {
  constexpr left_empty operator[](size_t /*i*/) const noexcept { return {}; }
};
/// Stands for an array with the same value everywhere.
template <class T> struct same_everywhere {
  const T &value;
  constexpr const T &operator[](size_t /*i*/) const noexcept { return value; }
};
template <class Alloc, class T> struct made_row;
/// Makes one object, which may be an array. Then the value has [], too.
template <class Alloc, class T, class... Value>
HEADSTART_CONSTEXPR20 void make_shared_part([[maybe_unused]] Alloc &alloc,
                                            T *place,
                                            [[maybe_unused]] Value &&...value) {
  if constexpr (is_array_v<T>) {
    made_row<Alloc, remove_extent_t<T>> made{alloc, *place, 0};
    for (; made.count != sizeof(T) / sizeof(**place); ++made.count) {
      detail::make_shared_part(alloc, *place + made.count,
                               value[made.count]...);
    }
    made.count = 0;
  } else if constexpr ((is_same_v<Value, left_empty> || ...)) {
    detail::make_empty(place);
  } else {
    allocator_traits<Alloc>::construct(alloc, place,
                                       static_cast<Value &&>(value)...);
  }
}
/// The first objects of a row. They end with it, the last one first.
template <class Alloc, class T> struct made_row {
  Alloc &alloc;
  T *first;
  size_t count;

  HEADSTART_CONSTEXPR20 ~made_row() {
    while (count != 0) {
      --count;
      if constexpr (is_array_v<T>) {
        made_row<Alloc, remove_extent_t<T>> parts{
            alloc,
            first[count],
            sizeof(T) / sizeof(*first[count]),
        };
      } else {
        allocator_traits<Alloc>::destroy(alloc, first + count);
      }
    }
  }
};

/// The allocator that makes objects, from the one of a count: this one for
/// another type, or one of our own, which are all the same. A count that kept
/// both would be larger with some compilers, even if they are empty.
template <class Maker, class Alloc>
HEADSTART_CONSTEXPR20 Maker maker_from(const Alloc &alloc) noexcept {
  if constexpr (is_constructible_v<Maker, const Alloc &>) {
    return Maker(alloc);
  } else {
    return Maker();
  }
}

/// A count with the object in it, so that both need memory only once. `Maker`
/// is the allocator that makes the object and ends it.
template <class T, class Alloc, class Maker>
class count_around final : public shared_count {
public:
  template <class... Args>
  HEADSTART_CONSTEXPR20 explicit count_around(const Alloc &alloc,
                                              Args &&...args)
      : shared_count(ways), alloc_(alloc) {
    auto maker = detail::maker_from<Maker>(alloc);
    detail::make_shared_part(maker, object(), static_cast<Args &&>(args)...);
  }
  count_around(const count_around &) = delete;
  count_around &operator=(const count_around &) = delete;
  // NOLINTNEXTLINE(modernize-use-equals-default): the object ended before.
  HEADSTART_CONSTEXPR20 ~count_around() {}

  [[nodiscard]] HEADSTART_CONSTEXPR20 T *object() noexcept {
    return __builtin_addressof(value);
  }

private:
  static HEADSTART_CONSTEXPR20 void end_object(shared_count &count,
                                               bool is_watched) noexcept {
    auto &self = static_cast<count_around &>(count);
    auto maker = detail::maker_from<Maker>(self.alloc_);
    allocator_traits<Maker>::destroy(maker, self.object());
    if (!is_watched) {
      detail::end_count_with(&self, self.alloc_);
    }
  }
  static HEADSTART_CONSTEXPR20 void end_count(shared_count &count) noexcept {
    auto &self = static_cast<count_around &>(count);
    detail::end_count_with(&self, self.alloc_);
  }
  static constexpr count_ways ways = {end_object, end_count, nullptr};

  union {
    T value;
  };
  HEADSTART_NO_UNIQUE_ADDRESS Alloc alloc_;
};

/// Memory for a count and an array behind it. It comes in units, so that both
/// have the alignment that they need.
template <class Count, class T> struct row_memory {
  static constexpr size_t alignment = alignof(T) > alignof(Count)
                                          ? alignof(T)
                                          : alignof(Count);
  struct alignas(alignment) unit {
    unsigned char bytes[alignment];
  };
  static constexpr size_t units_of(size_t bytes) noexcept {
    return (bytes + alignment - 1) / alignment;
  }
  static constexpr size_t in_front = units_of(sizeof(Count));
};

/// The count of an array, which begins right behind it. Only in a constant the
/// array has memory of its own, because nothing there can have an array of any
/// length inside.
template <class T, class Alloc, class Maker>
class count_of_row final : public shared_count {
public:
  template <class... Value>
  [[nodiscard]] static HEADSTART_CONSTEXPR20 count_of_row *
  make(const Alloc &alloc, size_t count, Value... value) {
#if HEADSTART_CONSTANT_MEMORY
    if (__builtin_is_constant_evaluated()) {
      return detail::make_count<count_of_row>(
          alloc, allocator<T>().allocate(count), count, value...);
    }
#endif
    if (count > (static_cast<size_t>(-1) / 2) / sizeof(T)) {
      detail::too_many_objects();
    }
    using memory = row_memory<count_of_row, T>;
    using unit = typename memory::unit;
    using own = typename allocator_traits<Alloc>::template rebind_alloc<unit>;
    own units(alloc);
    const size_t size = memory::in_front + memory::units_of(count * sizeof(T));
    unique_ptr<unit, returns_memory<own>> place(
        allocator_traits<own>::allocate(units, size),
        returns_memory<own>{units, size});
    unit *const first = headstart::to_address(place.get());
    auto *const made = ::new (placement{}, static_cast<void *>(first))
        count_of_row(alloc, reinterpret_cast<T *>(first + memory::in_front),
                     count, value...);
    static_cast<void>(place.release());
    return made;
  }
  /// Use make(). A count also gets the place of its array.
  template <class... Value>
  HEADSTART_CONSTEXPR20 count_of_row(const Alloc &alloc, T *first, size_t count,
                                     const Value &...value)
      : shared_count(ways), first_(first), count_(count), alloc_(alloc) {
    auto maker = detail::maker_from<Maker>(alloc);
    made_row<Maker, T> made{maker, first_, 0};
    for (; made.count != count_; ++made.count) {
      detail::make_shared_part(maker, first_ + made.count,
                               value[made.count]...);
    }
    made.count = 0;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 T *object() const noexcept {
    return first_;
  }

private:
  static HEADSTART_CONSTEXPR20 void end_object(shared_count &count,
                                               bool is_watched) noexcept {
    auto &self = static_cast<count_of_row &>(count);
    auto maker = detail::maker_from<Maker>(self.alloc_);
    {
      made_row<Maker, T> made{maker, self.first_, self.count_};
    }
    if (!is_watched) {
      end_count(count);
    }
  }
  static HEADSTART_CONSTEXPR20 void end_count(shared_count &count) noexcept {
    auto &self = static_cast<count_of_row &>(count);
#if HEADSTART_CONSTANT_MEMORY
    if (__builtin_is_constant_evaluated()) {
      allocator<T>().deallocate(self.first_, self.count_);
      detail::end_count_with(&self, self.alloc_);
      return;
    }
#endif
    using memory = row_memory<count_of_row, T>;
    using unit = typename memory::unit;
    using own = typename allocator_traits<Alloc>::template rebind_alloc<unit>;
    using pointer = typename allocator_traits<own>::pointer;
    own units(self.alloc_);
    const size_t size =
        memory::in_front + memory::units_of(self.count_ * sizeof(T));
    auto &first = *reinterpret_cast<unit *>(&self);
    detail::unmake(self);
    allocator_traits<own>::deallocate(
        units, pointer_traits<pointer>::pointer_to(first), size);
  }
  static constexpr count_ways ways = {end_object, end_count, nullptr};

  T *first_;
  size_t count_;
  HEADSTART_NO_UNIQUE_ADDRESS Alloc alloc_;
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
