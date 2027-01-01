// needs: c++20
// refused: a_point_has_no_letters
#include <headstart/format.hpp>

struct point {};
void a_point_has_no_letters() {}
template <> struct headstart::formatter<point> {
  constexpr auto parse(headstart::format_parse_context &from) {
    if (from.begin() != from.end() && *from.begin() != '}') {
      a_point_has_no_letters();
    }
    return from.begin();
  }
  auto format(point, headstart::format_context &to) const { return to.out(); }
};

#ifdef __cpp_consteval
headstart::string text() { return headstart::format("{:x}", point()); }
#else
#error "GCC 10 finds a_point_has_no_letters only in a constant"
#endif
