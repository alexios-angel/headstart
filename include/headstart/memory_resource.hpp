#ifndef HEADSTART_MEMORY_RESOURCE_HPP
#define HEADSTART_MEMORY_RESOURCE_HPP

#include "cstddef.hpp"
#include "detail/allocator.hpp"
#include "detail/atomic_operations.hpp"
#include "detail/immortal.hpp"
#include "detail/made_with_allocator.hpp"
#include "detail/pmr.hpp"
#include "detail/raise.hpp"
#include "new.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Containers of one type whose memory comes from different places. In a
/// constant all of it comes from `new`, because nothing else can give any.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace pmr {

/// Where memory comes from. A class that is derived from it says how to get
/// some bytes, and how to give them back.
class memory_resource {
public:
  constexpr memory_resource() noexcept = default;
  constexpr memory_resource(const memory_resource &) noexcept = default;
  memory_resource &operator=(const memory_resource &) noexcept = default;
  HEADSTART_CONSTEXPR20 virtual ~memory_resource() = default;

  /// Gets some bytes, at an address that the alignment divides.
  [[nodiscard]] void *allocate(size_t bytes,
                               size_t alignment = alignof(max_align_t)) {
    return do_allocate(bytes, alignment);
  }
  /// Gives them back. Both numbers are the same as before.
  void deallocate(void *place, size_t bytes,
                  size_t alignment = alignof(max_align_t)) {
    do_deallocate(place, bytes, alignment);
  }
  /// Whether each of both can take back what the other one has given.
  [[nodiscard]] bool is_equal(const memory_resource &other) const noexcept {
    return do_is_equal(other);
  }

private:
  virtual void *do_allocate(size_t bytes, size_t alignment) = 0;
  virtual void do_deallocate(void *place, size_t bytes, size_t alignment) = 0;
  [[nodiscard]] virtual bool
  do_is_equal(const memory_resource &other) const noexcept = 0;
};
[[nodiscard]] constexpr bool operator==(const memory_resource &a,
                                        const memory_resource &b) noexcept {
  return &a == &b || a.is_equal(b);
}
#if !HEADSTART_SPACESHIP
[[nodiscard]] constexpr bool operator!=(const memory_resource &a,
                                        const memory_resource &b) noexcept {
  return !(a == b);
}
#endif
} // namespace pmr

namespace detail {
class new_resource final : public pmr::memory_resource {
  void *do_allocate(size_t bytes, size_t alignment) override {
    return alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__
               ? ::operator new(bytes, static_cast<align_val_t>(alignment))
               : ::operator new(bytes);
  }
  void do_deallocate(void *place, size_t /*bytes*/, size_t alignment) override {
    if (alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
      ::operator delete(place, static_cast<align_val_t>(alignment));
    } else {
      ::operator delete(place);
    }
  }
  [[nodiscard]] bool
  do_is_equal(const memory_resource &other) const noexcept override {
    return this == &other;
  }
};
class no_resource final : public pmr::memory_resource {
  void *do_allocate(size_t /*bytes*/, size_t /*alignment*/) override {
#if __has_include(<new>)
    detail::raise<bad_alloc>();
#else
    detail::fail("this resource has no memory");
#endif
  }
  void do_deallocate(void * /*place*/, size_t /*bytes*/,
                     size_t /*alignment*/) override {}
  [[nodiscard]] bool
  do_is_equal(const memory_resource &other) const noexcept override {
    return this == &other;
  }
};
struct HEADSTART_ONE_PER_PROGRAM resources {
  HEADSTART_NEVER_ENDED static inline immortal<new_resource> from_new{};
  HEADSTART_NEVER_ENDED static inline immortal<no_resource> none{};
  /// The one that everybody gets who names no other.
  static inline pmr::memory_resource *usual = &from_new.value;
};
/// The address of one of them, without a hint which one it is. GCC guesses that
/// a virtual call goes to some other resource of the program, and then warns
/// that this object is too small for it. It isn't constexpr, or GCC would look
/// behind it after all.
template <class Resource>
[[nodiscard]] Resource *out_of_sight(Resource &resource) noexcept {
  return __builtin_launder(&resource);
}
} // namespace detail

namespace pmr {
/// The resource that uses `new` and `delete`.
[[nodiscard]] constexpr memory_resource *new_delete_resource() noexcept {
  return __builtin_is_constant_evaluated()
             ? &detail::resources::from_new.value
             : detail::out_of_sight(detail::resources::from_new.value);
}
/// A resource without any memory. Behind a buffer it makes sure that a program
/// gets no other memory.
[[nodiscard]] constexpr memory_resource *null_memory_resource() noexcept {
  return __builtin_is_constant_evaluated()
             ? &detail::resources::none.value
             : detail::out_of_sight(detail::resources::none.value);
}
/// The resource of all containers for which nobody names one.
[[nodiscard]] constexpr memory_resource *get_default_resource() noexcept {
  return __builtin_is_constant_evaluated()
             ? new_delete_resource()
             : detail::atoms::load(detail::resources::usual,
                                   memory_order::acquire);
}
/// Changes it for the whole program, and gives the old one. nullptr stands for
/// new_delete_resource().
inline memory_resource *
set_default_resource(memory_resource *resource) noexcept {
  return detail::atoms::exchange(detail::resources::usual,
                                 resource == nullptr ? new_delete_resource()
                                                     : resource,
                                 memory_order::acq_rel);
}

/// An allocator that asks a memory_resource. All containers with it have the
/// same type, whatever resource each one uses.
template <class T> class polymorphic_allocator {
public:
  using value_type = T;

  constexpr polymorphic_allocator() noexcept
      : resource_(pmr::get_default_resource()) {}
  constexpr polymorphic_allocator(memory_resource *resource) noexcept
      : resource_(resource) {}
  constexpr polymorphic_allocator(const polymorphic_allocator &) noexcept =
      default;
  template <class U>
  constexpr polymorphic_allocator(
      const polymorphic_allocator<U> &other) noexcept
      : resource_(other.resource()) {}
  polymorphic_allocator &operator=(const polymorphic_allocator &) = delete;

  [[nodiscard]] HEADSTART_CONSTEXPR20 T *allocate(size_t count) {
    return allocate_object<T>(count);
  }
  HEADSTART_CONSTEXPR20 void deallocate(T *place, size_t count) noexcept {
    deallocate_object(place, count);
  }
  [[nodiscard]] void *allocate_bytes(size_t bytes,
                                     size_t alignment = alignof(max_align_t)) {
    return resource_->allocate(bytes, alignment);
  }
  void deallocate_bytes(void *place, size_t bytes,
                        size_t alignment = alignof(max_align_t)) {
    resource_->deallocate(place, bytes, alignment);
  }
  /// Memory for objects of any type.
  template <class U>
  [[nodiscard]] HEADSTART_CONSTEXPR20 U *allocate_object(size_t count = 1) {
    if (HEADSTART_IN_CONSTANT20) {
      return detail::allocate<U>(count);
    }
    if (count > static_cast<size_t>(-1) / sizeof(U)) {
      detail::too_many_objects();
    }
    return static_cast<U *>(resource_->allocate(count * sizeof(U), alignof(U)));
  }
  template <class U>
  HEADSTART_CONSTEXPR20 void deallocate_object(U *place, size_t count = 1) {
    if (HEADSTART_IN_CONSTANT20) {
      detail::free(place, count);
    } else {
      resource_->deallocate(place, count * sizeof(U), alignof(U));
    }
  }
  /// Memory and an object in it, as `new` makes it.
  template <class U, class... Args>
  [[nodiscard]] HEADSTART_CONSTEXPR20 U *new_object(Args &&...args) {
    unused_memory<U> memory{*this, allocate_object<U>()};
    construct(memory.place, static_cast<Args &&>(args)...);
    U *const made = memory.place;
    memory.place = nullptr;
    return made;
  }
  template <class U> HEADSTART_CONSTEXPR20 void delete_object(U *place) {
    detail::unmake(*place);
    deallocate_object(place);
  }
  /// Makes an object, and hands this allocator on if its type wants one. So the
  /// texts in a vector get their memory from where the vector has its own.
  template <class U, class... Args>
  HEADSTART_CONSTEXPR20 void construct(U *place, Args &&...args) {
    headstart::uninitialized_construct_using_allocator(
        place, *this, static_cast<Args &&>(args)...);
  }

  [[nodiscard]] constexpr polymorphic_allocator
  select_on_container_copy_construction() const noexcept {
    return polymorphic_allocator();
  }
  [[nodiscard]] constexpr memory_resource *resource() const noexcept {
    return resource_;
  }

private:
  /// Gives the memory back if a constructor throws.
  template <class U> struct unused_memory {
    polymorphic_allocator &from;
    U *place;
    HEADSTART_CONSTEXPR20 ~unused_memory() {
      if (place != nullptr) {
        from.deallocate_object(place);
      }
    }
  };

  memory_resource *resource_;
};
template <class T, class U>
[[nodiscard]] constexpr bool
operator==(const polymorphic_allocator<T> &a,
           const polymorphic_allocator<U> &b) noexcept {
  return *a.resource() == *b.resource();
}
#if !HEADSTART_SPACESHIP
template <class T, class U>
[[nodiscard]] constexpr bool
operator!=(const polymorphic_allocator<T> &a,
           const polymorphic_allocator<U> &b) noexcept {
  return !(a == b);
}
#endif

/// Gives memory from one block after another, and takes nothing back before
/// release() or its end. Nothing is faster for many small objects that end
/// together. Only one thread at a time may use it.
class monotonic_buffer_resource : public memory_resource {
public:
  monotonic_buffer_resource() noexcept
      : monotonic_buffer_resource(pmr::get_default_resource()) {}
  explicit monotonic_buffer_resource(memory_resource *upstream) noexcept
      : upstream_(upstream) {}
  explicit monotonic_buffer_resource(
      size_t size,
      memory_resource *upstream = pmr::get_default_resource()) noexcept
      : upstream_(upstream), first_next_(size), next_(size) {}
  /// Begins with memory that is there already, such as a local array.
  monotonic_buffer_resource(
      void *buffer, size_t size,
      memory_resource *upstream = pmr::get_default_resource()) noexcept
      : upstream_(upstream), buffer_(static_cast<char *>(buffer)), size_(size),
        at_(buffer_), left_(size), first_next_(2 * size), next_(first_next_) {}
  monotonic_buffer_resource(const monotonic_buffer_resource &) = delete;
  monotonic_buffer_resource &
  operator=(const monotonic_buffer_resource &) = delete;
  HEADSTART_CONSTEXPR20 ~monotonic_buffer_resource() override { release(); }

  /// Gives all blocks back, and begins again with the memory from before.
  HEADSTART_CONSTEXPR20 void release() {
    while (newest_ != nullptr) {
      block *const older = newest_->older;
      upstream_->deallocate(newest_, newest_->size);
      newest_ = older;
    }
    at_ = buffer_;
    left_ = size_;
    next_ = first_next_;
  }
  [[nodiscard]] memory_resource *upstream_resource() const noexcept {
    return upstream_;
  }

private:
  struct alignas(max_align_t) block {
    block *older;
    size_t size;
  };

  void *do_allocate(size_t bytes, size_t alignment) override {
    size_t gap = gap_before(alignment);
    if (left_ < gap || left_ - gap < bytes) {
      get_block(bytes, alignment);
      gap = gap_before(alignment);
    }
    char *const place = at_ + gap;
    at_ = place + bytes;
    left_ -= gap + bytes;
    return place;
  }
  void do_deallocate(void * /*place*/, size_t /*bytes*/,
                     size_t /*alignment*/) override {}
  [[nodiscard]] bool
  do_is_equal(const memory_resource &other) const noexcept override {
    return this == &other;
  }

  /// The bytes that are left out so that the alignment divides the address.
  [[nodiscard]] size_t gap_before(size_t alignment) const noexcept {
    return (0 - reinterpret_cast<size_t>(at_)) & (alignment - 1);
  }
  void get_block(size_t bytes, size_t alignment) {
    const size_t room = bytes > next_ ? bytes : next_;
    const size_t whole = room + sizeof(block) + alignment;
    // More than a number can say: upstream refuses the largest one instead.
    const size_t size = whole < room ? static_cast<size_t>(-1) : whole;
    void *const place = upstream_->allocate(size);
    newest_ = detail::make(static_cast<block *>(place), block{newest_, size});
    at_ = reinterpret_cast<char *>(newest_ + 1);
    left_ = size - sizeof(block);
    next_ = 2 * size;
  }

  memory_resource *upstream_;
  char *buffer_ = nullptr;
  size_t size_ = 0;
  char *at_ = nullptr;
  size_t left_ = 0;
  size_t first_next_ = 1024;
  size_t next_ = 1024;
  block *newest_ = nullptr;
};

} // namespace pmr
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
