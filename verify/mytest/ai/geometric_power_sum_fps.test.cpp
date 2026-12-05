#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/geometric_power_sum.hpp"
#include "math/fps/geometric_power_sum.hpp"

template <class T>
vc<T> naive(int n, T r, int d)
{
  vc<T> result(d + 1);
  T weight = 1;
  for (int i = 0; i < n; ++i)
  {
    T power = 1;
    for (int k = 0; k <= d; ++k)
    {
      result[k] += power * weight;
      power *= T(i);
    }
    weight *= r;
  }
  return result;
}

template <class T>
vc<T> limit_oracle(T r, int d)
{
  vc<T> result(d + 1), row(d + 1);
  row[0] = 1;
  T factorial = 1;
  for (int k = 0; k <= d; ++k)
  {
    T sum = 0, power = 1;
    factorial = 1;
    for (int j = 0; j <= k; ++j)
    {
      if (j) factorial *= j;
      sum += row[j] * factorial * power / (T(1) - r).pow(j + 1);
      power *= r;
    }
    result[k] = sum;
    if (k < d)
    {
      for (int j = k + 1; j > 0; --j) row[j] = row[j - 1] + T(j) * row[j];
      row[0] = 0;
    }
  }
  return result;
}

template <class T>
void small()
{
  mt19937 rng(712747);
  for (int it = 0; it < 180; ++it)
  {
    const int n = rng() % 75, d = rng() % min(18, int(T::mod()) - 1);
    const T r(rng());
    const auto got = geometric_power_sum_fps(n, r, d);
    assert(got == naive(n, r, d));
    vc<T> c(d + 1);
    for (auto &x : c) x = T(rng());
    T expected = 0;
    for (int k = 0; k <= d; ++k) expected += c[k] * got[k];
    assert(polynomial_geometric_sum_fps(n, r, c) == expected);
    vc<T> values(d + 1);
    for (int i = 0; i <= d; ++i)
      for (int k = d; k >= 0; --k) values[i] = values[i] * T(i) + c[k];
    const auto original = values;
    assert(polynomial_geometric_sum_from_values_fps(n, r, values) == expected);
    assert(values == original);
    if (r != T(1))
    {
      const auto limit = geometric_power_sum_limit_fps(r, d);
      assert(limit == limit_oracle(r, d));
      expected = 0;
      for (int k = 0; k <= d; ++k) expected += c[k] * limit[k];
      assert(polynomial_geometric_sum_limit_fps(r, c) == expected);
      assert(polynomial_geometric_sum_limit_from_values_fps(r, std::move(values)) == expected);
    }
  }
  for (int d : {0, 1, 7})
  {
    if (d + 1 >= int(T::mod())) continue;
    for (T r : {T(0), T(1), T(-1)})
      for (int n : {0, 1, 2, 17, 83}) assert(geometric_power_sum_fps(n, r, d) == naive(n, r, d));
  }
  assert(polynomial_geometric_sum_fps(100, T(2), {}) == 0);
  assert(polynomial_geometric_sum_limit_fps(T(0), {}) == 0);
  assert(polynomial_geometric_sum_from_values_fps(100, T(1), {}) == 0);
  assert(polynomial_geometric_sum_limit_from_values_fps(T(0), {}) == 0);
}

template <class I, class T>
void large(I n, T r, int d)
{
  const auto result = geometric_power_sum_fps(n, r, d);
  assert(result == geometric_power_sum(n, r, d));
  vc<T> monomial(d + 1);
  for (int i = 0; i <= d; ++i) monomial[i] = T(i).pow(d);
  assert(polynomial_geometric_sum_from_values_fps(n, r, monomial) == result[d]);
  if (r != T(1))
  {
    const auto limit = geometric_power_sum_limit_fps(r, d);
    assert(polynomial_geometric_sum_limit_from_values_fps(r, monomial) == limit[d]);
    const auto next = geometric_power_sum_limit_fps(r, d + 1);
    assert(equal(limit.begin(), limit.end(), next.begin()));
    vc<T> tail(d + 1);
    T choose = 1;
    for (int k = 0; k <= d; ++k)
    {
      T sum = 0;
      choose = 1;
      for (int j = 0; j <= k; ++j)
      {
        sum += choose * T(n).pow(k - j) * limit[j];
        if (j < k) choose *= T(k - j) / T(j + 1);
      }
      tail[k] = limit[k] - r.pow(n) * sum;
    }
    assert(result == tail);
  }
}

int main()
{
  small<modint998244353>();
  small<modint1000000007>();
  small<static_modint32<3>>();
  small<static_modint32<17>>();
  using D = dynamic_modint32<712747>;
  for (int mod : {998244353, 17, 1000000007, 3})
  {
    D::set_mod(mod);
    small<D>();
  }
  const u128 n = (u128(1) << 110) + 982194;
  large(n, modint998244353(7), 250);
  large(i128(n), modint998244353(1), 250);
  large(n, modint1000000007(12), 320);
  large(1000000000000000123ULL, modint998244353(0), 75);
  assert(geometric_power_sum_fps(5, static_modint32<3>(2), 2) == naive(5, static_modint32<3>(2), 2));
  assert(geometric_power_sum_limit_fps(static_modint32<3>(2), 2) == limit_oracle(static_modint32<3>(2), 2));
  assert(polynomial_geometric_sum_limit_from_values_fps(static_modint32<3>(2), {0, 1, 1}) == static_modint32<3>(0));
  using T = modint998244353;
  assert((geometric_power_sum_limit_fps(T(2), 3) == vc<T>{-1, 2, -6, 26}));
  cout << "Hello World" << endl;
}
