#pragma once

#include "internal_power_sum.hpp"
#include "monoid_power.hpp"

/**
 * @brief 等比数列で重み付けした添字の累乗和の連結モノイド
 * @docs docs/algebra/geometric_power_sum.md
 */

template <class T, int D = -1>
struct MonoidGeometricPowerSum
{
  static_assert(D >= -1);
  using A = conditional_t<D == -1, vc<T>, array<T, D + 1>>;
  struct S
  {
    T length{}, power = T(1);
    A sum{};
    CPP_DUMP_DEFINE_DATA(length, power, sum);
  };
  static constexpr S e() { return {}; }

  // 長さ 1、公比 r の要素。D=-1 の場合は d>=0 を指定する。
  static constexpr S single(T r, int d = D)
  {
    assert(d >= 0);
    if constexpr (D >= 0) assert(d == D);
    S res;
    if constexpr (D == -1) res.sum.resize(d + 1);
    res.length = T(1);
    res.power = r;
    res.sum[0] = T(1);
    return res;
  }

  // a の後ろに b を連結する。動的次数では、空要素以外の次数を揃える。
  static constexpr S op(const S &a, const S &b)
  {
    if constexpr (D == -1)
    {
      if (a.sum.empty()) return b;
      if (b.sum.empty()) return a;
      assert(a.sum.size() == b.sum.size());
    }
    using U = unsigned_arithmetic_t<T>;
    S res;
    res.length = T(U(a.length) + U(b.length));
    res.power = T(U(a.power) * U(b.power));
    if constexpr (D == -1) res.sum.resize(a.sum.size());
    internal_power_sum::affine(b.sum, res.sum, T(1), a.length);
    repi(k, a.sum.size()) res.sum[k] = T(U(a.sum[k]) + U(a.power) * U(res.sum[k]));
    return res;
  }
};
