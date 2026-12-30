// refused: only ratios can be compared
#include <headstart/ratio.hpp>

struct half {
  static constexpr int num = 1;
  static constexpr int den = 2;
};
bool is_less = headstart::ratio_less_v<half, headstart::ratio<1>>;
