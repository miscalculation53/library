#pragma once

#include "../template/template_all_but_modint.hpp"

#include "extgcd.hpp"
#include "../utils/larger_int.hpp"

/**
 * @brief 二元一次方程式・連立方程式の整数解
 * @docs docs/math/linear_equations_integer.md
 */

template <class T>
struct LinearEquationsIntegerResult
{
  int dim = 0;
  pair<T, T> sol{};
  array<pair<T, T>, 2> basis{};
  CPP_DUMP_DEFINE_DATA(dim, sol, basis);
};

// ax + by == c の整数解全体を返す。
// 解がなければ nullopt。値があるとき sol + Σ k_i basis[i] (k_i は整数) が全解。
// T: 返す特解 sol と基底 basis の各成分の型
// U: 入力係数 a,b,c、ベズー係数と c/g の積を含む中間値の型
template <class T = ll, class U = larger_int_t<T>, class A, class B, class C>
constexpr optional<LinearEquationsIntegerResult<T>>
linear_equations_integer(A a, B b, C c)
{
  const U aa = a, bb = b, cc = c;
  if constexpr (is_same_v<U, i128> && is_integral_v<A> && is_signed_v<A> && sizeof(A) <= sizeof(ll) &&
                is_integral_v<B> && is_signed_v<B> && sizeof(B) <= sizeof(ll) &&
                is_integral_v<C> && is_signed_v<C> && sizeof(C) <= sizeof(ll))
  {
    constexpr ull offset = 1ULL << 31;
    if (((ull(a) + offset) | (ull(b) + offset) | (ull(c) + offset)) < 2 * offset)
      return linear_equations_integer<T, ll>(ll(aa), ll(bb), ll(cc));
  }
  if (aa == 0 && bb == 0)
  {
    if (cc != 0) return nullopt;
    return LinearEquationsIntegerResult<T>{2, {0, 0}, {{{1, 0}, {0, 1}}}};
  }
  auto [g, x, y] = extgcd<U>(aa, bb);
  if (cc % g != 0) return nullopt;
  const U z = cc / g;
  return LinearEquationsIntegerResult<T>{1,
          {T(x * z), T(y * z)},
          {{{T(bb / g), T(-aa / g)}, {0, 0}}}};
}

// ax + by == c, dx + ey == f の整数解全体を返す
// 解がなければ nullopt。値があるとき sol + Σ k_i basis[i] (k_i は整数) が全解
// T: 返す特解 sol と基底 basis の各成分の型
// U: 入力係数 a,b,c,d,e,f、行列式 ae - bd、解を構成する中間値の型
template <class T = ll, class U = larger_int_t<T>,
          class A, class B, class C, class D, class E, class F>
optional<LinearEquationsIntegerResult<T>>
linear_equations_integer(A a, B b, C c, D d, E e, F f)
{
  const U aa = a, bb = b, cc = c, dd = d, ee = e, ff = f;
  if constexpr (is_same_v<U, i128> && is_integral_v<A> && is_signed_v<A> && sizeof(A) <= sizeof(ll) &&
                is_integral_v<B> && is_signed_v<B> && sizeof(B) <= sizeof(ll) &&
                is_integral_v<C> && is_signed_v<C> && sizeof(C) <= sizeof(ll) &&
                is_integral_v<D> && is_signed_v<D> && sizeof(D) <= sizeof(ll) &&
                is_integral_v<E> && is_signed_v<E> && sizeof(E) <= sizeof(ll) &&
                is_integral_v<F> && is_signed_v<F> && sizeof(F) <= sizeof(ll))
  {
    // 各入力が [-2^31, 2^31) なら、中間値も ll に収まる。
    constexpr ull offset = 1ULL << 31;
    if (((ull(a) + offset) |
         (ull(b) + offset) |
         (ull(c) + offset) |
         (ull(d) + offset) |
         (ull(e) + offset) |
         (ull(f) + offset)) < 2 * offset)
      return linear_equations_integer<T, ll>(ll(aa), ll(bb), ll(cc), ll(dd), ll(ee), ll(ff));
  }
  const U det = aa * ee - bb * dd;
  if (det != 0)
  {
    const U x = cc * ee - bb * ff;
    const U y = aa * ff - cc * dd;
    if (x % det != 0 || y % det != 0)
      return nullopt;
    return LinearEquationsIntegerResult<T>{0, {T(x / det), T(y / det)}, {}};
  }

  const bool zero1 = aa == 0 && bb == 0;
  const bool zero2 = dd == 0 && ee == 0;
  if ((zero1 && cc != 0) || (zero2 && ff != 0))
    return nullopt;
  if (zero1 && zero2)
    return LinearEquationsIntegerResult<T>{2, {0, 0}, {{{1, 0}, {0, 1}}}};
  if (!zero1 && !zero2 &&
      (aa * ff != cc * dd || bb * ff != cc * ee))
    return nullopt;

  const U p = zero1 ? dd : aa;
  const U q = zero1 ? ee : bb;
  const U r = zero1 ? ff : cc;
  return linear_equations_integer<T, U>(p, q, r);
}
