#ifndef HEADSTART_DETAIL_SEED_SEQ_HPP
#define HEADSTART_DETAIL_SEED_SEQ_HPP

#include "../cstdint.hpp"
#include "arithmetic.hpp"
#include "initializer_list.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The seed_seq of <random>, which makes many seeds of a few.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// The numbers of seed_seq::generate(), which mixes them in a circle. All sums
/// and products are modulo 2^32.
template <class Iterator> struct seed_circle {
  using word = uint_least32_t;
  Iterator begin;
  size_t size;

  [[nodiscard]] constexpr word at(size_t i) const {
    return static_cast<word>(begin[static_cast<ptrdiff_t>(i)]);
  }
  constexpr void set(size_t i, word value) const {
    begin[static_cast<ptrdiff_t>(i)] = value;
  }
  static constexpr word mix(word x) { return x ^ (x >> 27U); }

  /// One step of the first round, where `more` is a seed.
  constexpr void add(size_t k, size_t before, size_t p, size_t q,
                     word more) const {
    const word first = word{1664525} * mix(at(k) ^ at(p) ^ at(before));
    const word second = first + more;
    set(p, at(p) + first);
    set(q, at(q) + second);
    set(k, second);
  }
  /// One step of the second round.
  constexpr void cross(size_t k, size_t before, size_t p, size_t q) const {
    const word first = word{1566083941} * mix(at(k) + at(p) + at(before));
    const word second = first - static_cast<word>(k);
    set(p, at(p) ^ first);
    set(q, at(q) ^ second);
    set(k, second);
  }
};

} // namespace detail

/// Mixes seeds, so that every bit of them has an effect on all numbers that an
/// engine takes from it.
///
///     hs::seed_seq seeds{2026, 12, 30};
///     hs::mt19937 random(seeds);
class seed_seq {
public:
  using result_type = uint_least32_t;

  constexpr seed_seq() noexcept = default;
  template <class T, enable_if_t<detail::is_integer<T>, int> = 0>
  HEADSTART_CONSTEXPR20 seed_seq(std::initializer_list<T> seeds)
      : seed_seq(seeds.begin(), seeds.end()) {}
  template <class Iterator>
  HEADSTART_CONSTEXPR20 seed_seq(Iterator begin, Iterator end) : seed_seq() {
    for (; begin != end; ++begin) {
      add(static_cast<result_type>(*begin));
    }
  }
  seed_seq(const seed_seq &) = delete;
  void operator=(const seed_seq &) = delete;
  HEADSTART_CONSTEXPR20 ~seed_seq() { delete[] seeds_; }

  /// Fills a row of numbers that have 32 bits, or more.
  template <class Iterator>
  HEADSTART_CONSTEXPR20 void generate(Iterator begin, Iterator end) const {
    const auto n = static_cast<size_t>(end - begin);
    if (n == 0) {
      return;
    }
    const detail::seed_circle<Iterator> row{begin, n};
    for (size_t i = 0; i < n; ++i) {
      row.set(i, 0x8b8b8b8b);
    }
    const size_t t = n >= 623  ? 11
                     : n >= 68 ? 7
                     : n >= 39 ? 5
                     : n >= 7  ? 3
                               : (n - 1) / 2;
    mix(row, (n - t) / 2, ((n - t) / 2) + t);
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 size_t size() const noexcept {
    return size_;
  }
  /// Copies the seeds.
  template <class Iterator>
  HEADSTART_CONSTEXPR20 void param(Iterator to) const {
    for (size_t i = 0; i < size_; ++i, ++to) {
      *to = seeds_[i];
    }
  }

private:
  HEADSTART_CONSTEXPR20 void add(result_type seed) {
    if (size_ == room_) {
      room_ = (2 * size_) + 8;
      auto *more = new result_type[room_]{};
      for (size_t i = 0; i < size_; ++i) {
        more[i] = seeds_[i];
      }
      delete[] seeds_;
      seeds_ = more;
    }
    seeds_[size_++] = seed;
  }
  /// What the first round adds in a step, besides its place.
  HEADSTART_CONSTEXPR20 result_type seed_of(size_t step) const {
    return step > 0 && step <= size_ ? seeds_[step - 1] : 0;
  }
  static constexpr size_t behind(size_t i, size_t n) {
    return i + 1 == n ? 0 : i + 1;
  }
  /// Goes through the circle from 0 on. The first round takes the seeds, and
  /// goes on without one until it was everywhere. The second one goes around
  /// once.
  template <class Circle>
  HEADSTART_CONSTEXPR20 void mix(const Circle &row, size_t p, size_t q) const {
    const size_t n = row.size;
    const size_t first = size_ + 1 < n ? n : size_ + 1;
    size_t before = n - 1;
    size_t k = 0;
    for (size_t step = 0; step < first + n; ++step) {
      if (step < first) {
        const auto place = static_cast<result_type>(step == 0 ? size_ : k);
        row.add(k, before, p, q, place + seed_of(step));
      } else {
        row.cross(k, before, p, q);
      }
      before = k;
      k = behind(k, n);
      p = behind(p, n);
      q = behind(q, n);
    }
  }

  result_type *seeds_ = nullptr;
  size_t size_ = 0;
  size_t room_ = 0;
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
