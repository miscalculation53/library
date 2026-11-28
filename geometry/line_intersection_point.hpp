#pragma once

#include "internal_integer_geometry.hpp"

/**
 * @brief 二直線で表す交点
 * @docs docs/geometry/line_intersection_point.md
 */

// T: 入力する直線 ax+by+c=0 の係数型。
// Calc: 保存する直線係数、法線の行列式、座標の整数部・剰余を表す型。
// 整数係数の絶対値上限を H>=1 とすると、2H^2 が Calc に収まれば十分。
// 一次式を評価するときは、法線との行列式と返す値も計算型に収まること。
template <class T = ll, class Calc = geometry_detail::coefficient_calculation_t<T>>
class LineIntersectionPoint2D
{
public:
  using coefficient_type = Calc;
  using integer_type = geometry_detail::integer_coefficient_t<Calc>;
  using value_type = conditional_t<is_integral_ext<Calc>, Rational<Calc>, Calc>;
  using HalfPlane = HalfPlane2D<Calc>;
  static_assert(!is_integral_ext<integer_type> || is_signed_ext<integer_type>);

private:
  HalfPlane first, second;

  template <class U> static HalfPlane converted(const HalfPlane2D<U> &h)
  {
    if constexpr (is_rational_v<Calc> || is_integral_ext<Calc>)
    {
      auto r = geometry_detail::integer_halfplane<integer_type>(h);
      return {Calc(r.a), Calc(r.b), Calc(r.c), h.id};
    }
    else return {geometry_detail::cast<Calc>(h.a), geometry_detail::cast<Calc>(h.b), geometry_detail::cast<Calc>(h.c), h.id};
  }
  static integer_type integer(const Calc &x)
  {
    if constexpr (is_rational_v<Calc>) { assert(x.den == 1); return x.num; }
    else return x;
  }

  template <class I, class A, class B> tuple<I, I, I> division(const A &p, const B &q) const
  {
    static_assert(is_integral_ext<I> && is_signed_ext<I>);
    static_assert(is_integral_ext<integer_type>);
    I a = integer(first.a), b = integer(first.b), c = integer(first.c);
    I d = integer(second.a), e = integer(second.b), f = integer(second.c);
    I m = geometry_detail::cross_value(a, b, d, e);
    if constexpr (is_rational_v<A>) assert(p.den == 1);
    if constexpr (is_rational_v<B>) assert(q.den == 1);
    I pp = geometry_detail::cast<I>(p), qq = geometry_detail::cast<I>(q);
    I u = geometry_detail::cross_value(d, e, pp, qq), v = geometry_detail::cross_value(a, b, pp, qq);
    if (m < 0) m = -m, u = -u, v = -v;
    auto result = sum_products_divmod(c, u, I(-f), v, m);
    return {result.first, result.second, m};
  }

  template <class R, class A, class B> R evaluated(const A &p, const B &q) const
  {
    if constexpr (is_rational_v<R>)
    {
      using Out = typename R::value_type;
      using I = geometry_detail::geometry_result_calc_t<Out, integer_type>;
      auto [whole, r, m] = division<I>(p, q);
      I g = gcd(r, m);
      using U = unsigned_arithmetic_t<I>;
      return {Out(wrapping_cast<I>(U(whole) * U(m / g) + U(r / g))), Out(m / g)};
    }
    else if constexpr (is_integral_ext<R>)
    {
      using I = geometry_detail::geometry_result_calc_t<R, integer_type>;
      auto [whole, r, m] = division<I>(p, q);
      assert(r == 0);
      return R(whole);
    }
    else
    {
      using Work = common_type_t<R, integer_type, long double>;
      auto cast = [](const auto &x) { return geometry_detail::cast<Work>(x); };
      Work a = cast(first.a), b = cast(first.b), c = cast(first.c);
      Work d = cast(second.a), e = cast(second.b), f = cast(second.c);
      return R((cast(p) * (b * f - c * e) + cast(q) * (c * d - a * f)) / (a * e - b * d));
    }
  }

public:
  CPP_DUMP_DEFINE_DATA(first, second);

  // 非平行な2直線の交点を作る。半平面の不等号の向きと id は交点に影響しない。
  template <class A, class B>
  LineIntersectionPoint2D(const HalfPlane2D<A> &a, const HalfPlane2D<B> &b)
      : first(converted(a)), second(converted(b))
  {
    if constexpr (is_integral_ext<integer_type>)
      assert(geometry_detail::cross_sign(integer(first.a), integer(first.b),
                                          integer(second.a), integer(second.b)) != 0);
    else assert(first.a * second.b - first.b * second.a != 0);
  }

  const HalfPlane &first_line() const { return first; }
  const HalfPlane &second_line() const { return second; }

  // ax+by+c の符号を返す。整数・有理数は厳密、実数では eps を使う。
  template <class U> int side(const HalfPlane2D<U> &h, ld eps = EPS) const
  {
    auto r = converted(h);
    auto identical = [&](const HalfPlane &a) { return a.a == r.a && a.b == r.b && a.c == r.c; };
    if (identical(first) || identical(second)) return 0;
    if constexpr (is_integral_ext<integer_type>)
    {
      using I = integer_type;
      HalfPlane2D<I> a{integer(first.a), integer(first.b), integer(first.c), -1};
      HalfPlane2D<I> b{integer(second.a), integer(second.b), integer(second.c), -1};
      HalfPlane2D<I> c{integer(r.a), integer(r.b), integer(r.c), -1};
      I w = geometry_detail::cross_value(a.a, a.b, b.a, b.b);
      return (w > 0 ? 1 : -1) * geometry_detail::determinant3_sign(a, b, c);
    }
    else
    {
      Calc w = first.a * second.b - first.b * second.a;
      Calc x = first.b * second.c - first.c * second.b;
      Calc y = first.c * second.a - first.a * second.c;
      return geometry_detail::sign(Calc((r.a * x + r.b * y + r.c * w) / w), eps);
    }
  }

  // Result: 返す座標型。分数の分子・分母が収まること。整数型では交点が整数点であること。
  // 整数・有理数出力には整数・有理数の Calc、実数の Calc には実数出力を使う。
  template <class Result = value_type> Point<Result> point() const
  { return {evaluated<Result>(1, 0), evaluated<Result>(0, 1)}; }

  // Result: 返す px+qy の型。整数・有理数の直線には整数目的係数 p,q を与える。
  // 直線法線と目的係数の行列式、結果の分子・分母が計算する整数型に収まること。
  template <class Result = value_type, class A, class B> Result linear(const A &p, const B &q) const
  { return evaluated<Result>(p, q); }

  // Result: 返す整数座標型。整数部分がこの型に収まること。交点が整数点ならその点を返す。
  template <class Result = integer_type> optional<Point<Result>> integer_point() const
  {
    using I = geometry_detail::geometry_result_calc_t<Result, integer_type>;
    auto [x, xr, xm] = division<I>(1, 0);
    if (xr != 0) return nullopt;
    auto [y, yr, ym] = division<I>(0, 1);
    return yr == 0 ? optional<Point<Result>>(Point<Result>{Result(x), Result(y)}) : nullopt;
  }

  // I: 返す床・天井の整数型。計算には Calc の整数部分との共通の符号付き型を使う。
  template <class I = integer_type> I floor_x() const { return floor_linear<I>(1, 0); }
  template <class I = integer_type> I floor_y() const { return floor_linear<I>(0, 1); }
  template <class I = integer_type> I ceil_x() const { return ceil_linear<I>(1, 0); }
  template <class I = integer_type> I ceil_y() const { return ceil_linear<I>(0, 1); }

  // I: 返す px+qy の床・天井の整数型。
  // 整数目的係数 p,q と法線の行列式が、Calc と I を含む符号付き作業型に収まること。
  template <class I = integer_type, class A, class B> I floor_linear(const A &p, const B &q) const
  { return I(get<0>(division<geometry_detail::geometry_result_calc_t<I, integer_type>>(p, q))); }
  template <class I = integer_type, class A, class B> I ceil_linear(const A &p, const B &q) const
  {
    using C = geometry_detail::geometry_result_calc_t<I, integer_type>;
    auto [a, r, m] = division<C>(p, q);
    return I(a + C(r != 0));
  }

  // 座標を比較して負・零・正を返す。整数部分と法線の行列式が Calc に収まること。
  int compare_x(const LineIntersectionPoint2D &q) const
  {
    if constexpr (is_integral_ext<integer_type>)
    {
      auto [a, b, c] = division<integer_type>(1, 0);
      auto [d, e, f] = q.template division<integer_type>(1, 0);
      return a != d ? (a > d ? 1 : -1) : compare_fraction(b, c, e, f);
    }
    else return geometry_detail::sign(Calc(evaluated<Calc>(1, 0) - q.template evaluated<Calc>(1, 0)), EPS);
  }
  int compare_y(const LineIntersectionPoint2D &q) const
  {
    if constexpr (is_integral_ext<integer_type>)
    {
      auto [a, b, c] = division<integer_type>(0, 1);
      auto [d, e, f] = q.template division<integer_type>(0, 1);
      return a != d ? (a > d ? 1 : -1) : compare_fraction(b, c, e, f);
    }
    else return geometry_detail::sign(Calc(evaluated<Calc>(0, 1) - q.template evaluated<Calc>(0, 1)), EPS);
  }
};

namespace geometry_detail
{
template <class A, class B>
using intersection_coefficient_t = conditional_t<
    (is_rational_v<A> || is_rational_v<B>) &&
    is_integral_ext<common_type_t<integer_coefficient_t<A>, integer_coefficient_t<B>>>,
    Rational<common_type_t<integer_coefficient_t<A>, integer_coefficient_t<B>>>,
    common_type_t<integer_coefficient_t<A>, integer_coefficient_t<B>>>;
}

template <class A, class B> LineIntersectionPoint2D(const HalfPlane2D<A> &, const HalfPlane2D<B> &)
    -> LineIntersectionPoint2D<geometry_detail::intersection_coefficient_t<A, B>>;
