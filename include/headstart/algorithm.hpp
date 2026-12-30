#ifndef HEADSTART_ALGORITHM_HPP
#define HEADSTART_ALGORITHM_HPP

#include "detail/bounds.hpp"
#include "detail/changed_copies.hpp"
#include "detail/copy.hpp"
#include "detail/counting.hpp"
#include "detail/each.hpp"
#include "detail/equal.hpp"
#include "detail/fill.hpp"
#include "detail/find.hpp"
#include "detail/heap.hpp"
#include "detail/merge.hpp"
#include "detail/min_element.hpp"
#include "detail/min_max.hpp"
#include "detail/neighbors.hpp"
#include "detail/pair.hpp"
#include "detail/partition.hpp"
#include "detail/permutations.hpp"
#include "detail/remove.hpp"
#include "detail/rotate.hpp"
#include "detail/search.hpp"
#include "detail/select.hpp"
#include "detail/sets.hpp"
#include "detail/shift_elements.hpp"
#include "detail/shuffle.hpp"
#include "detail/sort.hpp"
#include "detail/stable_sort.hpp"
#include "detail/swap_ranges.hpp"

// C++17 has no use for these, and shouldn't pay for them.
#if HEADSTART_CONCEPTS
#include "detail/range_bounds.hpp"
#include "detail/range_change.hpp"
#include "detail/range_compare.hpp"
#include "detail/range_copy.hpp"
#include "detail/range_fold.hpp"
#include "detail/range_merge.hpp"
#include "detail/range_min_max.hpp"
#include "detail/range_moves.hpp"
#include "detail/range_order.hpp"
#include "detail/range_parts.hpp"
#include "detail/range_search.hpp"
#include "detail/range_sort.hpp"
#endif

// std has these since C++23, and the optional that they give takes longer to
// read than all other folds.
#if HEADSTART_STANDARD > 202002L
#include "detail/range_fold_first.hpp"
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Everything that searches, copies, changes and compares ranges of elements.
/// The forms with an execution policy are missing, which would use threads.

#endif
