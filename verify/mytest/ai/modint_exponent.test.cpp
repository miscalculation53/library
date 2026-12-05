#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/modint/modint_exponent.hpp"
#include <boost/multiprecision/cpp_int.hpp>

using boost::multiprecision::cpp_int;

cpp_int exact_integer(u128 x)
{
  cpp_int res = ull(x >> 64);
  res <<= 64;
  res += ull(x);
  return res;
}

cpp_int exact_power(cpp_int a, ull b)
{
  cpp_int res = 1;
  while (b)
  {
    if (b & 1) res *= a;
    b >>= 1;
    if (b) a *= a;
  }
  return res;
}

int bit_length(const cpp_int &x)
{
  return x == 0 ? 0 : int(boost::multiprecision::msb(x)) + 1;
}

template <class E>
void check(const E &actual, const cpp_int &expected)
{
  assert(actual.val() == (expected % E::mod()).template convert_to<decltype(E::mod())>());
  assert(actual.is_zero() == (expected == 0));
}

void exhaustive_small()
{
  using E = ExponentModint<dynamic_modint32<71001>>;
  for (int m = 1; m <= 48; m++)
  {
    E::set_mod(m);
    E::precompute();
    for (int a = 0; a <= 10; a++)
      for (int b = 0; b <= 8; b++)
      {
        E x = a, y = b;
        const cpp_int ax = a, by = b;
        check(x + y, ax + by);
        check(x * y, ax * by);
        check(x.pow(y), exact_power(ax, b));
        for (int c = 0; c <= 3; c++)
        {
          const cpp_int exponent = exact_power(by, c);
          check(x.pow(y.pow(c)), exact_power(ax, exponent.convert_to<ull>()));
          check((x.pow(y) + y).pow(c), exact_power(exact_power(ax, b) + by, c));
        }
      }
  }
}

template <class mint>
void test_integers()
{
  using E = ExponentModint<mint>;
  static_assert(is_same_v<decltype(E::mod()), decltype(mint::mod())>);
  static_assert(is_same_v<decltype(declval<const E &>().val()), decltype(mint::mod())>);
  static_assert(is_copy_constructible_v<E> && is_copy_assignable_v<E>);
  static_assert(is_move_constructible_v<E> && is_move_assignable_v<E>);
  const u128 wide = (u128(1) << 121) + (u128(1) << 73) + 123456789;
  const i128 signed_wide = (i128(1) << 113) + 987654321;
  const vc<u128> values{0, 1, 2, 3, 63, 64, 65, 1000000007,
                       u128(mint::mod()), u128(mint::mod()) + 1,
                       (u128(1) << 64) + 17, wide, u128(signed_wide)};
  check(E(), 0);
  check(E(false), 0);
  check(E(true), 1);
  check(E(char(7)), 7);
  check(E(static_cast<signed char>(8)), 8);
  check(E(static_cast<unsigned char>(9)), 9);
  check(E(short(10)), 10);
  check(E(static_cast<unsigned short>(11)), 11);
  check(E(int(12)), 12);
  check(E(uint(13)), 13);
  check(E(long(14)), 14);
  check(E(static_cast<unsigned long>(15)), 15);
  check(E(ll(16)), 16);
  check(E(ull(17)), 17);
  check(E(signed_wide), exact_integer(signed_wide));
  const volatile i128 volatile_value = signed_wide;
  check(E(volatile_value), exact_integer(signed_wide));
  for (u128 a : values)
  {
    const cpp_int ax = exact_integer(a);
    E x = a;
    check(x, ax);
    check(7 + x, ax + 7);
    check(x + 7, ax + 7);
    check(7 * x, ax * 7);
    check(x * 7, ax * 7);
    check(x.pow(0), 1);
    check(x.pow(1), ax);
    check(x.pow(2), ax * ax);
    E copy = x;
    copy += copy;
    check(copy, ax + ax);
    copy = x;
    copy *= copy;
    check(copy, ax * ax);
    E moved = move(copy);
    check(moved, ax * ax);
    copy = move(moved);
    check(copy, ax * ax);
    check(x, ax);
    const E &ref = x;
    check(ref + ref, ax + ax);
    check(ref * ref, ax * ax);
    for (u128 b : values)
    {
      const cpp_int by = exact_integer(b);
      const E y = b;
      check(x + y, ax + by);
      check(x * y, ax * by);
      E assign = x;
      assign += y;
      check(assign, ax + by);
      assign = x;
      assign *= y;
      check(assign, ax * by);
      if (a <= 1) check(x.pow(y), a == 0 && b != 0 ? 0 : 1);
    }
  }
  check(E(0).pow(E(0)), 1);
  check(E(0).pow(E(wide)), 0);
  check(E(1).pow(E(wide)), 1);
  check(E(2).pow(E(2).pow(8)), exact_power(2, 256));
  check(E(2).pow(E(2).pow(0).pow(wide)), 2);
  check(E(2).pow(E(0).pow(wide)), 1);
  check(E(2).pow(E(0).pow(0)), 2);
  check(E(2).pow(E(0) * wide), 1);
  E duplicate = 3;
  check(duplicate.pow(duplicate), 27);
}

template <class mint>
void random_dags(ull seed)
{
  using E = ExponentModint<mint>;
  mt19937_64 rng(seed);
  for (int trial = 0; trial < 18; trial++)
  {
    vc<pair<E, cpp_int>> dag;
    for (int x = 0; x <= 5; x++) dag.emplace_back(E(x), cpp_int(x));
    const u128 wide = (u128(1) << 110) + rng();
    dag.emplace_back(E(wide), exact_integer(wide));
    for (int step = 0; step < 70; step++)
    {
      const auto &a = dag[rng() % dag.size()];
      const auto &b = dag[rng() % dag.size()];
      const int op = rng() % 3;
      E result;
      cpp_int expected;
      if (op == 0)
      {
        result = a.first + b.first;
        expected = a.second + b.second;
      }
      else if (op == 1)
      {
        result = a.first * b.first;
        expected = a.second * b.second;
      }
      else if (b.second <= 128 && bit_length(a.second) * b.second <= 4096)
      {
        result = a.first.pow(b.first);
        expected = exact_power(a.second, b.second.template convert_to<ull>());
      }
      else
      {
        const ull exponent = rng() % 5;
        result = a.first.pow(exponent);
        expected = exact_power(a.second, exponent);
      }
      if (bit_length(expected) > 4096) continue;
      check(result, expected);
      dag.emplace_back(move(result), move(expected));
    }
    for (const auto &[actual, expected] : dag)
    {
      check(actual, expected);
      check(actual.pow(2) + 3, expected * expected + 3);
      check(E(0).pow(actual), expected == 0 ? 1 : 0);
    }
  }
}

template <class mint>
void test_decimal_strings()
{
  using E = ExponentModint<mint>;
  string repeated;
  for (int i = 0; i < 40; i++) repeated += "1234567890";
  const vc<string> values{"0", "000", "0000001", "000000123456789012345678901234567890",
                          string(300, '0'), string(450, '9'), string(70, '0') + repeated};
  for (const string &s : values)
  {
    const size_t first = s.find_first_not_of('0');
    const cpp_int expected = first == string::npos ? cpp_int(0) : cpp_int(s.substr(first));
    const E x(s);
    check(x, expected);
    check(x + 11, expected + 11);
    check(x * 13, expected * 13);
    check(x.pow(3), exact_power(expected, 3));
    check(E(0).pow(x), expected == 0 ? 1 : 0);
    check(E(1).pow(x), 1);
    const E power = E(7).pow(x);
    const cpp_int reference = boost::multiprecision::powm(cpp_int(7), expected, cpp_int(E::mod()));
    assert(power.val() == (reference % E::mod()).template convert_to<decltype(E::mod())>());
    assert(!power.is_zero());
  }
}

template <class mint>
void run(ull seed)
{
  test_integers<mint>();
  test_decimal_strings<mint>();
  random_dags<mint>(seed);
}

void dynamic_moduli()
{
  using M32 = dynamic_modint32<71002>;
  using M64 = dynamic_modint64<71002>;
  using MOdd = dynamic_modint64_odd<71002>;
  for (int m : {1, 2, 12, 65536, 1000000007})
  {
    M32::set_mod(m);
    run<M32>(m);
    ExponentModint<M32>::set_mod(m);
    ExponentModint<M32>::precompute();
    check(ExponentModint<M32>(7).pow(9), exact_power(7, 9));
  }
  for (ll m : {1LL, 2LL, 12LL, (1LL << 32) - 1, 1LL << 32, (1LL << 32) + 1,
               1000000000000000000LL, (1LL << 61) - 1})
  {
    M64::set_mod(m);
    run<M64>(m);
  }
  for (ll m : {1LL, 9LL, 999999999999999999LL, (1LL << 61) - 1})
  {
    MOdd::set_mod(m);
    run<MOdd>(m);
  }
  using Reserved32 = dynamic_modint32<INT_MIN>;
  Reserved32::set_mod(1009 * 1013);
  const Reserved32 held32 = 12345;
  run<Reserved32>(123);
  assert(Reserved32::mod() == 1009 * 1013 && held32.val() == 12345);
  using Reserved64 = dynamic_modint64_odd<INT_MIN>;
  Reserved64::set_mod((1LL << 61) - 1);
  const Reserved64 held64 = 123456789;
  run<Reserved64>(456);
  assert(Reserved64::mod() == (1LL << 61) - 1 && held64.val() == 123456789);
}

int main()
{
  exhaustive_small();
  run<static_modint32<1>>(1);
  run<static_modint32<12>>(12);
  run<static_modint32<1000000007>>(1000000007);
  run<static_modint64<1>>(1);
  run<static_modint64<1000000000000000000LL>>(1000000000000000000LL);
  run<static_modint64<(1LL << 61) - 1>>((1LL << 61) - 1);
  run<static_modint64<(1LL << 62)>>(1LL << 62);
  dynamic_moduli();
#ifdef LOCAL
  using E = ExponentModint<static_modint32<12>>;
  cp::options::es_style = cp::types::es_style_t::no_es;
  const string zero_dump = cp::export_var(E(0));
  const string multiple_dump = cp::export_var(E(12));
  assert(zero_dump.find("mod") != string::npos);
  assert(zero_dump.find("remainder") != string::npos);
  assert(zero_dump.find("value_range") != string::npos);
  assert(zero_dump.find("residues") != string::npos);
  assert(zero_dump != multiple_dump);
  dump(E(0), E(12), E(2).pow(E(2).pow(8)));
#endif
  PRINT("Hello World");
}
