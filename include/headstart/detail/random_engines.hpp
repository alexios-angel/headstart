#ifndef HEADSTART_DETAIL_RANDOM_ENGINES_HPP
#define HEADSTART_DETAIL_RANDOM_ENGINES_HPP

#include "../cstdint.hpp"
#include "stream_text.hpp"
#include "wide_divide.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The three engines of <random>. Each is a source of numbers that look random,
/// and the same seed always gives the same ones.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// Whether an engine takes its seeds from an object. It doesn't if that is a
/// number, or an engine to copy.
template <class Seeds, class Engine>
inline constexpr bool gives_seeds =
    !is_convertible_v<Seeds, typename Engine::result_type> &&
    !is_same_v<remove_cv_t<Seeds>, Engine>;

/// A number whose lowest bits are 1, as many as `count`.
template <class UInt> constexpr UInt low_ones(size_t count) noexcept {
  constexpr size_t all = sizeof(UInt) * 8;
  constexpr UInt ones = static_cast<UInt>(~UInt{0});
  return count == 0 ? UInt{0} : static_cast<UInt>(ones >> (all - count));
}
/// Shifts, which may be as long as the number.
template <class UInt> constexpr UInt shift_left(UInt x, size_t count) noexcept {
  return count < sizeof(UInt) * 8 ? static_cast<UInt>(x << count) : UInt{0};
}
template <class UInt>
constexpr UInt shift_right(UInt x, size_t count) noexcept {
  return count < sizeof(UInt) * 8 ? static_cast<UInt>(x >> count) : UInt{0};
}

/// Takes `Count` numbers of `Bits` bits from an object that gives 32 bits at a
/// time, the lowest ones of each number first.
template <size_t Bits, size_t Count, class UInt, class Seeds>
constexpr void take_seeds(Seeds &seeds, UInt (&to)[Count]) {
  constexpr size_t words = (Bits + 31) / 32;
  uint_least32_t row[Count * words]{};
  seeds.generate(row + 0, row + (Count * words));
  for (size_t i = 0; i < Count; ++i) {
    unsigned long long sum = row[i * words];
    if constexpr (words > 1) {
      sum |= static_cast<unsigned long long>(row[(i * words) + words - 1])
             << 32U;
    }
    to[i] = static_cast<UInt>(sum) & detail::low_ones<UInt>(Bits);
  }
}

/// (a * x + c) % m, where nothing is lost on the way. An m of 0 is 2^64.
HEADSTART_ALWAYS_INLINE constexpr unsigned long long
step_linear(unsigned long long x, unsigned long long a, unsigned long long c,
            unsigned long long m) noexcept {
  if (m == 0) {
    return (a * x) + c;
  }
  if (a == 0 || m - 1 <= (~0ULL - c) / a) {
    return ((a * x) + c) % m;
  }
  return detail::divide_wide(detail::append_digit({0, x}, a, c), m).rest;
}

} // namespace detail

/// x becomes (A * x + C) % M with each number. An M of 0 is one more than the
/// largest UInt.
template <class UInt, UInt A, UInt C, UInt M>
class linear_congruential_engine
    : public detail::has_text<linear_congruential_engine<UInt, A, C, M>> {
  friend detail::has_text<linear_congruential_engine>;
  static_assert(static_cast<UInt>(-1) > UInt{0}, "UInt has no sign");
  static_assert(M == 0 || (A < M && C < M), "A and C are less than M");

public:
  using result_type = UInt;
  static constexpr result_type multiplier = A;
  static constexpr result_type increment = C;
  static constexpr result_type modulus = M;
  static constexpr result_type default_seed = 1;

  constexpr linear_congruential_engine()
      : linear_congruential_engine(default_seed) {}
  constexpr explicit linear_congruential_engine(result_type value)
      : state_(begin_with(value)) {}
  template <class Seeds,
            enable_if_t<detail::gives_seeds<Seeds, linear_congruential_engine>,
                        int> = 0>
  constexpr explicit linear_congruential_engine(Seeds &seeds) {
    seed(seeds);
  }

  constexpr void seed(result_type value = default_seed) {
    state_ = begin_with(value);
  }
  template <class Seeds,
            enable_if_t<detail::gives_seeds<Seeds, linear_congruential_engine>,
                        int> = 0>
  constexpr void seed(Seeds &seeds) {
    constexpr bool is_long = M == 0 ? sizeof(UInt) > 4 : M - 1 > 0xffffffff;
    uint_least32_t row[is_long ? 5 : 4]{};
    seeds.generate(row + 0, row + (is_long ? 5 : 4));
    unsigned long long value = row[3];
    if constexpr (is_long) {
      value |= static_cast<unsigned long long>(row[4]) << 32U;
    }
    state_ = begin_with(value);
  }

  [[nodiscard]] static constexpr result_type min() { return C == 0 ? 1 : 0; }
  [[nodiscard]] static constexpr result_type max() {
    return static_cast<result_type>(M - 1);
  }
  constexpr result_type operator()() {
    state_ = static_cast<result_type>(detail::step_linear(state_, A, C, M));
    return state_;
  }
  constexpr void discard(unsigned long long count) {
    for (; count > 0; --count) {
      (*this)();
    }
  }

  friend constexpr bool operator==(const linear_congruential_engine &a,
                                   const linear_congruential_engine &b) {
    return a.state_ == b.state_;
  }
  friend constexpr bool operator!=(const linear_congruential_engine &a,
                                   const linear_congruential_engine &b) {
    return a.state_ != b.state_;
  }

private:
  /// The state for a seed. Without a C it can't be 0, and stay there.
  static constexpr result_type begin_with(unsigned long long value) {
    const auto state = static_cast<result_type>(M == 0 ? value : value % M);
    return C == 0 && state == 0 ? result_type{1} : state;
  }
  template <class Function> constexpr void show_state(Function show) {
    show(state_);
  }
  [[nodiscard]] constexpr bool is_state() const {
    return state_ == begin_with(state_);
  }
  result_type state_ = 0;
};

/// Matsumoto and Nishimura's Mersenne Twister. It keeps N numbers of W bits,
/// and makes the next N when they are used up. The other parameters are those
/// of the standard, which has names for them below.
template <class UInt, size_t W, size_t N, size_t M, size_t R, UInt A, size_t U,
          UInt D, size_t S, UInt B, size_t T, UInt C, size_t L, UInt F>
class mersenne_twister_engine
    : public detail::has_text<mersenne_twister_engine<UInt, W, N, M, R, A, U, D,
                                                      S, B, T, C, L, F>> {
  friend detail::has_text<mersenne_twister_engine>;
  static constexpr UInt largest = detail::low_ones<UInt>(W);
  static_assert(static_cast<UInt>(-1) > UInt{0} && W <= sizeof(UInt) * 8,
                "UInt has W bits, and no sign");
  static_assert(0 < M && M <= N && 2 <= W, "M is 1 to N, and W more than 1");
  static_assert(R <= W && U <= W && S <= W && T <= W && L <= W,
                "no number of bits is more than W");
  static_assert(A <= largest && B <= largest && C <= largest && D <= largest &&
                    F <= largest,
                "no number has more than W bits");

public:
  using result_type = UInt;
  static constexpr size_t word_size = W;
  static constexpr size_t state_size = N;
  static constexpr size_t shift_size = M;
  static constexpr size_t mask_bits = R;
  static constexpr result_type xor_mask = A;
  static constexpr size_t tempering_u = U;
  static constexpr result_type tempering_d = D;
  static constexpr size_t tempering_s = S;
  static constexpr result_type tempering_b = B;
  static constexpr size_t tempering_t = T;
  static constexpr result_type tempering_c = C;
  static constexpr size_t tempering_l = L;
  static constexpr result_type initialization_multiplier = F;
  static constexpr result_type default_seed = 5489;

  constexpr mersenne_twister_engine() : mersenne_twister_engine(default_seed) {}
  constexpr explicit mersenne_twister_engine(result_type value) { seed(value); }
  template <
      class Seeds,
      enable_if_t<detail::gives_seeds<Seeds, mersenne_twister_engine>, int> = 0>
  constexpr explicit mersenne_twister_engine(Seeds &seeds) {
    seed(seeds);
  }

  constexpr void seed(result_type value = default_seed) {
    word last = static_cast<word>(value & largest);
    state_[0] = last;
    for (size_t i = 1; i < N; ++i) {
      last ^= detail::shift_right(last, W - 2);
      last = static_cast<word>((last * static_cast<word>(F)) + i) & ones;
      state_[i] = last;
    }
    next_ = N;
  }
  template <
      class Seeds,
      enable_if_t<detail::gives_seeds<Seeds, mersenne_twister_engine>, int> = 0>
  constexpr void seed(Seeds &seeds) {
    detail::take_seeds<W>(seeds, state_);
    next_ = N;
    // It would never get away from 0.
    if (all_bits() == 0) {
      state_[0] = static_cast<word>(word{1} << (W - 1));
    }
  }

  [[nodiscard]] static constexpr result_type min() { return 0; }
  [[nodiscard]] static constexpr result_type max() { return largest; }
  constexpr result_type operator()() {
    word x = take();
    x ^= detail::shift_right(x, U) & static_cast<word>(D);
    x ^= detail::shift_left(x, S) & static_cast<word>(B);
    x ^= detail::shift_left(x, T) & static_cast<word>(C);
    return x ^ detail::shift_right(x, L);
  }
  constexpr void discard(unsigned long long count) {
    for (; count > N - next_; make_more()) {
      count -= N - next_;
    }
    next_ += static_cast<size_t>(count);
  }

  /// Whether both will go on with the same numbers. The numbers they keep can
  /// begin at another place, so that they only show it when they go on.
  friend constexpr bool operator==(const mersenne_twister_engine &a,
                                   const mersenne_twister_engine &b) {
    return a.has_same_state(b) || goes_on_like(a, b);
  }
  friend constexpr bool operator!=(const mersenne_twister_engine &a,
                                   const mersenne_twister_engine &b) {
    return !(a == b);
  }

private:
  /// The numbers need W bits, however long a UInt is.
  using word = conditional_t<(W <= 32), uint_least32_t, unsigned long long>;
  static constexpr word ones = detail::low_ones<word>(W);
  static constexpr word lower = detail::low_ones<word>(R);

  /// Which bits are set in any number of the state. The lower ones of the first
  /// number count as if they weren't there.
  [[nodiscard]] constexpr word all_bits() const {
    word any = state_[0] & static_cast<word>(~lower);
    for (size_t i = 1; i < N; ++i) {
      any |= state_[i];
    }
    return any;
  }
  /// The next number as it is in the state.
  constexpr word take() {
    if (next_ == N) {
      make_more();
    }
    return state_[next_++];
  }
  constexpr void twist(size_t i, size_t next, size_t far) {
    const word both = (state_[i] & (ones ^ lower)) | (state_[next] & lower);
    state_[i] =
        state_[far] ^ (both >> 1U) ^ ((0 - (both & 1U)) & static_cast<word>(A));
  }
  /// Makes the numbers from Begin to End, each from one that is N - M before
  /// it, or M behind it. Compilers do several at once if a loop has a multiple
  /// of 8. The last number of all needs the first one again. It is made here
  /// and not in make_more(), because that has to be small: compilers put a copy
  /// of it wherever a number is drawn.
  template <size_t Begin, size_t End, bool Behind> constexpr void twist_row() {
    constexpr size_t whole = Begin + ((End - Begin) / 8 * 8);
    for (size_t i = Begin; i < whole; ++i) {
      twist(i, i + 1, Behind ? i + M : i - (N - M));
    }
    for (size_t i = whole; i < End; ++i) {
      twist(i, i + 1, Behind ? i + M : i - (N - M));
    }
    if constexpr (!Behind) {
      twist(N - 1, 0, M - 1);
    }
  }
  constexpr void make_more() {
    twist_row<0, N - M, true>();
    twist_row<N - M, N - 1, false>();
    next_ = 0;
  }

  [[nodiscard]] constexpr bool
  has_same_state(const mersenne_twister_engine &other) const {
    for (size_t i = 0; i < N; ++i) {
      if (state_[i] != other.state_[i]) {
        return false;
      }
    }
    return next_ == other.next_;
  }
  static constexpr bool goes_on_like(mersenne_twister_engine a,
                                     mersenne_twister_engine b) {
    for (size_t i = 0; i < N; ++i) {
      if (a.take() != b.take()) {
        return false;
      }
    }
    return true;
  }

  /// What twist() has made x of. If A hasn't the highest bit, there are two
  /// such numbers, and `low` says which one.
  static constexpr word untwist(word x, word low) {
    constexpr word mask = static_cast<word>(A);
    const word odd = mask >> (W - 1) != 0 ? x >> (W - 1) : low & 1U;
    return (((x ^ ((0 - odd) & mask)) << 1U) | odd) & ones;
  }
  /// Turns the state back until it has the last N numbers, as in its text.
  /// Those that are written over come from the ones that were made of them, the
  /// last one first. Each was made of the upper bits of one number, and of the
  /// lower ones of the next.
  constexpr void look_back() {
    const size_t gone = N - next_;
    if (gone == 0) {
      return;
    }
    word last[N]{};
    for (size_t i = gone; i < N; ++i) {
      last[i] = state_[i - gone];
    }
    for (size_t i = gone; i-- > 0;) {
      const word far = i + M < gone ? last[i + M] : state_[i + M - gone];
      const word both = untwist(state_[next_ + i] ^ far, last[i + 1]);
      last[i] |= both & (ones ^ lower);
      last[i + 1] |= both & lower;
    }
    last[0] |= untwist(state_[next_ - 1] ^ last[M - 1], 0) & lower;
    for (size_t i = 0; i < N; ++i) {
      state_[i] = last[i];
    }
    next_ = N;
  }
  template <class Function> constexpr void show_state(Function show) {
    look_back();
    for (word &number : state_) {
      show(number);
    }
  }
  /// Nothing leads to 0, unless the parameters are unlike those of mt19937.
  [[nodiscard]] constexpr bool is_state() const {
    constexpr bool can_be_0 = M == 1 || M == N || R == W || A >> (W - 1) == 0;
    const word any = all_bits();
    return any <= ones && (any != 0 || can_be_0);
  }

  word state_[N]{};
  size_t next_ = N;
};

/// Marsaglia and Zaman's subtraction with a carry. Each number of W bits is the
/// one S before it less the one R before it.
template <class UInt, size_t W, size_t S, size_t R>
class subtract_with_carry_engine
    : public detail::has_text<subtract_with_carry_engine<UInt, W, S, R>> {
  friend detail::has_text<subtract_with_carry_engine>;
  static_assert(static_cast<UInt>(-1) > UInt{0} && 0 < W &&
                    W <= sizeof(UInt) * 8,
                "UInt has W bits, and no sign");
  static_assert(0 < S && S < R, "S is 1 to R - 1");

public:
  using result_type = UInt;
  static constexpr size_t word_size = W;
  static constexpr size_t short_lag = S;
  static constexpr size_t long_lag = R;
  static constexpr uint_least32_t default_seed = 19780503;

  constexpr subtract_with_carry_engine() : subtract_with_carry_engine(0) {}
  constexpr explicit subtract_with_carry_engine(result_type value) {
    seed(value);
  }
  template <class Seeds,
            enable_if_t<detail::gives_seeds<Seeds, subtract_with_carry_engine>,
                        int> = 0>
  constexpr explicit subtract_with_carry_engine(Seeds &seeds) {
    seed(seeds);
  }

  constexpr void seed(result_type value = 0) {
    linear_congruential_engine<uint_least32_t, 40014, 0, 2147483563> source(
        value == 0 ? default_seed
                   : static_cast<uint_least32_t>(value % 2147483563));
    for (UInt &number : state_) {
      unsigned long long sum = source();
      if constexpr (W > 32) {
        sum |= static_cast<unsigned long long>(source()) << 32U;
      }
      number = static_cast<UInt>(sum) & max();
    }
    begin();
  }
  template <class Seeds,
            enable_if_t<detail::gives_seeds<Seeds, subtract_with_carry_engine>,
                        int> = 0>
  constexpr void seed(Seeds &seeds) {
    detail::take_seeds<W>(seeds, state_);
    begin();
  }

  [[nodiscard]] static constexpr result_type min() { return 0; }
  [[nodiscard]] static constexpr result_type max() {
    return detail::low_ones<UInt>(W);
  }
  constexpr result_type operator()() {
    const UInt from = state_[next_ < S ? next_ + R - S : next_ - S];
    const UInt less = state_[next_];
    const auto result =
        static_cast<UInt>(0U + from - less - (carry_ ? 1U : 0U)) & max();
    // The sum only fits if there is a bit to spare.
    carry_ = W < sizeof(UInt) * 8 ? from < less + (carry_ ? 1U : 0U)
             : carry_             ? from <= less
                                  : from < less;
    state_[next_] = static_cast<UInt>(result);
    next_ = next_ + 1 == R ? 0 : next_ + 1;
    return static_cast<UInt>(result);
  }
  constexpr void discard(unsigned long long count) {
    for (; count > 0; --count) {
      (*this)();
    }
  }

  friend constexpr bool operator==(const subtract_with_carry_engine &a,
                                   const subtract_with_carry_engine &b) {
    for (size_t i = 0; i < R; ++i) {
      if (a.state_[(a.next_ + i) % R] != b.state_[(b.next_ + i) % R]) {
        return false;
      }
    }
    return a.carry_ == b.carry_;
  }
  friend constexpr bool operator!=(const subtract_with_carry_engine &a,
                                   const subtract_with_carry_engine &b) {
    return !(a == b);
  }

private:
  constexpr void begin() {
    next_ = 0;
    carry_ = state_[R - 1] == 0;
  }

  template <class Function> constexpr void show_state(Function show) {
    for (size_t i = 0; i < R; ++i) {
      show(state_[(next_ + i) % R]);
    }
    unsigned carry = carry_ ? 1 : 0;
    show(carry);
    carry_ = carry != 0;
  }
  /// It would never get away from 0 without a carry, and no seed leads there.
  [[nodiscard]] constexpr bool is_state() const {
    unsigned long long any = carry_ ? 1 : 0;
    for (const UInt number : state_) {
      any |= number;
    }
    return any != 0 && any <= max();
  }

  UInt state_[R]{};
  size_t next_ = 0;
  bool carry_ = false;
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
