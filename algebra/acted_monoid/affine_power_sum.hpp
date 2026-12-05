#pragma once

#include "../internal_power.hpp"
#include "../power_sum.hpp"
#include "../affine_function.hpp"
#include "../internal_power_sum.hpp"

/**
 * @brief 作用つきモノイド：一次関数作用・累乗和取得
 * @docs docs/algebra/acted_monoid/affine_power_sum.md
 */

template <class T, int D>
struct ActedMonoidAffinePowerSum
{
  using M = MonoidPowerSum<T, D>;
  using MF = MonoidAffineFunction<T>;
  using S = typename M::S;
  using F = typename MF::S;
  static constexpr auto op = M::op;
  static constexpr auto e = M::e;
  template <class I>
  static constexpr S pow(const S &x, I k) { return internal_monoid_power::power<M>(x, k); }

  static constexpr S mapping(const F &f, const S &x)
  {
    if (f.b == T(1) && f.c == T{}) return x;
    S res;
    internal_power_sum::affine(x.power_sum, res.power_sum, f.b, f.c);
    return res;
  }
  static constexpr F composition(const F &f, const F &g)
  {
    if constexpr (is_integral_ext<T>)
    {
      using U = decltype(0U + make_unsigned_ext_t<T>{});
      return {T(U(f.b) * U(g.b)), T(U(f.b) * U(g.c) + U(f.c))};
    }
    else
      return MF::op(f, g);
  }
  static constexpr F id() { return {T(1), T{}}; }
};
