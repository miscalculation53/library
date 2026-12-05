#pragma once

#include "../algebra/geometric_power_sum.hpp"
#include "dot_product.hpp"

/**
 * @brief 多項式と等比数列の積の有限和（除算なし）
 * @docs docs/math/geometric_power_sum.md
 */

// k=0,...,D の sum_{i=0}^{n-1} i^k*r^i を返す。n>=0、D>=0。
template <int D, class I, class T>
constexpr array<T, D + 1> geometric_power_sum(I n, T r)
{
  static_assert(D >= 0 && is_integral_ext<I>);
  using M = MonoidGeometricPowerSum<T, D>;
  return pow_monoid<M>(M::single(r), n).sum;
}

// k=0,...,d の sum_{i=0}^{n-1} i^k*r^i を返す。n>=0、d>=0。
template <class I, class T>
vc<T> geometric_power_sum(I n, T r, int d)
{
  static_assert(is_integral_ext<I>);
  assert(d >= 0);
  using M = MonoidGeometricPowerSum<T>;
  auto res = pow_monoid<M>(M::single(r, d), n).sum;
  res.resize(d + 1);
  return res;
}

// 昇冪順の係数 c に対する sum_{i=0}^{n-1} P(i)*r^i を返す。n>=0。
template <class I, class T, size_t N>
T polynomial_geometric_sum(I n, T r, const array<T, N> &c)
{
  internal_monoid_power::check_exponent(n);
  if constexpr (N == 0) return T{};
  else
  {
    const auto sum = geometric_power_sum<int(N) - 1>(n, r);
    using R = SemiRingFromMonoidMonoid<MonoidAdd<T>, MonoidMul<T>>;
    return dot_product<R>(N, c.begin(), sum.begin());
  }
}

// 昇冪順の係数 c に対する sum_{i=0}^{n-1} P(i)*r^i を返す。n>=0。
template <class I, class T>
T polynomial_geometric_sum(I n, T r, const vc<T> &c)
{
  internal_monoid_power::check_exponent(n);
  if (c.empty()) return T{};
  const auto sum = geometric_power_sum(n, r, int(c.size()) - 1);
  using R = SemiRingFromMonoidMonoid<MonoidAdd<T>, MonoidMul<T>>;
  return dot_product<R>(c.size(), c.begin(), sum.begin());
}
