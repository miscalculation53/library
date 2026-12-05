#pragma once

#include "extgcd.hpp"
#include "../utils/integer_arithmetic.hpp"

/**
 * @brief 整数の法に対する逆元
 * @docs docs/math/inv_mod.md
 */

// ax == 1 (mod m) を満たす 0 <= x < m を返す。存在しなければ nullopt。
// T は法 m と返す逆元の符号付き整数型。m >= 1 とする。
template <class T = ll, class A, class M>
constexpr optional<T> inv_mod(A a, M m)
{
  static_assert(is_integral_ext<T> && is_signed_ext<T>);
  static_assert(is_integral_ext<A> && is_integral_ext<M>);
  assert(m >= 1);
  const T mod = T(m);
  T r = T(unsigned_abs(a) % unsigned_abs(m));
  if (is_negative(a) && r != 0) r = mod - r;
  auto [g, x, y] = extgcd<T>(r, mod);
  if (g != 1) return nullopt;
  return safemod<T>(x, mod);
}
