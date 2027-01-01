#ifndef HEADSTART_STOP_TOKEN_HPP
#define HEADSTART_STOP_TOKEN_HPP

#include "detail/count.hpp"
#include "detail/lock_word.hpp"
#include "type_traits.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Asks others to stop what they do. They look at a token from time to time, or
/// give it a function that runs as soon as somebody asks.
///
///     hs::stop_source source;
///     void work(hs::stop_token token) {
///       while (!token.stop_requested()) {
///         // One more step.
///       }
///     }
///     void end() { source.request_stop(); }

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A function that runs when somebody asks to stop. While it waits, `place` is
/// what points to it.
struct stop_entry {
  void (*run)(stop_entry *self) noexcept;
  // Its neighbours in the list change these two even if the callback is const.
  // In a constant GCC before 13 and clang 11 can't read what is mutable.
#if (HEADSTART_GCC && HEADSTART_GCC < 13) || HEADSTART_CLANG_11
  stop_entry *next = nullptr;
  stop_entry **place = nullptr;
#else
  mutable stop_entry *next = nullptr;
  mutable stop_entry **place = nullptr;
#endif
};

/// What all sources, tokens and functions of one request share.
class stop_state {
public:
  HEADSTART_CONSTEXPR20 void add_owner() noexcept { detail::count_up(owners_); }
  HEADSTART_CONSTEXPR20 void remove_owner() noexcept {
    if (detail::count_down(owners_) == 0) {
      delete this;
    }
  }
  constexpr void add_source() noexcept { detail::count_up(sources_); }
  constexpr void remove_source() noexcept { detail::count_down(sources_); }

  [[nodiscard]] constexpr bool is_asked() const noexcept {
    return atoms::load(asked_, memory_order::acquire) != 0;
  }
  /// Whether somebody has asked, or still can. The last source may ask before
  /// it goes, so this looks for a source first.
  [[nodiscard]] constexpr bool can_be_asked() const noexcept {
    return atoms::load(sources_, memory_order::acquire) != 0 || is_asked();
  }

  /// Runs all functions, unless somebody has asked before. No function runs
  /// under the lock, so each may use this state, too, or end itself.
  constexpr bool ask() noexcept {
    door_.lock(atoms::no_end{});
    if (is_asked()) {
      door_.unlock();
      return false;
    }
    runner_ = detail::number_of_this_thread();
    atoms::store(asked_, 1, memory_order::release);
    while (first_ != nullptr) {
      stop_entry *const entry = first_;
      take_out(*entry);
      atoms::store(running_, entry, memory_order::relaxed);
      door_.unlock();
      entry->run(entry);
      door_.lock(atoms::no_end{});
      atoms::store(running_, static_cast<stop_entry *>(nullptr),
                   memory_order::release);
      atoms::notify(running_, true);
    }
    door_.unlock();
    return true;
  }
  /// Says false if the function has to run at once.
  constexpr bool add(stop_entry &entry) noexcept {
    door_.lock(atoms::no_end{});
    const bool waits = !is_asked();
    if (waits) {
      entry.next = first_;
      entry.place = &first_;
      if (first_ != nullptr) {
        first_->place = &entry.next;
      }
      first_ = &entry;
    }
    door_.unlock();
    return waits;
  }
  /// Waits for the end of a function that another thread runs now.
  constexpr void remove(stop_entry &entry) noexcept {
    door_.lock(atoms::no_end{});
    if (entry.place != nullptr) {
      take_out(entry);
    }
    const bool runs = atoms::load(running_, memory_order::relaxed) == &entry &&
                      runner_ != detail::number_of_this_thread();
    door_.unlock();
    if (runs) {
      atoms::wait(running_, &entry, memory_order::acquire);
    }
  }

private:
  static constexpr void take_out(stop_entry &entry) noexcept {
    *entry.place = entry.next;
    if (entry.next != nullptr) {
      entry.next->place = entry.place;
    }
    entry.place = nullptr;
  }

  int owners_ = 1;
  int sources_ = 1;
  int asked_ = 0;
  lock_word door_;
  stop_entry *first_ = nullptr;
  stop_entry *running_ = nullptr;
  size_t runner_ = 0;
};

/// Points to a state and is one of its owners, or points to none. By `shared`
/// and `ptr` clang's analyzer knows that others may still own it.
class shared_stop_ptr {
public:
  HEADSTART_CONSTEXPR20 shared_stop_ptr() noexcept = default;
  HEADSTART_CONSTEXPR20 explicit shared_stop_ptr(stop_state *made) noexcept
      : state_(made) {}
  HEADSTART_CONSTEXPR20 shared_stop_ptr(const shared_stop_ptr &other) noexcept
      : state_(other.state_) {
    if (state_ != nullptr) {
      state_->add_owner();
    }
  }
  HEADSTART_CONSTEXPR20 shared_stop_ptr(shared_stop_ptr &&other) noexcept
      : state_(other.state_) {
    other.state_ = nullptr;
  }
  HEADSTART_CONSTEXPR20 shared_stop_ptr &
  operator=(const shared_stop_ptr &other) noexcept {
    shared_stop_ptr copy(other);
    swap(copy);
    return *this;
  }
  HEADSTART_CONSTEXPR20 shared_stop_ptr &
  operator=(shared_stop_ptr &&other) noexcept {
    shared_stop_ptr moved(static_cast<shared_stop_ptr &&>(other));
    swap(moved);
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~shared_stop_ptr() {
    if (state_ != nullptr) {
      state_->remove_owner();
    }
  }
  HEADSTART_CONSTEXPR20 void swap(shared_stop_ptr &other) noexcept {
    stop_state *const mine = state_;
    state_ = other.state_;
    other.state_ = mine;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 stop_state *get() const noexcept {
    return state_;
  }

private:
  stop_state *state_ = nullptr;
};

} // namespace detail

template <class CallbackFn> class stop_callback;

/// Says whether somebody has asked to stop.
class stop_token {
public:
  template <class CallbackFn> using callback_type = stop_callback<CallbackFn>;

  HEADSTART_CONSTEXPR20 stop_token() noexcept = default;

  [[nodiscard]] HEADSTART_CONSTEXPR20 bool stop_requested() const noexcept {
    return owner_.get() != nullptr && owner_.get()->is_asked();
  }
  /// Says false if nobody has asked, and nobody can any more.
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool stop_possible() const noexcept {
    return owner_.get() != nullptr && owner_.get()->can_be_asked();
  }

  HEADSTART_CONSTEXPR20 void swap(stop_token &other) noexcept {
    owner_.swap(other.owner_);
  }
  friend HEADSTART_CONSTEXPR20 void swap(stop_token &a,
                                         stop_token &b) noexcept {
    a.swap(b);
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool
  operator==(const stop_token &a, const stop_token &b) noexcept {
    return a.owner_.get() == b.owner_.get();
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool
  operator!=(const stop_token &a, const stop_token &b) noexcept {
    return !(a == b);
  }

private:
  friend class stop_source;
  template <class CallbackFn> friend class stop_callback;

  detail::shared_stop_ptr owner_;
};

/// Says that a stop_source isn't meant to ask anybody.
struct nostopstate_t {
  explicit nostopstate_t() = default;
};
inline constexpr nostopstate_t nostopstate{};

/// Asks everybody to stop who has one of its tokens. Copies of it ask the same
/// ones.
class stop_source {
public:
  HEADSTART_CONSTEXPR20 stop_source() : owner_(new detail::stop_state) {}
  HEADSTART_CONSTEXPR20 explicit stop_source(nostopstate_t /*none*/) noexcept {}
  HEADSTART_CONSTEXPR20 stop_source(const stop_source &other) noexcept
      : owner_(other.owner_) {
    if (stop_possible()) {
      owner_.get()->add_source();
    }
  }
  HEADSTART_CONSTEXPR20 stop_source(stop_source &&other) noexcept = default;
  HEADSTART_CONSTEXPR20 stop_source &
  operator=(const stop_source &other) noexcept {
    stop_source copy(other);
    swap(copy);
    return *this;
  }
  HEADSTART_CONSTEXPR20 stop_source &operator=(stop_source &&other) noexcept {
    stop_source moved(static_cast<stop_source &&>(other));
    swap(moved);
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~stop_source() {
    if (stop_possible()) {
      owner_.get()->remove_source();
    }
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 stop_token get_token() const noexcept {
    stop_token token;
    token.owner_ = owner_;
    return token;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool stop_possible() const noexcept {
    return owner_.get() != nullptr;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool stop_requested() const noexcept {
    return stop_possible() && owner_.get()->is_asked();
  }
  /// Asks, and runs the functions that wait for it. Says false if somebody has
  /// asked before. One of the functions may end this source.
  HEADSTART_CONSTEXPR20 bool request_stop() noexcept {
    const detail::shared_stop_ptr state(owner_);
    return state.get() != nullptr && state.get()->ask();
  }

  HEADSTART_CONSTEXPR20 void swap(stop_source &other) noexcept {
    owner_.swap(other.owner_);
  }
  friend HEADSTART_CONSTEXPR20 void swap(stop_source &a,
                                         stop_source &b) noexcept {
    a.swap(b);
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool
  operator==(const stop_source &a, const stop_source &b) noexcept {
    return a.owner_.get() == b.owner_.get();
  }
  [[nodiscard]] friend HEADSTART_CONSTEXPR20 bool
  operator!=(const stop_source &a, const stop_source &b) noexcept {
    return !(a == b);
  }

private:
  detail::shared_stop_ptr owner_;
};

/// Has a function that runs once when somebody asks to stop: in the thread that
/// asks, or at once if somebody has asked already. Its destructor waits until
/// the function is over, unless it is called by that function.
template <class CallbackFn> class stop_callback : detail::stop_entry {
  static_assert(is_invocable_v<CallbackFn>,
                "stop_callback: the function must work without arguments");
  static_assert(is_nothrow_destructible_v<CallbackFn>,
                "stop_callback: the function's destructor must not throw");
  template <class Initializer>
  using makes_one =
      enable_if_t<is_constructible_v<CallbackFn, Initializer>, int>;

public:
  using callback_type = CallbackFn;

  template <class Initializer, makes_one<Initializer> = 0>
  HEADSTART_CONSTEXPR20 explicit stop_callback(
      const stop_token &token,
      Initializer
          &&init) noexcept(is_nothrow_constructible_v<CallbackFn, Initializer>)
      : stop_callback(stop_token(token), static_cast<Initializer &&>(init)) {}
  template <class Initializer, makes_one<Initializer> = 0>
  HEADSTART_CONSTEXPR20 explicit stop_callback(
      stop_token &&token,
      Initializer
          &&init) noexcept(is_nothrow_constructible_v<CallbackFn, Initializer>)
      : stop_entry{run_one}, function_(static_cast<Initializer &&>(init)) {
    token_.swap(token);
    detail::stop_state *const state = token_.owner_.get();
    if (state != nullptr && !state->add(*this)) {
      token_ = stop_token(); // So the destructor has nothing to wait for.
      run_one(this);
    }
  }
  stop_callback(const stop_callback &) = delete;
  stop_callback &operator=(const stop_callback &) = delete;
  HEADSTART_CONSTEXPR20 ~stop_callback() {
    if (token_.owner_.get() != nullptr) {
      token_.owner_.get()->remove(*this);
    }
  }

private:
  static HEADSTART_CONSTEXPR20 void
  run_one(detail::stop_entry *entry) noexcept {
    static_cast<CallbackFn &&>(
        static_cast<stop_callback *>(entry)->function_)();
  }

  // Behind an empty member, Visual Studio 2022 would put the token over the
  // entry of the list.
  stop_token token_;
  HEADSTART_NO_UNIQUE_ADDRESS CallbackFn function_;
};
template <class CallbackFn>
stop_callback(stop_token, CallbackFn) -> stop_callback<CallbackFn>;

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
