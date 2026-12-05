#pragma once

#include "../../algebra/internal_power.hpp"
#include "../../utils/integer_arithmetic.hpp"
#include "../../utils/mul_add_divmod.hpp"

/**
 * @brief 一次式の床関数に沿うモノイド積
 * @docs docs/math/mod_of_linear/floor_monoid_product.md
 */

namespace internal
{
// 0 <= a,b < m として (a*n+b) の商・剰余を返す。
template <bool small = false, class U>
pair<U, U> floor_path_divmod(U n, U m, U a, U b)
{
  if constexpr (small)
  {
    const ull value = ull(a) * n + b;
    if (value < m) return {0, U(value)};
    return {U(value / m), U(value % m)};
  }
  else return mul_add_divmod(a, n, b, m);
}

// 0 <= a,b < m。経路の縮小ごとに evaluate を呼び、残る水平辺数を返す。
template <bool small, class U, class F>
U floor_path_reduce_core(U n, U m, U a, U b, F &evaluate)
{
  while (n > 0)
  {
    const auto [q, r] = floor_path_divmod<small>(n, m, a, b);
    if (q == 0) break;
    const U c = m - b - 1;
    evaluate(n, q, r, a, m / a, c / a + 1);
    n = q - 1;
    b = c % a;
    const U next_a = m % a;
    m = a;
    a = next_a;
  }
  return n;
}

template <class U, class F>
U floor_path_reduce(U n, U m, U a, U b, F &&evaluate)
{
  if constexpr (sizeof(U) <= sizeof(uint))
    return floor_path_reduce_core<true>(ull(n), ull(m), ull(a), ull(b), evaluate);
  else
  {
    if ((n | m) <= numeric_limits<uint>::max())
      return floor_path_reduce_core<true>(ull(n), ull(m), ull(a), ull(b), evaluate);
    if constexpr (sizeof(U) > sizeof(ull))
      if ((n | m) <= numeric_limits<ull>::max())
        return floor_path_reduce_core<false>(ull(n), ull(m), ull(a), ull(b), evaluate);
    return floor_path_reduce_core<false>(n, m, a, b, evaluate);
  }
}

// 0 <= a,b < m。水平辺 n 本と、その終点までの垂直辺の積を返す。
template <class M, class U>
typename M::S floor_path_product(U n, U m, U a, U b, typename M::S x, typename M::S y)
{
  auto left = M::e(), right = M::e();
  const U tail = floor_path_reduce(n, m, a, b, [&](auto, auto, auto r, auto slope, auto quotient, auto gap)
  {
    left = M::op(left, internal_monoid_power::power<M>(x, gap));
    right = M::op(M::op(y, internal_monoid_power::power<M>(x, r / slope)), right);
    auto next = M::op(y, internal_monoid_power::power<M>(x, quotient));
    y = std::move(x);
    x = std::move(next);
  });
  return M::op(M::op(left, internal_monoid_power::power<M>(x, tail)), right);
}
}

// h_i=floor((a*i+b)/m) として y^h_0 x y^(h_1-h_0) x ... x を返す。
// n,a,b >= 0、m > 0。各入力は bool を除く組み込み整数型。
template <class M, class N, class D, class A, class B>
typename M::S floor_monoid_product(N n, D m, A a, B b, const typename M::S &x, const typename M::S &y)
{
  using U = common_type_t<unsigned int, make_unsigned_ext_t<N>, make_unsigned_ext_t<D>,
                          make_unsigned_ext_t<A>, make_unsigned_ext_t<B>>;
  assert(!is_negative(n) && m > 0 && !is_negative(a) && !is_negative(b));
  const U count = U(n), mod = U(m), slope = U(a), intercept = U(b);
  if (count == 0) return M::e();
  const auto step = M::op(x, internal_monoid_power::power<M>(y, slope / mod));
  const auto path = internal::floor_path_product<M>(count - 1, mod, slope % mod, intercept % mod, step, y);
  return M::op(M::op(internal_monoid_power::power<M>(y, intercept / mod), path), x);
}
