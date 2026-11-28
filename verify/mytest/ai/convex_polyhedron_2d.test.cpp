#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "geometry/lattice_points.hpp"
#include "geometry/convex_cut.hpp"

using F = Rational<i128>;
using P = Point<F>;
using Region = ConvexPolyhedron2D<ll, i128>;
using H = HalfPlane2D<ll>;

bool feasible(const vector<H> &hs, const P &p)
{
  for (auto h : hs) if (F(h.a) * p.x + F(h.b) * p.y + F(h.c) > F(0)) return false;
  return true;
}

vector<P> distinct(vector<P> p)
{
  sort(ALL(p));
  p.erase(unique(ALL(p)), p.end());
  return p;
}

vector<P> intersections(const vector<H> &hs)
{
  vector<P> points;
  for (size_t i = 0; i < hs.size(); ++i) for (size_t j = 0; j < i; ++j)
  {
    auto a = hs[i], b = hs[j];
    i128 w = i128(a.a) * b.b - i128(a.b) * b.a;
    if (w == 0) continue;
    P p{F(i128(a.b) * b.c - i128(a.c) * b.b, w),
        F(i128(a.c) * b.a - i128(a.a) * b.c, w)};
    if (feasible(hs, p)) points.push_back(p);
  }
  return distinct(std::move(points));
}

bool negative_direction(const vector<H> &hs, ll p, ll q)
{
  vector<pair<ll, ll>> candidates{{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (auto h : hs)
  {
    if (h.a == 0 && h.b == 0) continue;
    candidates.push_back({-h.b, h.a}); candidates.push_back({h.b, -h.a});
  }
  for (auto [x, y] : candidates)
  {
    bool valid = true;
    for (auto h : hs) if (h.a * x + h.b * y > 0) valid = false;
    if (valid && p * x + q * y < 0) return true;
  }
  return false;
}

void test_examples()
{
  Region p;
  assert(!p.empty() && !p.is_bounded() && p.dimension() == 2 && !p.polygon());
  assert(p.contains(P(100, -200)) == Location::Inside);
  assert(p.feasible_point() == optional<P>(P(0, 0)));
  assert(p.minimize(0, 0)->first == F(0));
  assert(!p.minimize(1, 0) && p.is_unbounded(1, 0));
  assert(has_lattice_point(p) && !count_lattice_points(p));
  assert(find_lattice_point(p));
  p.cut(-1, 0, 1);
  assert(p.minimize(1, 0)->first == F(1));
  assert(p.minimize(1, 0)->second.x == F(1));
  assert(feasible({{-1, 0, 1}}, *p.feasible_point()));
  p.cut(1, 0, -2);
  assert(!p.is_bounded() && p.dimension() == 2);
  assert(p.minimize(-1, 0)->first == F(-2));
  assert(p.minimize(1, 0)->first == F(1));
  p.cut(0, -1, 3);
  assert(p.minimize(1, 1)->first == F(4));
  p.cut(0, 1, -4);
  assert(p.is_bounded() && p.polygon()->size() == 4);
  assert(count_lattice_points(p) == 4);
  p.cut(1, 0, 0);
  assert(p.empty() && p.is_bounded() && p.dimension() == -1);
  assert(p.polygon() && p.polygon()->empty());
  assert(count_lattice_points(p) == 0 && !has_lattice_point(p) && !find_lattice_point(p));
  assert(!p.feasible_point() && !p.minimize(0, 0) && !p.is_unbounded(1, 0));

  Region fractional;
  fractional.cut(2, 0, -1); fractional.cut(-2, 0, 1);
  assert(!fractional.is_bounded() && fractional.dimension() == 1);
  assert(!has_lattice_point(fractional) && count_lattice_points(fractional) == 0);
  assert(!find_lattice_point(fractional));
  fractional.cut(0, -1, 0);
  assert(!has_lattice_point(fractional));
  fractional.clear();
  fractional.cut(-3, 0, 1); fractional.cut(3, 0, -2); fractional.cut(0, -1, 0);
  assert(!has_lattice_point(fractional) && count_lattice_points(fractional) == 0);
  fractional.clear();
  fractional.cut(-2, 0, 1); fractional.cut(2, 0, -3);
  assert(fractional.has_lattice_point_unbounded());
  assert(!count_lattice_points(fractional));
  assert(find_lattice_point(fractional)->x == 1);

  Region ray;
  ray.cut(1, -2, 0); ray.cut(-1, 2, 0); ray.cut(-1, 0, 3);
  assert(ray.dimension() == 1 && !ray.is_bounded());
  assert(ray.finite_vertices() == vector<P>({{3, F(3, 2)}}));
  assert(ray.minimize(1, 1)->first == F(9, 2));
  assert(!ray.minimize(-1, -1));
  auto point = find_lattice_point(ray);
  assert(point && point->x >= 3 && point->x == 2 * point->y);

  ConvexCut<ll> cut;
  assert(!cut.empty() && !cut.is_bounded() && !cut.polygon());
  cut.cut(Point<ll>{1, 0}, Point<ll>{1, 1});
  assert(cut.polyhedron().minimize(-1, 0)->first == F(-1));
  static_assert(!is_constructible_v<ConvexCut<ll>, ll>);
  ConvexCut<unsigned int> square(vector<Point<unsigned int>>{{0, 0}, {5, 0}, {5, 5}, {0, 5}});
  square.cut(Point<unsigned int>{1, 1}, Point<unsigned int>{1, 0});
  assert(square.is_bounded());
  for (auto v : square.nw_poly()) assert(F(1) <= v.x && v.x <= F(5));
}

void test_random_geometry()
{
  mt19937 rng(20261126);
  for (int trial = 0; trial < 2000; ++trial)
  {
    vector<H> hs;
    for (int i = 0, n = rng() % 11; i < n; ++i)
      hs.push_back({int(rng() % 11) - 5, int(rng() % 11) - 5, int(rng() % 31) - 15, i});
    auto clipped = hs;
    for (auto h : vector<H>{{1, 0, -1000}, {-1, 0, -1000}, {0, 1, -1000}, {0, -1, -1000}})
      clipped.push_back(h);
    auto candidates = intersections(clipped), finite = intersections(hs);
    bool unbounded = false;
    for (auto v : candidates) unbounded |= abs(v.x) == F(1000) || abs(v.y) == F(1000);
    auto hull = convex_hull(candidates);
    int dimension = hull.empty() ? -1 : hull.size() == 1 ? 0 : hull.size() == 2 ? 1 : 2;
    auto p = Region::from_halfplanes(hs);
    Region sequential;
    for (auto h : hs) sequential.cut(h);
    assert(p.empty() == candidates.empty());
    assert(p.dimension() == dimension && p.is_bounded() == !unbounded);
    assert(sequential.empty() == p.empty());
    assert(sequential.dimension() == p.dimension() && sequential.is_bounded() == p.is_bounded());
    assert(distinct(p.finite_vertices()) == finite);
    assert(distinct(sequential.finite_vertices()) == finite);
    assert(p.polygon().has_value() == !unbounded);
    for (auto d : p.recession_directions())
    {
      assert(d.x != 0 || d.y != 0);
      for (auto h : hs) assert(h.a * d.x + h.b * d.y <= 0);
    }
    auto witness = p.feasible_point();
    assert(witness.has_value() == !candidates.empty());
    if (witness) assert(feasible(hs, *witness));
    for (int objective = 0; objective < 4; ++objective)
    {
      ll a = int(rng() % 13) - 6, b = int(rng() % 13) - 6;
      bool neg = !candidates.empty() && negative_direction(hs, a, b);
      assert(p.is_unbounded(a, b) == neg);
      auto answer = p.minimize(a, b), other = sequential.minimize(a, b);
      assert(answer.has_value() == (!candidates.empty() && !neg));
      assert(other.has_value() == answer.has_value());
      if (answer)
      {
        F expected = F(a) * candidates[0].x + F(b) * candidates[0].y;
        for (auto v : candidates) chmin(expected, F(a) * v.x + F(b) * v.y);
        assert(answer->first == expected && other->first == expected);
        assert(feasible(hs, answer->second) && feasible(hs, other->second));
        assert(answer->first == F(a) * answer->second.x + F(b) * answer->second.y);
      }
    }
  }
}

void test_lattice_random()
{
  mt19937 rng(20992026);
  for (int trial = 0; trial < 1000; ++trial)
  {
    vector<H> hs{{1, 0, -4}, {-1, 0, -4}, {0, 1, -4}, {0, -1, -4}};
    for (int i = 0, n = rng() % 9; i < n; ++i)
      hs.push_back({int(rng() % 9) - 4, int(rng() % 9) - 4, int(rng() % 17) - 8});
    auto p = Region::from_halfplanes(hs);
    int count = 0;
    for (int x = -4; x <= 4; ++x) for (int y = -4; y <= 4; ++y)
      count += feasible(hs, P(x, y));
    assert(count_lattice_points(p) == count);
    assert(has_lattice_point(p) == (count != 0));
    auto point = find_lattice_point(p);
    assert(point.has_value() == (count != 0));
    if (point) assert(feasible(hs, P(F(point->x), F(point->y))));
  }
  for (int trial = 0; trial < 1500; ++trial)
  {
    ll a = int(rng() % 13) - 6, b = int(rng() % 13) - 6;
    if (a == 0 && b == 0) a = 1;
    ll g = gcd(a, b); a /= g; b /= g;
    F low(int(rng() % 21) - 10, rng() % 8 + 1);
    F high = low + F(rng() % 9, rng() % 8 + 1);
    vector<H> hs{{-ll(low.den) * a, -ll(low.den) * b, ll(low.num)},
                 {ll(high.den) * a, ll(high.den) * b, -ll(high.num)}};
    if (trial % 2) hs.push_back({b, -a, int(rng() % 21) - 10});
    auto p = Region::from_halfplanes(hs);
    assert(!p.empty() && !p.is_bounded());
    bool expected = divceil<i128>(low.num, low.den) <= divfloor<i128>(high.num, high.den);
    assert(has_lattice_point(p) == expected);
    assert(p.has_lattice_point_unbounded() == expected);
    auto count = count_lattice_points(p);
    assert(expected ? !count : count && *count == 0);
    auto point = find_lattice_point(p);
    assert(point.has_value() == expected);
    if (point) assert(feasible(hs, P(F(point->x), F(point->y))));
  }
}

template <class T> void test_type()
{
  using R = ConvexPolyhedron2D<T>;
  using V = typename R::value_type;
  vector<Point<T>> points{{T(1), T(1)}, {T(3), T(1)}, {T(3), T(3)}, {T(1), T(3)}};
  R p(points);
  assert(p.is_bounded() && p.dimension() == 2);
  assert(p.contains(Point<T>{T(2), T(2)}) == Location::Inside);
  assert(p.minimize(T(1), T(1))->first == V(2));
  p.cut(Line<T>{Point<T>{T(2), T(1)}, Point<T>{T(2), T(3)}});
  assert(p.polygon()->size() == 4);
  if constexpr (is_integral_ext<T> || is_rational_v<T>) assert(count_lattice_points(p) == 6);
  auto copy = p;
  p.cut(-1, 0, 4);
  assert(p.empty() && !copy.empty());
  auto moved = std::move(copy);
  assert(moved.is_bounded() && moved.dimension() == 2);
  copy.clear(); assert(!copy.is_bounded() && !copy.empty());
  local(dump(moved));
}

void test_intersection_view()
{
  using Narrow = ConvexPolyhedron2D<ll, ll>;
  vector<HalfPlane2D<ll>> rows{{1, 0, -3, -1}, {-1, 0, 0, -1},
                              {0, 1, -2, -1}, {0, -1, 0, -1}};
  auto p = Narrow::from_halfplanes(rows);
  auto view = p.vertex_intersections();
  static_assert(std::ranges::random_access_range<decltype(view)>);
  vector<Point<F>> points;
  for (auto v : view) points.push_back(v.point<F>());
  assert(points.size() == 4 && p.polygon<F>() == optional<Polygon<F>>(points));
  assert(p.boundary_halfplanes().size() == 4);
  auto narrow = p.polygon<Rational<int>>();
  assert(narrow && narrow->size() == 4);
  for (size_t i = 0; i < view.size(); ++i) assert(view[i].point<F>() == points[i]);
  auto copy = p;
  p.cut(1, 0, -1);
  assert(copy.polygon<F>() == optional<Polygon<F>>(points));
  auto moved = std::move(copy);
  assert(moved.polygon<F>() == optional<Polygon<F>>(points));
  copy.clear();
  assert(copy.vertex_intersections().empty() && !copy.is_bounded());
  ConvexCut<ll, ll> cut(moved);
  assert(cut.polygon<F>() == optional<Polygon<F>>(points));
  assert(cut.nw_poly<F>().size() == 4);
  auto alias = moved;
  auto old = alias.polygon<F>();
  alias.cut(alias.halfplanes()[0]);
  assert(alias.polygon<F>() == old);
  alias.cut(alias.boundary_halfplanes()[0]);
  assert(alias.polygon<F>() == old);
  local(dump(view, moved, cut));
}

void test_wide_and_fractional()
{
  {
    vector<HalfPlane2D<double>> rows{{-1e-8, 1, 0}, {1e-8, 1, 0}};
    auto near = ConvexPolyhedron2D<double>::from_halfplanes(rows, 1e-6);
    assert(!near.empty() && !near.is_bounded());
    assert(near.contains(Point<double>{0, -1}) == Location::Inside);
  }
  {
    const i128 h = i128(1) << 40;
    ConvexPolyhedron2D<i128, i128> narrow;
    narrow.cut(h, 0, -1); narrow.cut(-h, 0, 1);
    narrow.cut(0, 1, 0); narrow.cut(0, -1, 0);
    auto a = narrow.minimize<Rational<int>, F>(h, 0);
    assert(a && a->first == Rational<int>(1) && a->second.x == F(1, h));
    auto b = narrow.minimize<int, F>(h, 0);
    assert(b && b->first == 1);
    auto c = narrow.minimize<ld, ld>(h, 0);
    assert(c && abs(c->first - 1) < 1e-14L);
    narrow.clear(); narrow.cut(-1, 0, 0); narrow.cut(0, -1, 0);
    auto zero = narrow.minimize<Rational<ll>, Rational<ll>>(h, h);
    assert(zero && zero->first == Rational<ll>(0));
  }
  const i128 shift = i128(1) << 70;
  ConvexPolyhedron2D<i128, i128> p;
  p.cut(-1, 0, shift); p.cut(1, 0, -shift - 2);
  p.cut(0, -1, -shift); p.cut(0, 1, shift - 2);
  assert(p.is_bounded() && count_lattice_points(p) == 9);
  assert(p.minimize(1, 1)->first == F(0));
  assert(find_lattice_point(p));
  const i128 cost = i128(1) << 110;
  ConvexPolyhedron2D<ll, i128> q;
  q.cut(-1, 100000000, 0); q.cut(0, -1, 0);
  assert(!q.is_unbounded(cost, cost));
  assert(q.minimize(cost, cost)->first == F(0));
  assert(q.is_unbounded(-cost, 0));
  using Small = Rational<ll>;
  ConvexPolyhedron2D<Small> point(vector<Point<Small>>{{{1, 2}, {1, 3}}});
  auto answer = point.minimize(Small(1, 2), Small(1, 3));
  assert(answer && answer->first == F(13, 36));
  assert(!has_lattice_point(point) && count_lattice_points(point) == 0);
  ConvexPolyhedron2D deduced(vector<Point<ll>>{{0, 0}, {1, 0}, {0, 1}});
  static_assert(is_same_v<decltype(deduced), ConvexPolyhedron2D<ll>>);
  auto constant = Region::from_halfplanes(vector<HalfPlane2D<const int>>{{-1, 0, 1}, {1, 0, -3}});
  assert(constant.minimize(1, 0)->first == F(1));
  assert(constant.has_lattice_point_unbounded());
}

void test_rational_rows()
{
  mt19937 rng(20261127);
  using R = Rational<ll>;
  using Q = ConvexPolyhedron2D<R>;
  for (int trial = 0; trial < 300; ++trial)
  {
    vector<H> hs;
    vector<HalfPlane2D<R>> rational;
    Q sequential;
    for (int i = 0, n = rng() % 12; i < n; ++i)
    {
      H h{int(rng() % 11) - 5, int(rng() % 11) - 5, int(rng() % 31) - 15, i};
      hs.push_back(h);
      ll denominator = rng() % 9 + 1;
      HalfPlane2D<R> row{R(h.a, denominator), R(h.b, denominator), R(h.c, denominator), i};
      rational.push_back(row);
      sequential.cut(row);
    }
    auto expected = Region::from_halfplanes(hs);
    auto actual = Q::from_halfplanes(rational);
    assert(actual.empty() == expected.empty() && sequential.empty() == expected.empty());
    assert(actual.dimension() == expected.dimension() && actual.is_bounded() == expected.is_bounded());
    assert(distinct(actual.finite_vertices()) == distinct(expected.finite_vertices()));
    assert(distinct(sequential.finite_vertices()) == distinct(expected.finite_vertices()));
    for (int i = 0; i < 4; ++i)
    {
      ll p = int(rng() % 9) - 4, q = int(rng() % 9) - 4, d = rng() % 7 + 1;
      auto a = actual.minimize(R(p, d), R(q, d)), b = expected.minimize(p, q);
      assert(a.has_value() == b.has_value());
      if (a) assert(a->first == b->first / F(d));
    }
    assert(has_lattice_point(actual) == has_lattice_point(expected));
    auto witness = find_lattice_point(actual);
    assert(witness.has_value() == has_lattice_point(actual));
    if (witness) assert(feasible(hs, P(F(witness->x), F(witness->y))));
  }
}

void test_input_normalization_calculation()
{
  {
    const int h = 1600000000;
    vector<Point<int>> points{{-h, -h}, {h, -h}, {h, h}, {-h, h}};
    ConvexPolyhedron2D<int> region(points);
    assert(region.is_bounded() && region.contains(Point<int>(0, 0)) == Location::Inside);
    assert(area(*region.polygon()) == F(4 * i128(h) * h));
  }
  using R = Rational<int>;
  vector<Point<R>> points{{R(1, 1000003), R(1, 1000033)},
                          {R(1, 1000037), R(1, 1000039)}, {0, 0}};
  F expected(14000552, i128(1000003) * 1000033 * 1000037 * 1000039);
  for (int reverse_input = 0; reverse_input < 2; ++reverse_input)
  {
    ConvexPolyhedron2D<R> region(points);
    assert(region.is_bounded() && region.dimension() == 2);
    auto polygon = region.polygon();
    assert(polygon && polygon->size() == 3 && area(*polygon) == expected);
    for (const auto &p : points) assert(region.contains(p) == Location::Boundary);
    ConvexCut<R> cut(points);
    assert(cut.polygon() && area(*cut.polygon()) == expected);
    reverse(ALL(points));
  }
}

template <class T> void test_unsigned_input_orientation()
{
  vector<Point<T>> points{{0, 0}, {0, 5}, {5, 5}, {5, 0}};
  for (int reverse_input = 0; reverse_input < 2; ++reverse_input)
  {
    ConvexPolyhedron2D<T> region(points);
    assert(region.is_bounded() && region.dimension() == 2);
    assert(region.contains(Point<T>(2, 2)) == Location::Inside);
    assert(area(*region.polygon()) == F(25));
    assert(count_lattice_points(region) == 36);
    ConvexCut<T> cut(points);
    cut.cut(Point<T>(0, 2), Point<T>(5, 2));
    assert(cut.polygon() && area(*cut.polygon()) == F(15));
    assert(count_lattice_points(cut.polyhedron()) == 24);
    reverse(ALL(points));
  }
}

int main()
{
  test_intersection_view();
  test_examples(); test_random_geometry(); test_lattice_random(); test_wide_and_fractional(); test_rational_rows();
  test_type<int>(); test_type<ll>(); test_type<i128>(); test_type<unsigned int>(); test_type<u128>();
  test_type<Rational<ll>>(); test_type<Rational<i128>>();
  test_type<float>(); test_type<double>(); test_type<ld>(); test_type<f128>();
  test_input_normalization_calculation();
  test_unsigned_input_orientation<unsigned int>(); test_unsigned_input_orientation<ull>();
  test_unsigned_input_orientation<u128>();
  PRINT("Hello World");
}
