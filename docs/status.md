# Status

Which names of the standard library Headstart has, counted by the C++ that brought them. A name
counts for `<optional>` when `headstart/optional.hpp` has it. `tools/status.py` writes this page
from the code.

| header | C++17 | C++20 | C++23 | C++26 | missing |
|---|---|---|---|---|---|
| `<bit>` |  | 13 of 13 | 1 of 1 |  |  |
| `<compare>` |  | 16 of 16 |  |  |  |
| `<concepts>` |  | 31 of 31 |  |  |  |
| `<cstddef>` | 6 of 6 |  |  |  |  |
| `<cstdint>` | 28 of 28 |  |  |  |  |
| `<exception>` | 3 of 15 |  |  |  | `current_exception`, `exception_ptr`, `get_terminate`, `make_exception_ptr`, `nested_exception`, `rethrow_exception`, `rethrow_if_nested`, `set_terminate`, `swap`, `terminate_handler`, `throw_with_nested`, `uncaught_exceptions` |
| `<expected>` |  |  | 5 of 5 |  |  |
| `<functional>` | 44 of 47 | 9 of 10 | 2 of 2 |  | `boyer_moore_horspool_searcher`, `boyer_moore_searcher`, `compare_three_way`, `default_searcher` |
| `<initializer_list>` | 1 of 3 |  |  |  | `begin`, `end` |
| `<iterator>` | 23 of 36 | 2 of 51 |  |  | `back_insert_iterator`, `back_inserter`, `bidirectional_iterator`, `common_iterator`, `contiguous_iterator`, `counted_iterator`, `default_sentinel`, `default_sentinel_t`, `disable_sized_sentinel_for`, `forward_iterator`, `front_insert_iterator`, `front_inserter`, `incrementable`, `incrementable_traits`, `indirect_binary_predicate`, `indirect_equivalence_relation`, `indirect_result_t`, `indirect_strict_weak_order`, `indirect_unary_predicate`, `indirectly_comparable`, `indirectly_copyable`, `indirectly_copyable_storable`, `indirectly_movable`, `indirectly_movable_storable`, `indirectly_readable`, `indirectly_readable_traits`, `indirectly_regular_unary_invocable`, `indirectly_swappable`, `indirectly_unary_invocable`, `indirectly_writable`, `input_iterator`, `input_or_output_iterator`, `insert_iterator`, `inserter`, `istream_iterator`, `istreambuf_iterator`, `iter_common_reference_t`, `iter_difference_t`, `iter_reference_t`, `iter_rvalue_reference_t`, `iter_value_t`, `iterator`, `make_move_iterator`, `mergeable`, `move_iterator`, `move_sentinel`, `ostream_iterator`, `ostreambuf_iterator`, `output_iterator`, `permutable`, `projected`, `random_access_iterator`, `ranges::advance`, `ranges::distance`, `ranges::next`, `ranges::prev`, `sentinel_for`, `sized_sentinel_for`, `sortable`, `unreachable_sentinel`, `unreachable_sentinel_t`, `weakly_incrementable` |
| `<limits>` | 3 of 3 |  |  |  |  |
| `<new>` | 11 of 11 | 2 of 2 |  |  |  |
| `<optional>` | 7 of 7 |  |  |  |  |
| `<source_location>` |  | 1 of 1 |  |  |  |
| `<stdexcept>` | 9 of 9 |  |  |  |  |
| `<tuple>` | 15 of 16 | 0 of 1 |  |  | `basic_common_reference`, `common_type` |
| `<type_traits>` | 205 of 205 | 18 of 18 | 8 of 8 | 2 of 3 | `is_within_lifetime` |
| `<utility>` | 25 of 26 | 7 of 8 | 3 of 3 | 0 of 2 | `basic_common_reference`, `common_type`, `constant_wrapper`, `cw` |

Not begun yet: `<algorithm>`, `<any>`, `<array>`, `<atomic>`, `<barrier>`, `<bitset>`, `<cctype>`, `<cfenv>`, `<charconv>`, `<cinttypes>`, `<cmath>`, `<complex>`, `<condition_variable>`, `<coroutine>`, `<cstdio>`, `<cstdlib>`, `<cstring>`, `<ctime>`, `<cuchar>`, `<cwchar>`, `<cwctype>`, `<deque>`, `<filesystem>`, `<flat_map>`, `<flat_set>`, `<format>`, `<forward_list>`, `<fstream>`, `<future>`, `<iomanip>`, `<ios>`, `<iosfwd>`, `<iostream>`, `<istream>`, `<latch>`, `<list>`, `<map>`, `<mdspan>`, `<memory>`, `<memory_resource>`, `<mutex>`, `<numbers>`, `<numeric>`, `<ostream>`, `<print>`, `<queue>`, `<random>`, `<ranges>`, `<ratio>`, `<regex>`, `<scoped_allocator>`, `<semaphore>`, `<set>`, `<shared_mutex>`, `<span>`, `<sstream>`, `<stack>`, `<stop_token>`, `<streambuf>`, `<string>`, `<string_view>`, `<system_error>`, `<text_encoding>`, `<thread>`, `<typeindex>`, `<typeinfo>`, `<unordered_map>`, `<unordered_set>`, `<valarray>`, `<variant>`, `<vector>`.
