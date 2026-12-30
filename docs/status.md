# Status

Which names of the standard library Headstart has, counted by the C++ that brought them. A name
counts for `<optional>` when `headstart/optional.hpp` has it. `tools/status.py` writes this page
from the code.

| header | C++17 | C++20 | C++23 | C++26 | missing |
|---|---|---|---|---|---|
| `<algorithm>` | 86 of 86 | 3 of 125 | 0 of 19 |  | `ranges::adjacent_find`, `ranges::all_of`, `ranges::any_of`, `ranges::binary_search`, `ranges::binary_transform_result`, `ranges::clamp`, `ranges::contains`, `ranges::contains_subrange`, `ranges::copy`, `ranges::copy_backward`, `ranges::copy_backward_result`, `ranges::copy_if`, `ranges::copy_if_result`, `ranges::copy_n`, `ranges::copy_n_result`, `ranges::copy_result`, `ranges::count`, `ranges::count_if`, `ranges::ends_with`, `ranges::equal`, `ranges::equal_range`, `ranges::fill`, `ranges::fill_n`, `ranges::find`, `ranges::find_end`, `ranges::find_first_of`, `ranges::find_if`, `ranges::find_if_not`, `ranges::find_last`, `ranges::find_last_if`, `ranges::find_last_if_not`, `ranges::fold_left`, `ranges::fold_left_first`, `ranges::fold_left_first_with_iter`, `ranges::fold_left_first_with_iter_result`, `ranges::fold_left_with_iter`, `ranges::fold_left_with_iter_result`, `ranges::fold_right`, `ranges::fold_right_last`, `ranges::for_each`, `ranges::for_each_n`, `ranges::for_each_n_result`, `ranges::for_each_result`, `ranges::generate`, `ranges::generate_n`, `ranges::in_found_result`, `ranges::in_fun_result`, `ranges::in_in_out_result`, `ranges::in_in_result`, `ranges::in_out_out_result`, `ranges::in_out_result`, `ranges::in_value_result`, `ranges::includes`, `ranges::inplace_merge`, `ranges::is_heap`, `ranges::is_heap_until`, `ranges::is_partitioned`, `ranges::is_permutation`, `ranges::is_sorted`, `ranges::is_sorted_until`, `ranges::lexicographical_compare`, `ranges::lower_bound`, `ranges::make_heap`, `ranges::max`, `ranges::max_element`, `ranges::merge`, `ranges::merge_result`, `ranges::min`, `ranges::min_element`, `ranges::min_max_result`, `ranges::minmax`, `ranges::minmax_element`, `ranges::minmax_element_result`, `ranges::minmax_result`, `ranges::mismatch`, `ranges::mismatch_result`, `ranges::move`, `ranges::move_backward`, `ranges::move_backward_result`, `ranges::move_result`, `ranges::next_permutation`, `ranges::next_permutation_result`, `ranges::none_of`, `ranges::nth_element`, `ranges::out_value_result`, `ranges::partial_sort`, `ranges::partial_sort_copy`, `ranges::partial_sort_copy_result`, `ranges::partition`, `ranges::partition_copy`, `ranges::partition_copy_result`, `ranges::partition_point`, `ranges::pop_heap`, `ranges::prev_permutation`, `ranges::prev_permutation_result`, `ranges::push_heap`, `ranges::remove`, `ranges::remove_copy`, `ranges::remove_copy_if`, `ranges::remove_copy_if_result`, `ranges::remove_copy_result`, `ranges::remove_if`, `ranges::replace`, `ranges::replace_copy`, `ranges::replace_copy_if`, `ranges::replace_copy_if_result`, `ranges::replace_copy_result`, `ranges::replace_if`, `ranges::reverse`, `ranges::reverse_copy`, `ranges::reverse_copy_result`, `ranges::rotate`, `ranges::rotate_copy`, `ranges::rotate_copy_result`, `ranges::sample`, `ranges::search`, `ranges::search_n`, `ranges::set_difference`, `ranges::set_difference_result`, `ranges::set_intersection`, `ranges::set_intersection_result`, `ranges::set_symmetric_difference`, `ranges::set_symmetric_difference_result`, `ranges::set_union`, `ranges::set_union_result`, `ranges::shift_left`, `ranges::shift_right`, `ranges::shuffle`, `ranges::sort`, `ranges::sort_heap`, `ranges::stable_partition`, `ranges::stable_sort`, `ranges::starts_with`, `ranges::swap_ranges`, `ranges::swap_ranges_result`, `ranges::transform`, `ranges::unary_transform_result`, `ranges::unique`, `ranges::unique_copy`, `ranges::unique_copy_result`, `ranges::upper_bound` |
| `<any>` | 5 of 5 |  |  |  |  |
| `<array>` | 5 of 5 | 1 of 1 |  |  |  |
| `<atomic>` | 85 of 85 | 12 of 12 |  |  |  |
| `<bit>` |  | 13 of 13 | 1 of 1 |  |  |
| `<bitset>` | 2 of 2 |  |  |  |  |
| `<cctype>` | 14 of 14 |  |  |  |  |
| `<charconv>` | 5 of 5 |  |  |  |  |
| `<cmath>` | 189 of 189 | 1 of 1 |  |  |  |
| `<compare>` |  | 16 of 16 |  |  |  |
| `<concepts>` |  | 31 of 31 |  |  |  |
| `<cstddef>` | 6 of 6 |  |  |  |  |
| `<cstdint>` | 28 of 28 |  |  |  |  |
| `<cstring>` | 23 of 23 |  |  |  |  |
| `<exception>` | 3 of 15 |  |  |  | `current_exception`, `exception_ptr`, `get_terminate`, `make_exception_ptr`, `nested_exception`, `rethrow_exception`, `rethrow_if_nested`, `set_terminate`, `swap`, `terminate_handler`, `throw_with_nested`, `uncaught_exceptions` |
| `<expected>` |  |  | 5 of 5 |  |  |
| `<functional>` | 44 of 47 | 9 of 10 | 2 of 2 |  | `boyer_moore_horspool_searcher`, `boyer_moore_searcher`, `compare_three_way`, `default_searcher` |
| `<initializer_list>` | 1 of 3 |  |  |  | `begin`, `end` |
| `<iterator>` | 32 of 36 | 51 of 51 |  |  | `istream_iterator`, `istreambuf_iterator`, `ostream_iterator`, `ostreambuf_iterator` |
| `<limits>` | 3 of 3 |  |  |  |  |
| `<list>` | 2 of 3 | 2 of 2 |  |  | `pmr::list` |
| `<map>` | 3 of 5 | 1 of 1 |  |  | `pmr::map`, `pmr::multimap` |
| `<memory>` | 39 of 50 | 9 of 27 | 5 of 5 | 1 of 1 | `atomic_compare_exchange_strong`, `atomic_compare_exchange_strong_explicit`, `atomic_compare_exchange_weak`, `atomic_compare_exchange_weak_explicit`, `atomic_exchange`, `atomic_exchange_explicit`, `atomic_is_lock_free`, `atomic_load`, `atomic_load_explicit`, `atomic_store`, `atomic_store_explicit`, `ranges::construct_at`, `ranges::destroy`, `ranges::destroy_at`, `ranges::destroy_n`, `ranges::uninitialized_copy`, `ranges::uninitialized_copy_n`, `ranges::uninitialized_copy_n_result`, `ranges::uninitialized_copy_result`, `ranges::uninitialized_default_construct`, `ranges::uninitialized_default_construct_n`, `ranges::uninitialized_fill`, `ranges::uninitialized_fill_n`, `ranges::uninitialized_move`, `ranges::uninitialized_move_n`, `ranges::uninitialized_move_n_result`, `ranges::uninitialized_move_result`, `ranges::uninitialized_value_construct`, `ranges::uninitialized_value_construct_n` |
| `<new>` | 11 of 11 | 2 of 2 |  |  |  |
| `<numbers>` |  | 26 of 26 |  |  |  |
| `<numeric>` | 13 of 13 | 1 of 1 | 0 of 2 | 5 of 5 | `ranges::iota`, `ranges::iota_result` |
| `<optional>` | 7 of 7 |  |  |  |  |
| `<ranges>` | 2 of 2 | 30 of 74 | 0 of 27 | 0 of 3 | `from_range`, `from_range_t`, `ranges::adjacent_transform_view`, `ranges::adjacent_view`, `ranges::as_rvalue_view`, `ranges::basic_istream_view`, `ranges::borrowed_iterator_t`, `ranges::chunk_by_view`, `ranges::common_view`, `ranges::concat_view`, `ranges::drop_view`, `ranges::drop_while_view`, `ranges::elements_of`, `ranges::elements_view`, `ranges::empty_view`, `ranges::enumerate_view`, `ranges::filter_view`, `ranges::iota_view`, `ranges::istream_view`, `ranges::join_view`, `ranges::join_with_view`, `ranges::keys_view`, `ranges::lazy_split_view`, `ranges::owning_view`, `ranges::range_adaptor_closure`, `ranges::ref_view`, `ranges::repeat_view`, `ranges::reverse_view`, `ranges::single_view`, `ranges::split_view`, `ranges::stride_view`, `ranges::take_view`, `ranges::take_while_view`, `ranges::to`, `ranges::transform_view`, `ranges::values_view`, `ranges::views::adjacent`, `ranges::views::adjacent_transform`, `ranges::views::all`, `ranges::views::all_t`, `ranges::views::as_rvalue`, `ranges::views::chunk_by`, `ranges::views::common`, `ranges::views::concat`, `ranges::views::counted`, `ranges::views::drop`, `ranges::views::drop_while`, `ranges::views::elements`, `ranges::views::empty`, `ranges::views::enumerate`, `ranges::views::filter`, `ranges::views::indices`, `ranges::views::iota`, `ranges::views::istream`, `ranges::views::join`, `ranges::views::join_with`, `ranges::views::keys`, `ranges::views::lazy_split`, `ranges::views::pairwise`, `ranges::views::pairwise_transform`, `ranges::views::repeat`, `ranges::views::reverse`, `ranges::views::single`, `ranges::views::split`, `ranges::views::stride`, `ranges::views::take`, `ranges::views::take_while`, `ranges::views::transform`, `ranges::views::values`, `ranges::views::zip`, `ranges::views::zip_transform`, `ranges::wistream_view`, `ranges::zip_transform_view`, `ranges::zip_view` |
| `<ratio>` | 33 of 33 |  |  |  |  |
| `<set>` | 3 of 5 | 1 of 1 |  |  | `pmr::multiset`, `pmr::set` |
| `<source_location>` |  | 1 of 1 |  |  |  |
| `<span>` |  | 4 of 6 |  |  | `ranges::enable_borrowed_range`, `ranges::enable_view` |
| `<stdexcept>` | 9 of 9 |  |  |  |  |
| `<string>` | 17 of 24 | 3 of 4 |  |  | `getline`, `pmr::basic_string`, `pmr::string`, `pmr::u16string`, `pmr::u32string`, `pmr::u8string`, `pmr::wstring`, `stold` |
| `<string_view>` | 6 of 6 | 1 of 3 |  |  | `ranges::enable_borrowed_range`, `ranges::enable_view` |
| `<tuple>` | 15 of 16 | 0 of 1 |  |  | `basic_common_reference`, `common_type` |
| `<type_traits>` | 205 of 205 | 18 of 18 | 8 of 8 | 2 of 3 | `is_within_lifetime` |
| `<typeindex>` | 2 of 2 |  |  |  |  |
| `<unordered_map>` | 3 of 5 | 1 of 1 |  |  | `pmr::unordered_map`, `pmr::unordered_multimap` |
| `<unordered_set>` | 3 of 5 | 1 of 1 |  |  | `pmr::unordered_multiset`, `pmr::unordered_set` |
| `<utility>` | 25 of 26 | 7 of 8 | 3 of 3 | 0 of 2 | `basic_common_reference`, `common_type`, `constant_wrapper`, `cw` |
| `<variant>` | 14 of 14 |  |  |  |  |
| `<vector>` | 2 of 4 | 2 of 2 | 0 of 1 |  | `formatter`, `hash`, `pmr::vector` |

Not begun yet: `<barrier>`, `<cfenv>`, `<cinttypes>`, `<complex>`, `<condition_variable>`, `<coroutine>`, `<cstdio>`, `<cstdlib>`, `<ctime>`, `<cuchar>`, `<cwchar>`, `<cwctype>`, `<deque>`, `<filesystem>`, `<flat_map>`, `<flat_set>`, `<format>`, `<forward_list>`, `<fstream>`, `<future>`, `<iomanip>`, `<ios>`, `<iosfwd>`, `<iostream>`, `<istream>`, `<latch>`, `<mdspan>`, `<memory_resource>`, `<mutex>`, `<ostream>`, `<print>`, `<queue>`, `<random>`, `<ranges>`, `<regex>`, `<scoped_allocator>`, `<semaphore>`, `<shared_mutex>`, `<sstream>`, `<stack>`, `<stop_token>`, `<streambuf>`, `<system_error>`, `<text_encoding>`, `<thread>`, `<typeinfo>`, `<unordered_map>`, `<unordered_set>`, `<valarray>`.
