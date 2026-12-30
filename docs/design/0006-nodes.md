# 6. Nodes, trees, tables and pages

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

A `forward_list` has no ways back and no end, only a pointer to its first node, so it is as large as a
pointer. All its functions change what is behind a node, and the list itself is the node before the first.
Its `sort` can't restore an order, but it loses nothing: the parts that it merges stay in one row all the
time, and two links make the list whole again when a comparison throws. The merge has no branch, because
nobody can foresee which part has the next element.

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

The elements of the unordered containers are one chain, with equal keys side by side. A null is at both
ends, so no node leads to its container, and an empty table has no memory. To copy or to clear a table is a
walk along the chain, and growing moves no element.

Beside the chain is an index, `detail/table_index.hpp`: groups of 64 bytes, with places for seven nodes and
a tag of 8 bits for each. Of equal keys, only the first one is in it.

1. The hash is multiplied once, because the hash of a number is the number itself. Some bits of the product
   choose the group, others are the tag. A hash of texts mixes them well, and is multiplied all the same.
2. All seven tags are compared at once, as one number of 64 bits. The code is the same in a constant and on
   every machine. Only nodes whose tag fits are looked at.
3. The eighth byte has marks. There are eight kinds of hashes, and a mark says that an element of this kind
   had to go on to the next group, because this one was full. So a search ends at the first group without a
   mark of its kind. A key that isn't there mostly costs one line of the cache, and no node.
4. A mark stays when its element goes, because nobody knows whether it was the only one. So a table counts how
   many elements may still come until it makes a new index, and one that leaves a group with marks still counts.
   That keeps some groups without marks, and each search ends.

**Buckets.** The standard lets one walk through a bucket. Here it is all elements of one group and one kind: a
search for one of them looks at the same groups as a search for another one. So there are eight buckets for
each group, and at most six elements.

**The hash in a node.** A node of a text keeps its hash, already multiplied. So nothing is hashed again when the
table grows, and two texts are compared only if their hashes are equal. For a number that would only cost
memory. The type of the key decides it, and not the hash function, because `merge` and `extract` move nodes to a
table with another one.

**Growing.** The next index has twice as many groups, but up to 64 it has four times as many: a small one is
cheap, and most tables are small. So a table of 100 elements makes three of them and not five.

**A bad hash.** If many keys have the same hash, they fill one group after another, and a search looks at all of
them, as in every table. Nothing is wrong then, only slow.

## Pages

The elements of a `deque` are on pages, `detail/page_iterator.hpp`: pieces of memory of one length, and an array
of pointers that leads to them. So it grows at both ends, and no element has to move. A `stack` and a `queue` are
a deque with fewer functions.

- **A page has up to 1024 bytes, but at least 8 elements.** libstdc++ takes 512 bytes and libc++ 4096. glibc keeps
  freed pieces of up to 1032 bytes at hand for each thread, and gives them out again without a lock.
- **The number of elements on a page is a power of two.** So an index needs a shift and a mask, and no division.
- **The end is on a page, too.** There is one more place than there are elements. So an iterator that comes to the
  limit of a page turns to the next one, and needn't ask whether there is one.
- **An empty page goes to the other end.** Each end keeps one page that it has left, and the other end takes it
  before it asks for memory. So a queue that has reached its length needs no more. When its pointers come to the end
  of their array they move to the middle again, if they fill no more than half of it.
- **The shorter side makes way.** An insertion moves the elements on the shorter side, a row at a time, and leaves
  raw memory for the new ones. If one of those can't be made, the others go back. So nothing has changed then,
  unless a move can fail as well.
- **Private functions take a number and not an iterator.** An iterator has three words, so it goes to a function
  through memory. A processor that reads two of them at once waits for some 15 cycles, because they were written one
  by one.

## What was tried

1,000 numbers in a tree and 10,000 in a table, in microseconds. std is libstdc++ 16 with GCC 16, and the
better one of libstdc++ and libc++ with clang 23. The first two rows are from programs with nothing but the
structure, the others from the finished containers, with keys in an order that never repeats.

| | std | this one | the other way |
|---|---|---|---|
| tree: put | 33.2 / 28.0 | **24.8 / 25.3** | without threads: 27.1 / 27.8 |
| tree: walk | 5.4 / 5.1 | **4.6 / 4.6** | without threads: 5.2 / 5.1 |
| tree: find | 39.0 / 26.6 | **20.9 / 19.9** | with guesses: 44.6 / 42.7 |
| tree: find what isn't there | 33.6 / 27.0 | **23.2 / 22.1** | with guesses: 41.0 / 40.6 |
| tree: put in order | 38.0 / 30.4 | **18.9 / 22.0** | without a look at the ends: 44.1 / 43.1 |
| table: put | 463 / 557 | **399 / 440** | groups on whole lines of the cache: 496 / 503 |
| table: put, reserved | 399 / 453 | **270 / 290** | |
| table: find | 71.6 / 114 | **42.2 / 38.7** | |
| table: find what isn't there | 133 / 224 | **32.0 / 31.0** | |
| table: walk | 28.0 / 27.8 | **12.3 / 11.8** | |

A program that asks for the same few keys again and again, in the same order, is better off with guesses: the
processor learns the order, and a search takes 8 instead of 13 microseconds. We took the form for keys
that nobody can foresee, because the other one loses more there than it wins here.

Without a guess, a search for texts is 15 to 20 % slower than with one.

A group of a table takes six elements before the table grows, and one with a single group takes seven. With five,
searches are no faster, and the table grows earlier.
