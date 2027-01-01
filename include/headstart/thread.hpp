#ifndef HEADSTART_THREAD_HPP
#define HEADSTART_THREAD_HPP

#include "detail/error_code.hpp"
#include "detail/hash.hpp"
#include "detail/invoke.hpp"
#include "detail/raise.hpp"
#include "detail/relations.hpp"
#include "detail/threads.hpp"
#include "detail/tuple_parts.hpp"
#include "stop_token.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Threads: functions that run at the same time as the rest of the program.
///
///     hs::jthread worker([](const hs::stop_token &token) {
///       while (!token.stop_requested()) {
///         // One more step.
///       }
///     });
///
/// At the end of its life a jthread asks its function to stop and waits for
/// it. A thread has to be joined or detached before.
///
/// In a constant there is only one thread, so it does the work of a new one at
/// once. If that waits for something that comes later, it is an error.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The number of a thread whose function has run in a constant. No system has
/// a thread with this number.
inline constexpr size_t done_in_a_constant = 1;

/// Says which thread it is. All that are no thread are equal.
class thread_id {
public:
  constexpr thread_id() noexcept = default;
  constexpr explicit thread_id(size_t number) noexcept : number_(number) {}
  [[nodiscard]] constexpr size_t number() const noexcept { return number_; }

  [[nodiscard]] friend constexpr bool operator==(thread_id a,
                                                 thread_id b) noexcept {
    return a.number_ == b.number_;
  }
  [[nodiscard]] friend constexpr bool operator!=(thread_id a,
                                                 thread_id b) noexcept {
    return a.number_ != b.number_;
  }
  [[nodiscard]] friend constexpr bool operator<(thread_id a,
                                                thread_id b) noexcept {
    return a.number_ < b.number_;
  }
  [[nodiscard]] friend constexpr bool operator>(thread_id a,
                                                thread_id b) noexcept {
    return a.number_ > b.number_;
  }
  [[nodiscard]] friend constexpr bool operator<=(thread_id a,
                                                 thread_id b) noexcept {
    return a.number_ <= b.number_;
  }
  [[nodiscard]] friend constexpr bool operator>=(thread_id a,
                                                 thread_id b) noexcept {
    return a.number_ >= b.number_;
  }
#if HEADSTART_SPACESHIP && HEADSTART_CONCEPTS
  template <class None = int>
  [[nodiscard]] constexpr auto
  operator<=>(const thread_id &other) const noexcept
      -> detail::known<std::strong_ordering, None> {
    using order = typename detail::later<std::strong_ordering, None>::type;
    return number_ == other.number_  ? order::equal
           : number_ < other.number_ ? order::less
                                     : order::greater;
  }
#endif

private:
  size_t number_ = 0;
};
/// Writes the number to a stream of any library.
template <class Stream>
auto operator<<(Stream &to, thread_id id) -> decltype(to << id.number()) {
  return to << id.number();
}

/// Copies of a function and of its arguments, for a new thread.
template <class Indices, class... T> struct thread_work;
template <size_t... I, class... T>
struct thread_work<index_sequence<I...>, T...>
    : tuple_parts<index_sequence<I...>, T...> {
  using tuple_parts<index_sequence<I...>, T...>::tuple_parts;

  static void *run(void *self) {
    auto *const work = static_cast<thread_work *>(self);
    static_cast<void>(detail::invoke(
        static_cast<T &&>(static_cast<tuple_leaf<I, T> *>(work)->value)...));
    delete work;
    return nullptr;
  }
};

/// What a thread and a jthread have in common. Its destructor does nothing, so
/// these functions are constexpr in C++17, too.
class thread_owner {
public:
  using id = thread_id;
  /// What the functions of the system call a thread: a pthread_t, or a HANDLE.
  using native_handle_type = size_t;

  /// Whether this stands for a thread that nobody has joined or detached. The
  /// function may be done already.
  [[nodiscard]] constexpr bool joinable() const noexcept {
    return number_ != 0;
  }
  /// Waits until the function is done.
  constexpr void join() { expect_none(leave(threads::join)); }
  /// Lets the thread go on alone.
  constexpr void detach() { expect_none(leave(threads::detach)); }

  [[nodiscard]] constexpr id get_id() const noexcept {
    return id(threads::id_of(number_));
  }
  [[nodiscard]] constexpr native_handle_type native_handle() const noexcept {
    return threads::handle_of(number_);
  }
  /// How many threads can run at the same time, or 0 if nobody knows. It isn't
  /// constexpr, or a compiler would set a global variable to its own answer.
  [[nodiscard]] static unsigned hardware_concurrency() noexcept {
    return static_cast<unsigned>(system::count_processors());
  }

protected:
  /// In a constant the function runs at once, and the number says so.
  template <class F, class... Args>
  constexpr void begin(F &&function, Args &&...args) {
    if (is_constant_evaluated()) {
      static_cast<void>(
          detail::invoke(decay_t<F>(static_cast<F &&>(function)),
                         decay_t<Args>(static_cast<Args &&>(args))...));
      number_ = done_in_a_constant;
    } else {
      begin_really(static_cast<F &&>(function), static_cast<Args &&>(args)...);
    }
  }
  /// Says 0, or what went wrong. Then this still stands for the thread.
  constexpr int leave(int (*in_some_way)(size_t)) noexcept {
    int error = 0;
    if (!joinable()) {
      error = static_cast<int>(errc::invalid_argument);
    } else if (number_ != done_in_a_constant) {
      error = in_some_way(number_);
    }
    if (error == 0) {
      number_ = 0;
    }
    return error;
  }
  constexpr void swap_threads(thread_owner &other) noexcept {
    const size_t mine = number_;
    number_ = other.number_;
    other.number_ = mine;
  }

private:
  template <class F, class... Args>
  void begin_really(F &&function, Args &&...args) {
    using work = thread_work<index_sequence_for<F, Args...>, decay_t<F>,
                             decay_t<Args>...>;
    auto *const made = new work(from_values{}, static_cast<F &&>(function),
                                static_cast<Args &&>(args)...);
    const int error = threads::begin(&number_, nullptr, work::run, made);
    if (error != 0) {
      delete made;
      expect_none(error);
    }
  }
  static constexpr void expect_none(int error) {
    if (error != 0) {
      detail::raise<system_error>(known_error{static_cast<errc>(error)});
    }
  }

  size_t number_ = 0;
};

} // namespace detail

template <> struct hash<detail::thread_id> {
  [[nodiscard]] constexpr size_t
  operator()(detail::thread_id id) const noexcept {
    return id.number();
  }
};
/// format.hpp has the one for the number of a thread. Here it's only a name.
template <class T, class Char> struct formatter;

/// Runs a function in a thread of its own.
class thread : public detail::thread_owner {
public:
  constexpr thread() noexcept = default;
  /// Calls the function with these arguments in a new thread. It gets copies of
  /// them, so what it shall change needs a reference_wrapper around it.
  template <class F, class... Args,
            enable_if_t<!is_same_v<remove_cvref_t<F>, thread>, int> = 0>
  HEADSTART_CONSTEXPR20 explicit thread(F &&function, Args &&...args) {
    static_assert(is_invocable_v<decay_t<F>, decay_t<Args>...>,
                  "thread: the function must take copies of these arguments");
    begin(static_cast<F &&>(function), static_cast<Args &&>(args)...);
  }
  thread(const thread &) = delete;
  thread &operator=(const thread &) = delete;
  constexpr thread(thread &&other) noexcept { swap_threads(other); }
  HEADSTART_CONSTEXPR20 thread &operator=(thread &&other) noexcept {
    expect_the_end();
    swap_threads(other);
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~thread() { expect_the_end(); }

  HEADSTART_CONSTEXPR20 void swap(thread &other) noexcept {
    swap_threads(other);
  }
  friend HEADSTART_CONSTEXPR20 void swap(thread &a, thread &b) noexcept {
    a.swap(b);
  }

private:
  HEADSTART_CONSTEXPR20 void expect_the_end() const noexcept {
    if (joinable()) {
      headstart::terminate(); // Nobody has called join() or detach().
    }
  }
};

/// A thread that is asked to stop and joined at the end of its life. If its
/// function can take a stop_token as the first argument, it gets one.
class jthread : public detail::thread_owner {
public:
  HEADSTART_CONSTEXPR20 jthread() noexcept : source_(nostopstate) {}
  template <class F, class... Args,
            enable_if_t<!is_same_v<remove_cvref_t<F>, jthread>, int> = 0>
  HEADSTART_CONSTEXPR20 explicit jthread(F &&function, Args &&...args) {
    if constexpr (is_invocable_v<decay_t<F>, stop_token, decay_t<Args>...>) {
      begin(static_cast<F &&>(function), source_.get_token(),
            static_cast<Args &&>(args)...);
    } else {
      static_assert(
          is_invocable_v<decay_t<F>, decay_t<Args>...>,
          "jthread: the function must take copies of these arguments");
      begin(static_cast<F &&>(function), static_cast<Args &&>(args)...);
    }
  }
  jthread(const jthread &) = delete;
  jthread &operator=(const jthread &) = delete;
  HEADSTART_CONSTEXPR20 jthread(jthread &&other) noexcept : jthread() {
    swap(other);
  }
  /// Ends the old thread first, which may look at this object until then.
  HEADSTART_CONSTEXPR20 jthread &operator=(jthread &&other) noexcept {
    if (this != &other) {
      stop_and_join();
      jthread taken(static_cast<jthread &&>(other));
      swap(taken);
    }
    return *this;
  }
  HEADSTART_CONSTEXPR20 ~jthread() { stop_and_join(); }

  HEADSTART_CONSTEXPR20 void swap(jthread &other) noexcept {
    source_.swap(other.source_);
    swap_threads(other);
  }
  friend HEADSTART_CONSTEXPR20 void swap(jthread &a, jthread &b) noexcept {
    a.swap(b);
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 stop_source get_stop_source() noexcept {
    return source_;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 stop_token
  get_stop_token() const noexcept {
    return source_.get_token();
  }
  HEADSTART_CONSTEXPR20 bool request_stop() noexcept {
    return source_.request_stop();
  }

private:
  HEADSTART_CONSTEXPR20 void stop_and_join() noexcept {
    if (joinable()) {
      request_stop();
      if (leave(detail::threads::join) != 0) {
        headstart::terminate(); // A thread that ends its own jthread.
      }
    }
  }

  stop_source source_;
};

/// What a thread can do with itself. Nothing here is constexpr: a compiler
/// would set a global variable to the number of a thread that isn't there, and
/// clang would leave out a wait in `a ? f() : g()`.
namespace this_thread {

[[nodiscard]] inline thread::id get_id() noexcept {
  return thread::id(detail::threads::self());
}
/// Lets another thread run first.
inline void yield() noexcept { detail::system::give_way(); }
template <class Duration, detail::duration_only<Duration> = 0>
void sleep_for(const Duration &length) {
  detail::threads::sleep(detail::deadline(length));
}
/// Somebody may set the clock of the moment meanwhile, so this looks at it
/// again at the end.
template <class Moment, detail::moment_only<Moment> = 0>
void sleep_until(const Moment &when) {
  while (!detail::is_over(when)) {
    detail::threads::sleep(detail::deadline_at(when));
  }
}

} // namespace this_thread

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
