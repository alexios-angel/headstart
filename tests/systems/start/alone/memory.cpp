// new and delete, also from several places at once.
#include "alone.hpp"
#include <headstart/algorithm.hpp>
#include <headstart/map.hpp>
#include <headstart/string.hpp>
#include <headstart/vector.hpp>

namespace {

using bytes = unsigned char;
struct alignas(256) wide {
  int value = 7;
};

template <class T> bool is_aligned(const T *place, alone::size_t to) {
  return reinterpret_cast<alone::size_t>(place) % to == 0;
}

/// Gets blocks of many sizes and fills them. Then none may have written into
/// another one.
void blocks_of_all_sizes() {
  static bytes *blocks[600];
  alone::size_t sizes[600];
  for (int i = 0; i < 600; ++i) {
    sizes[i] = i < 500 ? static_cast<alone::size_t>(i)
                       : static_cast<alone::size_t>(i) * 4001;
    blocks[i] = new bytes[sizes[i]];
    CHECK(is_aligned(blocks[i], 16));
    memset(blocks[i], i, sizes[i]);
  }
  for (int i = 0; i < 600; ++i) {
    bool good = true;
    for (alone::size_t at = 0; at < sizes[i]; ++at) {
      good = good && blocks[i][at] == static_cast<bytes>(i);
    }
    CHECK(good);
    delete[] blocks[i];
  }
}

void a_block_is_used_again() {
  int *const first = alone::hidden(new int(5));
  delete first;
  int *const second = alone::hidden(new int(6));
  CHECK(first == second && *second == 6);
  delete second;
  delete alone::hidden(static_cast<int *>(nullptr));
}

void large_alignment() {
  auto *const one = alone::hidden(new wide);
  auto *const some = alone::hidden(new wide[3]);
  CHECK(is_aligned(one, 256) && is_aligned(some, 256));
  CHECK(one->value == 7 && some[2].value == 7);
  delete one;
  delete[] some;
}

void more_than_there_is() {
  const auto &quiet = headstart::detail::no_exception();
  CHECK(::operator new(alone::hidden(~alone::size_t(0)), quiet) == nullptr);
  CHECK(::operator new(alone::hidden(~alone::size_t(0) / 5), quiet) == nullptr);
}

void containers() {
  headstart::vector<headstart::string> texts;
  for (int i = 0; i < 300; ++i) {
    texts.push_back(headstart::string(40, static_cast<char>('a' + i % 7)));
  }
  headstart::stable_sort(texts.begin(), texts.end());
  CHECK(texts.size() == 300 && texts.front()[39] == 'a');
  CHECK(texts.back()[0] == 'g');
  headstart::map<headstart::string, int> counts;
  for (const auto &text : texts) {
    ++counts[text];
  }
  CHECK(counts.size() == 7 && counts.begin()->second == 43);
}

} // namespace

int main() {
  blocks_of_all_sizes();
  a_block_is_used_again();
  large_alignment();
  more_than_there_is();
  containers();
  return alone::wrong;
}
