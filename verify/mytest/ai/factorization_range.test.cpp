#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/prime/sieve/segmented_sieve.hpp"
#include "math/prime/large/order_primitive_root.hpp"
#include "math/prime/large/zeta_mobius_divisor_multiple_large.hpp"

namespace adl_range_test
{
  struct Range
  {
    enum { begin, end };
    array<PrimePower<int>, 2> values{{{2, 2, 4}, {3, 1, 3}}};
    CPP_DUMP_DEFINE_DATA(values);
  };
  const PrimePower<int> *begin(const Range &range) { return range.values.data(); }
  const PrimePower<int> *end(const Range &range) { return range.values.data() + range.values.size(); }
}

vc<PrimePower<ll>> oracle_factorization(ll n)
{
  vc<PrimePower<ll>> result;
  for (ll p = 2; p <= n / p; ++p)
    if (n % p == 0)
    {
      int e = 0;
      ll pe = 1;
      do n /= p, pe *= p, ++e;
      while (n % p == 0);
      result.emplace_back(p, e, pe);
    }
  if (n > 1) result.emplace_back(n, 1, n);
  return result;
}

ll oracle_order(ll x, ll m)
{
  ll value = x % m, result = 1;
  while (value != 1) value = value * x % m, ++result;
  return result;
}

template <class A, class B>
bool equal_ranges(const A &a, const B &b)
{
  auto i = begin(a);
  auto j = begin(b);
  const auto last1 = end(a);
  const auto last2 = end(b);
  while (i != last1 && j != last2)
    if (*i++ != *j++) return false;
  return i == last1 && j == last2;
}

template <class F>
void check_range(const F &fac, const vc<PrimePower<ll>> &expected)
{
  static_assert(FactorizationRange<F>);
  static_assert(is_base_of_v<forward_iterator_tag,
                typename iterator_traits<decltype(begin(fac))>::iterator_category>
                || is_base_of_v<internal::factorization_multipass_iterator_tag,
                   typename iterator_traits<decltype(begin(fac))>::iterator_category>);
#if __cplusplus >= 202002L
  static_assert(forward_iterator<decltype(begin(fac))>);
#endif
  assert(internal::factorization_vector<ll>(fac) == expected);
  assert(internal::factorization_vector<ll>(fac) == expected);
  auto it = begin(fac), copied = it;
  if (it != end(fac))
  {
    const auto first = *it++;
    assert(*copied == first);
    ++copied;
    assert(it == copied);
  }
  const auto squared = factorized_mul(fac, fac);
  assert(squared.size() == expected.size());
  for (size_t i = 0; i < squared.size(); ++i)
  {
    assert(squared[i].p == expected[i].p && squared[i].e == 2 * expected[i].e);
    assert(i128(squared[i].pe) == i128(expected[i].pe) * expected[i].pe);
  }
}

void test_producers()
{
  static_assert(FactorizationRange<Eratosthenes::FactorRange<int>>);
#if __cplusplus >= 202002L
  static_assert(ranges::view<Eratosthenes::FactorRange<int>>);
  static_assert(ranges::borrowed_range<Eratosthenes::FactorRange<int>>);
#endif
  static_assert(sizeof(Eratosthenes::FactorRange<int>) == sizeof(int));
  static_assert(FactorizationRange<StoredFactorization<ll>>);
  static_assert(FactorizationRange<array<PrimePower<ll>, 2>>);
  static_assert(!FactorizationRange<vc<int>>);
  static_assert(!FactorizationRange<int>);
  for (int n = 1; n <= 5000; ++n)
  {
    const auto expected = oracle_factorization(n);
    const auto sieve = Eratosthenes::factorize<ll>(n);
    const auto stored = factorize(n);
    check_range(sieve, expected);
    check_range(stored, expected);
    vc<PrimePower<ll>> a = sieve, b = stored;
    assert(a == expected && b == expected);
  }
  auto iterator = Eratosthenes::factorize(12).begin();
  const auto first = *iterator;
  Eratosthenes::lpf_table(1000000);
  assert(*iterator == first && (*++iterator).p == 3);
  const ll primorial = 614889782588491410LL;
  const auto many = factorize(primorial);
  assert(many.size() == 15);
  ll product = 1;
  for (const auto &pp : many) product *= pp.pe;
  assert(product == primorial);
  for (const auto &[n, expected] : vc<pair<ll, vc<PrimePower<ll>>>>{
      {1LL << 60, {{2, 60, 1LL << 60}}},
      {(1LL << 61) - 1, {{(1LL << 61) - 1, 1, (1LL << 61) - 1}}},
      {1000000007LL * 1000000009LL, {{1000000007, 1, 1000000007}, {1000000009, 1, 1000000009}}}})
  {
    const auto fac = factorize(n);
    assert(internal::factorization_vector<ll>(fac) == expected);
  }
}

void test_storage()
{
  StoredFactorization<ll> a{{3, 1, 3}, {2, 1, 2}, {2, 1, 2}, {5, 0, 1}};
  assert(a.size() == 2 && a[0] == PrimePower<ll>(2, 2, 4));
  auto b = a;
  b.add({5, 1, 5});
  assert(a.size() == 2 && b.size() == 3);
  auto moved = std::move(b);
  assert(b.empty() && moved.size() == 3);
  b = a;
  b = b;
  const auto assign_move = [](auto &destination, auto &source) { destination = std::move(source); };
  assign_move(b, b);
  assert(b.size() == 2);
  moved = std::move(b);
  assert(b.empty() && moved.size() == 2);
  assert((StoredFactorization<ll, 0>().empty()));
  assert(PrimePower<i128>(2, 80).pe == (i128(1) << 80));
  assert(uint(PrimePower<int>(65537, 2).pe) == uint(ull(65537) * 65537));
  const vc<PrimePower<int>> v{{2, 2, 4}, {3, 1, 3}};
  const StoredFactorization<ll> from_vector(v);
  assert(internal::factorization_vector<ll>(from_vector) == vc<PrimePower<ll>>(v.begin(), v.end()));
}

void test_consumers()
{
  for (int n = 1; n <= 1000; ++n)
  {
    const auto sieve = Eratosthenes::factorize(n);
    const auto stored = factorize(n);
    vc<ll> expected_divisors, expected_primes;
    ll phi = 0;
    for (int d = 1; d <= n; ++d)
    {
      if (n % d == 0) expected_divisors.push_back(d);
      phi += gcd(d, n) == 1;
    }
    for (const auto &pp : oracle_factorization(n)) expected_primes.push_back(pp.p);
    assert(divisors_sorted(sieve) == expected_divisors);
    assert(divisors_sorted(stored) == expected_divisors);
    assert(factors(stored) == expected_primes);
    assert(euler_phi(sieve) == phi && euler_phi(stored) == phi);
    if (n <= 100)
    {
      ll lambda = 1;
      for (int x = 1; x < n; ++x) if (gcd(x, n) == 1) lambda = lcm(lambda, oracle_order(x, n));
      assert(carmichael(sieve) == lambda && carmichael(stored) == lambda);
    }
  }
  assert(euler_phi<int>({{2, 2, 4}, {3, 1, 3}}) == 4);
  assert(carmichael<int>({{2, 2, 4}, {3, 1, 3}}) == 2);
  assert(factors<int>({{2, 2, 4}, {3, 1, 3}}) == vc<int>({2, 3}));
  assert(factorized_mul<int>({{2, 1, 2}}, {{3, 1, 3}}) == vc<PrimePower<int>>({{2, 1, 2}, {3, 1, 3}}));
  const array<PrimePower<int>, 2> array_fac{{{2, 2, 4}, {3, 1, 3}}};
  check_range(array_fac, oracle_factorization(12));
  const adl_range_test::Range adl_fac;
  check_range(adl_fac, oracle_factorization(12));
  assert(divisors_sorted(adl_fac) == divisors_sorted(array_fac));
  assert(factors(adl_fac) == vc<int>({2, 3}));
  assert(euler_phi(adl_fac) == 4 && carmichael(adl_fac) == 2);
  assert(primitive_root_min(13, adl_fac) == 2 && order_mod(2, 13, adl_fac) == 12);
  assert(StoredFactorization<int>(adl_fac).size() == 2);
  ZetaMobiusDivisorMultipleLarge adl_zeta(12, adl_fac);
  assert(adl_zeta.dnum == 6);
#if __cplusplus >= 202002L
  const span<const PrimePower<int>> span_fac(array_fac);
  const auto subrange = ranges::subrange(counted_iterator(array_fac.begin(), 2), default_sentinel);
  check_range(span_fac, oracle_factorization(12));
  check_range(subrange, oracle_factorization(12));
#endif
  const array<PrimePower<u128>, 1> wide_fac{{{5, 1, 5}}};
  const auto mixed = factorized_mul(Eratosthenes::factorize(12), wide_fac);
  static_assert(is_same_v<remove_cv_t<decltype(mixed)>, vc<PrimePower<u128>>>);
  assert(mixed.size() == 3 && mixed[2] == wide_fac[0]);
  const auto wide_sieve = Eratosthenes::factorize<u128>(12);
  assert(euler_phi(wide_sieve) == 4 && divisors_sorted(wide_sieve) == divisors_sorted(array_fac));
  const auto qualified_sieve = Eratosthenes::factorize<const int>(12);
  assert(factors(qualified_sieve) == vc<int>({2, 3}));
  const StoredFactorization<const u128> qualified_stored(wide_sieve);
  assert(divisors_sorted(qualified_stored) == divisors_sorted(array_fac));
  assert(factorized_mul(qualified_sieve, qualified_stored).size() == 2);
#if __cplusplus >= 202002L
  const auto reversed = array_fac | views::reverse;
  assert(divisors_sorted(reversed) == divisors_sorted(array_fac));
#endif
}

void test_orders()
{
  for (int m = 2; m <= 100; ++m)
  {
    const ll phi = euler_phi(Eratosthenes::factorize(m));
    for (int x = 1; x < m; ++x) if (gcd(x, m) == 1)
    {
      const ll expected = oracle_order(x, m);
      assert(order_mod(x, m, Eratosthenes::factorize(phi)) == expected);
      assert(order_mod(x, m, factorize(phi)) == expected);
    }
  }
  for (int p = 2; p <= 500; ++p) if (Eratosthenes::is_prime(p))
  {
    ll expected = 1;
    while (oracle_order(expected, p) != p - 1) ++expected;
    const auto sieve = Eratosthenes::factorize(p - 1);
    assert(primitive_root_min(p, sieve) == expected);
    assert(primitive_root_min(p, factorize(p - 1)) == expected);
    assert(oracle_order(primitive_root(p, sieve), p) == p - 1);
  }
  assert(primitive_root_min<int>(13, {{2, 2, 4}, {3, 1, 3}}) == 2);
  assert(order_mod<int>(2, 13, {{2, 2, 4}, {3, 1, 3}}) == 12);
}

void test_segmented_and_transform()
{
  auto all = segmented_factorize(1, 10000);
#if __cplusplus >= 202002L
  static_assert(ranges::forward_range<SegmentedFactorization>);
#endif
  static_assert(FactorizationRange<SegmentedFactorization::value_type>);
  for (int n = 1; n <= 10000; ++n)
    assert(internal::factorization_vector<ll>(all[n - 1]) == oracle_factorization(n));
  auto copied = all;
  assert(copied[11].data() != all[11].data() && equal_ranges(copied[11], all[11]));
  const auto old_row = copied[11];
  auto moved = std::move(copied);
  assert(copied.empty() && equal_ranges(old_row, moved[11]));
  vvc<PrimePower<ll>> materialized = moved;
  assert(materialized.size() == moved.size() && equal_ranges(materialized[11], all[11]));
  SegmentedFactorization assigned;
  assigned = std::move(moved);
  assert(moved.empty() && equal_ranges(assigned[11], all[11]));
  const auto assign_move = [](auto &destination, auto &source) { destination = std::move(source); };
  assign_move(assigned, assigned);
  assert(equal_ranges(assigned[11], all[11]));
  for (int n = 1; n <= 100; ++n)
  {
    ZetaMobiusDivisorMultipleLarge zm(n, all[n - 1]);
    auto map = zm.divisor_map([](ll d) { return d; });
    auto transformed = zm.zeta_divisor<GroupAddSub<ll>>(map);
    auto restored = zm.mobius_divisor<GroupAddSub<ll>>(transformed);
    for (ll d : zm.ds)
    {
      ll expected = 0;
      for (int x = 1; x <= d; ++x) if (d % x == 0) expected += x;
      assert(transformed.get_by_d(d) == expected && restored.get_by_d(d) == d);
    }
  }
  const auto sieve = Eratosthenes::factorize(12);
  const auto stored = factorize(12);
  assert(euler_phi(sieve) == euler_phi(stored));
  dump(sieve, sieve.begin(), stored, stored.begin(), all[11]);
  dump(segmented_factorize(1, 3));
}

int main()
{
  mt.seed(20261123);
  test_producers();
  test_storage();
  test_consumers();
  test_orders();
  test_segmented_and_transform();
  PRINT("Hello World");
}
