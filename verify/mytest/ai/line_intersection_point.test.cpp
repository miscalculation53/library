#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "geometry/line_intersection_point.hpp"
#include <boost/multiprecision/cpp_int.hpp>

using Big = boost::multiprecision::cpp_int;
using BigR = boost::multiprecision::cpp_rational;
using F = Rational<i128>;

template <class T> void test_default_calculation_type()
{
  using C = larger_int_t<T>;
  C h = numeric_limits<T>::max() / 16;
  HalfPlane2D<T> a{T(h), T(h - 1), T(-h)}, b{T(h - 1), T(h - 2), T(h)};
  LineIntersectionPoint2D point(a, b);
  static_assert(is_same_v<typename decltype(point)::coefficient_type, C>);
  static_assert(is_same_v<typename decltype(point)::value_type, Rational<C>>);
  Point<C> expected{C(-2 * h * h + 3 * h), C(2 * h * h - h)};
  assert(point.integer_point() == optional<Point<C>>(expected));
  assert(point.point() == Point<Rational<C>>(expected));
  assert(point.floor_x() == expected.x && point.ceil_y() == expected.y);
  assert(point.side(HalfPlane2D<T>{T(h - 2), T(h - 3), T(h - 1)}) == -1);
  LineIntersectionPoint2D fraction(HalfPlane2D<T>{T(h), 1, T(-h)},
                                    HalfPlane2D<T>{1, T(h), T(-h)});
  assert(fraction.point().x == Rational<C>(h, h + 1));
  assert(fraction.floor_x() == 0 && fraction.ceil_y() == 1);
}

static_assert(is_same_v<LineIntersectionPoint2D<unsigned int>::coefficient_type, ll>);
static_assert(is_same_v<LineIntersectionPoint2D<Rational<int>>::coefficient_type, Rational<i128>>);

BigR rational(F x) { return BigR(Big(x.num)) / Big(x.den); }
pair<BigR, BigR> oracle(HalfPlane2D<i128> a, HalfPlane2D<i128> b)
{
  Big w = Big(a.a) * b.b - Big(a.b) * b.a;
  return {BigR(Big(a.b) * b.c - Big(a.c) * b.b) / w,
          BigR(Big(a.c) * b.a - Big(a.a) * b.c) / w};
}
Big floor_big(BigR a)
{
  Big n = numerator(a), d = denominator(a), q = n / d;
  return n % d < 0 ? Big(q - 1) : q;
}

template <class I> void check(HalfPlane2D<I> a, HalfPlane2D<I> b,
                              HalfPlane2D<I> h, I p, I q, bool materialize)
{
  LineIntersectionPoint2D<I, I> point(a, b), reversed(b, a);
  auto [x, y] = oracle({a.a, a.b, a.c, -1}, {b.a, b.b, b.c, -1});
  BigR side = Big(h.a) * x + Big(h.b) * y + Big(h.c), objective = Big(p) * x + Big(q) * y;
  assert(point.side(h) == int(side > 0) - int(side < 0));
  assert(reversed.side(h) == point.side(h));
  assert(Big(point.floor_x()) == floor_big(x) && Big(point.floor_y()) == floor_big(y));
  assert(Big(point.ceil_x()) == -floor_big(-x) && Big(point.ceil_y()) == -floor_big(-y));
  assert(Big(point.floor_linear(p, q)) == floor_big(objective));
  assert(Big(point.ceil_linear(p, q)) == -floor_big(-objective));
  auto integer = point.integer_point();
  assert(bool(integer) == (denominator(x) == 1 && denominator(y) == 1));
  if (integer) assert(Big(integer->x) == numerator(x) && Big(integer->y) == numerator(y));
  if (materialize)
  {
    auto v = point.template point<F>();
    assert(rational(v.x) == x && rational(v.y) == y);
    assert(rational(point.template linear<F>(p, q)) == objective);
  }
  auto floating = point.template point<ld>();
  ld xx = x.template convert_to<ld>(), yy = y.template convert_to<ld>();
  assert(abs(floating.x - xx) <= 1e-8L * (1 + abs(xx)));
  assert(abs(floating.y - yy) <= 1e-8L * (1 + abs(yy)));
  assert(point.compare_x(reversed) == 0 && point.compare_y(reversed) == 0);
  local(dump(point));
}

void test_random()
{
  mt19937_64 rng(20261130);
  auto draw = [&]() { return ll(rng() % 2000000001) - 1000000000; };
  for (int i = 0; i < 2000; ++i)
  {
    HalfPlane2D<ll> a{draw(), draw(), draw()}, b{draw(), draw(), draw()};
    if (i128(a.a) * b.b == i128(a.b) * b.a) { --i; continue; }
    HalfPlane2D<ll> h{draw(), draw(), draw()};
    ll p = draw(), q = draw();
    check(a, b, h, p, q, true);
    LineIntersectionPoint2D<ll, ll> u(a, b), v(HalfPlane2D<ll>{1, 0, draw()}, HalfPlane2D<ll>{0, 1, draw()});
    auto exact = u.point<F>(), other = v.point<F>();
    assert(u.compare_x(v) == int(exact.x > other.x) - int(exact.x < other.x));
    assert(u.compare_y(v) == int(exact.y > other.y) - int(exact.y < other.y));
  }
}

void test_wide()
{
  {
    LineIntersectionPoint2D p(HalfPlane2D<double>{0.5, 1, -2}, HalfPlane2D<double>{1, -0.5, -1});
    static_assert(is_same_v<decltype(p), LineIntersectionPoint2D<double>>);
    auto q = p.point();
    assert(abs(q.x - 1.6) < 1e-12 && abs(q.y - 1.2) < 1e-12);
    assert(p.side(HalfPlane2D<double>{1, 0, -2}) < 0);
    LineIntersectionPoint2D mixed(HalfPlane2D<double>{0.5, 1, -2}, HalfPlane2D<int>{1, -1, 0});
    static_assert(is_same_v<decltype(mixed), LineIntersectionPoint2D<double>>);
    assert(abs(mixed.point().x - 4.0 / 3) < 1e-12);
    LineIntersectionPoint2D fraction(HalfPlane2D<Rational<ll>>{{1, 2}, 1, -2}, HalfPlane2D<int>{1, -1, 0});
    static_assert(is_same_v<decltype(fraction), LineIntersectionPoint2D<Rational<ll>>>);
    assert(fraction.point().x == F(4, 3));
    LineIntersectionPoint2D<Rational<ll>, ll> integer_storage(
        HalfPlane2D<Rational<ll>>{{1, 2}, 1, -2}, HalfPlane2D<int>{1, -1, 0});
    assert(integer_storage.point().x == Rational<ll>(4, 3));
    LineIntersectionPoint2D real_fraction(HalfPlane2D<double>{0.5, 1, -2},
                                         HalfPlane2D<Rational<ll>>{1, {-1, 2}, -1});
    static_assert(is_same_v<decltype(real_fraction), LineIntersectionPoint2D<double>>);
    assert(abs(real_fraction.point().x - 1.6) < 1e-12);
  }
  {
    const i128 h = i128(1) << 40;
    LineIntersectionPoint2D<i128, i128> p(HalfPlane2D<i128>{h, 1, -h - 1},
                                         HalfPlane2D<i128>{1, h, -h - 1});
    assert(p.point<Rational<ll>>() == Point<Rational<ll>>(1, 1));
    assert(p.point<ll>() == Point<ll>(1, 1));
    assert(p.integer_point<ll>() == optional<Point<ll>>(Point<ll>(1, 1)));
    assert(p.point<ull>() == Point<ull>(1, 1));
    assert(p.integer_point<ull>() == optional<Point<ull>>(Point<ull>(1, 1)));
    assert(p.floor_x<ll>() == 1 && p.ceil_y<ll>() == 1);
  }
  {
    const i128 h = i128(1) << 60;
    LineIntersectionPoint2D<i128, i128> p(HalfPlane2D<i128>{h, 1, -h - 1},
                                         HalfPlane2D<i128>{1, h, -h - 1});
    assert(p.point<float>() == Point<float>(1, 1));
    assert(isfinite(p.linear<float>(h, 0)));
    assert(abs(p.linear<float>(h, 0) / float(h) - 1) < 1e-6);
  }
  const i128 d = (i128(1) << 60) + 7, e = (i128(1) << 100) + 3;
  HalfPlane2D<i128> a{d, d - 1, e}, b{d - 1, -d, -e / 2};
  for (int s : {-1, 1})
  {
    check(a, b, HalfPlane2D<i128>{d - 3, s * d, e - 7}, i128(s) * (i128(1) << 30), (i128(1) << 29) + 1, false);
    a.c = -a.c; b.c = -b.c;
  }
  LineIntersectionPoint2D<Rational<ll>> rational_point(
      HalfPlane2D<Rational<ll>>{{2, 3}, {1, 7}, {-5, 11}},
      HalfPlane2D<Rational<ll>>{{3, 5}, {-2, 9}, {4, 13}});
  auto point = rational_point.point();
  assert(rational_point.side(HalfPlane2D<Rational<ll>>{{2, 3}, {1, 7}, {-5, 11}}) == 0);
  assert(rational_point.floor_x() == point.x.floor() && rational_point.ceil_y() == point.y.ceil());
  auto floating = rational_point.point<ld>();
  assert(abs(floating.x - geometry_detail::cast<ld>(point.x)) < 1e-14L);
}

int main()
{
  test_random(); test_wide();
  test_default_calculation_type<signed char>(); test_default_calculation_type<short>();
  test_default_calculation_type<int>(); test_default_calculation_type<ll>();
  cout << "Hello World\n";
}
