#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "utils/sum_products_divmod.hpp"
#include <boost/multiprecision/cpp_int.hpp>

using Big = boost::multiprecision::cpp_int;
static_assert(sum_products_divmod(7, -11, 5, 3, 9) == pair<int, int>(-7, 1));

template <class I> void check(I a, I b, I c, I d, I m)
{
  Big n = Big(a) * b + Big(c) * d, q = n / m, r = n % m;
  if (r < 0) --q, r += m;
  if (q < Big(numeric_limits<I>::min()) || q > Big(numeric_limits<I>::max())) return;
  auto actual = sum_products_divmod(a, b, c, d, m);
  assert(Big(actual.first) == q && Big(actual.second) == r);
}

template <class I> void test()
{
  const I high = numeric_limits<I>::max(), low = numeric_limits<I>::min();
  for (I a : {low, I(low + 1), I(-1), I(0), I(1), I(high - 1), high})
    for (I b : {low, I(-1), I(0), I(1), high})
      for (I m : {I(1), I(2), I(high / 2), high})
      {
        I opposite = b == low ? high : I(-b);
        check(a, b, a, opposite, m);
        check(a, b, I(-1), I(-1), m);
        check(a, a, b, opposite, m);
      }
  mt19937_64 rng(20261129);
  auto draw = [&]() { return wrapping_cast<I>((u128(rng()) << 64) | rng()); };
  for (int i = 0; i < 10000; ++i)
  {
    I a = draw(), b = draw(), c = draw(), d = draw();
    I m = I(unsigned_abs(draw()) % make_unsigned_ext_t<I>(high)) + 1;
    check(a, b, c, d, m);
    if (a != low && b != low) check(a, b, I(-a), b, m);
    if (a > low + 1 && b != low) check(a, b, I(1 - a), b, m);
  }
}

int main()
{
  for (int a = -10; a <= 10; ++a) for (int b = -10; b <= 10; ++b)
    for (int c = -4; c <= 4; ++c) for (int m = 1; m <= 10; ++m)
      check<signed char>(a, b, c, 1, m);
  test<signed char>(); test<short>(); test<int>(); test<ll>(); test<i128>();
  cout << "Hello World\n";
}
