#ifndef HEADSTART_TESTS_CONTAINERS_ADDRESSES_HPP
#define HEADSTART_TESTS_CONTAINERS_ADDRESSES_HPP

/// \file
/// Objects that get another address in a constant although nobody moves them.
/// GCC does that when a function returns an object or puts it into an
/// aggregate, and before GCC 13 when it is a parameter. A pointer that leads to
/// a container from its own nodes has to be right afterwards, too.

#include "check.hpp"
#include "nodes.hpp"

#include <headstart/type_traits.hpp>

#include <initializer_list>

/// A container that a function returns by its name.
template <class C>
HEADSTART_CONSTEXPR20 C
returned(std::initializer_list<typename C::value_type> values) {
  C all(values);
  return all;
}
template <class C> struct held {
  C all;
};

/// Counts the elements, from both ends if there is a way back.
template <class C> HEADSTART_CONSTEXPR20 void is_whole(const C &all) {
  headstart::size_t count = 0;
  for (auto at = all.begin(); at != all.end(); ++at) {
    ++count;
  }
  CHECK_EQ(count, all.size());
  if constexpr (goes_back<C>) {
    for (auto at = all.end(); at != all.begin(); --at) {
      --count;
    }
    CHECK_EQ(count, 0U);
  }
}

/// Each action is the first one after a function has returned its container.
template <class C, class... Actions>
HEADSTART_CONSTEXPR20 void
does_first(std::initializer_list<typename C::value_type> values,
           Actions... actions) {
  const auto does = [&](auto action) {
    C all = returned<C>(values);
    action(all);
    is_whole(all);
  };
  (does(actions), ...);
}
/// A parameter that changes.
template <class C>
HEADSTART_CONSTEXPR20 void takes(C all, typename C::value_type value) {
  is_whole(all);
  all.insert(all.end(), value);
  CHECK(!all.empty());
  is_whole(all);
}
/// Hands these elements over in each way.
template <class C>
HEADSTART_CONSTEXPR20 void
keeps_its_nodes(std::initializer_list<typename C::value_type> values,
                typename C::value_type value) {
  is_whole(returned<C>(values));
  is_whole(held<C>{returned<C>(values)}.all);
  const held<C> one{C(values)};
  held<C> two = one;
  is_whole(two.all);
  const held<C> three = static_cast<held<C> &&>(two);
  is_whole(two.all); // NOLINT(bugprone-use-after-move)
  CHECK(three.all == one.all);
  does_first<C>(
      values, [&](C &all) { all.insert(all.end(), value); },
      [&](C &all) { all.insert(all.begin(), value); },
      [](C &all) { all.clear(); },
      [&](C &all) { all.erase(all.begin(), all.end()); },
      [&](C &all) { all = returned<C>({value}); },
      [&](C &all) {
        C other = returned<C>({value});
        all.swap(other);
        is_whole(other);
      },
      [](C &all) { const C moved = static_cast<C &&>(all); },
      [](C &all) { CHECK(all == C(all)); });
#if defined(__clang__) && __clang_major__ < 12
  // There a constant ends what was handed over, and forgets what became of it.
  if (headstart::is_constant_evaluated()) {
    return;
  }
#endif
  takes(returned<C>(values), value);
  takes(C(values), value);
}

#endif
