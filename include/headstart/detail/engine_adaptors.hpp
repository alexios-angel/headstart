#ifndef HEADSTART_DETAIL_ENGINE_ADAPTORS_HPP
#define HEADSTART_DETAIL_ENGINE_ADAPTORS_HPP

#include "bits.hpp"
#include "random_engines.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Engines of <random> that do something with the numbers of another engine.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The same for an engine made of another one.
template <class Seeds, class Engine, class Inner>
inline constexpr bool gives_seeds_to =
    gives_seeds<Seeds, Engine> && !is_convertible_v<Seeds, Inner>;

/// The largest number of an engine, counted from its smallest one.
template <class Engine>
inline constexpr unsigned long long engine_range =
    static_cast<unsigned long long>((Engine::max)()) -
    static_cast<unsigned long long>((Engine::min)());

/// How to make a number of some bits from those of an engine. Each of `count`
/// numbers gives `bits` bits, and one more from the one at `longer_from` on. A
/// number above `limit`, or above `longer_limit`, is left out, because it would
/// make some results more likely than others.
struct bit_plan {
  size_t count;
  size_t longer_from;
  size_t bits;
  unsigned long long limit;
  unsigned long long longer_limit;
};
/// The largest number up to `most` that ends with so many ones.
constexpr unsigned long long last_with_ones(unsigned long long most,
                                            size_t count) noexcept {
  if (count >= 64) {
    return ~0ULL;
  }
  const auto ones = detail::low_ones<unsigned long long>(count);
  const unsigned long long blocks =
      (most >> count) + ((most & ones) == ones ? 1 : 0);
  return (blocks << count) - 1;
}
/// The plan of the standard for `bits` bits from numbers up to `most`: with the
/// fewest numbers, or one more if that leaves out far less.
constexpr bit_plan plan_bits(unsigned long long most, size_t bits) noexcept {
  const auto known = static_cast<size_t>(
      most == ~0ULL ? 64 : 63 - detail::leading_zeros(most + 1));
  const size_t fewest = (bits + known - 1) / known;
  bit_plan plan{};
  for (size_t count = fewest; count <= fewest + 1; ++count) {
    const size_t each = bits / count;
    plan = {
        count,
        count - (bits % count),
        each,
        detail::last_with_ones(most, each),
        detail::last_with_ones(most, each + 1),
    };
    if (plan.limit == ~0ULL || most - plan.limit <= (plan.limit + 1) / count) {
      break;
    }
  }
  return plan;
}

} // namespace detail

/// Uses only the first R of each P numbers.
template <class Engine, size_t P, size_t R>
class discard_block_engine
    : public detail::has_text<discard_block_engine<Engine, P, R>> {
  friend detail::has_text<discard_block_engine>;
  static_assert(0 < R && R <= P, "R is 1 to P");

public:
  using result_type = typename Engine::result_type;
  static constexpr size_t block_size = P;
  static constexpr size_t used_block = R;

  constexpr discard_block_engine() = default;
  constexpr explicit discard_block_engine(const Engine &engine)
      : engine_(engine) {}
  constexpr explicit discard_block_engine(Engine &&engine)
      : engine_(static_cast<Engine &&>(engine)) {}
  constexpr explicit discard_block_engine(result_type value) : engine_(value) {}
  template <
      class Seeds,
      enable_if_t<detail::gives_seeds_to<Seeds, discard_block_engine, Engine>,
                  int> = 0>
  constexpr explicit discard_block_engine(Seeds &seeds) : engine_(seeds) {}

  constexpr void seed() {
    engine_.seed();
    used_ = 0;
  }
  constexpr void seed(result_type value) {
    engine_.seed(value);
    used_ = 0;
  }
  template <
      class Seeds,
      enable_if_t<detail::gives_seeds_to<Seeds, discard_block_engine, Engine>,
                  int> = 0>
  constexpr void seed(Seeds &seeds) {
    engine_.seed(seeds);
    used_ = 0;
  }

  [[nodiscard]] static constexpr result_type min() { return (Engine::min)(); }
  [[nodiscard]] static constexpr result_type max() { return (Engine::max)(); }
  constexpr result_type operator()() {
    if (used_ == R) {
      engine_.discard(P - R);
      used_ = 0;
    }
    ++used_;
    return engine_();
  }
  constexpr void discard(unsigned long long count) {
    for (; count > 0; --count) {
      (*this)();
    }
  }
  [[nodiscard]] constexpr const Engine &base() const noexcept {
    return engine_;
  }

  friend constexpr bool operator==(const discard_block_engine &a,
                                   const discard_block_engine &b) {
    return a.used_ == b.used_ && a.engine_ == b.engine_;
  }
  friend constexpr bool operator!=(const discard_block_engine &a,
                                   const discard_block_engine &b) {
    return !(a == b);
  }

private:
  template <class Function> constexpr void show_state(Function show) {
    show(engine_);
    show(used_);
  }
  [[nodiscard]] constexpr bool is_state() const { return used_ <= R; }
  Engine engine_{};
  size_t used_ = 0;
};

/// Makes numbers of W bits, from as many numbers of the engine as that takes.
template <class Engine, size_t W, class UInt>
class independent_bits_engine
    : public detail::has_text<independent_bits_engine<Engine, W, UInt>> {
  friend detail::has_text<independent_bits_engine>;
  static_assert(static_cast<UInt>(-1) > UInt{0} && 0 < W &&
                    W <= sizeof(UInt) * 8,
                "UInt has W bits, and no sign");

public:
  using result_type = UInt;

  constexpr independent_bits_engine() = default;
  constexpr explicit independent_bits_engine(const Engine &engine)
      : engine_(engine) {}
  constexpr explicit independent_bits_engine(Engine &&engine)
      : engine_(static_cast<Engine &&>(engine)) {}
  constexpr explicit independent_bits_engine(result_type value)
      : engine_(static_cast<typename Engine::result_type>(value)) {}
  template <class Seeds,
            enable_if_t<
                detail::gives_seeds_to<Seeds, independent_bits_engine, Engine>,
                int> = 0>
  constexpr explicit independent_bits_engine(Seeds &seeds) : engine_(seeds) {}

  constexpr void seed() { engine_.seed(); }
  constexpr void seed(result_type value) {
    engine_.seed(static_cast<typename Engine::result_type>(value));
  }
  template <class Seeds,
            enable_if_t<
                detail::gives_seeds_to<Seeds, independent_bits_engine, Engine>,
                int> = 0>
  constexpr void seed(Seeds &seeds) {
    engine_.seed(seeds);
  }

  [[nodiscard]] static constexpr result_type min() { return 0; }
  [[nodiscard]] static constexpr result_type max() {
    return detail::low_ones<UInt>(W);
  }
  constexpr result_type operator()() {
    constexpr detail::bit_plan plan =
        detail::plan_bits(detail::engine_range<Engine>, W);
    unsigned long long sum = 0;
    for (size_t i = 0; i < plan.longer_from; ++i) {
      sum = add_bits(sum, plan.bits, plan.limit);
    }
    for (size_t i = plan.longer_from; i < plan.count; ++i) {
      sum = add_bits(sum, plan.bits + 1, plan.longer_limit);
    }
    return static_cast<result_type>(sum);
  }
  constexpr void discard(unsigned long long count) {
    for (; count > 0; --count) {
      (*this)();
    }
  }
  [[nodiscard]] constexpr const Engine &base() const noexcept {
    return engine_;
  }

  friend constexpr bool operator==(const independent_bits_engine &a,
                                   const independent_bits_engine &b) {
    return a.engine_ == b.engine_;
  }
  friend constexpr bool operator!=(const independent_bits_engine &a,
                                   const independent_bits_engine &b) {
    return !(a == b);
  }

private:
  /// Puts the lowest bits of a number behind those that are there.
  constexpr unsigned long long add_bits(unsigned long long sum, size_t bits,
                                        unsigned long long limit) {
    for (;;) {
      const auto number = static_cast<unsigned long long>(engine_()) -
                          static_cast<unsigned long long>((Engine::min)());
      if (number <= limit) {
        return detail::shift_left(sum, bits) |
               (number & detail::low_ones<unsigned long long>(bits));
      }
    }
  }
  template <class Function> constexpr void show_state(Function show) {
    show(engine_);
  }
  Engine engine_{};
};

/// Gives the numbers of an engine in another order. It keeps K of them, and the
/// last number says which one is next.
template <class Engine, size_t K>
class shuffle_order_engine
    : public detail::has_text<shuffle_order_engine<Engine, K>> {
  friend detail::has_text<shuffle_order_engine>;
  static_assert(0 < K, "K is 1 at least");

public:
  using result_type = typename Engine::result_type;
  static constexpr size_t table_size = K;

  constexpr shuffle_order_engine() { fill(); }
  constexpr explicit shuffle_order_engine(const Engine &engine)
      : engine_(engine) {
    fill();
  }
  constexpr explicit shuffle_order_engine(Engine &&engine)
      : engine_(static_cast<Engine &&>(engine)) {
    fill();
  }
  constexpr explicit shuffle_order_engine(result_type value) : engine_(value) {
    fill();
  }
  template <
      class Seeds,
      enable_if_t<detail::gives_seeds_to<Seeds, shuffle_order_engine, Engine>,
                  int> = 0>
  constexpr explicit shuffle_order_engine(Seeds &seeds) : engine_(seeds) {
    fill();
  }

  constexpr void seed() {
    engine_.seed();
    fill();
  }
  constexpr void seed(result_type value) {
    engine_.seed(value);
    fill();
  }
  template <
      class Seeds,
      enable_if_t<detail::gives_seeds_to<Seeds, shuffle_order_engine, Engine>,
                  int> = 0>
  constexpr void seed(Seeds &seeds) {
    engine_.seed(seeds);
    fill();
  }

  [[nodiscard]] static constexpr result_type min() { return (Engine::min)(); }
  [[nodiscard]] static constexpr result_type max() { return (Engine::max)(); }
  constexpr result_type operator()() {
    result_type &next = row_[choose()];
    last_ = next;
    next = engine_();
    return last_;
  }
  constexpr void discard(unsigned long long count) {
    for (; count > 0; --count) {
      (*this)();
    }
  }
  [[nodiscard]] constexpr const Engine &base() const noexcept {
    return engine_;
  }

  friend constexpr bool operator==(const shuffle_order_engine &a,
                                   const shuffle_order_engine &b) {
    for (size_t i = 0; i < K; ++i) {
      if (a.row_[i] != b.row_[i]) {
        return false;
      }
    }
    return a.last_ == b.last_ && a.engine_ == b.engine_;
  }
  friend constexpr bool operator!=(const shuffle_order_engine &a,
                                   const shuffle_order_engine &b) {
    return !(a == b);
  }

private:
  constexpr void fill() {
    for (result_type &number : row_) {
      number = engine_();
    }
    last_ = engine_();
  }
  /// The last number as a part of all numbers, times K.
  [[nodiscard]] constexpr size_t choose() const {
    constexpr unsigned long long most = detail::engine_range<Engine>;
    const auto last = static_cast<unsigned long long>(last_) -
                      static_cast<unsigned long long>((Engine::min)());
    if constexpr (most <= ~0ULL / K && most != ~0ULL) {
      return static_cast<size_t>((last * K) / (most + 1));
    } else {
      const detail::wide_number product = detail::multiply_wide(last, K);
      return static_cast<size_t>(
          most == ~0ULL ? product.high
                        : detail::divide_wide(product, most + 1).quotient);
    }
  }
  template <class Function> constexpr void show_state(Function show) {
    show(engine_);
    for (result_type &number : row_) {
      show(number);
    }
    show(last_);
  }
  /// Each number will be the last one some day, and then it says where the next
  /// one is. So all of them have to be from the engine.
  [[nodiscard]] constexpr bool is_state() const {
    for (const result_type number : row_) {
      if (!can_be_last(number)) {
        return false;
      }
    }
    return can_be_last(last_);
  }
  [[nodiscard]] static constexpr bool can_be_last(result_type number) {
    return static_cast<unsigned long long>(number) -
               static_cast<unsigned long long>((Engine::min)()) <=
           detail::engine_range<Engine>;
  }
  Engine engine_{};
  result_type row_[K]{};
  result_type last_{};
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
