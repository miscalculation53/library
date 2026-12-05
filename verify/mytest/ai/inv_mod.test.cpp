#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/inv_mod.hpp"
#include "math/modint/modint.hpp"
#include <boost/multiprecision/cpp_int.hpp>

using Big = boost::multiprecision::cpp_int;

#if __cplusplus >= 202002L
static_assert(inv_mod(3, 7) == 5);
static_assert(inv_mod(-3, 7u) == 2);
static_assert(!inv_mod(6, 9));
static_assert(inv_mod(0, 1) == 0);
static_assert(inv_mod<int>(u128(1) << 100, 7) == 4);
#endif
static_assert(is_same_v<decltype(inv_mod(3u, 7)), optional<ll>>);

template <class T, class A, class M>
void check(A a, M m)
{
  const auto inverse = inv_mod<T>(a, m);
  Big x = a, mod = m;
  x %= mod;
  if (x < 0) x += mod;
  Big r = x, s = mod;
  while (s != 0)
  {
    Big next = r % s;
    r = s;
    s = next;
  }
  assert(bool(inverse) == (r == 1));
  if (inverse)
  {
    const Big y = *inverse;
    assert(0 <= y && y < mod);
    assert((x * y - 1) % mod == 0);
  }
}

int main()
{
  for (int m = 1; m <= 80; ++m)
    for (int a = -160; a <= 160; ++a)
    {
      optional<ll> expected;
      for (int x = 0; x < m; ++x)
        if ((a * x - 1) % m == 0) expected = x;
      assert(inv_mod(a, m) == expected);
      check<int>(a, uint(m));
    }

  check<ll>(LLONG_MIN, 1'000'000'007u);
  check<ll>((u128(1) << 127) + 12345, 1'000'000'007);
  check<i128>(-((i128(1) << 110) + 17), (u128(1) << 100) + 3);
  check<i128>((u128(1) << 120) + 5, (i128(1) << 90) + 7);
  mt19937_64 rng(20261129);
  for (int i = 0; i < 3000; ++i)
  {
    const ull m = 1 + rng() % (1ULL << 60);
    check<ll>(rng(), m);
    check<ll>(-ll(rng() >> 1), m);
    check<i128>((u128(rng()) << 64) | rng(), (u128(1) << 100) + rng());
  }

  dynamic_modint32<47>::set_mod(101);
  const dynamic_modint32<47> a = 37;
  dynamic_modint32<INT_MIN>::set_mod(103);
  dynamic_modint64<INT_MIN>::set_mod(107);
  dynamic_modint64_odd<INT_MIN>::set_mod(109);
  assert(inv_mod(5, 12) == 5);
  assert(!inv_mod(4, 12));
  assert(dynamic_modint32<47>::mod() == 101 && a.val() == 37);
  assert(dynamic_modint32<INT_MIN>::mod() == 103);
  assert(dynamic_modint64<INT_MIN>::mod() == 107);
  assert(dynamic_modint64_odd<INT_MIN>::mod() == 109);

  PRINT("Hello World");
}
