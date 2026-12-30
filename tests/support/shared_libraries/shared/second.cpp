// The library that looks at them.
#include "support/shared_libraries/libraries.hpp"

#include <headstart/optional.hpp>
#include <headstart/stdexcept.hpp>

namespace hs = headstart;

int second::number_in(const hs::any &kept) {
  const int *const number = hs::any_cast<int>(&kept);
  return number == nullptr ? -1 : *number;
}
bool second::knows(const hs::function<int(int)> &f) {
  return f.target<plus>() != nullptr;
}
bool second::knows(const hs::shared_ptr<int> &p) {
  return hs::get_deleter<plus>(p) != nullptr;
}
int second::catches(void (*act)(int), int how) {
#if HEADSTART_EXCEPTIONS
  try {
    act(how);
  } catch (const hs::logic_error &) {
    return 1;
  } catch (const hs::bad_optional_access &) {
    return 2;
  } catch (const hs::bad_function_call &) {
    return 3;
  } catch (const hs::bad_weak_ptr &) {
    return 4;
  }
  return 0;
#else
  static_cast<void>(act);
  return how;
#endif
}
