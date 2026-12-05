#pragma once

#include "fps.hpp"
#include "shift_of_sampling_points.hpp"
#include "../dot_product.hpp"
#include "../../algebra/monoid_power.hpp"

/**
 * @brief 多項式と等比数列の積の有限和・無限和（FPS）
 * @docs docs/math/fps/geometric_power_sum.md
 */

namespace internal
{
template <class mint>
FormalPowerSeries<mint> geometric_sum_denominator(mint r, int d)
{
  FormalPowerSeries<mint> f(d + 1);
  repi(k, d + 1) f[k] = -r * Binomial<mint>::finv(k);
  f[0] += 1;
  return f;
}

template <class mint>
void geometric_sum_weighted_prefix(vc<mint> &values, mint r)
{
  mint power = 1, sum = 0;
  for (auto &value : values)
  {
    sum += value * power;
    value = sum;
    power *= r;
  }
}

template <class mint>
mint geometric_sum_limit_from_prefix(mint r, const vc<mint> &prefix)
{
  const int d = int(prefix.size()) - 1;
  mint numerator = 0, coefficient = 1;
  repi(j, d + 1)
  {
    numerator += coefficient * prefix[d - j];
    if (j < d) coefficient *= -r * mint(d + 1 - j) * Binomial<mint>::inv(j + 1);
  }
  return numerator / (mint(1) - r).pow(d + 1);
}
}

// k=0,...,d の sum_{i=0}^{n-1} i^k*r^i を返す。n>=0、d>=0。次数と法の条件は文書を参照。
template <class I, class mint>
vc<mint> geometric_power_sum_fps(I n, mint r, int d)
{
  internal_monoid_power::check_exponent(n);
  assert(d >= 0);
  using F = FormalPowerSeries<mint>;
  if (n == 0) return vc<mint>(d + 1);
  if (r == mint(0))
  {
    vc<mint> res(d + 1);
    res[0] = 1;
    return res;
  }
  const mint count(n);
  F denominator(d + 1), numerator(d + 1);
  if (r == mint(1))
  {
    assert(u128(d) + 1 < u128(mint::mod()));
    mint power = count;
    repi(k, d + 1)
    {
      denominator[k] = Binomial<mint>::finv(k + 1);
      numerator[k] = power * denominator[k];
      power *= count;
    }
  }
  else
  {
    assert(u128(d) < u128(mint::mod()));
    denominator = internal::geometric_sum_denominator(r, d);
    mint power = r.pow(n);
    repi(k, d + 1)
    {
      numerator[k] = -power * Binomial<mint>::finv(k);
      power *= count;
    }
    numerator[0] += 1;
  }
  return (numerator * denominator.inv(d + 1)).resized(d + 1).ogf();
}

// k=0,...,d の sum_{i>=0} i^k*r^i を有理式として評価する。d>=0、r!=1、d<法。
template <class mint>
vc<mint> geometric_power_sum_limit_fps(mint r, int d)
{
  assert(d >= 0 && r != mint(1));
  assert(u128(d) < u128(mint::mod()));
  return internal::geometric_sum_denominator(r, d).inv(d + 1).ogf();
}

// 昇冪順の係数 c に対する sum_{i=0}^{n-1} P(i)*r^i を返す。次数と法の条件は文書を参照。
template <class I, class mint>
mint polynomial_geometric_sum_fps(I n, mint r, const vc<mint> &c)
{
  internal_monoid_power::check_exponent(n);
  if (c.empty()) return 0;
  const auto sum = geometric_power_sum_fps(n, r, int(c.size()) - 1);
  return dot_product<RingAddSubMul<mint>>(c.size(), c.begin(), sum.begin());
}

// 昇冪順の係数 c に対する sum_{i>=0} P(i)*r^i を有理式として評価する。r!=1。
template <class mint>
mint polynomial_geometric_sum_limit_fps(mint r, const vc<mint> &c)
{
  assert(r != mint(1));
  if (c.empty()) return 0;
  const auto sum = geometric_power_sum_limit_fps(r, int(c.size()) - 1);
  return dot_product<RingAddSubMul<mint>>(c.size(), c.begin(), sum.begin());
}

// values[i]=P(i) から sum_{i=0}^{n-1} P(i)*r^i を求める。次数・法の条件は文書を参照。
template <class I, class mint>
mint polynomial_geometric_sum_from_values_fps(I n, mint r, vc<mint> values)
{
  internal_monoid_power::check_exponent(n);
  if (values.empty() || n == 0) return 0;
  if (r == mint(0)) return values[0];
  if (u128(n) <= values.size())
  {
    values.resize(size_t(n));
    internal::geometric_sum_weighted_prefix(values, r);
    return values.back();
  }
  const int d = int(values.size()) - 1;
  if (r == mint(1))
  {
    assert(u128(d) + 1 < u128(mint::mod()));
    internal::geometric_sum_weighted_prefix(values, r);
    values.insert(values.begin(), mint(0));
    return shift_of_sampling_points_one(values, mint(n));
  }
  assert(u128(d) < u128(mint::mod()));
  internal::geometric_sum_weighted_prefix(values, r);
  const mint limit = internal::geometric_sum_limit_from_prefix(r, values);
  const mint inv_r = r.inv();
  mint power = 1;
  for (auto &value : values)
  {
    value = (value - limit) * power;
    power *= inv_r;
  }
  return limit + r.pow(n - 1) * shift_of_sampling_points_one(values, mint(n - 1));
}

// values[i]=P(i) から sum_{i>=0} P(i)*r^i を有理式として評価する。r!=1、次数は法未満。
template <class mint>
mint polynomial_geometric_sum_limit_from_values_fps(mint r, vc<mint> values)
{
  assert(r != mint(1));
  if (values.empty()) return 0;
  const int d = int(values.size()) - 1;
  assert(u128(d) < u128(mint::mod()));
  internal::geometric_sum_weighted_prefix(values, r);
  return internal::geometric_sum_limit_from_prefix(r, values);
}
