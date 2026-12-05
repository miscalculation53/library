#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/prime/sieve/eratosthenes.hpp"

int main()
{
  constexpr int block = 30 * (1 << 15), limit = 2 * block + 37;
  vc<unsigned char> prime(limit + 1, 1);
  prime[0] = prime[1] = 0;
  for (int p = 2; p <= limit / p; ++p)
    if (prime[p])
      for (int x = p * p; x <= limit; x += p) prime[x] = 0;
  vc<int> expected;
  for (int x = 2; x <= limit; ++x) if (prime[x]) expected.push_back(x);

  const auto small = Eratosthenes::primes<i128>(31);
  static_assert(is_same_v<decltype(*small.begin()), i128>);
  auto old = small.begin();
  for (int n : {-3, 0, 1, 2, 3, 5, 7, 29, 30, 31, 48, 49, 50, 120, 121,
                block - 1, block, block + 1, limit})
  {
    const auto ps = Eratosthenes::primes<int>(n);
    const auto last = upper_bound(expected.begin(), expected.end(), n);
    assert(ps.size<size_t>() == size_t(last - expected.begin()));
    assert(equal(ps.begin(), ps.end(), expected.begin(), last));
    if (!ps.empty()) assert(ps[ps.size() - 1] == *(last - 1));
  }
  assert(*old++ == 2 && *old == 3 && small.size() == 11 && small[10] == 31);
  assert(!Eratosthenes::is_prime(-7));
  for (int x = 0; x <= limit; ++x) assert(Eratosthenes::is_prime(x) == bool(prime[x]));
  assert(Eratosthenes::lpf_limit() == 0);
  const vc<PrimePower<int>> factors = Eratosthenes::factorize(1001);
  assert((factors == vc<PrimePower<int>>{{7, 1, 7}, {11, 1, 11}, {13, 1, 13}}));
  assert(Eratosthenes::lpf_limit() == 1001);
  Eratosthenes::reserve(3 * limit);
  Eratosthenes::primes(3 * limit);
  assert(Eratosthenes::lpf_limit() == 1001);
  for (int n = 0; n < 240; ++n)
    assert(Eratosthenes::primes(n).size() == upper_bound(expected.begin(), expected.end(), n) - expected.begin());
  PRINT("Hello World");
}
