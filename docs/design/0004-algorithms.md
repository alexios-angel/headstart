# 4. Algorithms

## The problem

`<algorithm>` has 230 names, and most of them exist twice: `sort` takes two iterators, and
`ranges::sort` a range, a comparison and a projection. Written out one by one, they make the largest
header of std. Clang reads 736 million instructions for it, before a program has sorted anything.

The loops themselves have four masters. They have to give std's answer in every rare case, be quick
for ten elements and for a million, work in a constant, where every step costs the same and memory is
no block of bytes, and stay readable.

## One loop for both names

The loop is in the classic function, for example in `detail/sort.hpp`. The function object for ranges
checks its arguments and calls the same loop. What a range can have in addition becomes something
that the loop knows already:

| A range may have | The loop gets |
|---|---|
| a projection, and a member instead of a function | one test that asks the projection first |
| an end of another type | an iterator, if one step leads there. A loop that only goes forward takes any end |
| an iterator with its own `iter_move` or `iter_swap` | `places`, an iterator whose elements do that when they are assigned or exchanged |
| `ranges::less` for numbers | the comparison that the loop knows from the classic function, so the quick way is open, too |

So `ranges::sort` of an array is the same code as `sort`, and a mistake is mended once. The classic
functions never include a concept, since those are what makes reading slow: in C++17, and for a header
that only needs `copy`, nobody pays for them.

## Where to find what

| File | What is in it |
|---|---|
| `contiguous.hpp` | which iterators point into one block of memory, and what may be done with its bytes |
| `blocks.hpp` | copying, filling, comparing and searching bytes. No algorithm calls `memcpy` itself |
| `rows.hpp` | looking at 16 bytes at once |
| `light.hpp` | sorting and splitting small elements without a jump that depends on them |
| `predicates.hpp` | what `<` and `==` mean if the caller names nothing |
| `range_shapes.hpp` | the forms of the arguments, for example `with_test`: (first, last, test, projection) or (range, test, projection) |
| `range_calls.hpp` | a function and its projections as one test, for loops that only look |
| `range_places.hpp` | the same for loops that move elements, and `places` |
| `range_results.hpp` | `in_out_result` and its relatives |

## To add an algorithm

`adjacent_find` is a short one to follow through all files: its loop `find_pair` and the classic
function are in `neighbors.hpp`, its class `finds_neighbors` is in `range_search.hpp`, and its tests
are in `neighbors.cpp` and `range_search.cpp`.

1. Write the loop as a classic function in a file of its own. Its last template parameter is
   `class... Never`, so that nobody can name the types by hand, and each answer of a test goes through
   `detail::truth`, because it may be anything that an `if` takes, such as an `optional`.
2. Elements may only be treated as bytes if `copies_block` or `compares_block` allows it, and if
   `__builtin_is_constant_evaluated()` says no.
3. For ranges, write a class with a function `run` that calls the loop, and pick the form of its
   arguments: `inline constexpr with_test<finds_first<true>> find_if{};` is all that `find_if` needs.
   If no form fits, write both calls yourself, as `sorter` in `range_sort.hpp` does. The call with a
   range only takes it apart and calls the other one.
4. If the loop moves elements, hand the iterators through `enter` and `leave`, and the comparison
   through `ask_order`. If it only looks, the form does all of that.
5. Test it with `each_range` in `tests/algorithms/range_kinds.hpp`. It calls the test for every kind of
   iterator, from one that can be read once to a pointer, and for ends of another type.
6. A new file needs its line in `algorithm.hpp`, and `tools/status.py` writes the new name into the
   table.

## What is easy to get wrong

The standard says in a few words what a loop has to do, and each word counts. So read "Effects",
"Returns" and "Complexity" before you write it, and once more beside the finished code. All of these
were wrong here once, and millions of random calls beside std didn't show it. Their functions gave
back the type that they took.

- **The type of a sum.** `fold_left_first` keeps what the function gives, and that may be a `double`
  although all elements are whole numbers. Test with a function that gives another type.
- **A value that is needed twice.** What a projection gives may be a new object, and a comparison may
  take it by value, so that it is gone afterwards. Only the last call may give it away.
- **The number of calls.** The standard limits how often a loop may ask, assign and exchange. The
  tests of `find_end` and `shift_right` count that.
- **How far an iterator can count.** Its difference may be a `signed char`. So look at the sign of a
  difference of two lengths before you turn it into that type.
- **What is gone after the call.** The forms take iterators into a temporary range out of the result.
  A value that the function of a user has made is none of these, not even if it is such an iterator.
- **What a program may hand in.** A test may take only elements that aren't `const`, and answer with
  an `optional`. An element may be an array, which nobody can copy, or it may have a constructor for
  everything. The tests in `calls.cpp`, `answers.cpp`, `bits.cpp` and `outputs.cpp` do such things.

## Sorting

`sort` first looks whether there is anything to do. A range that goes up is finished after one look,
and one that goes down is turned round. If only a few elements are out of place, they are put aside,
sorted, and merged with the others, because most of what a program sorts is like that.

Everything else is split around an element near the middle, again and again. A split with few elements
on one side is a bad one. A range may have as many of these as its length has bits. After that it
becomes a heap, so no input takes more than n log n steps.

How a range is split depends on what an element is:

- **Light elements**, which have at most 64 bytes and are copied as bytes. Processors guess the way of
  a jump, and with random elements every second guess is wrong. So 64 of them are compared first, each
  answer becomes a bit, and only those on the wrong side are exchanged. When only 20 are left, a fixed
  net of comparisons puts eight of them in order at a time.
- **All others** stay where they are for as long as possible, because it takes longer to move them than
  to guess wrong.
- **Numbers in a constant** go through a loop with few expressions. There is no wrong guess in a
  constant, but every call costs, and clang stops after a million steps.

`stable_sort` needs memory to be quick. Many numbers are sorted by their digits, and nobody can tell
whole numbers apart, so those may take the way of `sort`. Small elements go from one row to another
one and back. Large ones are merged with room for half of them, or, if there is no memory, without any.

`nth_element` splits like `sort`, but only looks again at the side with the place that somebody asked
for. `partial_sort` keeps the smallest elements in a heap, with the largest of them on top. Most of
the others aren't less than that one, and need no second comparison.

## What the header may cost

No header may cost more than half of std's. `tools/cost.py algorithm` measures it, and in C++20 this
one is at 47 % with clang. Most of that is for the concepts and the forms, which all algorithms share,
so one more name costs little. An include that only a few names need is what makes it grow:
`optional.hpp` was a fifteenth of the header, for three names. They have a file of their own now, and
only C++23 reads it.

## Loops without surprises

A loop without jumps isn't always the better one. `merge` would be half as fast again with random
elements, but four to eight times slower with sorted ones, so it has jumps. `lower_bound` takes a
third of the time without them, so it has none. Each such choice was measured with new elements in
every round: a benchmark that repeats its input teaches the processor the way, and then praises the
wrong loop.
