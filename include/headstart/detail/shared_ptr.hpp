#ifndef HEADSTART_DETAIL_SHARED_PTR_HPP
#define HEADSTART_DETAIL_SHARED_PTR_HPP

#include "shared_count.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Objects with several owners. The last one ends the object.

namespace headstart {
inline namespace HEADSTART_ABI {

/// Thrown when a shared_ptr is made of a weak_ptr whose object has ended.
class HEADSTART_ONE_PER_PROGRAM bad_weak_ptr : public exception {
public:
  constexpr bad_weak_ptr() noexcept = default;
  constexpr bad_weak_ptr(const bad_weak_ptr &) noexcept = default;
  bad_weak_ptr &operator=(const bad_weak_ptr &) noexcept = default;
  // GCC before version 13 finds it in a constant only if it has a body.
  // NOLINTNEXTLINE(modernize-use-equals-default)
  HEADSTART_CONSTEXPR20 ~bad_weak_ptr() override {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  what() const noexcept override {
    return "headstart::bad_weak_ptr";
  }
};

template <class T> class shared_ptr;
template <class T> class weak_ptr;
template <class T> class enable_shared_from_this;

namespace detail {

/// Whether a shared_ptr<Y> can become a shared_ptr<T>.
template <class Y, class T>
inline constexpr bool shares_as = is_convertible_v<Y *, T *>;
template <class Y, size_t N, class T>
inline constexpr bool shares_as<Y[N], T[]> = is_array_like<Y, T>;

template <class Y, class T, size_t N>
auto same_rows_convert(int)
    -> bool_constant<is_convertible_v<Y (*)[N], T (*)[N]>>;
template <class, class, size_t> false_type same_rows_convert(long);
/// Whether a shared_ptr<T> can own what a Y * points to.
template <class Y, class T>
inline constexpr bool points_for = is_convertible_v<Y *, T *>;
template <class Y, class T>
inline constexpr bool points_for<Y, T[]> = is_array_like<Y, T>;
template <class Y, class T, size_t N>
inline constexpr bool points_for<Y, T[N]> =
    decltype(detail::same_rows_convert<Y, T, N>(0))::value;

/// Ends an object that nobody gave a deleter for.
template <class Y, bool IsArray>
struct plain_delete : default_delete<conditional_t<IsArray, Y[], Y>> {};
template <class Y>
auto deletes(int, false_type /*one object*/)
    -> decltype(delete declval<Y *>(), true_type());
template <class Y>
auto deletes(int, true_type /*an array*/)
    -> decltype(delete[] declval<Y *>(), true_type());
template <class> false_type deletes(long, ...);
template <class Y, class T>
using if_deletes = enable_if_t<points_for<Y, T> &&decltype(detail::deletes<Y>(
                                   0, bool_constant<is_array_v<T>>()))::value,
                               int>;
template <class D, class P>
auto ends(int) -> decltype(declval<D &>()(declval<P &>()), true_type());
template <class, class> false_type ends(long);
template <class D, class P, class Type = int>
using if_ends = enable_if_t<
    is_constructible_v<D, D> &&decltype(detail::ends<D, P>(0))::value, Type>;
/// The last argument of a constructor for which nobody gives one. A condition
/// there is only looked at when the other arguments fit.
struct asked_last {};

/// Calls a deleter that somebody else has.
template <class D> struct borrowed_deleter {
  D *deleter;
  template <class P> HEADSTART_CONSTEXPR20 void operator()(P object) const {
    (*deleter)(object);
  }
};
/// Ends an object unless its owner has a count.
template <class P, class D> struct not_yet_shared {
  P object;
  D *deleter;
  HEADSTART_CONSTEXPR20 ~not_yet_shared() {
    if (deleter != nullptr) {
      (*deleter)(object);
    }
  }
};

/// The base of an object that wants to know its owners.
template <class T>
constexpr const enable_shared_from_this<T> *
wants_owner(const enable_shared_from_this<T> *base) noexcept {
  return base;
}
template <class Y, class = void> inline constexpr bool knows_owners = false;
template <class Y>
inline constexpr bool
    knows_owners<Y, void_t<decltype(detail::wants_owner(declval<Y *>()))>> =
        true;

/// Looks into owners of any type.
struct share_access {
  template <class Owner>
  static HEADSTART_CONSTEXPR20 shared_count *
  count(const Owner &owner) noexcept {
    return owner.count_;
  }
  template <class Owner>
  static HEADSTART_CONSTEXPR20 auto *object(const Owner &owner) noexcept {
    return owner.object_;
  }
  /// The first owner of the object that a new count has in it.
  template <class T, class Count>
  static HEADSTART_CONSTEXPR20 shared_ptr<T> own(Count *count) noexcept {
    shared_ptr<T> owner;
    owner.count_ = count;
    owner.object_ = count->object();
    owner.introduce(count->object());
    return owner;
  }
  template <class T, class Y>
  static HEADSTART_CONSTEXPR20 void tell(const enable_shared_from_this<T> *base,
                                         const shared_ptr<Y> &owner) noexcept {
    if (base->watcher_.expired()) {
      base->watcher_ = owner;
    }
  }
};

/// What a shared_ptr and a weak_ptr have in common: an order by their counts,
/// so that all owners of an object are equal, whatever part they point to.
template <class Self> class ordered_by_owner {
public:
  template <class Owner>
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool
  owner_before(const Owner &other) const noexcept {
    return count() < share_access::count(other);
  }
  template <class Owner>
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool
  owner_equal(const Owner &other) const noexcept {
    return count() == share_access::count(other);
  }
  [[nodiscard]] size_t owner_hash() const noexcept {
    return hash<shared_count *>()(count());
  }
  /// How many owners the object has now.
  [[nodiscard]] HEADSTART_CONSTEXPR20 long use_count() const noexcept {
    return count() == nullptr ? 0 : count()->owners();
  }

private:
  [[nodiscard]] HEADSTART_CONSTEXPR20 shared_count *count() const noexcept {
    return share_access::count(static_cast<const Self &>(*this));
  }
};
} // namespace detail

/// One of several owners of an object. The object ends with the last of them.
///
///     auto a = hs::make_shared<int>(5);
///     auto b = a;      // Both own the same 5.
///     a.reset();       // b still has it.
///
/// Several threads may each have an owner of the same object. One owner isn't
/// for several threads.
template <class T>
class shared_ptr : public detail::ordered_by_owner<shared_ptr<T>> {
  using count_allocator = allocator<char>;

public:
  using element_type = remove_extent_t<T>;
  using weak_type = weak_ptr<T>;

  constexpr shared_ptr() noexcept = default;
  constexpr shared_ptr(nullptr_t) noexcept {}
  /// Owns what `new` has made.
  template <class Y, detail::if_deletes<Y, T> = 0>
  HEADSTART_CONSTEXPR20 explicit shared_ptr(Y *object) {
    detail::plain_delete<Y, is_array_v<T>> deleter;
    own(object, deleter, count_allocator());
  }
  /// The deleter ends the object. The count gets its memory of the allocator.
  template <class Y, class D, class Alloc = count_allocator,
            enable_if_t<detail::points_for<Y, T>, int> = 0,
            detail::if_ends<D, Y *> = 0>
  HEADSTART_CONSTEXPR20 shared_ptr(Y *object, D deleter,
                                   Alloc alloc = Alloc()) {
    own(object, deleter, alloc);
  }
  // A deleter may be a lambda for every type that can't be asked whether it
  // takes a nullptr. So it is only asked if there is one.
  template <class D, class Alloc = count_allocator>
  HEADSTART_CONSTEXPR20
  shared_ptr(nullptr_t object, D deleter, Alloc alloc = Alloc(),
             detail::if_ends<D, nullptr_t, detail::asked_last> = {}) {
    own(object, deleter, alloc);
  }
  /// Owns the same object as another one, but points to something else, such as
  /// a member of it.
  template <class Y>
  HEADSTART_CONSTEXPR20 shared_ptr(const shared_ptr<Y> &other,
                                   element_type *object) noexcept
      : object_(object), count_(other.count_) {
    if (count_ != nullptr) {
      count_->add_owner();
    }
  }
  template <class Y>
  HEADSTART_CONSTEXPR20 shared_ptr(shared_ptr<Y> &&other,
                                   element_type *object) noexcept
      : object_(object), count_(other.count_) {
    other.object_ = nullptr;
    other.count_ = nullptr;
  }
  HEADSTART_CONSTEXPR20 shared_ptr(const shared_ptr &other) noexcept
      : shared_ptr(other, other.object_) {}
  HEADSTART_CONSTEXPR20 shared_ptr(shared_ptr &&other) noexcept
      : shared_ptr(static_cast<shared_ptr &&>(other), other.object_) {}
  template <class Y, enable_if_t<detail::shares_as<Y, T>, int> = 0>
  HEADSTART_CONSTEXPR20 shared_ptr(const shared_ptr<Y> &other) noexcept
      : shared_ptr(other, other.object_) {}
  template <class Y, enable_if_t<detail::shares_as<Y, T>, int> = 0>
  HEADSTART_CONSTEXPR20 shared_ptr(shared_ptr<Y> &&other) noexcept
      : shared_ptr(static_cast<shared_ptr<Y> &&>(other), other.object_) {}
  /// Throws bad_weak_ptr if the object has ended.
  template <class Y, enable_if_t<detail::shares_as<Y, T>, int> = 0>
  HEADSTART_CONSTEXPR20 explicit shared_ptr(const weak_ptr<Y> &other)
      : count_(other.count_) {
    if (count_ == nullptr || !count_->try_add_owner()) {
      detail::raise<bad_weak_ptr>();
    }
    object_ = other.object_;
  }
  template <class Y, class D,
            enable_if_t<detail::shares_as<Y, T> &&
                            is_convertible_v<typename unique_ptr<Y, D>::pointer,
                                             element_type *>,
                        int> = 0>
  HEADSTART_CONSTEXPR20 shared_ptr(unique_ptr<Y, D> &&other) {
    if (other.get() == nullptr) {
      return;
    }
    if constexpr (is_lvalue_reference_v<D>) {
      detail::borrowed_deleter<remove_reference_t<D>> deleter{
          __builtin_addressof(other.get_deleter()),
      };
      begin(other.get(), deleter, count_allocator());
    } else {
      begin(other.get(), other.get_deleter(), count_allocator());
    }
    introduce(headstart::to_address(other.release()));
  }
  HEADSTART_CONSTEXPR20 ~shared_ptr() {
    if (count_ != nullptr) {
      count_->remove_owner();
    }
  }

  // Clang before version 12 ends a parameter in a constant as if it still had
  // what it was given, so the old object is in a variable.
  HEADSTART_CONSTEXPR20 shared_ptr &
  operator=(const shared_ptr &other) noexcept {
    shared_ptr made(other);
    swap(made);
    return *this;
  }
  HEADSTART_CONSTEXPR20 shared_ptr &operator=(shared_ptr &&other) noexcept {
    return become(static_cast<shared_ptr &&>(other));
  }
  /// Takes anything that a shared_ptr can be made of without a cast.
  template <class Other,
            enable_if_t<is_convertible_v<Other, shared_ptr>, int> = 0>
  HEADSTART_CONSTEXPR20 shared_ptr &operator=(Other &&other) noexcept(
      is_nothrow_constructible_v<shared_ptr, Other>) {
    return become(static_cast<Other &&>(other));
  }
  HEADSTART_CONSTEXPR20 void swap(shared_ptr &other) noexcept {
    detail::swap_values(object_, other.object_);
    detail::swap_values(count_, other.count_);
  }
  HEADSTART_CONSTEXPR20 void reset() noexcept { *this = shared_ptr(); }
  /// Owns another object, with a deleter and an allocator if they are given.
  template <class Y, class... More,
            enable_if_t<is_constructible_v<shared_ptr, Y *, More...>, int> = 0>
  HEADSTART_CONSTEXPR20 void reset(Y *object, More... more) {
    *this = shared_ptr(object, static_cast<More &&>(more)...);
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 element_type *get() const noexcept {
    return object_;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20
      typename detail::add_reference<element_type>::lvalue
      operator*() const noexcept {
    HEADSTART_EXPECT(object_ != nullptr, "an empty shared_ptr has no *");
    return *object_;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 element_type *
  operator->() const noexcept {
    HEADSTART_EXPECT(object_ != nullptr, "an empty shared_ptr has no ->");
    return object_;
  }
  /// For a shared_ptr of an array.
  template <class Item = element_type>
  [[nodiscard]] HEADSTART_CONSTEXPR20 Item &operator[](ptrdiff_t i) const {
    HEADSTART_EXPECT(object_ != nullptr, "an empty shared_ptr has no []");
    return object_[i];
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 explicit operator bool() const noexcept {
    return object_ != nullptr;
  }

private:
  template <class> friend class shared_ptr;
  template <class> friend class weak_ptr;
  friend struct detail::share_access;

  template <class Other>
  HEADSTART_CONSTEXPR20 shared_ptr &become(Other &&other) {
    shared_ptr made(static_cast<Other &&>(other));
    swap(made);
    return *this;
  }
  template <class P, class D, class Alloc>
  HEADSTART_CONSTEXPR20 void begin(P object, D &deleter, const Alloc &alloc) {
    count_ = detail::make_count<detail::count_beside<P, D, Alloc>>(
        alloc, object, deleter);
    object_ = object;
  }
  /// The same for an object that has no owner. It ends if there is no memory.
  template <class P, class D, class Alloc>
  HEADSTART_CONSTEXPR20 void own(P object, D &deleter, const Alloc &alloc) {
    detail::not_yet_shared<P, D> guard{object, __builtin_addressof(deleter)};
    begin(object, deleter, alloc);
    guard.deleter = nullptr;
    introduce(object);
  }
  /// Tells an object about its first owner, if it wants to know.
  constexpr void introduce(nullptr_t) noexcept {}
  template <class Y>
  HEADSTART_CONSTEXPR20 void introduce([[maybe_unused]] Y *object) noexcept {
    using type = remove_cv_t<Y>;
    if constexpr (!is_array_v<T> && detail::knows_owners<type>) {
      if (object != nullptr) {
        auto *const found = const_cast<type *>(object);
        detail::share_access::tell(detail::wants_owner(found),
                                   shared_ptr<type>(*this, found));
      }
    }
  }

  element_type *object_ = nullptr;
  detail::shared_count *count_ = nullptr;
};
template <class T> shared_ptr(weak_ptr<T>) -> shared_ptr<T>;
template <class T, class D> shared_ptr(unique_ptr<T, D>) -> shared_ptr<T>;

namespace detail {
/// Whether a pointer to a Y becomes one to a T without a look at the object,
/// which may have ended. A virtual base needs that look.
template <class Y, class T, class = void>
inline constexpr bool converts_unseen = false;
template <class Y, class T>
inline constexpr bool
    converts_unseen<Y, T,
                    void_t<decltype(static_cast<remove_cv_t<Y> *>(
                        const_cast<remove_cv_t<T> *>(declval<T *>())))>> = true;
} // namespace detail

/// Watches an object that others own, without keeping it alive. lock() gives an
/// owner as long as there is one.
template <class T>
class weak_ptr : public detail::ordered_by_owner<weak_ptr<T>> {
public:
  using element_type = remove_extent_t<T>;

  constexpr weak_ptr() noexcept = default;
  HEADSTART_CONSTEXPR20 weak_ptr(const weak_ptr &other) noexcept
      : weak_ptr(other.object_, other.count_) {}
  HEADSTART_CONSTEXPR20 weak_ptr(weak_ptr &&other) noexcept { swap(other); }
  template <class Y, enable_if_t<detail::shares_as<Y, T>, int> = 0>
  HEADSTART_CONSTEXPR20 weak_ptr(const shared_ptr<Y> &other) noexcept
      : weak_ptr(other.object_, other.count_) {}
  template <class Y, enable_if_t<detail::shares_as<Y, T>, int> = 0>
  HEADSTART_CONSTEXPR20 weak_ptr(const weak_ptr<Y> &other) noexcept
      : weak_ptr(object_of(other), other.count_) {}
  HEADSTART_CONSTEXPR20 ~weak_ptr() {
    if (count_ != nullptr) {
      count_->remove_watcher();
    }
  }

  HEADSTART_CONSTEXPR20 weak_ptr &operator=(const weak_ptr &other) noexcept {
    weak_ptr made(other);
    swap(made);
    return *this;
  }
  HEADSTART_CONSTEXPR20 weak_ptr &operator=(weak_ptr &&other) noexcept {
    return become(static_cast<weak_ptr &&>(other));
  }
  /// Takes a shared_ptr, too.
  template <class Other,
            enable_if_t<is_convertible_v<Other, weak_ptr>, int> = 0>
  HEADSTART_CONSTEXPR20 weak_ptr &operator=(Other &&other) noexcept {
    return become(static_cast<Other &&>(other));
  }
  HEADSTART_CONSTEXPR20 void swap(weak_ptr &other) noexcept {
    detail::swap_values(object_, other.object_);
    detail::swap_values(count_, other.count_);
  }
  HEADSTART_CONSTEXPR20 void reset() noexcept { *this = weak_ptr(); }

  /// Whether the object has ended.
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool expired() const noexcept {
    return this->use_count() == 0;
  }
  /// An owner of the object, or an empty one if the object has ended.
  [[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T> lock() const noexcept {
    shared_ptr<T> owner;
    if (count_ != nullptr && count_->try_add_owner()) {
      owner.object_ = object_;
      owner.count_ = count_;
    }
    return owner;
  }

private:
  template <class> friend class shared_ptr;
  template <class> friend class weak_ptr;
  friend struct detail::share_access;

  template <class Other> HEADSTART_CONSTEXPR20 weak_ptr &become(Other &&other) {
    weak_ptr made(static_cast<Other &&>(other));
    swap(made);
    return *this;
  }
  HEADSTART_CONSTEXPR20 weak_ptr(element_type *object,
                                 detail::shared_count *count) noexcept
      : object_(object), count_(count) {
    if (count_ != nullptr) {
      count_->add_watcher();
    }
  }
  template <class Y>
  static HEADSTART_CONSTEXPR20 element_type *
  object_of(const weak_ptr<Y> &other) noexcept {
    if constexpr (detail::converts_unseen<Y, T>) {
      return other.object_;
    } else {
      return other.lock().get();
    }
  }

  element_type *object_ = nullptr;
  detail::shared_count *count_ = nullptr;
};
template <class T> weak_ptr(shared_ptr<T>) -> weak_ptr<T>;

/// A base for a class whose objects give out owners of themselves. An object
/// needs a first owner before it can do that.
template <class T> class enable_shared_from_this {
public:
  /// Throws bad_weak_ptr if the object has no owner.
  [[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<T> shared_from_this() {
    return shared_ptr<T>(watcher_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 shared_ptr<const T>
  shared_from_this() const {
    return shared_ptr<const T>(watcher_);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 weak_ptr<T> weak_from_this() noexcept {
    return watcher_;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 weak_ptr<const T>
  weak_from_this() const noexcept {
    return watcher_;
  }

protected:
  constexpr enable_shared_from_this() noexcept = default;
  // The owners of one object aren't those of its copy.
  constexpr enable_shared_from_this(
      const enable_shared_from_this & /*other*/) noexcept {}
  // NOLINTNEXTLINE(bugprone-unhandled-self-assignment)
  HEADSTART_CONSTEXPR20 enable_shared_from_this &
  operator=(const enable_shared_from_this & /*other*/) noexcept {
    return *this;
  }
  // NOLINTNEXTLINE(modernize-use-equals-default): GCC 10 wants a body.
  HEADSTART_CONSTEXPR20 ~enable_shared_from_this() {}

private:
  friend struct detail::share_access;
  mutable weak_ptr<T> watcher_;
};

template <class T>
HEADSTART_CONSTEXPR20 void swap(shared_ptr<T> &a, shared_ptr<T> &b) noexcept {
  a.swap(b);
}
template <class T>
HEADSTART_CONSTEXPR20 void swap(weak_ptr<T> &a, weak_ptr<T> &b) noexcept {
  a.swap(b);
}

HEADSTART_POINTER_RELATIONS(shared_ptr);

template <class T>
struct hash<shared_ptr<T>> : detail::hash_of_owner<shared_ptr<T>> {};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
