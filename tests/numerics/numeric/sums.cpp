// accumulate, inner_product, reduce and transform_reduce.
#include "algorithms/kinds.hpp"

#include <headstart/functional.hpp>
#include <headstart/numeric.hpp>

#include <numeric>
#include <string>
#include <vector>

namespace hs = headstart;
using kinds::level;

namespace {
/// Writes its two sides behind each other, so the order can be seen.
constexpr auto behind = [](long a, int b) { return (a * 10) + b; };
} // namespace

CONSTEXPR_TEST(numeric, accumulates_in_order) {
  kinds::each<level::input>([](auto it) {
    int row[] = {1, 2, 3, 4};
    CHECK_EQ(hs::accumulate(it(row + 0), it(row + 4), 10L), 20);
    CHECK_EQ(hs::accumulate(it(row + 0), it(row + 4), 9L, behind), 91234);
    CHECK_EQ(hs::accumulate(it(row + 2), it(row + 2), 5), 5);
    static_assert(
        hs::is_same_v<decltype(hs::accumulate(it(row), it(row), 0.0)), double>);
    const short few[] = {1, 2};
    CHECK_EQ(hs::accumulate(it(few + 0), it(few + 2), short{1}), 4);
  });
}
CONSTEXPR_TEST(numeric, multiplies_in_order) {
  kinds::each<level::input>([](auto it) {
    int row[] = {1, 2, 3};
    const long other[] = {4, 5, 6};
    CHECK_EQ(hs::inner_product(it(row + 0), it(row + 3), it(other + 0), 1L),
             33);
    CHECK_EQ(hs::inner_product(
                 it(row + 0), it(row + 3), it(other + 0), 0L, behind,
                 [](int a, long b) { return static_cast<int>(b - a); }),
             333);
    CHECK_EQ(hs::inner_product(it(row + 0), it(row + 0), it(other + 0), 7), 7);
  });
}

namespace {
/// Joins the first `size` numbers of two rows in all ways that keep no order.
template <class Make>
constexpr void reduce_rows(Make it, const int *row, const long *other,
                           int size) {
  long sum = 0;
  long product = 100;
  long squares = 100;
  for (int i = 0; i < size; ++i) {
    sum += row[i];
    product += row[i] * other[i];
    squares += row[i] * row[i];
  }
  const auto first = it(row + 0);
  const auto last = it(row + size);
  CHECK_EQ(hs::reduce(first, last), sum);
  CHECK_EQ(hs::reduce(first, last, 100L), 100 + sum);
  CHECK_EQ(hs::reduce(first, last, 100L, hs::plus<>()), 100 + sum);
  CHECK_EQ(hs::transform_reduce(first, last, it(other + 0), 100L), product);
  CHECK_EQ(hs::transform_reduce(first, last, it(other + 0), 100L, hs::plus<>(),
                                hs::multiplies<>()),
           product);
  const auto square = [](int x) { return x * x; };
  CHECK_EQ(hs::transform_reduce(first, last, 100L, hs::plus<>(), square),
           squares);
}
} // namespace

// The sum of two of these ints is too large for an int.
CONSTEXPR_TEST(numeric, reduces_ints_to_something_larger) {
  int row[20] = {};
  for (int &x : row) {
    x = 2000000000;
  }
  CHECK_EQ(hs::reduce(row, row + 20, 1LL), 40000000001LL);
  CHECK(hs::reduce(row, row + 20, 0.5) == 40000000000.5);
}
CONSTEXPR_TEST(numeric, reduces_in_any_order) {
  kinds::each<level::input>([](auto it) {
    const int row[] = {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5, 8, 9};
    const long other[] = {2, 7, 1, 8, 2, 8, 1, 8, 2, 8, 4, 5, 9};
    for (int size = 0; size <= 13; ++size) {
      reduce_rows(it, row, other, size);
    }
  });
}

namespace {
/// Something that only a function can turn into a number.
struct item {
  int price;
};
struct add_prices {
  static constexpr long price_of(long x) { return x; }
  static constexpr long price_of(const item &x) { return x.price; }
  template <class A, class B>
  constexpr long operator()(const A &a, const B &b) const {
    return price_of(a) + price_of(b);
  }
};
} // namespace

CONSTEXPR_TEST(numeric, reduces_objects_to_a_number) {
  const item row[] = {{3}, {1}, {4}, {1}, {5}, {9}, {2}, {6}, {5}, {3}, {5}};
  CHECK_EQ(hs::reduce(row, row + 11, 100, add_prices()), 144);
  CHECK_EQ(hs::reduce(row, row + 11, 100L, add_prices()), 144);
  const auto twice = [](const item &x) { return item{2 * x.price}; };
  CHECK_EQ(hs::transform_reduce(row, row + 11, 100, add_prices(), twice), 188);
  const auto both = [](const item &a, const item &b) {
    return item{a.price * b.price};
  };
  CHECK_EQ(hs::transform_reduce(row, row + 11, row, 100, add_prices(), both),
           332);
}

namespace {
/// An iterator that makes its elements when it is asked, so none of them lives
/// longer than the question.
struct made_texts {
  using iterator_category = hs::random_access_iterator_tag;
  using value_type = std::string;
  using difference_type = hs::ptrdiff_t;
  using pointer = void;
  using reference = std::string;
  difference_type at;
  std::string operator*() const {
    return "a text that is too long to be kept inside " + std::to_string(at);
  }
  std::string operator[](difference_type n) const {
    return *made_texts{at + n};
  }
  made_texts &operator++() {
    ++at;
    return *this;
  }
  friend bool operator!=(made_texts a, made_texts b) { return a.at != b.at; }
};
} // namespace

TEST(numeric, reduces_what_is_made_on_the_way) { // std::string isn't constexpr.
  const auto longest = [](const std::string &a, const std::string &b) {
    return a < b ? b : a;
  };
  CHECK(hs::reduce(made_texts{0}, made_texts{10}, std::string(), longest) ==
        "a text that is too long to be kept inside 9");
  const auto same = [](const std::string &x) -> const std::string & {
    return x;
  };
  CHECK(hs::transform_reduce(made_texts{0}, made_texts{10}, std::string(),
                             longest, same) ==
        "a text that is too long to be kept inside 9");
}
TEST(numeric, adds_like_std) { // Rounding is the same only while it runs.
  std::vector<double> row;
  std::vector<double> other;
  for (int i = 0; i < 1000; ++i) {
    row.push_back(1.0 / (i + 1));
    other.push_back(i * 0.1);
  }
  CHECK(hs::accumulate(row.begin(), row.end(), 0.5) ==
        std::accumulate(row.begin(), row.end(), 0.5));
  CHECK(hs::inner_product(row.begin(), row.end(), other.begin(), 0.5) ==
        std::inner_product(row.begin(), row.end(), other.begin(), 0.5));
  const double sum = hs::reduce(row.begin(), row.end(), 0.5);
  CHECK(sum > 7.98547 && sum < 7.98548);
  std::vector<std::string> texts = {"a", "b", "c"};
  CHECK(hs::accumulate(texts.begin(), texts.end(), std::string("-")) == "-abc");
}
