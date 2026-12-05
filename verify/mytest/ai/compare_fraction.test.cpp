#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#if defined(__GNUC__)
#pragma GCC diagnostic error "-Wdeprecated-declarations"
#endif

#include "math/compare_fraction.hpp"
#include "math/rational.hpp"
#include <boost/multiprecision/cpp_int.hpp>

using Big = boost::multiprecision::cpp_int;

template <class A, class B, class C, class D> void check(A a, B b, C c, D d)
{
  Big x(a), y(b), z(c), w(d);
  if (y < 0) x = -x, y = -y;
  if (w < 0) z = -z, w = -w;
  Big difference = x * w - z * y;
  int expected = int(difference > 0) - int(difference < 0);
  assert(compare_fraction(a, b, c, d) == expected);
  assert(compare_fraction(c, d, a, b) == -expected);
  if constexpr (is_same_v<A, B> && is_same_v<A, C> && is_same_v<A, D>)
  {
    if (b > 0 && d > 0)
    {
      Rational<A> lhs(a, b), rhs(c, d);
      assert((lhs < rhs) == (expected < 0));
      assert((lhs == rhs) == (expected == 0));
    }
  }
}

static_assert(compare_fraction(1, 3, 2, 5) == -1);
static_assert(compare_fraction(1, -2, -2, 4) == 0);
static_assert(compare_fraction(0, -3, 0ULL, 7ULL) == 0);
static_assert(compare_fraction(-1, 1, 1u, 1u) == -1);
static_assert(compare_fraction((u128(1) << 100) + 1, u128(1) << 100,
                              u128(1) << 100, (u128(1) << 100) - 1) == -1);

int main()
{
  for (int a = -8; a <= 8; ++a) for (int b = -8; b <= 8; ++b)
    for (int c = -8; c <= 8; ++c) for (int d = -8; d <= 8; ++d)
      if (b && d) check(a, b, c, d);
  mt19937_64 rng(20261126);
  auto wide = [&] { return (u128(rng()) << 64) | rng(); };
  for (int i = 0; i < 25000; ++i)
  {
    u128 a = wide(), b = wide() | 1, c = wide(), d = wide() | 1;
    check(a, b, c, d);
    i128 x = i128(a >> 2), y = i128(b >> 2) + 1, z = i128(c >> 2), w = i128(d >> 2) + 1;
    if (i & 1) x = -x;
    if (i & 2) y = -y;
    if (i & 4) z = -z;
    if (i & 8) w = -w;
    check(x, y, z, w);
    check(x, b, c, w);
  }
  check(numeric_limits<i128>::min(), -1, numeric_limits<u128>::max(), 1);
  check(numeric_limits<i128>::min(), numeric_limits<i128>::min(), 1, 1);
  u128 a = 1, b = 1;
  while (b <= (numeric_limits<u128>::max() - a) / 2)
  {
    check(a, b, b, a + b);
    auto c = a + b; a = b; b = c;
  }
  PRINT("Hello World");
}
