#ifndef HEADSTART_DETAIL_WEIGHTED_NUMBERS_HPP
#define HEADSTART_DETAIL_WEIGHTED_NUMBERS_HPP

#include "../vector.hpp"
#include "bounds.hpp"
#include "canonical.hpp"
#include "distribution.hpp"
#include "power_functions.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// The distributions of <random> whose chances come from a list. They keep it
/// in a vector, so they work in a constant from C++20 on.

namespace headstart {
inline namespace HEADSTART_ABI {

template <class T = int> class discrete_distribution;
template <class T = double> class piecewise_constant_distribution;
template <class T = double> class piecewise_linear_distribution;

namespace detail {

/// Shows so many numbers of a list. If they are read, it becomes as long.
template <class T, class Function>
HEADSTART_CONSTEXPR20 void show_list(vector<T> &list, size_t count,
                                     Function &show) {
  for (size_t i = 0; i < count; ++i) {
    if (i == list.size()) {
      list.push_back(T(0));
    }
    if (!show(list[i])) {
      return;
    }
  }
  list.resize(count);
}

/// Parts of the numbers from 0 to 1, side by side. Each number here is where
/// one of them ends. The last one has to be 1, whatever the sum of all parts
/// was rounded to, but parts without a length at the end stay as they are. T is
/// double. So nobody pays for the vector who doesn't need it.
template <class T> class unit_parts {
public:
  HEADSTART_CONSTEXPR20 void add(T part) {
    ends_.push_back((ends_.empty() ? T(0) : ends_.back()) + part);
  }
  HEADSTART_CONSTEXPR20 void close() {
    const T last = ends_.back();
    for (T &end : ends_) {
      end = end == last ? T(1) : end;
    }
    // Weights that add up to 0 make it NaN, which equals nothing. Then a search
    // would end behind the last part.
    ends_.back() = T(1);
  }
  /// The part that a number falls into.
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_t find(T share) const {
    return static_cast<size_t>(
        headstart::upper_bound(ends_.begin(), ends_.end(), share) -
        ends_.begin());
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 T begin_of(size_t part) const {
    return part == 0 ? T(0) : ends_[part - 1];
  }

private:
  vector<T> ends_;
};

/// The chances of 0, 1, 2 and so on, made of weights. T is double.
template <class T> class discrete_parameters {
  template <class> friend class headstart::discrete_distribution;

public:
  HEADSTART_CONSTEXPR20 discrete_parameters() { set_up(); }
  template <class It>
  HEADSTART_CONSTEXPR20 discrete_parameters(It first, It last)
      : chances_(first, last) {
    set_up();
  }
  HEADSTART_CONSTEXPR20 discrete_parameters(std::initializer_list<T> weights)
      : chances_(weights) {
    set_up();
  }
  template <class Function>
  HEADSTART_CONSTEXPR20 discrete_parameters(size_t count, T from, T to,
                                            Function weight) {
    const T step = (to - from) / static_cast<T>(count == 0 ? 1 : count);
    for (size_t i = 0; i < count; ++i) {
      chances_.push_back(static_cast<T>(weight(
          from + detail::round_now(static_cast<T>(i) * step) + (step / 2))));
    }
    set_up();
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 vector<T> probabilities() const {
    return chances_;
  }
  friend HEADSTART_CONSTEXPR20 bool operator==(const discrete_parameters &a,
                                               const discrete_parameters &b) {
    return a.chances_ == b.chances_;
  }
  friend HEADSTART_CONSTEXPR20 bool operator!=(const discrete_parameters &a,
                                               const discrete_parameters &b) {
    return !(a == b);
  }

protected:
  template <class Function>
  HEADSTART_CONSTEXPR20 void show_parameters(Function &show) {
    size_t count = chances_.size();
    show(count);
    detail::show_list(chances_, count, show);
    add_up();
  }

private:
  HEADSTART_CONSTEXPR20 void set_up() {
    T sum = 0;
    for (const T &weight : chances_) {
      HEADSTART_EXPECT(weight >= 0, "a weight is negative");
      sum += weight;
    }
    for (T &chance : chances_) {
      chance /= sum;
    }
    add_up();
  }
  /// Without weights there is only 0.
  HEADSTART_CONSTEXPR20 void add_up() {
    if (chances_.empty()) {
      chances_.push_back(T(1));
    }
    parts_ = unit_parts<T>();
    for (const T &chance : chances_) {
      parts_.add(chance);
    }
    parts_.close();
  }
  vector<T> chances_;
  unit_parts<T> parts_;
};

/// The same with a double. A compiler doesn't make it, and no vector, before
/// somebody has a discrete_distribution<T>.
template <class T>
using list_of_chances = discrete_parameters<when_used<0 * sizeof(T), double>>;

/// Points on a line, and how likely the numbers between them are. If that is
/// the same from one point to the next, there is a density for each interval.
/// With IsLinear there is one for each point, and between two of them it
/// changes evenly.
template <class T, bool IsLinear, class Real = double>
class piecewise_parameters {
  friend class piecewise_constant_distribution<T>;
  friend class piecewise_linear_distribution<T>;

public:
  HEADSTART_CONSTEXPR20 piecewise_parameters() { set_up(); }
  template <class Points, class Weights>
  HEADSTART_CONSTEXPR20 piecewise_parameters(Points first, Points last,
                                             Weights weight)
      : points_(first, last) {
    for (size_t i = 0; i < count_densities(); ++i) {
      densities_.push_back(static_cast<double>(*weight));
      ++weight;
    }
    set_up();
  }
  template <class Function>
  HEADSTART_CONSTEXPR20 piecewise_parameters(std::initializer_list<T> points,
                                             Function weight)
      : points_(points) {
    for (size_t i = 0; i < count_densities(); ++i) {
      densities_.push_back(static_cast<double>(
          weight(IsLinear ? points_[i] : (points_[i] + points_[i + 1]) / 2)));
    }
    set_up();
  }
  template <class Function>
  HEADSTART_CONSTEXPR20 piecewise_parameters(size_t count, T from, T to,
                                             Function weight) {
    count = count == 0 ? 1 : count;
    const T step = (to - from) / static_cast<T>(count);
    for (size_t i = 0; i <= count; ++i) {
      points_.push_back(from + detail::round_now(static_cast<T>(i) * step));
    }
    for (size_t i = 0; i < count_densities(); ++i) {
      densities_.push_back(static_cast<double>(
          weight(IsLinear ? points_[i] : points_[i] + (step / 2))));
    }
    set_up();
  }

  [[nodiscard]] HEADSTART_CONSTEXPR20 vector<T> intervals() const {
    return points_;
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 vector<T> densities() const {
    vector<T> result;
    for (const double density : densities_) {
      result.push_back(static_cast<T>(density));
    }
    return result;
  }
  friend HEADSTART_CONSTEXPR20 bool operator==(const piecewise_parameters &a,
                                               const piecewise_parameters &b) {
    return a.points_ == b.points_ && a.densities_ == b.densities_;
  }
  friend HEADSTART_CONSTEXPR20 bool operator!=(const piecewise_parameters &a,
                                               const piecewise_parameters &b) {
    return !(a == b);
  }

protected:
  template <class Function>
  HEADSTART_CONSTEXPR20 void show_parameters(Function &show) {
    size_t count = points_.size();
    show(count);
    detail::show_list(points_, count, show);
    detail::show_list(densities_, count_densities(), show);
    if (points_.size() < 2 || densities_.size() != count_densities()) {
      *this = piecewise_parameters();
    }
    add_up();
  }

private:
  [[nodiscard]] HEADSTART_CONSTEXPR20 size_t count_densities() const {
    return points_.size() < 2 ? 0 : points_.size() - (IsLinear ? 0 : 1);
  }
  /// How far it is from a point to the next one.
  [[nodiscard]] HEADSTART_CONSTEXPR20 double width(size_t i) const {
    return static_cast<double>(points_[i + 1] - points_[i]);
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 double area(size_t i) const {
    const double height =
        IsLinear ? (densities_[i] + densities_[i + 1]) / 2 : densities_[i];
    return detail::round_now(height * width(i));
  }
  /// Makes densities of the weights. Without two points there are 0 and 1, and
  /// all numbers between them are as likely as the others.
  HEADSTART_CONSTEXPR20 void set_up() {
    if (points_.size() < 2) {
      points_ = {T(0), T(1)};
      densities_.assign(count_densities(), 1.0);
    }
    double sum = 0;
    for (size_t i = 0; i + 1 < points_.size(); ++i) {
      HEADSTART_EXPECT(points_[i] < points_[i + 1], "a point is out of order");
      sum += IsLinear ? area(i) : densities_[i];
    }
    for (size_t i = 0; i < densities_.size(); ++i) {
      HEADSTART_EXPECT(densities_[i] >= 0, "a weight is negative");
      densities_[i] /= sum;
      if constexpr (!IsLinear) {
        densities_[i] /= width(i);
      }
    }
    add_up();
  }
  HEADSTART_CONSTEXPR20 void add_up() {
    parts_ = unit_parts<Real>();
    for (size_t i = 0; i + 1 < points_.size(); ++i) {
      parts_.add(area(i));
    }
    parts_.close();
  }

  /// The number that is as far on the line as `share` says, if the length of
  /// each interval is its chance.
  [[nodiscard]] HEADSTART_CONSTEXPR20 T find(double share) const {
    const size_t i = parts_.find(share);
    const double rest = share - parts_.begin_of(i);
    double height = densities_[i];
    if constexpr (IsLinear) {
      // The area from the point on is `rest`, which is a quadratic equation.
      const double slope = (densities_[i + 1] - height) / width(i);
      const double square = detail::round_now(height * height) +
                            detail::round_now(2 * slope * rest);
      height = (height + detail::find_sqrt(square > 0 ? square : 0.0)) / 2;
    }
    const T number =
        static_cast<T>(points_[i] + (rest > 0 ? rest / height : 0.0));
    return number < points_[i + 1]
               ? number
               : detail::step_towards(points_[i + 1], points_[i]);
  }

  vector<T> points_;
  vector<Real> densities_;
  unit_parts<Real> parts_;
};

} // namespace detail

/// Numbers from 0 on, where each has a weight of its own.
///
///     hs::discrete_distribution<int> coin_on_edge({50, 50, 1});
template <class T>
class discrete_distribution
    : public detail::distribution<discrete_distribution<T>, T,
                                  detail::list_of_chances<T>> {
  static_assert(detail::is_integer<T> && sizeof(T) <= 8,
                "T is a type of whole numbers with 64 bits at most");
  using base = typename discrete_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  discrete_distribution() = default;
  template <class It>
  HEADSTART_CONSTEXPR20 discrete_distribution(It first, It last)
      : base(param_type(first, last)) {}
  HEADSTART_CONSTEXPR20
  discrete_distribution(std::initializer_list<double> weights)
      : base(param_type(weights)) {}
  /// So many weights from a function. It gets the middle of each of as many
  /// parts of the numbers from `from` to `to`.
  template <class Function>
  HEADSTART_CONSTEXPR20 discrete_distribution(size_t count, double from,
                                              double to, Function weight)
      : base(param_type(count, from, to, weight)) {}
  HEADSTART_CONSTEXPR20
  explicit discrete_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] static constexpr T min() { return 0; }
  [[nodiscard]] HEADSTART_CONSTEXPR20 T max() const {
    return static_cast<T>(this->chances_.size() - 1);
  }

private:
  /// If there is only one, it takes no random number.
  template <class Random>
  HEADSTART_CONSTEXPR20 T pick(Random &random,
                               const detail::list_of_chances<T> &shape) {
    return shape.chances_.size() == 1 ? T(0)
                                      : static_cast<T>(shape.parts_.find(
                                            detail::canonical<double>(random)));
  }
};

/// Numbers from the first of some points to the last one, where each interval
/// has a weight of its own.
template <class T>
class piecewise_constant_distribution
    : public detail::distribution<piecewise_constant_distribution<T>, T,
                                  detail::piecewise_parameters<T, false>> {
  using base = typename piecewise_constant_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  piecewise_constant_distribution() = default;
  template <class Points, class Weights>
  HEADSTART_CONSTEXPR20
  piecewise_constant_distribution(Points first, Points last, Weights weight)
      : base(param_type(first, last, weight)) {}
  /// The weights come from a function, which gets the middle of each interval.
  template <class Function>
  HEADSTART_CONSTEXPR20
  piecewise_constant_distribution(std::initializer_list<T> points,
                                  Function weight)
      : base(param_type(points, weight)) {}
  template <class Function>
  HEADSTART_CONSTEXPR20 piecewise_constant_distribution(size_t count, T from,
                                                        T to, Function weight)
      : base(param_type(count, from, to, weight)) {}
  HEADSTART_CONSTEXPR20
  explicit piecewise_constant_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] HEADSTART_CONSTEXPR20 T min() const {
    return this->points_.front();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 T max() const {
    return this->points_.back();
  }

private:
  template <class Random>
  HEADSTART_CONSTEXPR20 T
  pick(Random &random, const detail::piecewise_parameters<T, false> &shape) {
    return shape.find(detail::canonical<double>(random));
  }
};

/// The same with a weight for each point, which changes evenly from one point
/// to the next.
template <class T>
class piecewise_linear_distribution
    : public detail::distribution<piecewise_linear_distribution<T>, T,
                                  detail::piecewise_parameters<T, true>> {
  using base = typename piecewise_linear_distribution::distribution;
  friend base;

public:
  using param_type = typename base::param_type;

  piecewise_linear_distribution() = default;
  template <class Points, class Weights>
  HEADSTART_CONSTEXPR20 piecewise_linear_distribution(Points first, Points last,
                                                      Weights weight)
      : base(param_type(first, last, weight)) {}
  /// The weights come from a function, which gets each point.
  template <class Function>
  HEADSTART_CONSTEXPR20
  piecewise_linear_distribution(std::initializer_list<T> points,
                                Function weight)
      : base(param_type(points, weight)) {}
  template <class Function>
  HEADSTART_CONSTEXPR20 piecewise_linear_distribution(size_t count, T from,
                                                      T to, Function weight)
      : base(param_type(count, from, to, weight)) {}
  HEADSTART_CONSTEXPR20
  explicit piecewise_linear_distribution(const param_type &parameters)
      : base(parameters) {}

  [[nodiscard]] HEADSTART_CONSTEXPR20 T min() const {
    return this->points_.front();
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 T max() const {
    return this->points_.back();
  }

private:
  template <class Random>
  HEADSTART_CONSTEXPR20 T
  pick(Random &random, const detail::piecewise_parameters<T, true> &shape) {
    return shape.find(detail::canonical<double>(random));
  }
};

} // namespace HEADSTART_ABI
} // namespace headstart

#endif
