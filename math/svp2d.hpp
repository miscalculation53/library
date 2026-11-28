#pragma once

#include "../template/template_all_but_modint.hpp"

#include "../utils/larger_int.hpp"

/**
 * @brief 最短ベクトル問題（$2$ 次元）
 * @docs docs/math/svp2d.md
 */

// 入力: a = (a1, a2), b = (b1, b2)
// 出力: 整数 x, y を用いて v = (v1, v2) = xa + yb と表されるベクトルのうち、
//      ノルムの 2 乗 v1^2 + v2^2 が最小のもののひとつ (符号は不定)
// T は整数、U は T の 2 倍のビット数
// 初期値の √2 倍が T から溢れないなら正しく動く
// T: 入力ベクトル a,b と返す最短ベクトル v の各成分の型
// U: 内積、ノルムの2乗、ベクトルの座標更新に使う中間値の型
template <class T = ll, class U = larger_int_t<T>>
pair<T, T> svp2d(const pair<T, T> &a, const pair<T, T> &b)
{
  assert((a != pair<T, T>{0, 0} && b != pair<T, T>{0, 0}));
  auto [a1, a2] = a;
  auto [b1, b2] = b;
  if constexpr (is_same_v<U, i128> && is_integral_v<T> && is_signed_v<T> && sizeof(T) <= sizeof(ll))
  {
    // 各入力が [-2^30, 2^30) なら、中間値も ll に収まる。
    constexpr ull offset = 1ULL << 30;
    if (((ull(a1) + offset) |
         (ull(a2) + offset) |
         (ull(b1) + offset) |
         (ull(b2) + offset)) < 2 * offset)
      return svp2d<T, ll>(a, b);
  }
  if ((U)a1 * a1 + (U)a2 * a2 < (U)b1 * b1 + (U)b2 * b2)
    swap(a1, b1), swap(a2, b2);
  while ((U)a1 * a1 + (U)a2 * a2 > (U)b1 * b1 + (U)b2 * b2)
  {
    swap(a1, b1), swap(a2, b2);
    const U dot = U(a1) * b1 + U(a2) * b2, norm = U(a1) * a1 + U(a2) * a2;
    U k = dot / norm, r = dot % norm;
    if (r > 0 && r >= norm - r) ++k;
    if (r < 0 && -r > norm + r) --k;
    b1 = T(U(b1) - k * a1), b2 = T(U(b2) - k * a2);
    if (b1 == 0 && b2 == 0)
      return {a1, a2};
  }
  return {a1, a2};
}
