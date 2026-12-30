#ifndef HEADSTART_DETAIL_TABLE_INDEX_HPP
#define HEADSTART_DETAIL_TABLE_INDEX_HPP

#include "bits.hpp"
#include "hash.hpp"

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// How a table finds a node by its hash. Nothing here knows what an element is.
///
/// An index has groups, each with places for seven nodes. The hash of a node
/// says in which group it belongs. If that one is full, it goes to the next
/// group with a free place, and each full group on the way gets a mark.
///
/// A place has a tag, a number of 8 bits that is made of the hash, too. The
/// seven tags and the marks of a group are one number. So a search compares
/// seven tags at once, and looks at a node only if its tag fits. It is over at
/// the first group without a mark, which is mostly the first one.

namespace headstart {
inline namespace HEADSTART_ABI {
namespace detail {

/// A hash whose bits all depend on each other. The hash of a number is the
/// number, so this is the place where it is mixed, by one multiplication.
struct mixed_hash {
  unsigned long long bits;

  mixed_hash() = default;
  explicit constexpr mixed_hash(size_t hash) noexcept
      : bits(detail::fold(hash, 0x9e3779b97f4a7c15)) {
    bits |= bits >> 57U == 0 ? 1ULL << 57U : 0;
  }

  /// The group where it belongs, if this is the number of the last one.
  [[nodiscard]] constexpr size_t group(size_t last) const noexcept {
    return static_cast<size_t>(bits) & last;
  }
  /// 2 to 255. An empty place has 0, and for 1 see places_with().
  [[nodiscard]] constexpr unsigned long long tag() const noexcept {
    return bits >> 56U;
  }
  /// One of eight kinds, 0 to 7. Each has a mark of its own.
  [[nodiscard]] constexpr unsigned kind() const noexcept {
    return static_cast<unsigned>(bits >> 53U) & 7U;
  }
  /// The number of the bit that is its mark.
  [[nodiscard]] constexpr unsigned mark() const noexcept {
    return kind() | 56U;
  }
};

/// Seven places. The first tag is in the lowest bits of `tags`, and the marks
/// are in the highest ones.
template <class Links> struct table_group {
  unsigned long long tags = 0;
  Links *place[7] = {};
};

/// Has a one in the highest bit of each place with this tag. There may be a
/// wrong one behind a right one, for tag ^ 1. So the first one is always right,
/// and no place is ever empty where a tag of 2 or more seems to be.
constexpr unsigned long long places_with(unsigned long long tags,
                                         unsigned long long tag) noexcept {
  constexpr unsigned long long lowest = 0x0001010101010101;
  constexpr unsigned long long highest = 0x0080808080808080;
  const unsigned long long differs = tags ^ (lowest * tag);
  return (differs - lowest) & ~differs & highest;
}
/// The number of the first of these places.
constexpr unsigned first_place(unsigned long long ones) noexcept {
  return static_cast<unsigned>(detail::trailing_zeros(ones)) / 8;
}

template <class Links> struct table_index {
  using group = table_group<Links>;
  group *groups = nullptr;
  size_t last = 0; ///< The number of the last group: 0, 1, 3, 7, 15 ...

  /// A place, or none.
  struct entry {
    group *in = nullptr;
    unsigned at = 0;
  };

  /// Looks for a node with this hash that passes a test.
  template <class Test>
  [[nodiscard]] constexpr entry look(mixed_hash hash, Test passes) const {
    if (groups == nullptr) {
      return {};
    }
    size_t number = hash.group(last);
    for (size_t step = 1;; ++step) {
      group &here = groups[number];
      if (const unsigned at = look_in(here, hash.tag(), passes); at < 7) {
        return {&here, at};
      }
      if ((here.tags >> hash.mark() & 1U) == 0) {
        return {};
      }
      number = (number + step) & last;
    }
  }
  /// Puts a node in. There is a free place.
  constexpr void enter(mixed_hash hash, Links *node) noexcept {
    size_t number = hash.group(last);
    for (size_t step = 1;; ++step) {
      group &here = groups[number];
      if (const auto empty = places_with(here.tags, 0); empty != 0) {
        const unsigned at = detail::first_place(empty);
        here.tags |= hash.tag() << (8 * at);
        here.place[at] = node;
        return;
      }
      here.tags |= 1ULL << hash.mark();
      number = (number + step) & last;
    }
  }
  /// Empties a place. Says whether that is as if there had been no node. If its
  /// group has a mark, it isn't: other nodes went past it.
  static constexpr bool leave(const entry &from) noexcept {
    from.in->tags &= ~(0xffULL << (8 * from.at));
    from.in->place[from.at] = nullptr;
    return from.in->tags >> 56 == 0;
  }

private:
  /// The number of the place in this group, or 7 if it isn't here.
  template <class Test>
  [[nodiscard]] static constexpr unsigned
  look_in(const group &here, unsigned long long tag, Test &passes) {
    for (auto fit = places_with(here.tags, tag); fit != 0; fit &= fit - 1) {
      const unsigned at = detail::first_place(fit);
      if (passes(here.place[at])) {
        return at;
      }
    }
    return 7;
  }
};

} // namespace detail
} // namespace HEADSTART_ABI
} // namespace headstart

#endif
