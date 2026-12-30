#ifndef HEADSTART_RANGES_HPP
#define HEADSTART_RANGES_HPP

#include "config.hpp"

// A range is a concept, so C++17 has none of this. A header of ours that these
// include has to be read before this line somewhere, see iterator.hpp.
#if HEADSTART_CONCEPTS
#include "detail/adjacent_transform_view.hpp"
#include "detail/adjacent_view.hpp"
#include "detail/all_view.hpp"
#include "detail/as_const_view.hpp"
#include "detail/as_rvalue_view.hpp"
#include "detail/cartesian_product_view.hpp"
#include "detail/chunk_by_view.hpp"
#include "detail/chunk_view.hpp"
#include "detail/common_view.hpp"
#include "detail/const_ends.hpp"
#include "detail/counted_view.hpp"
#include "detail/dangling.hpp"
#include "detail/drop_view.hpp"
#include "detail/elements_view.hpp"
#include "detail/empty_view.hpp"
#include "detail/enumerate_view.hpp"
#include "detail/filter_view.hpp"
#include "detail/from_range.hpp"
#include "detail/iota_view.hpp"
#include "detail/join_view.hpp"
#include "detail/join_with_view.hpp"
#include "detail/lazy_split_view.hpp"
#include "detail/range_adaptor.hpp"
#include "detail/range_concepts.hpp"
#include "detail/range_ends.hpp"
#include "detail/range_rbegin.hpp"
#include "detail/range_to.hpp"
#include "detail/repeat_view.hpp"
#include "detail/reverse_view.hpp"
#include "detail/single_view.hpp"
#include "detail/slide_view.hpp"
#include "detail/split_view.hpp"
#include "detail/stride_view.hpp"
#include "detail/subrange.hpp"
#include "detail/take_view.hpp"
#include "detail/transform_view.hpp"
#include "detail/view_interface.hpp"
#include "detail/zip_transform_view.hpp"
#include "detail/zip_view.hpp"
#endif

#if HEADSTART_SYSTEM_HEADER
#pragma GCC system_header
#endif

/// \file
/// Views: ranges that look at the elements of others, and what makes them.

#endif
