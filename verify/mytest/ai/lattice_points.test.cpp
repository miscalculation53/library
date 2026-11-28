#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "geometry/lattice_points.hpp"
#include "geometry/polygon.hpp"
#include "convex/halfplane_intersection.hpp"

using R = Rational<i128>;
using P = Point<R>;

i128 brute(const vc<P> &p)
{
  i128 count = 0;
  for (int x = -13; x <= 13; ++x)
    for (int y = -13; y <= 13; ++y)
      count += contains(p, P(R(x), R(y))) != Location::Outside;
  return count;
}

void check(vc<P> p, i128 expected)
{
  for (int variant = 0; variant < 4; ++variant)
  {
    assert(count_lattice_points(p) == expected);
    assert(count_lattice_points<ll>(p) == expected);
    assert(has_lattice_point(p) == (expected > 0));
    assert(has_lattice_point<ll>(p) == (expected > 0));
    auto point = find_lattice_point(p);
    auto narrow_point = find_lattice_point<ll>(p);
    assert(point.has_value() == (expected > 0));
    assert(narrow_point.has_value() == point.has_value());
    if (point) assert(contains(p, P(R(point->x), R(point->y))) != Location::Outside);
    if (narrow_point) assert(contains(p, P(R(narrow_point->x), R(narrow_point->y))) != Location::Outside);
    reverse(ALL(p));
    if (!p.empty()) rotate(p.begin(), p.begin() + 1, p.end());
  }
  vc<P> repeated;
  for (auto v : p) repeated.eb(v), repeated.eb(v);
  if (!repeated.empty()) repeated.eb(repeated.front());
  assert(count_lattice_points(repeated) == expected);
  assert(find_lattice_point(repeated).has_value() == (expected > 0));
  assert(has_lattice_point(repeated) == (expected > 0));
}

void test_box_constraints()
{
  auto check = [](const vc<array<ll, 3>> &hs, i128 expected)
  {
    HalfPlaneIntersection<ll> hpi;
    hpi.add(1, 0, -1); hpi.add(-1, 0, -1);
    hpi.add(0, 1, -1); hpi.add(0, -1, -1);
    for (auto [a, b, c] : hs) hpi.add(a, b, c);
    assert(count_lattice_points(hpi.polygon()) == expected);
    auto p = find_lattice_point(hpi.polygon());
    assert(p.has_value() == (expected > 0));
    if (p)
    {
      assert(abs(p->x) <= 1 && abs(p->y) <= 1);
      for (auto [a, b, c] : hs) assert(a * p->x + b * p->y + c <= 0);
    }
  };
  check({{-1, 0, 2}}, 0);
  check({{-1, 0, 1}, {0, -1, 1}}, 1);
  check({{-1, 0, 0}, {0, -1, 0}, {1, 1, -3}}, 4);
  check({{-1, -1, 2}}, 1);
  check({{-2, -2, 3}}, 1);
  check({{-1, -1, 3}}, 0);
  check({{1, -1, 0}, {-1, 1, 0}}, 3);
  check({{1, 0, -1}, {-1, 0, 1}}, 3);
}

void test_examples()
{
  check({}, 0);
  check({{0, 0}}, 1);
  check({{{1, 2}, 0}}, 0);
  check({{0, {1, 2}}}, 0);
  check({{0, 0}, {3, 0}, {0, 3}}, 10);
  check({{{1, 3}, {1, 3}}, {{2, 3}, {1, 3}}, {{2, 3}, {2, 3}}, {{1, 3}, {2, 3}}}, 0);
  check({{{-1, 3}, {-1, 3}}, {{1, 3}, {-1, 3}}, {{1, 3}, {1, 3}}, {{-1, 3}, {1, 3}}}, 1);
  check({{{1, 2}, {1, 2}}, {{9, 2}, {1, 2}}, {{1, 2}, {9, 2}}}, 10);
  check({{0, 0}, {6, 4}}, 3);
  check({{{1, 2}, 0}, {{1, 2}, 4}}, 0);
  check({{2, {-1, 3}}, {2, {10, 3}}}, 4);
  check({{0, {1, 2}}, {4, {-7, 2}}}, 0);
  check({{{1, 2}, {1, 2}}, {{7, 2}, {7, 2}}}, 3);
  check({{0, {1, 3}}, {4, 3}}, 2);
  check({{0, 0}, {1, 0}, {3, 0}, {3, 2}, {0, 2}, {0, 1}}, 12);
}

void test_random()
{
  mt19937 rng(20261125);
  for (int trial = 0; trial < 4000; ++trial)
  {
    vc<P> points;
    for (int i = 0, n = rng() % 11; i < n; ++i)
      points.eb(P(R(int(rng() % 25) - 12, rng() % 7 + 1),
                    R(int(rng() % 25) - 12, rng() % 7 + 1)));
    auto p = convex_hull(points, trial % 2);
    check(p, brute(p));
  }
}

void test_integer_random()
{
  mt19937 rng(20262099);
  for (int trial = 0; trial < 2000; ++trial)
  {
    vc<Point<ll>> points;
    for (int i = 0, n = rng() % 15; i < n; ++i)
      points.eb(ll(int(rng() % 25) - 12), ll(int(rng() % 25) - 12));
    auto p = convex_hull(points, trial % 2);
    vc<P> rational;
    for (auto v : p) rational.eb(R(v.x), R(v.y));
    auto expected = brute(rational);
    assert(count_lattice_points(p) == expected);
    reverse(ALL(p));
    assert(count_lattice_points(p) == expected);
  }
}

void test_hpi()
{
  mt19937 rng(2099);
  for (int trial = 0; trial < 1000; ++trial)
  {
    HalfPlaneIntersection<ll> hpi;
    vc<array<ll, 3>> hs{{1, 0, -3}, {-1, 0, -3}, {0, 1, -3}, {0, -1, -3}};
    for (int i = 0; i < 5; ++i)
    {
      ll a = int(rng() % 200000001) - 100000000;
      ll b = int(rng() % 200000001) - 100000000;
      ll c = int(rng() % 400000001) - 200000000;
      hs.push_back({a, b, c});
    }
    for (auto h : hs) hpi.add(h[0], h[1], h[2]);
    i128 expected = 0;
    for (int x = -3; x <= 3; ++x)
      for (int y = -3; y <= 3; ++y)
      {
        bool ok = true;
        for (auto h : hs) ok &= i128(h[0]) * x + i128(h[1]) * y + h[2] <= 0;
        expected += ok;
      }
    assert(count_lattice_points(hpi.polygon()) == expected);
    auto point = find_lattice_point(hpi.polygon());
    assert(point.has_value() == (expected > 0));
    if (point)
      for (auto h : hs) assert(h[0] * point->x + h[1] * point->y + h[2] <= 0);
  }
}

template <class T> void test_integer_type()
{
  using C = make_signed_ext_t<larger_int_t<T>>;
  vc<Point<T>> p{{T(1), T(2)}, {T(5), T(2)}, {T(5), T(5)}, {T(1), T(5)}};
  static_assert(is_same_v<decltype(count_lattice_points(p)), C>);
  static_assert(is_same_v<decltype(find_lattice_point(p)), optional<Point<C>>>);
  auto copy = p;
  assert(count_lattice_points(p) == 20);
  assert(find_lattice_point(p));
  assert(p == copy);
  reverse(ALL(p));
  assert(count_lattice_points(p) == 20);
  vc<Point<Rational<T>>> q;
  for (auto v : p) q.eb(Rational<T>(v.x), Rational<T>(v.y));
  using RC = make_signed_ext_t<larger_int_t<larger_int_t<T>>>;
  static_assert(is_same_v<decltype(count_lattice_points(q)), RC>);
  static_assert(is_same_v<decltype(find_lattice_point(q)), optional<Point<RC>>>);
  assert(count_lattice_points(q) == 20);
  assert(find_lattice_point(q));
}

template <class Calc> void test_calculation_type()
{
  using Fraction = Rational<ll>;
  vc<Point<Fraction>> p{{{1, 2}, {1, 2}}, {{9, 2}, {1, 2}}, {{1, 2}, {9, 2}}};
  static_assert(is_same_v<decltype(count_lattice_points<Calc>(p)), Calc>);
  static_assert(is_same_v<decltype(find_lattice_point<Calc>(p)), optional<Point<Calc>>>);
  assert((count_lattice_points<Calc, Calc>(p) == 10));
  assert(has_lattice_point<Calc>(p));
  auto point = find_lattice_point<Calc, Calc>(p);
  assert(point && point->x >= 1 && point->y >= 1 && point->x + point->y <= 5);
  geometry_detail::LatticePolygon<Calc> prepared(p);
  static_assert(is_same_v<decltype(prepared.left), Calc>);
  static_assert(is_same_v<decltype(prepared.points[0].x), Calc>);
  static_assert(is_same_v<decltype(prepared.strips[0].a), Calc>);
  assert(prepared.count(prepared.left, prepared.right) == 10);
  p = {{{1, 2}, {1, 2}}, {{7, 2}, {7, 2}}};
  assert((count_lattice_points<Calc, Calc>(p) == 3));
  assert((find_lattice_point<Calc, Calc>(p)));
  p = {{0, {1, 2}}, {4, {-7, 2}}};
  assert((count_lattice_points<Calc, Calc>(p) == 0));
  assert(!has_lattice_point<Calc>(p));
  assert((!find_lattice_point<Calc, Calc>(p)));
  const vc<Point<u128>> integral{{1, 2}, {5, 2}, {5, 5}, {1, 5}};
  assert((count_lattice_points<Calc, Calc>(integral) == 20));
  assert((find_lattice_point<Calc, Calc>(integral)->x == 1));
  local(dump(prepared));
}

void test_wide()
{
  const i128 shift = i128(1) << 70;
  vc<P> p{{R(3 * shift + 1, 3), R(-2, 3)}, {R(3 * shift + 7, 3), R(-2, 3)},
          {R(3 * shift + 7, 3), R(7, 3)}, {R(3 * shift + 1, 3), R(7, 3)}};
  assert(count_lattice_points(p) == 6);
  auto point = find_lattice_point(p);
  assert(point && shift + 1 <= point->x && point->x <= shift + 2 && 0 <= point->y && point->y <= 2);
  vc<Point<u128>> q{{u128(shift), 0}, {u128(shift + 2), 0}, {u128(shift + 2), 2}, {u128(shift), 2}};
  assert(count_lattice_points(q) == 9);
  vc<Point<i128>> translated{{shift, shift}, {shift + 2, shift},
                             {shift + 2, shift + 2}, {shift, shift + 2}};
  assert(count_lattice_points(translated) == 9);
  vc<P> rational_translated;
  for (auto v : translated) rational_translated.eb(R(3 * v.x + 1, 3), R(3 * v.y + 1, 3));
  assert(count_lattice_points(rational_translated) == 4);
  assert(find_lattice_point(rational_translated));
  const i128 n = 1000000000000000000LL;
  vc<Point<i128>> large{{0, 0}, {n, 0}, {n, n}, {0, n}};
  assert(count_lattice_points(large) == (n + 1) * (n + 1));
  geometry_detail::LatticePolygon<i128> debug(p);
  local(dump(debug));
}

int main()
{
  test_examples();
  test_random();
  test_integer_random();
  test_hpi();
  test_box_constraints();
  test_integer_type<int>(); test_integer_type<ll>(); test_integer_type<ull>();
  test_integer_type<signed char>(); test_integer_type<unsigned char>();
  test_integer_type<i128>(); test_integer_type<u128>();
  test_calculation_type<short>();
  test_calculation_type<int>(); test_calculation_type<ll>(); test_calculation_type<i128>();
  const vc<Point<int>> large{{0, 0}, {100000, 0}, {100000, 100000}, {0, 100000}};
  assert(count_lattice_points(large) == 10000200001LL);
  test_wide();
  PRINT("Hello World");
}
