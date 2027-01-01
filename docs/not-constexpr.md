# What isn't constexpr

Everything in Headstart works in a constant. This page lists the exceptions, each with what stands
in the way. A test notices when one of them becomes possible.

| What | Where | Why |
|---|---|---|
| `bit_cast` | GCC 10 | it has no `__builtin_bit_cast`, and nothing else can do it in a constant |
| what gets memory from the heap: `vector`, `string`, `map`, `function`, `shared_ptr` and all others with something in them | GCC 10 | it takes `new T[n]` for an array of one element if it learns `n` only in the constant. std's containers can't do it there either |
| `<` and `<=>` with a NaN, and what uses them, such as `partial_order` | GCC 10 and 11 | they refuse every such comparison in a constant but `==` and `!=` |
| `<`, `<=` and `<=>` with a NaN, in what compares the values of a program, such as `less`, `pair` and `optional` | Visual Studio | its own operators say in a constant that a NaN is less than every number, and every number less than a NaN. That is wrong, and it gives no error. `>` and `>=` are right, and so are all functions of `<cmath>`, `compare_three_way` and `partial_order` |
| a lambda that has captured an array, if it is copied or moved, as into a `function` | Visual Studio | it refuses that in a constant. A class with the array as a member works |
| an object of a class without members, handed over as it comes out of a `variant`, an `optional` or an `expected`, as in `f(get<0>(v))`, if `f` takes it by value | Visual Studio | it reads the byte of that object, which nobody has written. `const auto &x = get<0>(v); f(x);` works |
| `row[0]`, `begin(row)` and a loop over `row`, if `row` is the first row of a table and came through a pointer, as in `for (auto &row : table)` or in a function that an algorithm calls | Visual Studio | it takes the name of that row for the whole table. `(&row)[0][0]` is the same element and works, and so does `table[i][0]` |
| an object that `new` makes of a temporary with a pointer to a variable, as in `new function<int()>(counter{&n})` | Visual Studio 2022 | it reads the temporary once more when that is gone. `const counter counts{&n}; new function<int()>(counts);` works, and so does `make_unique` |
| writing to a member of a base through a pointer to that member, as in `square.*side = 2` and `invoke(side, square) = 2` with an `int shape::*side` | Visual Studio | it can't find the member from there. `shape &part = square; part.*side = 2;` works |
| `delete *p; *p = new int(2);`, where `p` points to a pointer | Visual Studio | nothing can be written to `*p` after that. `int *old = *p; *p = new int(2); delete old;` works |
| `copy_backward` and `move_backward` with pointers to the base of a larger object | Visual Studio | it can't step back from the end of such a base, and may end with an error of its own. `copy` and `move` work |
| `fdim` and `lerp` of `long double`, if the result has to be rounded | PowerPC | GCC refuses every sum of its two doubles in a constant that isn't exact |
| `hash` of a pointer | everywhere | a constant can't know where an object will be |
| `format` of a pointer that isn't null | everywhere | the same |
| `format_to` of a range or a tuple with a width, and of a range that is written like a string | C++17 | the whole text goes into a string first, and no constant of C++17 can have one |
| changing the key of a node that `extract()` has taken out of a map | everywhere | the key is `const` in its element, and only a running program can write over it. Since C++20, Visual Studio 2022 compiles it nevertheless |
| changing a container that a function takes by value, and so making a flat container of whole containers, as in `flat_set(keys)` | clang 11 | it ends the container as it was handed over, not as it became; a reference works, and a flat container can be made of a list or a range. The same goes for a view of a temporary, such as `vector<int>{1, 2, 3} \| views::reverse` |
| `shared_from_this()` | GCC 11 and 12, clang 11 | they refuse to read a `mutable` member, also of an object that the constant has made |
| a `const` `stop_callback` | GCC 11 and 12, clang 11 | its neighbours have to change it, and these compilers refuse to read a `mutable` member |
| a `stop_callback` made by `new` whose function runs | GCC 11 | it doesn't find the way from a base of such an object back to the object |
| a `stop_callback` made by `new` or `emplace()` | Visual Studio | it makes such an object in another place and copies it from there, so the list of those who wait leads to a place where nothing is any more. One that is a variable works |
| assigning to a map or a set that is a part of another object | GCC 11 | it doesn't find the way from a base of such an object back to the object |
| `hash` of floating point | GCC 10 | it has no `__builtin_bit_cast` |
| the number in a NaN, as in `nan("5")` | GCC 10 | the same. At run time it is there |
| a `volatile` `atomic` | everywhere | a constant can't use a volatile object |
| an exchange or a `wait` of an `atomic<T>`, if T has bytes between its members and no `==` | everywhere, for other T in GCC 10, too | a constant can't look at such bytes, and GCC 10 has no `__builtin_bit_cast` |
| `<` and `<=>` of two different `error_category`, and `hash` of an `error_code` or an `error_condition` | everywhere | they go by the address of the category, which a constant can't know |
| memory from a `pmr::memory_resource` | everywhere | it gives a `void *`, and a constant can't make an object of a known type there. In a constant, a `pmr::polymorphic_allocator` gets its memory from `new` and doesn't ask the resource |
| every function that asks the system and gets neither a `world` nor a `FILE *`. `puts` and `print("x")` are such functions, and `filesystem::exists(path)` will be one | everywhere | a constant has no files and no output. Outside of a function, `const bool there = exists("settings");` would begin with the answer of an empty world, because a compiler makes a constant of all that can be one |
| `puts`, `print` and `println` | everywhere | clang calls both functions in `good ? puts("yes") : puts("no")` if a constant could call them |
| `yield`, `sleep_for` and `sleep_until` of `this_thread` | everywhere | the same |
| `this_thread::get_id` and `thread::hardware_concurrency` | everywhere | a compiler would give a global variable its own answer. That isn't true for the program |
| `memcpy`, `strlen` and all else in `start.hpp` | everywhere | the compiler and the linker look for them in a program that runs |
| `function::target`, `any_cast` and `get_deleter` for a type that isn't the one inside | GCC 11 | it can't say that the addresses of two templates' variables differ |
| `<`, `hash_code()` and `name()` of a `type_index` | everywhere | they ask `std::type_info`, whose functions aren't constexpr |
| `!=` of two `type_index` with different types | GCC 10, 11 | the compiler thinks that the names of two types may be at the same place |
| `dynamic_pointer_cast` | GCC | its `dynamic_cast` finds no derived object in a constant, unless it sees where the pointer to the base was made |
| the order of two owners or pointers to different objects: `owner_before`, `owner_less` and `<` | everywhere | a constant can't know which object comes first in memory |
| `reinterpret_pointer_cast` and `owner_hash` | everywhere | no constant can look at an address as another type or as a number |
| `make_exception_ptr`, `rethrow_exception`, `throw_with_nested`, `get_terminate` and `set_terminate` | everywhere | a constant can't throw before C++26, and has no handler. In C++26 std's names have to be used |
| `current_exception` and an empty `nested_exception` | clang 11 | it works out what a `const` variable starts with as a constant, and then never ends the exception that the variable owns |
| changing a string or a vector in an array that began empty, as in `string w[2]; w[0] = "a long text ...";` | GCC 13 | it leaves elements whose bytes are all zero out of the array, and makes them again in the wrong object. `string w[2]{{}, {}};` and `array<string, 2> w;` work |
| texts in a list of strings, such as `vector<string>{"a long text ..."}` | GCC 14 | it ends the strings of the list twice, those of std too. `vector<string>{string("a long text ...")}` works |
| `current_exception` and `uncaught_exceptions` | GCC 16 as C++26 | a constant can throw there, but only std's functions know what was caught. Everywhere else they say that nothing was |
| `out_ptr` with a deleter that is made in the call | clang | it ends the deleter before the `out_ptr` that needs it |
