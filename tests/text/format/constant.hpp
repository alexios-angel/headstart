#ifndef HEADSTART_TESTS_FORMAT_CONSTANT_HPP
#define HEADSTART_TESTS_FORMAT_CONSTANT_HPP

/// Whether a constant can call an object of class Use: is_constant<Use>(0).
template <class Use, int = (Use{}(), 0)>
constexpr bool is_constant(int /*first*/) {
  return true;
}
template <class Use> constexpr bool is_constant(long /*second*/) {
  return false;
}

#endif
