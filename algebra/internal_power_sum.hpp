#pragma once

#include "../template/template_all_but_modint.hpp"
#include "../utils/integer_arithmetic.hpp"

namespace internal_power_sum
{
template <class U, class T, size_t N>
constexpr array<U, N> zeros_like(const array<T, N> &) { return {}; }

template <class U, class T>
constexpr vc<U> zeros_like(const vc<T> &x) { return vc<U>(x.size()); }

// x[k]=sum_i w_i*a_i^k に対し、res[k]=sum_i w_i*(b*a_i+c)^k を書き込む。x と res は異なる同じ長さの配列。
template <class A>
constexpr void affine(const A &x, A &res, const typename A::value_type &b_value,
                      const typename A::value_type &c_value)
{
  using T = typename A::value_type;
  using U = unsigned_arithmetic_t<T>;
  const U b = U(b_value), c = U(c_value);
  const int n = x.size();
  if (n == 0) return;
  if (b == U(1) && c == U{})
  {
    res = x;
    return;
  }
  res[0] = x[0];
  if (c == U{})
  {
    U p = U(1);
    repi(k, 1, n) p = p * b, res[k] = T(p * U(x[k]));
    return;
  }
  if (b == U{})
  {
    U p = U(x[0]);
    repi(k, 1, n) p = p * c, res[k] = T(p);
    return;
  }
  auto coeff = zeros_like<U>(x);
  coeff[0] = U(1);
  repi(k, 1, n)
  {
    coeff[k] = b * coeff[k - 1];
    repi(j, k - 1, 0, -1) coeff[j] = c * coeff[j] + b * coeff[j - 1];
    coeff[0] = coeff[0] * c;
    U sum{};
    repi(j, k + 1) sum = sum + coeff[j] * U(x[j]);
    res[k] = T(sum);
  }
}
}
