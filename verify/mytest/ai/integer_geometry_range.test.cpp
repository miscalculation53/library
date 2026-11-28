#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "geometry/lattice_points.hpp"
#include "convex/integer_linear_programming_2d.hpp"
#include "convex/halfplane_intersection.hpp"
#include "math/modint/modint.hpp"
#include <boost/multiprecision/cpp_int.hpp>

using Big = boost::multiprecision::cpp_int;
using BigR = boost::multiprecision::cpp_rational;
using F = Rational<i128>;
using M = static_modint32<998244353>;
using M2 = static_modint32<2>;

template <class T> void test_polyhedron_count_default()
{
  using C = larger_int_t<T>;
  using Result = larger_int_t<C>;
  const int h = sizeof(T) == 1 ? 60 : sizeof(T) == 2 ? 10000 : 10000000;
  HalfPlaneIntersection<T> hpi;
  hpi.add(-1, 0, 0); hpi.add(0, -1, 0);
  hpi.add(0, 1, T(-h)); hpi.add(1, T(-h), T(-h));
  auto count = count_lattice_points(hpi.polyhedron());
  static_assert(is_same_v<decltype(count), optional<Result>>);
  Result expected = Result(h + 1) * (h + 1) + Result(h) * h * (h + 1) / 2;
  assert(count && *count == expected);
  assert(*count > numeric_limits<C>::max());
  assert(count_lattice_points<M>(hpi.polyhedron()) == optional<M>(M(expected)));
  auto point = find_lattice_point(hpi.polyhedron());
  static_assert(is_same_v<decltype(point), optional<Point<C>>>);
  assert(point && point->x >= 0 && point->y >= 0 && point->y <= h);
  assert(point->x - C(h) * point->y <= h);
}

template <class Calc> void test_unbounded_quadratic_range()
{
  const Calc h = sizeof(Calc) <= sizeof(ll) ? 100000000LL : 100000000000000LL;
  for (Calc s : {Calc(-h), Calc(-h / 2), Calc(0), Calc(h / 2), h})
    for (Calc t : {Calc(-h), h})
    {
      ConvexPolyhedron2D<Calc, Calc> region;
      region.cut(h, h - 1, -s); region.cut(-h, 1 - h, s);
      region.cut(h - 1, h - 2, -t);
      assert(!region.empty() && !region.is_bounded());
      assert(has_lattice_point(region) && !count_lattice_points(region));
      auto point = find_lattice_point(region);
      assert(point);
      assert(Big(h) * point->x + Big(h - 1) * point->y == Big(s));
      assert(Big(h - 1) * point->x + Big(h - 2) * point->y <= Big(t));
      assert(abs(point->x) <= 2 * h * h + h && abs(point->y) <= 2 * h * h + h);
    }
}

BigR rational(F x) { return BigR(Big(x.num)) / Big(x.den); }

void test_modular_count()
{
  const i128 n = i128(1) << 80;
  vector<Point<i128>> integral{{0, 0}, {n, 0}, {n, n}, {0, n}};
  assert((count_lattice_points<M, i128>(integral) == (M(n) + 1) * (M(n) + 1)));
  assert((count_lattice_points<M2, i128>(integral) == 1));
  reverse(ALL(integral));
  assert((count_lattice_points<M, i128>(integral) == (M(n) + 1) * (M(n) + 1)));
  vector<Point<F>> fractional{{{1, 2}, {1, 2}}, {{2 * n + 1, 2}, {1, 2}},
                             {{2 * n + 1, 2}, {2 * n + 1, 2}}, {{1, 2}, {2 * n + 1, 2}}};
  assert((count_lattice_points<M, i128>(fractional) == M(n) * M(n)));
  assert((count_lattice_points<M2, i128>(fractional) == 0));
  assert(has_lattice_point(fractional));
  auto point = find_lattice_point<ll, i128>(fractional);
  assert(point && point->x >= 1 && point->y >= 1);
  ConvexPolyhedron2D<i128, i128> region;
  region.cut(-2, 0, 1); region.cut(2, 0, -2 * n - 1);
  region.cut(0, -2, 1); region.cut(0, 2, -2 * n - 1);
  auto count = count_lattice_points<M, i128>(region);
  assert(count && *count == M(n) * M(n));
  auto even = count_lattice_points<M2, i128>(region);
  assert(even && *even == 0 && has_lattice_point(region));
  auto narrow = find_lattice_point<ll, i128>(region);
  assert(narrow && narrow->x >= 1 && narrow->y >= 1);
}

void test_result_types()
{
  IntegerLinearProgramming2D<int> ip;
  ip.add(-1, 0, 0); ip.add(0, -1, 0); ip.add(-2, -3, 7);
  auto answer = ip.minimize<ll, ll>(1, 1);
  static_assert(is_same_v<decltype(answer), optional<pair<ll, Point<ll>>>>);
  assert(answer && answer->first == 3 && answer->second.x + answer->second.y == 3);
  auto mod = ip.minimize<M, ll>(1, 1);
  assert(mod && mod->first == M(3));
  auto point = ip.feasible_point<ll>();
  static_assert(is_same_v<decltype(point), optional<Point<ll>>>);
  assert(point && 2 * point->x + 3 * point->y >= 7);
  IntegerLinearProgramming2D<ll> normalized;
  normalized.add(-1, 100000000, 0); normalized.add(0, -1, 0);
  const i128 scale = i128(1) << 110;
  assert(normalized.minimize<ll>(scale, scale)->first == 0);
  assert(normalized.minimize<M>(scale, scale)->first == M(0));
  IntegerLinearProgramming2D<ll> wide_value;
  const ll x = 1LL << 30;
  wide_value.add(-1, 0, x);
  auto residue = wide_value.minimize<M, ll>(scale, 0);
  assert(residue && residue->first == M(scale) * M(x) && residue->second.x == x);
}

void test_division_comparison()
{
  const ll scale = 1LL << 45;
  mt19937_64 rng(20261128);
  using Region = ConvexPolyhedron2D<ll, i128>;
  for (int trial = 0; trial < 300; ++trial)
  {
    vector<HalfPlane2D<ll>> hs{{1, 0, -2}, {-1, 0, -2}, {0, 1, -2}, {0, -1, -2}};
    for (int i = 0; i < 8; ++i)
      hs.push_back({ll(rng() % (2 * scale + 1)) - scale,
                    ll(rng() % (2 * scale + 1)) - scale, -ll(rng() % scale) - 1});
    auto p = Region::from_halfplanes(hs);
    assert(!p.empty() && p.is_bounded());
    BigR expected;
    bool found = false;
    for (size_t i = 0; i < hs.size(); ++i) for (size_t j = 0; j < i; ++j)
    {
      auto a = hs[i], b = hs[j];
      Big w = Big(a.a) * b.b - Big(a.b) * b.a;
      if (w == 0) continue;
      BigR x = BigR(Big(a.b) * b.c - Big(a.c) * b.b) / w;
      BigR y = BigR(Big(a.c) * b.a - Big(a.a) * b.c) / w;
      bool valid = true;
      for (auto h : hs) if (Big(h.a) * x + Big(h.b) * y + h.c > 0) { valid = false; break; }
      if (valid && (!found || x + y < expected)) expected = x + y, found = true;
    }
    assert(found);
    auto minimum = p.minimize(1, 1);
    assert(minimum && rational(minimum->first) == expected);
    for (auto v : p.finite_vertices())
    {
      assert(p.contains(v) == Location::Boundary);
      for (auto h : hs) assert(Big(h.a) * rational(v.x) + Big(h.b) * rational(v.y) + h.c <= 0);
    }
  }
}

void test_linear_sign()
{
  mt19937_64 rng(20261129);
  auto wide = [&]
  {
    i128 value = i128(((u128(rng()) << 64) | rng()) >> 2);
    return rng() % 2 ? value : -value;
  };
  for (int i = 0; i < 15000; ++i)
  {
    HalfPlane2D<i128> h{wide(), wide(), wide(), -1};
    geometry_detail::LatticeHomogeneousPoint<i128> p{wide(), wide(), wide()};
    Big value = Big(h.a) * p.x + Big(h.b) * p.y + Big(h.c) * p.w;
    int expected = int(value > 0) - int(value < 0);
    assert(geometry_detail::linear_sign(h, p) == expected);
  }
  const i128 m = i128(1) << 100;
  for (int change = -1; change <= 1; ++change)
  {
    HalfPlane2D<i128> h{m - 1, m - 2 + change, -m, -1};
    geometry_detail::LatticeHomogeneousPoint<i128> p{m - 2, 1, m - 2};
    assert(geometry_detail::linear_sign(h, p) == change);
    h.a = -h.a; h.b = -h.b; h.c = -h.c;
    assert(geometry_detail::linear_sign(h, p) == -change);
  }
}

void test_thin_intervals()
{
  const i128 n = i128(1) << 80, m = i128(1) << 40;
  ConvexPolyhedron2D<i128, i128> empty_strip;
  empty_strip.cut(-1, 0, 0); empty_strip.cut(1, 0, -n);
  empty_strip.cut(8, -8, 3); empty_strip.cut(-8, 8, -5);
  assert(count_lattice_points(empty_strip) == 0);
  assert(!has_lattice_point(empty_strip) && !find_lattice_point(empty_strip));
  ConvexPolyhedron2D<i128, i128> sparse;
  sparse.cut(-1, 0, 0); sparse.cut(1, 0, -n - 2);
  sparse.cut(2, -2 * m, 1); sparse.cut(-2, 2 * m, -3);
  assert(count_lattice_points(sparse) == m);
  assert(has_lattice_point(sparse));
  auto point = find_lattice_point<ll, i128>(sparse);
  assert(point && point->x == ll(m - 1) && point->y == 1);
  IntegerLinearProgramming2D<i128> ip;
  ip.add(-1, 0, 0); ip.add(1, 0, -n - 2);
  ip.add(2, -2 * m, 1); ip.add(-2, 2 * m, -3);
  auto minimum = ip.minimize<ll, ll>(1, 0);
  assert(minimum && minimum->first == ll(m - 1) && minimum->second == Point<ll>(ll(m - 1), 1));
}

void test_rational_coefficients()
{
  mt19937 rng(20261130);
  bool fallback_needed = false;
  for (int trial = 0; trial < 100; ++trial)
  {
    ll h = 10000000 + rng() % 1000;
    vector<Point<Rational<ll>>> p{
        {{h / 3 + ll(rng() % 100), h - 1}, {h / 4 + ll(rng() % 100), h - 3}},
        {{2 * h + h / 3, h - 5}, {h / 5, h - 7}},
        {{h / 5, h - 11}, {2 * h + h / 3, h - 13}}};
    vector<pair<BigR, BigR>> q;
    for (auto v : p) q.push_back({BigR(v.x.num) / v.x.den, BigR(v.y.num) / v.y.den});
    int expected = 0;
    for (int x = 0; x <= 3; ++x) for (int y = 0; y <= 3; ++y)
    {
      bool inside = true;
      for (int i = 0; i < 3; ++i)
      {
        auto a = q[i], b = q[(i + 1) % 3];
        if ((b.first - a.first) * (y - a.second) - (b.second - a.second) * (x - a.first) < 0)
          inside = false;
      }
      expected += inside;
    }
    assert((count_lattice_points<ll, i128>(p) == expected));
    assert(has_lattice_point(p) == (expected != 0));
    auto point = find_lattice_point<ll, i128>(p);
    assert(point.has_value() == (expected != 0));
    auto a = geometry_detail::lattice_point<i128>(p[0]), b = geometry_detail::lattice_point<i128>(p[1]);
    i128 nx = a.y * b.w - a.w * b.y, ny = a.w * b.x - a.x * b.w;
    i128 g = gcd(nx, ny); nx /= g; ny /= g;
    Big first = Big(nx) * a.x, second = Big(ny) * a.y;
    Big limit(numeric_limits<i128>::max());
    fallback_needed |= first > limit || first < -limit || second > limit || second < -limit;
  }
  assert(fallback_needed);
}

void test_implicit_vertices()
{
  const i128 d = (i128(1) << 60) + 7, e = (i128(1) << 69) + 3;
  vector<HalfPlane2D<i128>> rows{{d, d - 1, -e}, {-d, 1 - d, -e + 1},
                                {d - 1, -d, -e + 2}, {1 - d, d, -e + 3}};
  auto p = ConvexPolyhedron2D<i128, i128>::from_halfplanes(rows);
  assert(p.is_bounded() && p.dimension() == 2 && p.finite_vertex_count() == 4);
  auto intersections = p.vertex_intersections();
  assert(intersections.size() == 4);
  for (auto v : intersections)
  {
    i128 x = v.floor_x(), y = v.floor_y();
    assert(abs(x) < 600 && abs(y) < 600);
    for (auto h : rows) assert(v.side(h) <= 0);
  }
  ll count = 0, optimum = 10000;
  for (ll x = -600; x <= 600; ++x) for (ll y = -600; y <= 600; ++y)
  {
    bool ok = true;
    for (auto h : rows) if (h.a * x + h.b * y + h.c > 0) ok = false;
    if (ok) ++count, optimum = min(optimum, x + 2 * y);
  }
  assert(count_lattice_points<ll>(p) == count);
  assert(has_lattice_point(p));
  auto witness = find_lattice_point<ll>(p);
  assert(witness && p.contains(*witness) != Location::Outside);
  auto floating = p.polygon<ld>();
  assert(floating && floating->size() == 4);
  auto minimum = p.minimizer(1, 2);
  assert(minimum && minimum->ceil_linear(1, 2) <= optimum);
  IntegerLinearProgramming2D<i128, i128> ip;
  for (auto h : rows) ip.add(h.a, h.b, h.c);
  auto answer = ip.minimize<ll, ll>(1, 2);
  assert(answer && answer->first == optimum && p.contains(answer->second) != Location::Outside);
  auto clipped = p;
  clipped.cut(1, 2, -optimum);
  assert(has_lattice_point(clipped));
  assert(!clipped.empty() && clipped.is_bounded());
  local(dump(p, minimum, answer));
}

int main()
{
  test_modular_count(); test_result_types(); test_division_comparison(); test_linear_sign();
  test_rational_coefficients(); test_thin_intervals();
  test_implicit_vertices();
  test_unbounded_quadratic_range<ll>(); test_unbounded_quadratic_range<i128>();
  test_polyhedron_count_default<signed char>(); test_polyhedron_count_default<short>();
  test_polyhedron_count_default<int>();
  PRINT("Hello World");
}
