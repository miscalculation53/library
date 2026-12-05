#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/prime/sieve/eratosthenes.hpp"
#include "math/prime/large/factorize.hpp"

void test_primes()
{
  auto trial_primes = [](int n)
  {
    vc<int> res;
    for (int p = 2; p <= n; p++)
    {
      bool prime = true;
      for (int d = 2; d <= p / d; d++) if (p % d == 0) prime = false;
      if (prime) res.push_back(p);
    }
    return res;
  };
  for (int limit : {-7, 0, 1, 2, 3, 4, 7, 11, 12, 97, 250})
  {
    const auto ps = Eratosthenes::primes(limit);
    static_assert(is_same_v<decltype(*ps.begin()), ll>);
    static_assert(is_same_v<decltype(ps[0]), ll>);
    static_assert(is_same_v<decltype(ps.size()), ll>);
    static_assert(is_same_v<decltype(ps.size<int>()), int>);
    static_assert(is_same_v<decltype(ps.size<size_t>()), size_t>);
    const auto expected = trial_primes(limit);
    assert(ps.size<size_t>() == expected.size() && ps.empty() == expected.empty());
    assert(vc<int>(ps.begin(), ps.end()) == expected);
    for (size_t i = 0; i < ps.size<size_t>(); i++) assert(ps[i] == expected[i]);
    const auto ints = Eratosthenes::primes<int>(limit);
    static_assert(is_same_v<decltype(*ints.begin()), int>);
    static_assert(is_same_v<decltype(ints[0]), int>);
    static_assert(is_same_v<decltype(ints.size()), ll>);
    static_assert(is_same_v<typename decltype(ints.begin())::value_type, int>);
    assert(ints.size<int>() == int(expected.size()));
    assert(vc<int>(ints.begin(), ints.end()) == expected);
  }

  const auto ps = Eratosthenes::primes(37), copied = ps;
  const auto unsigned_primes = Eratosthenes::primes<ull>(37);
  static_assert(is_same_v<decltype(*unsigned_primes.begin()), ull>);
  static_assert(is_same_v<decltype(unsigned_primes[0]), ull>);
  auto it = ps.begin();
  Eratosthenes::reserve(4096);
  assert(*it++ == 2 && *it == 3);
  assert(vc<int>(copied.begin(), copied.end()) == trial_primes(37));
  assert(vc<int>(unsigned_primes.begin(), unsigned_primes.end()) == trial_primes(37));
  vc<int> actual;
  for (int p : ps)
  {
    // ループ内での再確保と、上限が異なる範囲の入れ子。
    Eratosthenes::is_prime(10007);
    actual.push_back(p);
    const auto inner = Eratosthenes::primes(p);
    assert(vc<int>(inner.begin(), inner.end()) == trial_primes(p));
  }
  assert(actual == trial_primes(37));
  assert(ps.size<size_t>() == actual.size());
  const int prepared = Eratosthenes::lpf_limit();
  assert(Eratosthenes::primes(1).empty());
  assert(Eratosthenes::primes(10).size() == 4);
  assert(Eratosthenes::lpf_limit() == prepared);

  const auto large = Eratosthenes::primes(100000);
  const auto p = large[large.size() - 1];
  assert(p * p > INT_MAX);
}

void test1()
{
  const ll N = 10000;
  rep(n, 1, N + 1)
  {
    vc<PrimePower<ll>> fac1 = Eratosthenes::factorize<ll>(n);
    vc<PrimePower<ll>> fac2 = factorize(n);
    assert(fac1 == fac2);
  }
}

void test_lpf()
{
  static_assert(is_same_v<decltype(Eratosthenes::lpf(2)), optional<PrimePower<int>>>);
  static_assert(is_same_v<decltype(Eratosthenes::lpf<ull>(2)), optional<PrimePower<ull>>>);
  assert(!Eratosthenes::lpf(1));
  assert(!Eratosthenes::lpf<ull>(1));
  for (int n = 2; n <= 10000; ++n)
  {
    int p = 2;
    while (n % p) ++p;
    int e = 0, pe = 1, remaining = n;
    while (remaining % p == 0) remaining /= p, ++e, pe *= p;
    const auto factor = Eratosthenes::lpf(n);
    assert(factor && *factor == PrimePower<int>(p, e, pe));
    assert(Eratosthenes::lpf<ull>(n) == optional<PrimePower<ull>>(PrimePower<ull>(p, e, pe)));
    assert(Eratosthenes::is_prime(n) == (p == n));
  }
}

void test_shared_prime_powers()
{
  for (int x : {45, 63, 99})
    assert((Eratosthenes::lpf<i128>(x) == PrimePower<i128>(3, 2, 9)));
  const auto table = Eratosthenes::lpf_table(100);
  const auto table_copy = table;
  auto saved = Eratosthenes::factorize<i128>(27 * 25 * 7).begin();
  const auto copied = saved++;
  Eratosthenes::lpf_table(4782969);
  assert((table[45] == PrimePower<int>(3, 2, 9) && table_copy[99] == table[45]));
  assert((*copied == PrimePower<i128>(3, 3, 27)));
  assert((*saved++ == PrimePower<i128>(5, 2, 25)));
  assert((*saved == PrimePower<i128>(7, 1, 7)));
  for (int p : {2, 3, 5, 7, 97, 997})
  {
    ll pe = p;
    for (int e = 1; pe <= 4782969; ++e, pe *= p)
    {
      const auto q = PrimePower<int>(p, e, int(pe));
      assert(Eratosthenes::lpf(int(pe)) == q);
      assert(Eratosthenes::Omega(int(pe)) == e);
      assert(Eratosthenes::is_prime(int(pe)) == (e == 1));
    }
  }
}

int main()
{
  const auto initial = Eratosthenes::lpf_table(131108);
  const auto old_primes = Eratosthenes::primes(73);
  const auto old_factor = Eratosthenes::factorize(945).begin();
  int count = 0;
  for (int x = 2; x <= 131108; ++x)
  {
    const bool prime = initial[x].p == x;
    assert(Eratosthenes::is_prime(x) == prime);
    count += prime;
    if (x % 4096 == 0 || x == 131108)
      assert(Eratosthenes::primes(x).size() == count);
  }
  Eratosthenes::lpf_table(300000);
  Eratosthenes::primes(1000000);
  assert(old_primes.size() == 21 && old_primes[20] == 73);
  assert((*old_factor == PrimePower<int>(3, 3, 27)));
  assert((initial[131072] == PrimePower<int>(2, 17, 131072)));
  test_lpf();
  test_primes();
  test1();
  test_shared_prime_powers();

  PRINT("Hello World");
}
