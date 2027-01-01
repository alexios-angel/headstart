# A tour of Headstart

Every program on this page is compiled and run by `./check`, and has to print what stands below it.
Each one begins with `namespace hs = headstart;`, so that `hs::vector` is ours and `std::vector` is
still that of your compiler. Both can live in one program.

## Your compiler has already done the work

Text, memory, sorting: all of it works before your program starts. What you make this way costs
nothing at run time, and a mistake is an error of the compiler.

```cpp
#include <cstdio>
#include <headstart/algorithm.hpp>
#include <headstart/array.hpp>
#include <headstart/string.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

constexpr auto longest_first() {
  hs::vector<hs::string> words = {"to", "compile", "is", "to", "calculate"};
  hs::sort(words.begin(), words.end(), [](const auto &a, const auto &b) {
    return a.size() > b.size();
  });
  hs::array<char, 32> text = {};
  hs::copy(words[0].begin(), words[0].end(), text.begin());
  return text;
}

int main() {
  static constexpr auto word = longest_first(); // one word is left in the program
  std::puts(word.data());
}
```

```text
calculate
```

## A value, or a reason why there is none

`optional` holds a value or nothing. `expected` holds a value or an error, and nobody has to throw
anything. `variant` holds one of several types and knows which.

```cpp
#include <cstdio>
#include <headstart/charconv.hpp>
#include <headstart/expected.hpp>
#include <headstart/optional.hpp>
#include <headstart/string_view.hpp>
#include <headstart/variant.hpp>

namespace hs = headstart;

constexpr hs::expected<int, const char *> number_in(hs::string_view text) {
  int number = 0;
  const auto end = text.data() + text.size();
  if (hs::from_chars(text.data(), end, number).ec != hs::errc()) {
    return hs::unexpected("this isn't a number");
  }
  return number;
}
static_assert(number_in("42") == 42); // read while compiling

constexpr hs::optional<char> first_letter(hs::string_view text) {
  if (text.empty()) {
    return hs::nullopt;
  }
  return text.front();
}

int main() {
  std::printf("%d\n", number_in("17").value_or(0));
  std::printf("%s\n", number_in("many").error());
  std::printf("%c\n", first_letter("Headstart").value_or('?'));

  const hs::variant<int, double> half = 0.5;
  if (hs::holds_alternative<double>(half)) {
    std::printf("%.1f\n", hs::visit([](auto x) { return x * 3.0; }, half));
  }
}
```

```text
17
this isn't a number
H
1.5
```

## Text

`string` owns its letters, and `string_view` only looks at those of somebody else. Both are
`basic_string` and `basic_string_view` with `char` as the letter.

```cpp
#include <cstdio>
#include <headstart/string.hpp>
#include <headstart/string_view.hpp>

namespace hs = headstart;

constexpr bool is_header(hs::string_view name) {
  return name.ends_with(".hpp");
}
static_assert(is_header("headstart/string.hpp"));

int main() {
  hs::string line = "The answer is ";
  line += hs::to_string(6 * 7);
  std::puts(line.c_str());
  std::printf("%d\n", hs::stoi(line.substr(14)) + 1);

  const hs::basic_string<char16_t> wide = u"Text of two bytes a letter";
  std::printf("%zu letters\n", wide.size());
}
```

```text
The answer is 42
43
26 letters
```

## Text with values in it

`format` puts values into the braces of a text. If the text doesn't fit the values, that is an error
while compiling. `format_to` writes into memory that is there already, and does so in a constant of
C++17, too. A type of your own needs a `formatter`.

```cpp
#include <cstdio>
#include <headstart/format.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

struct point {
  int x;
  int y;
};
// What a field says, such as the + of "{:+}", goes to both numbers.
template <> struct headstart::formatter<point> : headstart::formatter<int> {
  template <class Context> constexpr auto format(point p, Context &to) const {
    to.advance_to(hs::format_to(to.out(), "("));
    to.advance_to(hs::formatter<int>::format(p.x, to));
    to.advance_to(hs::format_to(to.out(), ", "));
    to.advance_to(hs::formatter<int>::format(p.y, to));
    return hs::format_to(to.out(), ")");
  }
};

static_assert(hs::format("{:>5}", 42) == "   42");

int main() {
  std::puts(hs::format("{} of {} are {:.1f} %", 3, "eight", 37.5).c_str());
  std::puts(hs::format("{:>6}|{:<6}|{:^6}|{:06}", 42, 42, 42, 42).c_str());
  std::puts(hs::format("{0:#x} {0:#b} {1:?}", 10, "a\tb").c_str());
  std::puts(hs::format("{} {:+}", point{3, -4}, point{3, -4}).c_str());
  const hs::vector<hs::string> names{"Ada", "Alan"}; // as in C++23
  std::puts(hs::format("{} {:n:} {::>5}", names, names, names).c_str());

  char text[20];
  *hs::format_to(text, "{:e}", 1234.5) = '\0'; // no memory from the heap
  std::puts(text);
}
```

```text
3 of eight are 37.5 %
    42|42    |  42  |000042
0xa 0b1010 "a\tb"
(3, -4) (+3, -4)
["Ada", "Alan"] Ada, Alan [  Ada,  Alan]
1.234500e+03
```

A text that is only known while the program runs goes through `dynamic_format(text)`. Before C++20
every text is checked only then, unless it is in a constant. A wrong one throws a `format_error`.

[A page of its own](format.md) shows all that a field can say, and how a type gets letters of its own.

## Containers

They have the names and the rules that you know. `vector` is the one to begin with. `map` and `set`
keep their keys in order, and the `unordered_` ones are faster when you only want to find them.

```cpp
#include <cstdio>
#include <headstart/array.hpp>
#include <headstart/bitset.hpp>
#include <headstart/list.hpp>
#include <headstart/map.hpp>
#include <headstart/set.hpp>
#include <headstart/span.hpp>
#include <headstart/string.hpp>
#include <headstart/unordered_map.hpp>
#include <headstart/unordered_set.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

// A span takes a vector, an array or a piece of either.
int sum(hs::span<const int> numbers) {
  int result = 0;
  for (const int number : numbers) {
    result += number;
  }
  return result;
}

int main() {
  const hs::vector<int> many = {1, 2, 3, 4};
  const hs::array<int, 2> two = {10, 20};
  std::printf("%d %d\n", sum(many), sum(two));

  hs::map<hs::string, int> ages = {{"Grace", 37}, {"Ada", 36}};
  ages["Alan"] = 41;
  for (const auto &[name, age] : ages) {
    std::printf("%s is %d\n", name.c_str(), age);
  }

  hs::unordered_map<int, const char *> planets = {{3, "Earth"}, {4, "Mars"}};
  hs::unordered_set<int> visited = {3};
  std::printf("%s: %s\n", planets[4], visited.count(4) != 0 ? "yes" : "not yet");

  const hs::multimap<int, char> grades = {{2, 'b'}, {1, 'a'}, {2, 'c'}};
  std::printf("%zu grades, %zu of them a 2\n", grades.size(), grades.count(2));
  const hs::set<int> unique = {3, 1, 3, 1};
  std::printf("%zu different ones\n", unique.size());

  hs::list<int> queue = {1, 2, 3};
  queue.splice(queue.end(), queue, queue.begin()); // moves an element, copies none
  std::printf("%d is first now\n", queue.front());

  const hs::bitset<8> flags("00101101");
  std::printf("%zu flags are set\n", flags.count());
}
```

```text
10 30
Ada is 36
Alan is 41
Grace is 37
Mars: not yet
3 grades, 2 of them a 2
2 different ones
2 is first now
4 flags are set
```

Some containers only show one element, the one that is next. And a `forward_list` is a `list` that
saves a pointer in each element, because it only goes one way.

```cpp
#include <cstdio>
#include <headstart/forward_list.hpp>
#include <headstart/queue.hpp>
#include <headstart/stack.hpp>

namespace hs = headstart;

int main() {
  hs::priority_queue<int> waiting; // the largest one is next
  for (const int points : {3, 9, 5}) {
    waiting.push(points);
  }
  hs::stack<int> done; // the one that came last is next
  while (!waiting.empty()) {
    std::printf("%d ", waiting.top());
    done.push(waiting.top());
    waiting.pop();
  }
  std::printf("and %d on top\n", done.top());

  hs::forward_list<int> small = {1, 2, 3};
  small.remove(2);
  small.push_front(0);
  for (const int number : small) {
    std::printf("%d ", number);
  }
  std::printf("\n");
}
```

```text
9 5 3 and 3 on top
0 1 3 
```

A `flat_map` is a `map` that has its keys side by side in one vector and its values in another one.
Such a container is small and quick to search, and slow to add to. So it is for what is made once and
then looked up again and again. A `flat_set` has only the keys.

```cpp
#include <cstdio>
#include <headstart/flat_map.hpp>
#include <headstart/flat_set.hpp>

namespace hs = headstart;

int main() {
  const hs::flat_map<int, const char *> answers = {{404, "not found"}, {200, "fine"}};
  std::printf("404 means %s\n", answers.at(404));
  for (const auto [number, text] : answers) {
    std::printf("%d: %s\n", number, text);
  }

  const hs::flat_set<int> primes = {5, 2, 3, 2};
  std::printf("%zu primes, from %d on\n", primes.size(), *primes.begin());
}
```

```text
404 means not found
200: fine
404: not found
3 primes, from 2 on
```

## Search and sort

An algorithm takes the first element and the end of what it works on. That way each of them works
with every container, with a plain array and with half of either.

```cpp
#include <cstdio>
#include <headstart/algorithm.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

constexpr bool is_even(int number) { return number % 2 == 0; }

int main() {
  hs::vector<int> v = {5, 3, 8, 1, 9, 2};
  const auto count = hs::count_if(v.begin(), v.end(), is_even);
  const auto first = hs::find_if(v.begin(), v.end(), is_even);
  std::printf("%d are even, the first is %d\n", static_cast<int>(count), *first);
  std::printf("the smallest is %d\n", *hs::min_element(v.begin(), v.end()));

  // The three best, or only the one in the middle: less work than sorting all.
  hs::partial_sort(v.begin(), v.begin() + 3, v.end());
  std::printf("%d %d %d\n", v[0], v[1], v[2]);
  hs::nth_element(v.begin(), v.begin() + 3, v.end());
  std::printf("%d\n", v[3]);

  // In a sorted range a search needs only a few steps.
  hs::sort(v.begin(), v.end());
  std::printf("%d\n", hs::binary_search(v.begin(), v.end(), 8));
  std::printf("%d\n", *hs::lower_bound(v.begin(), v.end(), 6));
  const auto same = hs::equal_range(v.begin(), v.end(), 5);
  std::printf("%d\n", static_cast<int>(same.second - same.first));

  // Sorted by the last digit. Those with the same one keep their order.
  hs::vector<int> tens = {21, 12, 11, 22};
  hs::stable_sort(tens.begin(), tens.end(),
                  [](int a, int b) { return a % 10 < b % 10; });
  std::printf("%d %d %d %d\n", tens[0], tens[1], tens[2], tens[3]);

  const bool all_small = hs::all_of(v.begin(), v.end(), [](int x) { return x < 10; });
  const bool has_nine = hs::find(v.begin(), v.end(), 9) != v.end();
  const auto [low, high] = hs::minmax({4, 7, 2});
  std::printf("%d %d %d %d %d\n", all_small, has_nine, low, high, hs::clamp(15, 0, 10));
}
```

```text
2 are even, the first is 8
the smallest is 1
1 2 3
5
1
8
1
21 11 12 22
1 1 2 7 10
```

## Change what is there

```cpp
#include <cstdio>
#include <headstart/algorithm.hpp>
#include <headstart/iterator.hpp>
#include <headstart/numeric.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

void show(const hs::vector<int> &numbers) {
  for (const int number : numbers) {
    std::printf("%d ", number);
  }
  std::puts("");
}

int main() {
  hs::vector<int> v(6);
  hs::iota(v.begin(), v.end(), 1);
  hs::transform(v.begin(), v.end(), v.begin(), [](int x) { return x * x; });
  show(v);
  hs::reverse(v.begin(), v.end());
  hs::rotate(v.begin(), v.begin() + 1, v.end());
  show(v);

  // These only move the rest to the front and say where it ends.
  v.erase(hs::remove_if(v.begin(), v.end(), [](int x) { return x > 20; }), v.end());
  v.push_back(1);
  v.erase(hs::unique(v.begin(), v.end()), v.end());
  show(v);
  const auto even_end = hs::partition(v.begin(), v.end(), [](int x) { return x % 2 == 0; });
  std::printf("%d are even\n", static_cast<int>(hs::distance(v.begin(), even_end)));

  // back_inserter makes room for each element.
  const hs::vector<int> a = {1, 3, 5};
  const hs::vector<int> b = {3, 4};
  hs::vector<int> both;
  hs::merge(a.begin(), a.end(), b.begin(), b.end(), hs::back_inserter(both));
  show(both);
  hs::vector<int> once;
  hs::set_union(a.begin(), a.end(), b.begin(), b.end(), hs::back_inserter(once));
  show(once);
  std::printf("%d\n", hs::includes(once.begin(), once.end(), a.begin(), a.end()));

  // One place to the right, from the back, so that nothing is written over.
  hs::move_backward(once.begin(), once.end() - 1, once.end());
  hs::fill(once.begin(), hs::next(once.begin()), 0);
  show(once);
  hs::vector<int> copied(2);
  hs::copy(once.begin(), once.begin() + 2, copied.begin());
  while (hs::next_permutation(copied.begin(), copied.end())) {
    show(copied);
  }

  auto last = hs::reverse_iterator(a.end()); // goes from the back to the front
  hs::advance(last, 2);
  std::printf("%d\n", *last);
}
```

```text
1 4 9 16 25 36
25 16 9 4 1 36
16 9 4 1
2 are even
1 3 3 4 5
1 3 4 5
1
0 1 3 4
1 0
1
```

## Numbers

`from_chars` and `to_chars` read and write numbers without a locale and without memory of their
own. What `to_chars` writes is the shortest text that gives the same number again.

```cpp
#include <cstdio>
#include <headstart/charconv.hpp>
#include <headstart/cmath.hpp>
#include <headstart/numeric.hpp>
#include <headstart/ratio.hpp>
#include <headstart/vector.hpp>

namespace hs = headstart;

static_assert(hs::sqrt(2.0) == 1.4142135623730951); // while compiling, too
static_assert(hs::gcd(12, 18) == 6);
static_assert(hs::midpoint(10, 20) == 15);

int main() {
  char text[32];
  *hs::to_chars(text, text + 31, 0.1 + 0.2).ptr = '\0';
  std::puts(text);

  double price = 0;
  const char given[] = "19.90 dollars";
  const auto rest = hs::from_chars(given, given + 13, price).ptr;
  std::printf("%.2f and%s\n", price, rest);

  const hs::vector<double> v = {0.5, 1.5, 4};
  std::printf("%.1f\n", hs::accumulate(v.begin(), v.end(), 0.0));
  std::printf("%.1f\n", hs::reduce(v.begin(), v.end())); // in any order

  std::printf("%.0f %.0f\n", hs::pow(2.0, 10.0), hs::hypot(3.0, 4.0));
  std::printf("%.3f %.3f\n", hs::exp(1.0), hs::log(10.0));
  std::printf("%.3f %.0f\n", hs::sin(0.5), hs::floor(-2.5));

  using third = hs::ratio<1, 3>;
  using sum = hs::ratio_add<third, hs::ratio<1, 6>>;
  std::printf("%d/%d\n", static_cast<int>(sum::num), static_cast<int>(sum::den));
}
```

```text
0.30000000000000004
19.90 and dollars
6.0
6.0
1024 5
2.718 2.303
0.479 -3
1/2
```

## Who owns the memory

A `unique_ptr` is the one owner of an object. Several `shared_ptr` own it together, and a `weak_ptr`
only watches. Nobody calls `delete`.

```cpp
#include <cstdio>
#include <headstart/memory.hpp>

namespace hs = headstart;

struct person {
  explicit person(const char *who) : name(who) {}
  ~person() { std::printf("%s leaves\n", name); }

  const char *name;
  hs::shared_ptr<person> child;
  hs::weak_ptr<person> parent; // doesn't keep the parent alive
};

int main() {
  const hs::unique_ptr<int> one = hs::make_unique<int>(1);
  {
    auto anna = hs::make_shared<person>("Anna");
    anna->child = hs::make_shared<person>("Ben");
    anna->child->parent = anna;
    std::printf("%s is the parent\n", anna->child->parent.lock()->name);
  }

  // For those who write containers: memory first, then objects, one by one.
  hs::allocator<int> memory;
  int *const place = memory.allocate(2);
  hs::construct_at(place, 40);
  hs::construct_at(place + 1, *one + 1);
  std::printf("%d\n", place[0] + *hs::to_address(place + 1));
  hs::destroy_at(place);
  hs::destroy_at(place + 1);
  memory.deallocate(place, 2);
}
```

```text
Anna is the parent
Anna leaves
Ben leaves
42
```

## Functions as values

```cpp
#include <cstdio>
#include <headstart/functional.hpp>

namespace hs = headstart;

int add(int a, int b) { return a + b; }
void count(int &calls) { ++calls; }

int main() {
  const auto add_ten = hs::bind_front(add, 10);
  std::printf("%d\n", add_ten(5));

  const hs::function<bool(int)> is_even = [](int x) { return x % 2 == 0; };
  std::printf("%d %d\n", is_even(3), hs::not_fn(is_even)(3));

  int calls = 0;
  const hs::reference_wrapper<int> counter = hs::ref(calls); // can be copied
  hs::invoke(count, counter);
  hs::invoke(count, counter);
  std::printf("%d calls\n", calls);

  const hs::hash<int> number_of;
  std::printf("%d\n", number_of(7) == number_of(7));
}
```

```text
15
0 1
2 calls
1
```

## Pairs, tuples and moving

```cpp
#include <cstdio>
#include <headstart/string.hpp>
#include <headstart/tuple.hpp>
#include <headstart/utility.hpp>

namespace hs = headstart;

// index_sequence counts the parts of a tuple while compiling.
template <class Tuple, hs::size_t... I>
void show(const Tuple &parts, hs::index_sequence<I...>) {
  ((std::printf("%d ", hs::get<I>(parts))), ...);
}

// forward hands each argument on as it came: a temporary is moved, not copied.
template <class... Args> hs::string make_text(Args &&...args) {
  return hs::string(hs::forward<Args>(args)...);
}

int main() {
  hs::string text = make_text(3, 'a');
  hs::string owner = hs::move(text); // takes the letters and copies none
  const hs::string before = hs::exchange(owner, "new");
  hs::swap(text, owner);
  std::printf("%s, then %s\n", before.c_str(), text.c_str());

  const hs::pair<int, char> grade = hs::make_pair(1, 'A');
  int number = 0;
  char letter = ' ';
  hs::tie(number, letter) = grade;
  std::printf("%d%c\n", number, letter);

  const hs::tuple<int, int, int> date(2026, 12, 30);
  show(date, hs::index_sequence<0, 1, 2>());
  std::printf("%d\n", hs::apply([](int y, int m, int d) { return y + m + d; }, date));
}
```

```text
aaa, then new
1A
2026 12 30 2068
```

## Types and bits

Most of this is for people who write templates. It leaves nothing behind in the program.

```cpp
#include <cstdio>
#include <headstart/bit.hpp>
#include <headstart/limits.hpp>
#include <headstart/source_location.hpp>
#include <headstart/type_traits.hpp>

namespace hs = headstart;

template <class T> using at_least_int = hs::conditional_t<(sizeof(T) < sizeof(int)), int, T>;
static_assert(hs::is_same_v<at_least_int<char>, int>);
static_assert(hs::is_same_v<hs::remove_cvref_t<const int &>, int>);
static_assert(hs::is_same_v<hs::common_type_t<int, double>, double>);

// Only for whole numbers. With anything else this function isn't there.
template <class T, hs::enable_if_t<hs::is_integral_v<T>, int> = 0>
constexpr int ones(T value) {
  return hs::popcount(static_cast<hs::make_unsigned_t<T>>(value));
}
static_assert(ones(255) == 8);
static_assert(hs::countl_zero(0xffU) == 24);
static_assert(hs::rotl(0x12345678U, 8) == 0x34567812U);
static_assert(hs::byteswap(0x12345678U) == 0x78563412U);
static_assert(hs::bit_cast<unsigned>(1.0F) == 0x3f800000U);
static_assert(hs::numeric_limits<signed char>::max() == 127);

void log(const char *what, hs::source_location here = hs::source_location::current()) {
  std::printf("line %d: %s\n", static_cast<int>(here.line()), what);
}

int main() { log("no macro needed"); }
```

```text
line 30: no macro needed
```

## Several threads

An `atomic` can be read and written by all threads at once. A thread can also sleep until it
changes, which costs nothing while it waits.

```cpp
#include <cstdio>
#include <headstart/atomic.hpp>

namespace hs = headstart;

constexpr int count_to(int end) {
  hs::atomic<int> number = 0;
  while (number.fetch_add(1) + 1 != end) {
  }
  return number;
}
static_assert(count_to(10) == 10); // while compiling there is only one thread

int main() {
  hs::atomic<bool> done = false;
  done.store(true);
  done.notify_all();  // wakes everybody who waits for it
  done.wait(false);   // goes on at once, because it isn't false any more
  std::puts("done");
}
```

```text
done
```

What is larger than that gets a `mutex`, which only one thread at a time can lock. With a
`condition_variable` a thread sleeps until another one has something for it. A constant has only one
thread, so a new one does all of its work at once there.

```cpp
#include <cstdio>
#include <headstart/condition_variable.hpp>
#include <headstart/deque.hpp>
#include <headstart/mutex.hpp>
#include <headstart/thread.hpp>

namespace hs = headstart;

class mailbox {
public:
  constexpr void post(int letter) {
    const hs::lock_guard<hs::mutex> lock(mutex_); // unlocks at the end of the function
    letters_.push_back(letter);
    came_.notify_one();
  }
  constexpr int take() {
    hs::unique_lock<hs::mutex> lock(mutex_);
    came_.wait(lock, [this] { return !letters_.empty(); }); // unlocks while it sleeps
    const int letter = letters_.front();
    letters_.pop_front();
    return letter;
  }

private:
  hs::mutex mutex_;
  hs::condition_variable came_;
  hs::deque<int> letters_;
};

constexpr int send(int letters) {
  mailbox box;
  hs::thread writer([&box, letters] {
    for (int letter = 1; letter <= letters; ++letter) {
      box.post(letter);
    }
  });
  int sum = 0;
  for (int i = 0; i < letters; ++i) {
    sum += box.take();
  }
  writer.join();
  return sum;
}
static_assert(send(3) == 6); // with its locks, while compiling

int main() { std::printf("%d\n", send(100)); }
```

```text
5050
```

Whoever works for long looks at a `stop_token` from time to time. A `stop_callback` runs as soon as
somebody asks to stop, for example to wake a thread that sleeps.

```cpp
#include <cstdio>
#include <headstart/stop_token.hpp>

namespace hs = headstart;

int count_steps(hs::stop_source &source) {
  const hs::stop_token token = source.get_token();
  int steps = 0;
  while (!token.stop_requested()) {
    if (++steps == 3) {
      source.request_stop(); // most of the time another thread does this
    }
  }
  return steps;
}

int main() {
  hs::stop_source source;
  const hs::stop_callback goodbye(source.get_token(), [] { std::puts("tidying up"); });
  std::printf("%d steps\n", count_steps(source));
}
```

```text
tidying up
3 steps
```
