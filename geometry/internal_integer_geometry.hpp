#pragma once

#include "halfplane.hpp"
#include "../utils/make_unsigned_ext.hpp"
#include "../utils/mul_add_divmod.hpp"
#include "../utils/sum_products_divmod.hpp"
#include "../math/compare_fraction.hpp"

namespace geometry_detail
{
template <class T> struct IntegerCoefficient { using type = T; };
template <class T> struct IntegerCoefficient<Rational<T>> { using type = T; };
template <class T> using integer_coefficient_t = typename IntegerCoefficient<T>::type;
template <class T, bool = is_unsigned_ext<T>> struct SignedOutputInteger { using type = T; };
template <class T> struct SignedOutputInteger<T, true> { using type = make_signed_ext_t<larger_int_t<T>>; };
template <class Output, class Calculation>
using geometry_result_calc_t = common_type_t<typename SignedOutputInteger<Output>::type, Calculation>;

template <class T, class Calc> struct LatticeCalculation { using type = Calc; };
template <class T> struct LatticeCalculation<T, void>
{ using type = make_signed_ext_t<larger_int_t<T>>; };
template <class T> struct LatticeCalculation<Rational<T>, void>
{ using type = make_signed_ext_t<larger_int_t<larger_int_t<T>>>; };
template <class T, class Calc> using lattice_calc_t = typename LatticeCalculation<T, Calc>::type;

template <class Default, class Requested> struct SelectedCalculation { using type = Requested; };
template <class Default> struct SelectedCalculation<Default, void> { using type = Default; };
template <class T, class R, class Calc>
using lattice_result_t = typename SelectedCalculation<lattice_calc_t<T, Calc>, R>::type;
template <class T, class Requested>
using polyhedron_lattice_calc_t = typename SelectedCalculation<integer_coefficient_t<T>, Requested>::type;
template <class T, class R, class Calc>
using polyhedron_lattice_result_t = typename SelectedCalculation<polyhedron_lattice_calc_t<T, Calc>, R>::type;
template <class T, class R, class Calc>
using polyhedron_lattice_count_t = typename SelectedCalculation<larger_int_t<polyhedron_lattice_calc_t<T, Calc>>, R>::type;

template <class Calc> struct LatticeHomogeneousPoint
{
  Calc x, y, w;
  CPP_DUMP_DEFINE_DATA(x, y, w);
};

template <class Calc, class T> LatticeHomogeneousPoint<Calc> lattice_point(const Point<T> &p)
{
  if constexpr (is_integral_ext<T>) return {Calc(p.x), Calc(p.y), 1};
  else
  {
    static_assert(is_rational_v<T>);
    static_assert(is_integral_ext<typename T::value_type>);
    Calc xd = p.x.den, yd = p.y.den;
    assert(xd > 0 && yd > 0);
    Calc g = gcd(xd, yd);
    LatticeHomogeneousPoint<Calc> q{Calc(Calc(p.x.num) * (yd / g)),
                                   Calc(Calc(p.y.num) * (xd / g)), Calc(xd / g * yd)};
    g = gcd(gcd(q.x, q.y), q.w);
    q.x /= g, q.y /= g, q.w /= g;
    return q;
  }
}

template <class I, class T> HalfPlane2D<I> integer_halfplane(const HalfPlane2D<T> &h)
{
  if constexpr (is_integral_ext<T>) return {I(h.a), I(h.b), I(h.c), h.id};
  else
  {
    static_assert(is_rational_v<T>);
    I ad = h.a.den, bd = h.b.den, cd = h.c.den;
    assert(ad > 0 && bd > 0 && cd > 0);
    I d = ad / gcd(ad, bd) * bd;
    d = d / gcd(d, cd) * cd;
    I a = I(h.a.num) * (d / ad), b = I(h.b.num) * (d / bd), c = I(h.c.num) * (d / cd);
    I g = gcd(gcd(a, b), c);
    if (g != 0) a /= g, b /= g, c /= g;
    return {a, b, c, h.id};
  }
}

template <class I> I floor_affine(I a, I b, I x, I m)
{
  return sum_products_divmod(a, x, b, I(1), m).first;
}

template <class I>
int linear_sign(const HalfPlane2D<I> &h, const LatticeHomogeneousPoint<I> &p)
{
  using W = larger_int_t<I>;
  W a, b, c, sum;
  if (!__builtin_mul_overflow(W(h.a), W(p.x), &a) &&
      !__builtin_mul_overflow(W(h.b), W(p.y), &b) &&
      !__builtin_mul_overflow(W(h.c), W(p.w), &c) &&
      !__builtin_add_overflow(a, b, &sum) && !__builtin_add_overflow(sum, c, &sum))
    return int(sum > 0) - int(sum < 0);
  using U = make_unsigned_ext_t<I>;
  array<U, 3> pa{}, pb{}, na{}, nb{};
  int positives = 0, negatives = 0;
  auto append = [&](I coefficient, I coordinate)
  {
    if (coefficient == 0 || coordinate == 0) return;
    if (is_negative(coefficient) == is_negative(coordinate))
      pa[positives] = unsigned_abs(coefficient), pb[positives++] = unsigned_abs(coordinate);
    else na[negatives] = unsigned_abs(coefficient), nb[negatives++] = unsigned_abs(coordinate);
  };
  append(h.a, p.x); append(h.b, p.y); append(h.c, p.w);
  if (positives == 0 || negatives == 0) return int(positives != 0) - int(negatives != 0);
  auto compare = [](U a, U b, U c, U d) { return compare_fraction(a, c, d, b); };
  if (positives == 1 && negatives == 1) return compare(pa[0], pb[0], na[0], nb[0]);
  int direction = 1;
  if (positives == 1) { swap(pa, na); swap(pb, nb); direction = -1; }
  U divisor = na[0], target = nb[0];
  if (compare(pa[0], pb[0], divisor, target) >= 0 ||
      compare(pa[1], pb[1], divisor, target) >= 0) return direction;
  auto divide = [&](U a, U b)
  {
    auto qr = mul_add_divmod<U>(a % divisor, b, 0, divisor);
    qr.first += (a / divisor) * b;
    return qr;
  };
  auto x = divide(pa[0], pb[0]), y = divide(pa[1], pb[1]);
  if (x.first > target - y.first) return direction;
  U gap = target - x.first - y.first;
  if (gap == 0) return direction * int(x.second != 0 || y.second != 0);
  if (gap > 1) return -direction;
  U remaining = divisor - y.second;
  return direction * (int(x.second > remaining) - int(x.second < remaining));
}

template <class I> int cross_sign(I ax, I ay, I bx, I by)
{
  auto sign = [](I x) { return int(x > 0) - int(x < 0); };
  if (bx == 0) return sign(ax) * sign(by);
  if (by == 0) return -sign(ay) * sign(bx);
  return sign(bx) * sign(by) * compare_fraction(ax, bx, ay, by);
}

template <class I> I cross_value(I ax, I ay, I bx, I by)
{ return sum_products_divmod(ax, by, I(-ay), bx, I(1)).first; }

template <class I>
int determinant3_sign(const HalfPlane2D<I> &p, const HalfPlane2D<I> &q,
                      const HalfPlane2D<I> &r)
{
  I a = cross_value(q.a, q.b, r.a, r.b);
  I b = cross_value(r.a, r.b, p.a, p.b);
  I c = cross_value(p.a, p.b, q.a, q.b);
  return linear_sign(HalfPlane2D<I>{p.c, q.c, r.c, -1},
                     LatticeHomogeneousPoint<I>{a, b, c});
}

template <class I> struct UnboundedLatticeProjection
{
  Point<I> direction, normal;
  optional<I> low, high;
  CPP_DUMP_DEFINE_DATA(direction, normal, low, high);
};

template <class I, class T>
optional<UnboundedLatticeProjection<I>>
unbounded_lattice_projection(const vector<HalfPlane2D<T>> &hs, const Point<T> &direction)
{
  static_assert(is_integral_ext<I> && is_signed_ext<I>);
  auto d = lattice_point<I>(direction);
  I g = gcd(d.x, d.y);
  assert(g != 0);
  Point<I> r{I(d.x / g), I(d.y / g)}, n{I(-r.y), r.x};
  UnboundedLatticeProjection<I> result{r, n, nullopt, nullopt};
  for (const auto &row : hs)
  {
    auto [a, b, c, id] = integer_halfplane<I>(row);
    I slope = a * r.x + b * r.y;
    assert(slope <= 0);
    if (slope != 0) continue;
    if (a == 0 && b == 0) { if (c > 0) return nullopt; else continue; }
    I k = n.x != 0 ? a / n.x : b / n.y;
    if (k > 0)
    {
      I bound = divfloor<I>(-c, k);
      if (!result.high || bound < *result.high) result.high = bound;
    }
    else
    {
      I bound = divceil<I>(-c, k);
      if (!result.low || *result.low < bound) result.low = bound;
    }
  }
  if (result.low && result.high && *result.high < *result.low) return nullopt;
  return result;
}
}
