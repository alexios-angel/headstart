// A library with error numbers of its own.
#include "check.hpp"

#include <headstart/system_error.hpp>

namespace hs = headstart;

namespace post {
enum class error { lost = 1, late, wet };
enum class reason { weather = 1, people };

class category final : public hs::error_category {
public:
  constexpr category() noexcept = default;
  // NOLINTNEXTLINE(modernize-use-equals-default): GCC before 13 needs a body.
  HEADSTART_CONSTEXPR20 ~category() override {}
  [[nodiscard]] HEADSTART_CONSTEXPR20 const char *
  name() const noexcept override {
    return "post";
  }
  [[nodiscard]] HEADSTART_CONSTEXPR20 hs::string
  message(int value) const override {
    return value == 1 ? "lost" : value == 2 ? "late" : "wet";
  }
  /// What is late has timed out.
  [[nodiscard]] HEADSTART_CONSTEXPR20 hs::error_condition
  default_error_condition(int value) const noexcept override {
    if (value == static_cast<int>(error::late)) {
      return hs::errc::timed_out;
    }
    return {value, *this};
  }
  /// The weather makes letters wet, and people lose them.
  [[nodiscard]] HEADSTART_CONSTEXPR20 bool
  equivalent(const hs::error_code &code, int value) const noexcept override {
    return code.category() == *this &&
           (code.value() == static_cast<int>(error::wet)) ==
               (value == static_cast<int>(reason::weather));
  }
};
struct office {
  static HEADSTART_CONSTEXPR20 const category all{};
};
// These are found because they are beside the enums.
HEADSTART_CONSTEXPR20 hs::error_code make_error_code(error e) noexcept {
  return {static_cast<int>(e), office::all};
}
HEADSTART_CONSTEXPR20 hs::error_condition
make_error_condition(reason r) noexcept {
  return {static_cast<int>(r), office::all};
}
} // namespace post

template <> struct hs::is_error_code_enum<post::error> : hs::true_type {};
template <> struct hs::is_error_condition_enum<post::reason> : hs::true_type {};

static_assert(hs::is_error_code_enum_v<post::error>);
static_assert(!hs::is_error_code_enum_v<hs::errc>);
static_assert(hs::is_error_condition_enum_v<hs::errc>);
static_assert(!hs::is_error_condition_enum_v<int>);
static_assert(__is_constructible(hs::error_code, post::error));
static_assert(!__is_constructible(hs::error_code, hs::errc));
static_assert(!__is_constructible(hs::error_condition, post::error));

CONSTEXPR_20_TEST(own_category, turns_an_enum_into_an_error) {
  hs::error_code code = post::error::lost;
  CHECK(code.category() == post::office::all);
  CHECK(code.message() == "lost");
  code = post::error::late;
  CHECK_EQ(code.value(), 2);
  CHECK(code == post::error::late);
  CHECK(code != post::error::wet);
}
CONSTEXPR_20_TEST(own_category, says_what_its_errors_mean_to_others) {
  const hs::error_code late = post::error::late;
  CHECK(late == hs::errc::timed_out);
  CHECK(late != hs::errc::io_error);
  const hs::error_code wet = post::error::wet;
  CHECK(wet == post::reason::weather);
  CHECK(wet != post::reason::people);
  CHECK(hs::error_code(post::error::lost) == post::reason::people);
}
