#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/prime/sieve/eratosthenes.hpp"

vc<ll> trial_divisors(ll n)
{
  vc<ll> res;
  for (ll d = 1; d <= n / d; d++)
    if (n % d == 0)
    {
      res.push_back(d);
      if (d != n / d) res.push_back(n / d);
    }
  sort(res.begin(), res.end());
  return res;
}

vc<PrimePower<int>> trial_factorize(int n)
{
  vc<PrimePower<int>> res;
  for (int p = 2; p <= n / p; p++)
    if (n % p == 0)
    {
      int e = 0, pe = 1;
      do n /= p, e++, pe *= p;
      while (n % p == 0);
      res.emplace_back(p, e, pe);
    }
  if (n > 1) res.emplace_back(n, 1, n);
  return res;
}

template <class P>
void check_factorization(int n, const vc<PrimePower<int>> &expected)
{
  const auto actual = Eratosthenes::factorize<P>(n);
  static_assert(FactorizationRange<remove_cv_t<decltype(actual)>>);
  const vc<PrimePower<P>> materialized = actual;
  assert(materialized == vc<PrimePower<P>>(expected.begin(), expected.end()));
}

template <class P>
void check_divisors(const vc<PrimePower<int>> &base, const vc<ll> &expected)
{
  const vc<PrimePower<P>> fac(base.begin(), base.end());
  auto sorted_function = &divisors_sorted<P>;
  static_assert(is_same_v<decltype(sorted_function), vc<ll> (*)(const vc<PrimePower<P>> &)>);
  assert(sorted_function(fac) == expected);
  auto actual = divisors_unsorted(fac);
  sort(actual.begin(), actual.end());
  assert(actual == expected);
  auto copy = fac;
  reverse(copy.begin(), copy.end());
  assert(divisors_sorted(copy) == expected);
  actual = divisors_unsorted(std::move(copy));
  sort(actual.begin(), actual.end());
  assert(actual == expected);
}

template <class P>
void check_wide()
{
  const vc<PrimePower<P>> fac{{2, 40, P(1) << 40}, {3, 10, 59049}};
  const ll n = (1LL << 40) * 59049;
  const auto sorted = divisors_sorted(fac);
  assert(sorted.size() == 451 && sorted.front() == 1 && sorted.back() == n);
  assert(is_sorted(sorted.begin(), sorted.end()));
  assert(adjacent_find(sorted.begin(), sorted.end()) == sorted.end());
  for (ll d : sorted) assert(n % d == 0);
  auto unsorted = divisors_unsorted(fac);
  sort(unsorted.begin(), unsorted.end());
  assert(unsorted == sorted);
}

int main()
{
  Eratosthenes::reserve(1000000);
  for (int n = 1; n <= 10000; n++)
  {
    const auto fac = trial_factorize(n);
    const auto expected = trial_divisors(n);
    check_factorization<int>(n, fac);
    check_divisors<int>(fac, expected);
  }
  mt19937 rng(20261123);
  for (int t = 0; t < 2000; t++)
  {
    const int n = 1 + rng() % 1000000;
    const auto fac = trial_factorize(n);
    const auto expected = trial_divisors(n);
    check_factorization<uint>(n, fac);
    check_factorization<ll>(n, fac);
    check_factorization<ull>(n, fac);
    check_factorization<i128>(n, fac);
    check_factorization<u128>(n, fac);
    check_divisors<uint>(fac, expected);
    check_divisors<ll>(fac, expected);
    check_divisors<ull>(fac, expected);
    check_divisors<i128>(fac, expected);
    check_divisors<u128>(fac, expected);
  }
  const vc<PrimePower<int>> many{{2, 1}, {3, 1}, {5, 1}, {7, 1}, {11, 1}, {13, 1}, {17, 1}};
  const vc<PrimePower<int>> many_actual = Eratosthenes::factorize(510510);
  assert(many_actual == many);
  assert(divisors_sorted<int>({}) == vc<ll>({1}));
  assert(divisors_unsorted<int>({}) == vc<ll>({1}));
  assert(divisors_sorted<int>({{2, 2, 4}, {3, 1, 3}}) == vc<ll>({1, 2, 3, 4, 6, 12}));
  assert(divisors_sorted<int>({{2, 0, 1}, {3, 2, 9}, {5, 0, 1}}) == vc<ll>({1, 3, 9}));
  check_wide<ll>();
  check_wide<ull>();
  check_wide<i128>();
  check_wide<u128>();
  PRINT("Hello World");
}
