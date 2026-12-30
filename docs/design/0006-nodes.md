# 6. Nodes, trees and tables

## The problem

An element of a `list`, a `map` or an `unordered_map` stays in its place for all its life, and
`splice` and `extract` give it to another container without a move. So each element needs a piece of
memory of its own, a node. Ten containers of std work like this. They differ in how they find a
node, not in how they make, end or copy one.

## A node

A node is its links and, behind them, the element: `detail/node.hpp`.

- **Links know nothing of the element.** Linking, balancing and walking work on the links alone, so a
  program has that code once, whatever its containers hold.
- **The element is in a union.** The node itself makes and ends nothing, the allocator of the
  container does. So a constant can make a node of nothing for every type, and needs no header of
  std for its memory.
- **A new node has an owner until it is linked.** `node_memory` gives the memory back if the element
  can't be made. A function that adds several elements makes them in a second container of the same
  type and moves its nodes over when all are there. So a copy that fails changes nothing, and there is
  no `catch`.

## Rings

A list is a ring: the last node leads to an end inside of the container, and that one to the first.
Every node has two neighbors, so no function asks whether there is one. `detail/links.hpp` has all
of it. `sort` splits and merges chains that know only the way forward, and sets the ways back when it
is done. If a comparison throws, the ways back are still the old ones, and restore the old order.

## The tree

`map`, `set` and their `multi` forms are one red-black tree. A link that would lead nowhere leads to
the next element on that side instead, and is marked as such, a thread. The end is a node, too: its
threads lead to the first and the last element.

So a step to the next element never climbs back up, and to clear or copy a tree is a plain walk without
recursion. A search ends at the node and the side where a new element would go, so a search and an
insertion are the same way down, once.

If comparing is cheap, as with numbers, a search stops as soon as it meets an equal key. For other keys it
compares once on each level, and once more at the end.

## The table

The elements of the unordered containers are a ring, as in a list, with equal keys side by side.
Iterators, copies and `clear` come from there, and growing moves nothing. Beside the ring is an index:
groups of 64 bytes, with places for seven nodes and a tag of 8 bits for each.

1. The hash is multiplied, because the hash of a number is the number itself. Some bits of the
   product choose the group, others are the tag.
2. All seven tags are compared at once, as one number of 64 bits. The code is the same in a constant
   and on every machine. Only nodes whose tag fits are looked at.
3. The eighth byte says for which elements this group had no place left. Only then a search goes on
   to the next group. So a key that isn't there mostly costs one line of the cache, and no node.

## What was tried

Programs with nothing but the structure, 1,000 numbers in a tree and 10,000 in a table, in
microseconds. std is libstdc++ 16 with GCC 16, and the better one of libstdc++ and libc++ with clang 23.

| | std | this one | the other way |
|---|---|---|---|
| tree: put | 33.2 / 28.0 | **24.8 / 25.3** | without threads: 27.1 / 27.8 |
| tree: walk | 5.4 / 5.1 | **4.6 / 4.6** | without threads: 5.2 / 5.1 |
| tree: find | 9.3 / 8.4 | **7.7 / 8.4** | one comparison on each level: 9.4 / 10.2 |
| table: put | 479 / 565 | **347 / 354** | |
| table: find | 34.6 / 23.9 | **27.6 / 26.1** | |
| table: find what isn't there | 47.2 / 51.6 | **24.3 / 24.1** | |
| table: walk | 40.7 / 41.2 | **13.3 / 12.7** | |

A search in the tree guesses which way it goes. If a program asks for the same keys again and again, the
processor learns them, and the guesses are right. If nobody can foresee the keys, a search that
loads both links and chooses one without a guess is faster: 27 instead of 39 microseconds with clang,
but 13 instead of 8 when the keys repeat. GCC doesn't make that code from the same source. We took the one
that is good at keys that repeat. Who knows better can change it in one place.
