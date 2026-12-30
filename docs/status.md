# Status

Which names of the standard library Headstart has, counted by the C++ that brought them. A name
counts for `<optional>` when `headstart/optional.hpp` has it. `tools/status.py` writes this page
from the code.

| header | C++17 | C++20 | C++23 | C++26 | missing |
|---|---|---|---|---|---|
| `<algorithm>` | 30 of 86 | 1 of 125 | 0 of 19 |  | `adjacent_find`, `all_of`, `any_of`, `copy_if`, `count`, `count_if`, `find_end`, `find_first_of`, `for_each`, `for_each_n`, `generate`, `generate_n`, `includes`, `inplace_merge`, `is_partitioned`, `is_permutation`, `is_sorted`, `is_sorted_until`, `iter_swap`, `max_element`, `merge`, `min_element`, `minmax_element`, `next_permutation`, `none_of`, `nth_element`, `partial_sort`, `partial_sort_copy`, `partition`, `partition_copy`, `partition_point`, `prev_permutation`, `ranges::adjacent_find`, `ranges::all_of`, `ranges::any_of`, `ranges::binary_search`, `ranges::binary_transform_result`, `ranges::clamp`, `ranges::contains`, `ranges::contains_subrange`, `ranges::copy`, `ranges::copy_backward`, `ranges::copy_backward_result`, `ranges::copy_if`, `ranges::copy_if_result`, `ranges::copy_n`, `ranges::copy_n_result`, `ranges::copy_result`, `ranges::count`, `ranges::count_if`, `ranges::ends_with`, `ranges::equal`, `ranges::equal_range`, `ranges::fill`, `ranges::fill_n`, `ranges::find`, `ranges::find_end`, `ranges::find_first_of`, `ranges::find_if`, `ranges::find_if_not`, `ranges::find_last`, `ranges::find_last_if`, `ranges::find_last_if_not`, `ranges::fold_left`, `ranges::fold_left_first`, `ranges::fold_left_first_with_iter`, `ranges::fold_left_first_with_iter_result`, `ranges::fold_left_with_iter`, `ranges::fold_left_with_iter_result`, `ranges::fold_right`, `ranges::fold_right_last`, `ranges::for_each`, `ranges::for_each_n`, `ranges::for_each_n_result`, `ranges::for_each_result`, `ranges::generate`, `ranges::generate_n`, `ranges::in_found_result`, `ranges::in_fun_result`, `ranges::in_in_out_result`, `ranges::in_in_result`, `ranges::in_out_out_result`, `ranges::in_out_result`, `ranges::in_value_result`, `ranges::includes`, `ranges::inplace_merge`, `ranges::is_heap`, `ranges::is_heap_until`, `ranges::is_partitioned`, `ranges::is_permutation`, `ranges::is_sorted`, `ranges::is_sorted_until`, `ranges::lexicographical_compare`, `ranges::lower_bound`, `ranges::make_heap`, `ranges::max`, `ranges::max_element`, `ranges::merge`, `ranges::merge_result`, `ranges::min`, `ranges::min_element`, `ranges::min_max_result`, `ranges::minmax`, `ranges::minmax_element`, `ranges::minmax_element_result`, `ranges::minmax_result`, `ranges::mismatch`, `ranges::mismatch_result`, `ranges::move`, `ranges::move_backward`, `ranges::move_backward_result`, `ranges::move_result`, `ranges::next_permutation`, `ranges::next_permutation_result`, `ranges::none_of`, `ranges::nth_element`, `ranges::out_value_result`, `ranges::partial_sort`, `ranges::partial_sort_copy`, `ranges::partial_sort_copy_result`, `ranges::partition`, `ranges::partition_copy`, `ranges::partition_copy_result`, `ranges::partition_point`, `ranges::pop_heap`, `ranges::prev_permutation`, `ranges::prev_permutation_result`, `ranges::push_heap`, `ranges::remove`, `ranges::remove_copy`, `ranges::remove_copy_if`, `ranges::remove_copy_if_result`, `ranges::remove_copy_result`, `ranges::remove_if`, `ranges::replace`, `ranges::replace_copy`, `ranges::replace_copy_if`, `ranges::replace_copy_if_result`, `ranges::replace_copy_result`, `ranges::replace_if`, `ranges::reverse`, `ranges::reverse_copy`, `ranges::reverse_copy_result`, `ranges::rotate`, `ranges::rotate_copy`, `ranges::rotate_copy_result`, `ranges::sample`, `ranges::search`, `ranges::search_n`, `ranges::set_difference`, `ranges::set_difference_result`, `ranges::set_intersection`, `ranges::set_intersection_result`, `ranges::set_symmetric_difference`, `ranges::set_symmetric_difference_result`, `ranges::set_union`, `ranges::set_union_result`, `ranges::shift_left`, `ranges::shift_right`, `ranges::shuffle`, `ranges::sort`, `ranges::sort_heap`, `ranges::stable_partition`, `ranges::stable_sort`, `ranges::starts_with`, `ranges::swap_ranges`, `ranges::swap_ranges_result`, `ranges::transform`, `ranges::unary_transform_result`, `ranges::unique`, `ranges::unique_copy`, `ranges::unique_copy_result`, `ranges::upper_bound`, `remove_copy`, `remove_copy_if`, `replace`, `replace_copy`, `replace_copy_if`, `replace_if`, `reverse_copy`, `rotate_copy`, `sample`, `search`, `search_n`, `set_difference`, `set_intersection`, `set_symmetric_difference`, `set_union`, `shift_left`, `shift_right`, `shuffle`, `sort`, `sort_heap`, `stable_partition`, `stable_sort`, `swap_ranges`, `transform`, `unique`, `unique_copy` |
| `<any>` | 5 of 5 |  |  |  |  |
| `<array>` | 5 of 5 | 1 of 1 |  |  |  |
| `<bit>` |  | 13 of 13 | 1 of 1 |  |  |
| `<bitset>` | 2 of 2 |  |  |  |  |
| `<cctype>` | 14 of 14 |  |  |  |  |
| `<charconv>` | 5 of 5 |  |  |  |  |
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
| `<memory>` | 38 of 50 | 6 of 27 | 1 of 5 | 1 of 1 | `atomic_compare_exchange_strong`, `atomic_compare_exchange_strong_explicit`, `atomic_compare_exchange_weak`, `atomic_compare_exchange_weak_explicit`, `atomic_exchange`, `atomic_exchange_explicit`, `atomic_is_lock_free`, `atomic_load`, `atomic_load_explicit`, `atomic_store`, `atomic_store_explicit`, `inout_ptr`, `inout_ptr_t`, `make_obj_using_allocator`, `out_ptr`, `out_ptr_t`, `ranges::construct_at`, `ranges::destroy`, `ranges::destroy_at`, `ranges::destroy_n`, `ranges::uninitialized_copy`, `ranges::uninitialized_copy_n`, `ranges::uninitialized_copy_n_result`, `ranges::uninitialized_copy_result`, `ranges::uninitialized_default_construct`, `ranges::uninitialized_default_construct_n`, `ranges::uninitialized_fill`, `ranges::uninitialized_fill_n`, `ranges::uninitialized_move`, `ranges::uninitialized_move_n`, `ranges::uninitialized_move_n_result`, `ranges::uninitialized_move_result`, `ranges::uninitialized_value_construct`, `ranges::uninitialized_value_construct_n`, `uninitialized_construct_using_allocator`, `uninitialized_move_n`, `uses_allocator_construction_args` |
| `<new>` | 11 of 11 | 2 of 2 |  |  |  |
| `<optional>` | 7 of 7 |  |  |  |  |
| `<set>` | 3 of 5 | 1 of 1 |  |  | `pmr::multiset`, `pmr::set` |
| `<source_location>` |  | 1 of 1 |  |  |  |
| `<span>` |  | 4 of 6 |  |  | `ranges::enable_borrowed_range`, `ranges::enable_view` |
| `<stdexcept>` | 9 of 9 |  |  |  |  |
| `<string>` | 8 of 24 | 3 of 4 |  |  | `getline`, `pmr::basic_string`, `pmr::string`, `pmr::u16string`, `pmr::u32string`, `pmr::u8string`, `pmr::wstring`, `stod`, `stof`, `stoi`, `stol`, `stold`, `stoll`, `stoul`, `stoull`, `to_string`, `to_wstring` |
| `<string_view>` | 6 of 6 | 1 of 3 |  |  | `ranges::enable_borrowed_range`, `ranges::enable_view` |
| `<tuple>` | 15 of 16 | 0 of 1 |  |  | `basic_common_reference`, `common_type` |
| `<type_traits>` | 205 of 205 | 18 of 18 | 8 of 8 | 2 of 3 | `is_within_lifetime` |
| `<typeindex>` | 2 of 2 |  |  |  |  |
| `<utility>` | 25 of 26 | 7 of 8 | 3 of 3 | 0 of 2 | `basic_common_reference`, `common_type`, `constant_wrapper`, `cw` |
| `<variant>` | 14 of 14 |  |  |  |  |
| `<vector>` | 2 of 4 | 2 of 2 | 0 of 1 |  | `formatter`, `hash`, `pmr::vector` |

Not begun yet: `<atomic>`, `<barrier>`, `<cfenv>`, `<cinttypes>`, `<cmath>`, `<complex>`, `<condition_variable>`, `<coroutine>`, `<cstdio>`, `<cstdlib>`, `<ctime>`, `<cuchar>`, `<cwchar>`, `<cwctype>`, `<deque>`, `<filesystem>`, `<flat_map>`, `<flat_set>`, `<format>`, `<forward_list>`, `<fstream>`, `<future>`, `<iomanip>`, `<ios>`, `<iosfwd>`, `<iostream>`, `<istream>`, `<latch>`, `<map>`, `<mdspan>`, `<memory_resource>`, `<mutex>`, `<numbers>`, `<numeric>`, `<ostream>`, `<print>`, `<queue>`, `<random>`, `<ranges>`, `<ratio>`, `<regex>`, `<scoped_allocator>`, `<semaphore>`, `<set>`, `<shared_mutex>`, `<sstream>`, `<stack>`, `<stop_token>`, `<streambuf>`, `<system_error>`, `<text_encoding>`, `<thread>`, `<typeinfo>`, `<unordered_map>`, `<unordered_set>`, `<valarray>`.
