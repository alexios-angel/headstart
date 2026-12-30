// refused: T is a type whose bytes can be copied
#include <headstart/atomic.hpp>

struct owner {
  owner(const owner &);
};
headstart::atomic<owner> *value = nullptr;
bool free_of_locks = value->is_lock_free();
