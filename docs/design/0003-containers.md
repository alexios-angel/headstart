# 3. Containers

## The problem

The containers of std have about thirty functions each, and two thirds of them are the same in every
one: `cbegin`, `push_back`, `insert` in five forms, six comparisons. Written out for each container,
they are most of its code and hide the part that is special. Containers are also where a mistake
hurts most: an element that ends twice, or never, when a copy fails.

## Layers

A container says what it can do with a few functions of its own. The rest comes from a base, and each
of these stands on the one before. They are in `detail/container.hpp`, which also says what they
expect of a container.

| Layer | What it adds |
|---|---|
| `basic_container` | names of types, `empty`, `cbegin` |
| `container` | `max_size`, `swap`, and which allocator an assignment takes along |
| `ordered_container` | all comparisons, element by element |
| `reversible_container` | `rbegin` and its relatives |
| `sequence` | `push_back`, `front`, `back`, and each form of `insert`, `assign`, `erase` and of the functions for ranges |

The base knows the type of the container, so there are no virtual functions, and it is empty, so a
`vector` has three pointers and nothing else. The comparisons are templates for the layer, so a new
container brings none.

## Rows of elements

`detail/allocator_rows.hpp` makes, moves and ends whole rows of elements in raw memory:

- **`growing_row`** owns the elements that it has made, until somebody takes them. A function that
  adds elements first makes them in such a row, and changes the container when all are there. So
  there is no `catch` anywhere.
- **`relocate`** moves elements to raw memory and ends the old ones. If an allocator has no
  functions of its own for that, and the type allows it, the bytes are moved at once.
- **`temporary`** is an element without a place yet. `v.insert(v.begin(), v.back())` needs one,
  because `v.back()` moves before it is copied.

A function that adds elements takes a function that makes them: `insert_made(where, count, fill)`.
Copies of one value, a range, and a list differ only in `fill`.

## Types that move as bytes

`unique_ptr`, `string` and `vector` own memory, and nothing points back into them. Moved as bytes,
the old object is simply forgotten. A type says so with a member `using headstart_moves_as_bytes = the type;`.
It names itself, because a class that derives from it may have a pointer into itself, and must not
inherit the promise. The compiler can't find that out: it only knows types that are trivial.

## Strings

A `string` has 24 bytes. 16 of them hold up to 15 characters, or a pointer and the room of a block.
The other 8 are the size, and its highest bit says which of the two it is. Nothing points into the
object, so a string moves as bytes.

- **`readable_text`** has everything that only reads: searching, comparing, `starts_with`. `string`
  and `string_view` both derive from it, so it exists once for each type of characters.
- **`set_size`** is the only function that writes the size and the 0 at the end.
- **`make_gap`** makes room in the middle. `insert` and `replace` only fill it.
- A function that takes a text looks whether the text is a part of the string itself (`may_have`).
  If so, it copies the text first. A constant can't compare two places, so there it always copies.
- An assignment that fails leaves the string as it was, because the new block comes first.

A function that names `string` as its result makes the compiler build the whole class, which costs
22 million instructions for each type of characters. So the literals `u"text"s` and the like are
templates, and only `"text"s` is a plain function. This made the header a third cheaper.

## When an element can't be made

The vector is as before, also after `insert` in the middle, which std doesn't promise. That comes
for free when moves can't fail: the elements behind the hole go back. With moves that can fail,
growing copies instead, and `insert` leaves all elements alive in some order.

## Memory

A full vector takes twice as much memory. The first block has at least 24 bytes, because no system
gives less: a `vector<char>` begins with 24 elements, not with 1. libstdc++ and libc++ begin with one
element, and allocate four times for the first eight.

In a constant, elements move one by one, because there are no bytes there. All other code is the
same.

## The pages of a deque

A page has up to 1024 bytes, and at least 8 elements. glibc has freed blocks of up to 1032 bytes at
hand, so a deque of a few elements costs little. The pages of libc++ have 4096 bytes. It clears 1000
zeros at once, where we have to clear four pages, and needs 259 cycles instead of 337. We have tried
4096 bytes, too. A copy of 1000 numbers takes only six tenths of the time then, but the first ten
`push_back`s take a third longer, and so does each `d[i]` with GCC. So the pages stay small.

## Flat containers

A flat container keeps its elements in another one, sorted by their keys. It has nothing but this row,
and all that it does is in two places:

| File | What it has |
|---|---|
| `detail/flat.hpp` | everything that all of them have in common, and at its top what it asks of a class of rows |
| `flat_set.hpp` | `key_row`, the class of rows of a set, and what only sets have |

Above that is the layer `keyed_functions`, which trees and tables have, too. So `find` and `insert` exist
once for all containers with keys.

- **A place is a number.** It still counts after the row got new memory. Only the functions that others
  call take and give iterators.
- **An element is made before another one moves.** What it is made of may be a part of one that
  moves. And if it can't be made, nothing has happened yet.
- **Up to eight new elements are put in their places one by one.** More are sorted first and then
  merged with the old ones.

An exception could leave keys out of order. If only one element was to be added to a `vector` or a
`deque`, and moves can't fail, it is taken back, and all is as before. In all other cases the container is
empty then, which std allows, too, as nobody knows what a container of somebody else does when it fails.
`order_guard` sees to both.
