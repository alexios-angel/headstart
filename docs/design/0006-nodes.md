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

Which way a search goes is as good as random. A processor guesses it all the same, and is wrong half of the
time. How much that matters depends on the comparison:

- **Numbers and pointers with `less` or `greater`.** A wrong guess costs more than the comparison itself. So
  the search loads both links and chooses one of them by arithmetic, without a guess
  (`detail/unforeseen.hpp`). It stops as soon as it meets an equal key. An insertion looks at both ends
  first, because keys often come in order.
- **Everything else.** Comparing two texts takes as long as a wrong guess, and a right one lets the next
  comparison begin early. So here the search guesses. It compares once on each level, and once more at the
  end.

## The end in a constant

An end is inside of its container, so the outer nodes hold the address of the container. When a container
moves, its constructor tells them. But in a constant GCC gives an object another address without any
constructor: when a function returns it, when an aggregate is made of it, and before GCC 13 when it is a
parameter. Pointers in the object itself follow, those in its nodes don't.

So nobody asks for the end but through `end_place()`. In a constant it looks whether the last node still
leads there, and tells the nodes if not. A running program has none of that.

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
The last three rows of the tree are from the finished `map`, with keys in an order that never repeats.

| | std | this one | the other way |
|---|---|---|---|
| tree: put | 33.2 / 28.0 | **24.8 / 25.3** | without threads: 27.1 / 27.8 |
| tree: walk | 5.4 / 5.1 | **4.6 / 4.6** | without threads: 5.2 / 5.1 |
| tree: find | 39.0 / 26.6 | **20.9 / 19.9** | with guesses: 44.6 / 42.7 |
| tree: find what isn't there | 33.6 / 27.0 | **23.2 / 22.1** | with guesses: 41.0 / 40.6 |
| tree: put in order | 38.0 / 30.4 | **18.9 / 22.0** | without a look at the ends: 44.1 / 43.1 |
| table: put | 479 / 565 | **347 / 354** | |
| table: find | 34.6 / 23.9 | **27.6 / 26.1** | |
| table: find what isn't there | 47.2 / 51.6 | **24.3 / 24.1** | |
| table: walk | 40.7 / 41.2 | **13.3 / 12.7** | |

A program that asks for the same few keys again and again, in the same order, is better off with guesses: the
processor learns the order, and a search takes 8 instead of 13 microseconds. We took the form for keys
that nobody can foresee, because the other one loses more there than it wins here.

Without a guess, a search for texts is 15 to 20 % slower than with one.
