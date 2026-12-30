#include "check.hpp"

#include <headstart/bitset.hpp>

namespace hs = headstart;

CONSTEXPR_TEST(bitset, begins_with_a_number) {
  constexpr hs::bitset<8> none;
  static_assert(none.none() && !none.any() && !none.all() && none.size() == 8);
  constexpr hs::bitset<8> bits = 0b1010;
  CHECK(bits[1] && bits[3] && !bits[0] && !bits.test(7));
  CHECK(bits.count() == 2 && bits.any() && bits.to_ulong() == 10);
  CHECK_EQ(hs::bitset<4>(0xff).to_ullong(), 15U); // The rest has no place.
  CHECK_EQ(hs::bitset<100>(~0ULL).count(), 64U);
  CHECK(hs::bitset<64>(~0ULL).all() && !hs::bitset<65>(~0ULL).all());
  CHECK(hs::bitset<0>(5).none() && hs::bitset<0>(5).all());
}

CONSTEXPR_TEST(bitset, changes_single_bits) {
  hs::bitset<70> bits;
  bits.set(69).set(3).set(4, false);
  CHECK(bits.count() == 2 && bits[69] && bits[3]);
  bits[64] = true;
  bits[3] = bits[4];
  CHECK(bits[64] && !bits[3] && ~bits[3]);
  bits[0].flip();
  bits.flip(1).reset(69);
  CHECK(bits[0] && bits[1] && !bits[69] && bits.count() == 3);
  CHECK_EQ((~bits).count(), 67U);
  bits.set();
  CHECK(bits.all() && bits.count() == 70);
  bits.flip();
  CHECK(bits.none());
  bits.set().reset();
  CHECK(bits.none());
}

CONSTEXPR_TEST(bitset, combines_and_moves) {
  constexpr hs::bitset<8> a = 0b1100;
  constexpr hs::bitset<8> b = 0b1010;
  CHECK((a & b) == 0b1000 && (a | b) == 0b1110 && (a ^ b) == 0b0110);
  CHECK(a != b && a == a && (~a).to_ulong() == 0b11110011);
  CHECK((a << 2) == 0b110000 && (a >> 2) == 0b11 && (a << 5) == 0b10000000);
  CHECK((a << 8).none() && (a >> 8).none() && (a << 0) == a && (a >> 0) == a);
  CHECK((a << 1000).none() && (a >> 1000).none());
  hs::bitset<8> c = a;
  c &= b;
  c |= 1;
  c ^= 0b11;
  c <<= 1;
  c >>= 2;
  CHECK_EQ(c.to_ulong(), 0b101U);
}

/// Compares each bit of a row that was moved both ways.
template <hs::size_t N>
constexpr bool moves_by(const hs::bitset<N> &bits, hs::size_t by) {
  const auto up = bits << by;
  const auto down = bits >> by;
  for (hs::size_t i = 0; i < N; ++i) {
    if (up[i] != (i >= by && bits[i - by]) ||
        down[i] != (i + by < N && bits[i + by])) {
      return false;
    }
  }
  return true;
}
/// Moves a pattern over the borders of the numbers.
template <hs::size_t N> constexpr bool moves_each_bit() {
  hs::bitset<N> bits;
  for (hs::size_t i = 0; i < N; i += 1 + i % 7) {
    bits.set(i);
  }
  for (const unsigned by : {0U, 1U, 63U, 64U, 65U, 127U, 128U, 150U}) {
    if (!moves_by(bits, by)) {
      return false;
    }
  }
  return true;
}
CONSTEXPR_TEST(bitset, moves_over_the_borders_of_numbers) {
  CHECK(moves_each_bit<64>());
  CHECK(moves_each_bit<65>());
  CHECK(moves_each_bit<128>());
  CHECK(moves_each_bit<150>());
}

CONSTEXPR_TEST(bitset, reads_a_text) {
  constexpr hs::bitset<6> bits("1010");
  static_assert(bits.to_ulong() == 10);
  CHECK_EQ(hs::bitset<3>("11011").to_ulong(), 6U); // the first three
  CHECK_EQ(hs::bitset<8>("1011", 2).to_ulong(), 2U);
  CHECK_EQ(hs::bitset<8>("xyyx", 4, 'y', 'x').to_ulong(), 9U);
  CHECK_EQ(hs::bitset<8>(hs::string_view("__101"), 2).to_ulong(), 5U);
  CHECK_EQ(hs::bitset<8>(u"101").to_ulong(), 5U);
  CHECK_EQ(hs::bitset<8>("").to_ulong(), 0U);
}
CONSTEXPR_20_TEST(bitset, writes_a_text) {
  const hs::bitset<5> bits = 0b1010;
  CHECK(bits.to_string() == "01010");
  CHECK(bits.to_string('.', 'x') == ".x.x.");
  CHECK(bits.to_string<wchar_t>() == L"01010");
  CHECK(hs::bitset<0>().to_string().empty());
  CHECK(hs::bitset<5>(hs::string("xx01010"), 2) == bits);
  CHECK(hs::bitset<100>(hs::string(70, '1')).count() == 70);
}

CONSTEXPR_TEST(bitset, has_a_hash) {
  using hash = hs::hash<hs::bitset<70>>;
  hs::bitset<70> bits = 5;
  const hs::size_t before = hash()(bits);
  CHECK_EQ(before, hash()(5));
  bits.set(69);
  CHECK(hash()(bits) != before);
}

#if HEADSTART_EXCEPTIONS
// A constant can catch an exception only in C++26.
TEST(bitset, throws_at_what_it_can_not_hold) {
  int thrown = 0;
  const auto refuses = [&](auto error, auto action) {
    try {
      action();
    } catch (const typename decltype(error)::type &) {
      ++thrown;
    }
  };
  hs::bitset<70> bits;
  refuses(hs::type_identity<hs::out_of_range>(), [&] { bits.set(70); });
  refuses(hs::type_identity<hs::out_of_range>(), [&] { bits.reset(70); });
  refuses(hs::type_identity<hs::out_of_range>(), [&] { bits.flip(70); });
  refuses(hs::type_identity<hs::out_of_range>(),
          [&] { static_cast<void>(bits.test(70)); });
  refuses(hs::type_identity<hs::invalid_argument>(),
          [] { static_cast<void>(hs::bitset<4>("0000002")); });
  refuses(hs::type_identity<hs::out_of_range>(),
          [] { static_cast<void>(hs::bitset<4>(hs::string("01"), 3)); });
  bits.set(64);
  refuses(hs::type_identity<hs::overflow_error>(),
          [&] { static_cast<void>(bits.to_ullong()); });
  CHECK_EQ(thrown, 7);
}
#endif
