# Status

Which names of the standard library Headstart has, counted by the C++ that brought them. A name
counts for `<optional>` when `headstart/optional.hpp` has it. `tools/status.py` writes this page
from the code.

| header | C++17 | C++20 | C++23 | C++26 | missing |
|---|---|---|---|---|---|
| `<algorithm>` | 86 of 86 | 95 of 125 | 14 of 19 |  | `ranges::binary_search`, `ranges::equal_range`, `ranges::find_end`, `ranges::find_last`, `ranges::find_last_if`, `ranges::find_last_if_not`, `ranges::inplace_merge`, `ranges::lower_bound`, `ranges::make_heap`, `ranges::next_permutation`, `ranges::next_permutation_result`, `ranges::nth_element`, `ranges::partial_sort`, `ranges::partial_sort_copy`, `ranges::partial_sort_copy_result`, `ranges::partition`, `ranges::pop_heap`, `ranges::prev_permutation`, `ranges::prev_permutation_result`, `ranges::push_heap`, `ranges::remove`, `ranges::remove_if`, `ranges::reverse`, `ranges::rotate`, `ranges::search`, `ranges::search_n`, `ranges::shift_left`, `ranges::shift_right`, `ranges::shuffle`, `ranges::sort`, `ranges::sort_heap`, `ranges::stable_partition`, `ranges::stable_sort`, `ranges::unique`, `ranges::upper_bound` |
| `<any>` | 5 of 5 |  |  |  |  |
| `<array>` | 5 of 5 | 1 of 1 |  |  |  |
| `<atomic>` | 85 of 85 | 12 of 12 |  |  |  |
| `<barrier>` |  | 1 of 1 |  |  |  |
| `<bit>` |  | 13 of 13 | 1 of 1 |  |  |
| `<bitset>` | 2 of 2 |  |  |  |  |
| `<cctype>` | 14 of 14 |  |  |  |  |
| `<charconv>` | 5 of 5 |  |  |  |  |
| `<cmath>` | 189 of 189 | 1 of 1 |  |  |  |
| `<compare>` |  | 16 of 16 |  |  |  |
| `<concepts>` |  | 31 of 31 |  |  |  |
| `<condition_variable>` | 3 of 4 |  |  |  | `notify_all_at_thread_exit` |
| `<cstddef>` | 6 of 6 |  |  |  |  |
| `<cstdint>` | 28 of 28 |  |  |  |  |
| `<cstdio>` | 2 of 48 |  |  |  | `FILE`, `clearerr`, `fclose`, `feof`, `ferror`, `fflush`, `fgetc`, `fgetpos`, `fgets`, `fopen`, `fpos_t`, `fprintf`, `fputc`, `fputs`, `fread`, `freopen`, `fscanf`, `fseek`, `fsetpos`, `ftell`, `fwrite`, `getc`, `getchar`, `perror`, `printf`, `putc`, `putchar`, `remove`, `rename`, `rewind`, `scanf`, `setbuf`, `setvbuf`, `snprintf`, `sprintf`, `sscanf`, `tmpfile`, `tmpnam`, `ungetc`, `vfprintf`, `vfscanf`, `vprintf`, `vscanf`, `vsnprintf`, `vsprintf`, `vsscanf` |
| `<cstring>` | 23 of 23 |  |  |  |  |
| `<exception>` | 14 of 15 |  |  |  | `swap` |
| `<expected>` |  |  | 5 of 5 |  |  |
| `<functional>` | 44 of 47 | 9 of 10 | 2 of 2 |  | `boyer_moore_horspool_searcher`, `boyer_moore_searcher`, `compare_three_way`, `default_searcher` |
| `<initializer_list>` | 1 of 3 |  |  |  | `begin`, `end` |
| `<iterator>` | 32 of 36 | 51 of 51 |  |  | `istream_iterator`, `istreambuf_iterator`, `ostream_iterator`, `ostreambuf_iterator` |
| `<latch>` |  | 1 of 1 |  |  |  |
| `<limits>` | 3 of 3 |  |  |  |  |
| `<list>` | 2 of 3 | 2 of 2 |  |  | `pmr::list` |
| `<map>` | 3 of 5 | 1 of 1 |  |  | `pmr::map`, `pmr::multimap` |
| `<memory>` | 39 of 50 | 9 of 27 | 5 of 5 | 1 of 1 | `atomic_compare_exchange_strong`, `atomic_compare_exchange_strong_explicit`, `atomic_compare_exchange_weak`, `atomic_compare_exchange_weak_explicit`, `atomic_exchange`, `atomic_exchange_explicit`, `atomic_is_lock_free`, `atomic_load`, `atomic_load_explicit`, `atomic_store`, `atomic_store_explicit`, `ranges::construct_at`, `ranges::destroy`, `ranges::destroy_at`, `ranges::destroy_n`, `ranges::uninitialized_copy`, `ranges::uninitialized_copy_n`, `ranges::uninitialized_copy_n_result`, `ranges::uninitialized_copy_result`, `ranges::uninitialized_default_construct`, `ranges::uninitialized_default_construct_n`, `ranges::uninitialized_fill`, `ranges::uninitialized_fill_n`, `ranges::uninitialized_move`, `ranges::uninitialized_move_n`, `ranges::uninitialized_move_n_result`, `ranges::uninitialized_move_result`, `ranges::uninitialized_value_construct`, `ranges::uninitialized_value_construct_n` |
| `<mutex>` | 18 of 18 |  |  |  |  |
| `<new>` | 11 of 11 | 2 of 2 |  |  |  |
| `<numbers>` |  | 26 of 26 |  |  |  |
| `<numeric>` | 13 of 13 | 1 of 1 | 0 of 2 | 5 of 5 | `ranges::iota`, `ranges::iota_result` |
| `<optional>` | 7 of 7 |  |  |  |  |
| `<semaphore>` |  | 2 of 2 |  |  |  |
| `<shared_mutex>` | 4 of 4 |  |  |  |  |
| `<ranges>` | 2 of 2 | 31 of 74 | 0 of 27 | 0 of 3 | `from_range`, `from_range_t`, `ranges::adjacent_transform_view`, `ranges::adjacent_view`, `ranges::as_rvalue_view`, `ranges::basic_istream_view`, `ranges::chunk_by_view`, `ranges::common_view`, `ranges::concat_view`, `ranges::drop_view`, `ranges::drop_while_view`, `ranges::elements_of`, `ranges::elements_view`, `ranges::empty_view`, `ranges::enumerate_view`, `ranges::filter_view`, `ranges::iota_view`, `ranges::istream_view`, `ranges::join_view`, `ranges::join_with_view`, `ranges::keys_view`, `ranges::lazy_split_view`, `ranges::owning_view`, `ranges::range_adaptor_closure`, `ranges::ref_view`, `ranges::repeat_view`, `ranges::reverse_view`, `ranges::single_view`, `ranges::split_view`, `ranges::stride_view`, `ranges::take_view`, `ranges::take_while_view`, `ranges::to`, `ranges::transform_view`, `ranges::values_view`, `ranges::views::adjacent`, `ranges::views::adjacent_transform`, `ranges::views::all`, `ranges::views::all_t`, `ranges::views::as_rvalue`, `ranges::views::chunk_by`, `ranges::views::common`, `ranges::views::concat`, `ranges::views::counted`, `ranges::views::drop`, `ranges::views::drop_while`, `ranges::views::elements`, `ranges::views::empty`, `ranges::views::enumerate`, `ranges::views::filter`, `ranges::views::indices`, `ranges::views::iota`, `ranges::views::istream`, `ranges::views::join`, `ranges::views::join_with`, `ranges::views::keys`, `ranges::views::lazy_split`, `ranges::views::pairwise`, `ranges::views::pairwise_transform`, `ranges::views::repeat`, `ranges::views::reverse`, `ranges::views::single`, `ranges::views::split`, `ranges::views::stride`, `ranges::views::take`, `ranges::views::take_while`, `ranges::views::transform`, `ranges::views::values`, `ranges::views::zip`, `ranges::views::zip_transform`, `ranges::wistream_view`, `ranges::zip_transform_view`, `ranges::zip_view` |
| `<ratio>` | 33 of 33 |  |  |  |  |
| `<set>` | 3 of 5 | 1 of 1 |  |  | `pmr::multiset`, `pmr::set` |
| `<source_location>` |  | 1 of 1 |  |  |  |
| `<span>` |  | 4 of 6 |  |  | `ranges::enable_borrowed_range`, `ranges::enable_view` |
| `<stdexcept>` | 9 of 9 |  |  |  |  |
| `<string>` | 17 of 24 | 3 of 4 |  |  | `getline`, `pmr::basic_string`, `pmr::string`, `pmr::u16string`, `pmr::u32string`, `pmr::u8string`, `pmr::wstring`, `stold` |
| `<string_view>` | 6 of 6 | 1 of 3 |  |  | `ranges::enable_borrowed_range`, `ranges::enable_view` |
| `<system_error>` | 14 of 14 |  |  |  |  |
| `<tuple>` | 15 of 16 | 0 of 1 |  |  | `basic_common_reference`, `common_type` |
| `<type_traits>` | 205 of 205 | 18 of 18 | 8 of 8 | 2 of 3 | `is_within_lifetime` |
| `<typeindex>` | 2 of 2 |  |  |  |  |
| `<unordered_map>` | 3 of 5 | 1 of 1 |  |  | `pmr::unordered_map`, `pmr::unordered_multimap` |
| `<unordered_set>` | 3 of 5 | 1 of 1 |  |  | `pmr::unordered_multiset`, `pmr::unordered_set` |
| `<utility>` | 25 of 26 | 7 of 8 | 3 of 3 | 0 of 2 | `basic_common_reference`, `common_type`, `constant_wrapper`, `cw` |
| `<variant>` | 14 of 14 |  |  |  |  |
| `<vector>` | 2 of 4 | 2 of 2 | 0 of 1 |  | `formatter`, `hash`, `pmr::vector` |

Not begun yet: `<barrier>`, `<cfenv>`, `<cinttypes>`, `<complex>`, `<condition_variable>`, `<coroutine>`, `<cstdio>`, `<cstdlib>`, `<ctime>`, `<cuchar>`, `<cwchar>`, `<cwctype>`, `<deque>`, `<filesystem>`, `<flat_map>`, `<flat_set>`, `<format>`, `<forward_list>`, `<fstream>`, `<future>`, `<iomanip>`, `<ios>`, `<iosfwd>`, `<iostream>`, `<istream>`, `<latch>`, `<mdspan>`, `<memory_resource>`, `<mutex>`, `<ostream>`, `<print>`, `<queue>`, `<random>`, `<regex>`, `<scoped_allocator>`, `<semaphore>`, `<shared_mutex>`, `<sstream>`, `<stack>`, `<stop_token>`, `<streambuf>`, `<system_error>`, `<text_encoding>`, `<thread>`, `<typeinfo>`, `<valarray>`.
