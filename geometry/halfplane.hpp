#pragma once

#include "line.hpp"
#include "../utils/make_unsigned_ext.hpp"

/**
 * @brief 閉半平面
 * @docs docs/geometry/halfplane.md
 */

// T: ax + by + c <= 0 の係数 a,b,c の型
template <class T> struct HalfPlane2D
{
  T a{}, b{}, c{};
  int id = -1;
  CPP_DUMP_DEFINE_DATA(a, b, c, id);
};

namespace geometry_detail
{
template <class T, bool = is_integral_ext<T>> struct SignedGeometryScalar { using type = T; };
template <class T> struct SignedGeometryScalar<T, true> { using type = make_signed_ext_t<T>; };
template <class T> struct SignedGeometryScalar<Rational<T>, false>
{ using type = Rational<make_signed_ext_t<T>>; };
template <class T>
using convex_calculation_t = typename SignedGeometryScalar<larger_int_t<larger_int_t<T>>>::type;
template <class T>
using coefficient_calculation_t = conditional_t<is_integral_ext<T>,
    typename SignedGeometryScalar<larger_int_t<T>>::type, convex_calculation_t<T>>;
}

// T: 入力直線の端点座標の型。Calc: 返す半平面の係数の型（整数部分は符号付き）。
// 整数座標の絶対値が L 以下なら、係数は 2L^2+2L 以下に収まる。
template <class Calc, class T>
HalfPlane2D<Calc> left_halfplane(const Line<T> &line, int id = -1)
{
  static_assert(is_same_v<Calc, typename geometry_detail::SignedGeometryScalar<Calc>::type>);
  Calc x(line.a.x), y(line.a.y);
  Calc dx = Calc(line.b.x) - x, dy = Calc(line.b.y) - y;
  return {dy, Calc(-dx), Calc(Calc(line.b.x) * y - Calc(line.b.y) * x), id};
}
