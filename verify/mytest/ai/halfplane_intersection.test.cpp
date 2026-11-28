#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "template/template_all_but_modint.hpp"
#include "convex/halfplane_intersection.hpp"
#include "geometry/polygon.hpp"

// Test focus: bounded, unbounded, and empty intersections; redundant boundaries and IDs;
// exact rational vertices, randomized clipping, and different integer coefficient types.
using HPI = HalfPlaneIntersection<ll>;
using Status = HPI::Status;

template <class T> void test_default_calculation_type()
{
  using C = larger_int_t<T>;
  using H = HalfPlaneIntersection<T>;
  using F = Rational<C>;
  static_assert(is_same_v<typename H::Fraction, F>);
  static_assert(is_same_v<typename H::Point, Point<F>>);
  static_assert(is_same_v<typename H::Polyhedron::coefficient_type, C>);
  H hpi;
  C h = numeric_limits<T>::max() / 16;
  hpi.add(T(h), T(h - 1), T(-h)); hpi.add(T(-h), T(1 - h), T(h));
  hpi.add(T(h - 1), T(h - 2), T(h)); hpi.add(T(1 - h), T(2 - h), T(-h));
  auto result = hpi.intersection();
  assert(result.status == H::Status::Bounded && result.vertices.size() == 1);
  Point<F> expected{F(-2 * h * h + 3 * h), F(2 * h * h - h)};
  assert(result.vertices.front() == expected);
  assert(hpi.polyhedron().contains(expected) == Location::Boundary);
  auto widened = hpi.template polygon<Rational<i128>>();
  assert(widened.front() == Point<Rational<i128>>(expected));
  auto copy = hpi;
  assert(copy.polygon() == hpi.polygon());
  local(dump(copy));
}

long double real(const HPI::Fraction &x)
{
  return static_cast<long double>(x.num) / static_cast<long double>(x.den);
}

bool near(long double x, long double y, long double eps = 1e-9L)
{
  return abs(x - y) <= eps;
}

long double polygon_cross_sum(const vc<HPI::Point> &ps)
{
  long double res = 0;
  repi(i, ps.size())
  {
    const auto &p = ps[i], &q = ps[(i + 1) % ps.size()];
    res += real(p.x) * real(q.y) - real(p.y) * real(q.x);
  }
  return res;
}

long double polygon_area(const vc<HPI::Point> &ps) { return abs(polygon_cross_sum(ps)) / 2; }

void test_bounded_and_id()
{
  HPI hpi;
  hpi.add(1, 0, -3);
  hpi.add(0, 1, -5, 42);
  hpi.add(-1, 0, -2);
  hpi.add(0, -1, -4);
  auto res = hpi.intersection();
  assert(res.status == Status::Bounded);
  assert(res.boundaries.size() == 4);
  assert(res.vertices.size() == 4);
  assert(polygon_cross_sum(res.vertices) > 0);
  assert(near(polygon_area(res.vertices), 45));

  set<int> ids;
  for (auto h : res.boundaries) ids.insert(h.id);
  assert(ids == set<int>({0, 2, 3, 42}));
  for (auto p : res.vertices)
  {
    assert(real(p.x) <= 3 + 1e-9L && real(p.x) >= -2 - 1e-9L);
    assert(real(p.y) <= 5 + 1e-9L && real(p.y) >= -4 - 1e-9L);
  }

  hpi.clear();
  hpi.add(1, 0, 0);
  assert(hpi.intersection().boundaries[0].id == 0);
}

void test_unbounded()
{
  {
    HPI hpi;
    auto res = hpi.intersection();
    assert(res.status == Status::Unbounded);
    assert(res.boundaries.empty() && res.vertices.empty());
  }
  {
    HPI hpi;
    hpi.add(1, 0, -1, 10);
    auto res = hpi.intersection();
    assert(res.status == Status::Unbounded);
    assert(res.boundaries.size() == 1 && res.boundaries[0].id == 10);
    assert(res.vertices.empty());
  }
  {
    HPI hpi;
    hpi.add(-1, 0, 0, 10);
    hpi.add(0, -1, 0, 20);
    auto res = hpi.intersection();
    assert(res.status == Status::Unbounded);
    assert(res.boundaries.size() == 2);
    assert(res.vertices.size() == 1);
    assert(res.vertices[0].x == HPI::Fraction(0));
    assert(res.vertices[0].y == HPI::Fraction(0));
  }
  {
    HPI hpi;
    hpi.add(-1, 0, 0);
    hpi.add(1, 0, -1);
    auto res = hpi.intersection();
    assert(res.status == Status::Unbounded);
    assert(res.boundaries.size() == 2);
    assert(res.vertices.empty());
  }
}

void test_empty_and_redundant()
{
  {
    HPI hpi;
    hpi.add(1, 0, 0);
    hpi.add(-1, 0, 1);
    assert(hpi.intersection().status == Status::Empty);
  }
  {
    HPI hpi;
    hpi.add(0, 0, -1);
    assert(hpi.intersection().status == Status::Unbounded);
    hpi.add(0, 0, 1);
    assert(hpi.intersection().status == Status::Empty);
  }
  {
    HPI hpi;
    hpi.add(1, 0, -5, 10);
    hpi.add(1, 0, -1, 20);
    auto res = hpi.intersection();
    assert(res.status == Status::Unbounded);
    assert(res.boundaries.size() == 1);
    assert(res.boundaries[0].id == 20);
  }
  {
    HPI hpi;
    hpi.add(-1, 0, 0);
    hpi.add(1, 0, -1);
    hpi.add(0, -1, 0);
    hpi.add(0, 1, 0);
    auto res = hpi.intersection();
    assert(res.status == Status::Bounded);
    assert(res.vertices.size() == 2);
    assert(contains_convex(res.vertices, HPI::Point(0, 0)) == Location::Boundary);
    assert(contains_convex(res.vertices, HPI::Point(1, 0)) == Location::Boundary);
    assert(contains_convex(res.vertices, HPI::Point(2, 0)) == Location::Outside);
  }
  {
    HPI hpi;
    hpi.add(-1, 0, 0);
    hpi.add(1, 0, 0);
    hpi.add(0, -1, 0);
    hpi.add(0, 1, 0);
    auto res = hpi.intersection();
    assert(res.status == Status::Bounded);
    assert(res.vertices == vc<HPI::Point>({{0, 0}}));
    assert(contains_convex(res.vertices, HPI::Point(0, 0)) == Location::Boundary);
    assert(contains_convex(res.vertices, HPI::Point(1, 0)) == Location::Outside);
  }
}

void test_rational_vertices()
{
  HPI hpi;
  hpi.add(-1, 0, 0);
  hpi.add(0, -1, 0);
  hpi.add(2, 2, -1);
  auto res = hpi.intersection();
  assert(res.status == Status::Bounded);
  assert(res.vertices.size() == 3);
  set<pair<HPI::Fraction, HPI::Fraction>> vertices;
  for (const auto &p : res.vertices) vertices.emplace(p.x, p.y);
  assert((vertices == set<pair<HPI::Fraction, HPI::Fraction>>{
                          {{0}, {0}}, {{0}, {1, 2}}, {{1, 2}, {0}}}));
  assert(near(polygon_area(res.vertices), 0.125L));
}

struct NaivePoint
{
  long double x, y;
};

vc<NaivePoint> clip(vc<NaivePoint> ps, ll a, ll b, ll c)
{
  vc<NaivePoint> res;
  repi(i, ps.size())
  {
    NaivePoint p = ps[i], q = ps[(i + 1) % ps.size()];
    long double pv = a * p.x + b * p.y + c;
    long double qv = a * q.x + b * q.y + c;
    bool pin = pv <= 1e-12L, qin = qv <= 1e-12L;
    if (pin) res.eb(p);
    if (pin != qin)
    {
      long double t = pv / (pv - qv);
      res.eb(NaivePoint{p.x + (q.x - p.x) * t,
                        p.y + (q.y - p.y) * t});
    }
  }
  return res;
}

long double naive_area(const vc<NaivePoint> &ps)
{
  long double res = 0;
  repi(i, ps.size())
  {
    const auto &p = ps[i], &q = ps[(i + 1) % ps.size()];
    res += p.x * q.y - p.y * q.x;
  }
  return abs(res) / 2;
}

void test_random()
{
  constexpr ll B = 1000;
  mt19937 rng(1234567);
  repi(_, 2000)
  {
    HPI hpi;
    vc<tuple<ll, ll, ll>> hs;
    int n = rng() % 16;
    repi(i, n)
    {
      ll a = int(rng() % 11) - 5, b = int(rng() % 11) - 5;
      if (a == 0 && b == 0) a = 1;
      ll c = int(rng() % 41) - 20;
      hs.eb(a, b, c);
      hpi.add(a, b, c, i);
    }

    vc<NaivePoint> ps = {{-B, -B}, {B, -B}, {B, B}, {-B, B}};
    for (auto [a, b, c] : hs) ps = clip(std::move(ps), a, b, c);
    long double area = naive_area(ps);
    auto res = hpi.intersection();
    if (ps.empty())
    {
      assert(res.status == Status::Empty);
      continue;
    }

    bool touches_box = false;
    for (auto p : ps)
      touches_box |= abs(abs(p.x) - B) <= 1e-8L || abs(abs(p.y) - B) <= 1e-8L;
    assert(res.status == (touches_box ? Status::Unbounded : Status::Bounded));
    if (!touches_box)
    {
      if (area > 1e-8L) assert(polygon_cross_sum(res.vertices) > 0);
      else assert(res.vertices.size() <= 2);
      assert(near(polygon_area(res.vertices), area, 1e-7L));
    }
    for (auto p : res.vertices)
      for (auto [a, b, c] : hs)
        assert(a * real(p.x) + b * real(p.y) + c <= 1e-7L);
  }
}

void test_degenerate()
{
  auto check = [](const vc<array<ll, 3>> &hs, Status status, vc<HPI::Point> expected)
  {
    HPI hpi;
    for (auto h : hs) hpi.add(h[0], h[1], h[2]);
    auto res = hpi.intersection();
    assert(res.status == status);
    sort(ALL(res.vertices));
    sort(ALL(expected));
    assert(res.vertices == expected);
    for (auto p : res.vertices)
      for (auto h : hs)
        assert(HPI::Fraction(h[0]) * p.x + HPI::Fraction(h[1]) * p.y + HPI::Fraction(h[2]) <= HPI::Fraction(0));
  };
  check({{-1, 0, 0}, {0, -1, 0}, {1, 1, 0}}, Status::Bounded, {{0, 0}});
  check({{2, 0, -1}, {-2, 0, 1}, {0, 3, -1}, {0, -3, 1}},
        Status::Bounded, {{{1, 2}, {1, 3}}});
  check({{1, -2, 0}, {-1, 2, 0}, {-1, 0, 0}, {1, 0, -3}},
        Status::Bounded, {{0, 0}, {3, {3, 2}}});
  check({{1, -2, 0}, {-1, 2, 0}}, Status::Unbounded, {});
  check({{1, -2, 0}, {-1, 2, 0}, {-1, 0, 0}}, Status::Unbounded, {{0, 0}});
  check({{1, -2, 0}, {-1, 2, 0}, {1, 1, 0}, {2, 2, 0}},
        Status::Unbounded, {{0, 0}});
  check({{1, -2, 0}, {-1, 2, 0}, {-1, 0, 1}, {1, 0, 0}}, Status::Empty, {});
  check({{-1, 0, 0}, {0, -1, 0}, {1, 1, -1}, {1, 2, -2}},
        Status::Bounded, {{0, 0}, {1, 0}, {0, 1}});
  check({{-1, 0, 0}, {0, -1, 0}, {1, 1, -1}, {1, 1, 0}, {2, 1, 0}},
        Status::Bounded, {{0, 0}});
}

void test_exact_random()
{
  constexpr ll B = 1000;
  mt19937 rng(20261125);
  repi(trial, 20000)
  {
    HPI hpi;
    vc<array<ll, 3>> hs;
    auto add = [&](ll a, ll b, ll c)
    {
      hs.push_back({a, b, c});
      hpi.add(a, b, c);
    };
    ll a = int(rng() % 11) - 5, b = int(rng() % 11) - 5;
    if (a == 0 && b == 0) a = 1;
    ll c = int(rng() % 21) - 10;
    if (trial % 4 == 1)
    {
      add(a, b, c);
      add(-a, -b, -c);
    }
    if (trial % 4 == 2)
    {
      add(2, 0, -c);
      add(-2, 0, c);
      add(0, 3, -a);
      add(0, -3, a);
    }
    if (trial % 4 == 3)
    {
      add(1, 0, -c);
      add(0, 1, -a);
      add(-1, -1, a + c);
    }
    for (int i = 0, n = rng() % 13; i < n; ++i)
    {
      ll x = int(rng() % 11) - 5, y = int(rng() % 11) - 5;
      ll z = int(rng() % 41) - 20;
      add(x, y, z);
    }
    const int real_n = hs.size();
    hs.push_back({1, 0, -B});
    hs.push_back({-1, 0, -B});
    hs.push_back({0, 1, -B});
    hs.push_back({0, -1, -B});
    vc<HPI::Point> candidates, finite;
    for (int i = 0; i < int(hs.size()); ++i)
      for (int j = 0; j < i; ++j)
      {
        auto [a, b, c] = hs[i];
        auto [d, e, f] = hs[j];
        i128 den = i128(a) * e - i128(b) * d;
        if (den == 0) continue;
        i128 x = i128(b) * f - i128(c) * e;
        i128 y = i128(c) * d - i128(a) * f;
        if (den < 0) den = -den, x = -x, y = -y;
        bool ok = true;
        for (auto h : hs)
          if (h[0] * x + h[1] * y + h[2] * den > 0) { ok = false; break; }
        if (!ok) continue;
        HPI::Point p{{x, den}, {y, den}};
        candidates.push_back(p);
        if (i < real_n && j < real_n) finite.push_back(p);
      }
    auto distinct = [](vc<HPI::Point> &ps)
    {
      sort(ALL(ps));
      ps.erase(unique(ALL(ps)), ps.end());
    };
    distinct(candidates);
    distinct(finite);
    auto res = hpi.intersection();
    if (candidates.empty())
    {
      if (res.status != Status::Empty)
      {
        cerr << "trial " << trial << '\n';
        for (auto h : hs) cerr << h[0] << ' ' << h[1] << ' ' << h[2] << '\n';
        for (auto p : res.vertices) cerr << p << '\n';
      }
      assert(res.status == Status::Empty);
      assert(res.vertices.empty());
      assert(hpi.polygon().empty());
      assert(hpi.is_bounded());
      assert(hpi.boundary_ids().empty());
      continue;
    }
    bool unbounded = false;
    for (auto p : candidates)
      unbounded |= p.x == HPI::Fraction(B) || p.x == HPI::Fraction(-B) ||
                   p.y == HPI::Fraction(B) || p.y == HPI::Fraction(-B);
    assert(res.status == (unbounded ? Status::Unbounded : Status::Bounded));
    assert(hpi.is_bounded() == !unbounded);
    auto polygon = hpi.polyhedron().polygon();
    assert(polygon.has_value() == !unbounded);
    if (polygon)
    {
      assert(*polygon == hpi.polygon());
      auto polygon_size = polygon->size();
      distinct(*polygon);
      assert(polygon->size() == polygon_size);
      assert(*polygon == candidates);
    }
    const auto &ids = hpi.boundary_ids();
    assert(ids.size() == res.boundaries.size());
    for (size_t i = 0; i < ids.size(); ++i) assert(ids[i] == res.boundaries[i].id);
    auto original = res.vertices;
    distinct(res.vertices);
    assert(original.size() == res.vertices.size());
    assert(res.vertices == (unbounded ? finite : candidates));
    if (res.vertices.size() <= 2)
    {
      HPI replay;
      for (auto h : res.boundaries) replay.add(h.a, h.b, h.c, h.id);
      auto replayed = replay.intersection();
      assert(replayed.status == res.status);
      distinct(replayed.vertices);
      assert(replayed.vertices == res.vertices);
    }
    if (!unbounded && original.size() >= 3) assert(polygon_cross_sum(original) > 0);
    if (!unbounded)
      for (auto p : candidates) assert(contains_convex(original, p) == Location::Boundary);
  }
}

void test_lazy_queries()
{
  static_assert(is_same_v<decltype(declval<const HPI &>().polygon()), const Polygon<HPI::Fraction> &>);
  static_assert(is_same_v<decltype(declval<const HPI &>().boundary_ids()), const vc<int> &>);
  static_assert(is_nothrow_move_constructible_v<HPI>);
  static_assert(is_nothrow_move_assignable_v<HPI>);
  static_assert(!is_constructible_v<HPI, ll>);
  HPI hpi;
  const auto &view = hpi;
  assert(!view.is_bounded());
  assert(view.boundary_ids().empty());
  assert(!view.polyhedron().polygon());
  assert(view.polyhedron().finite_vertices().empty());

  hpi.add(-1, 0, 0, 37);
  assert(view.boundary_ids() == vc<int>({37}));
  assert(!view.is_bounded());
  assert(!view.polyhedron().polygon());

  hpi.add(1, 0, -3);
  hpi.add(0, -1, 0);
  hpi.add(0, 1, -3);
  const auto &polygon = view.polygon();
  const auto &ids = view.boundary_ids();
  assert(view.is_bounded());
  assert(area(polygon) == HPI::Fraction(9));
  assert(set<int>(ALL(ids)) == set<int>({1, 2, 3, 37}));
  const auto *points_data = polygon.data();
  const auto *ids_data = ids.data();
  for (int i = 0; i < 1000; ++i)
  {
    assert(&view.polygon() == &polygon);
    assert(&view.boundary_ids() == &ids);
    assert(view.polygon().data() == points_data);
    assert(view.boundary_ids().data() == ids_data);
    assert(view.is_bounded());
  }
  auto snapshot = view.intersection();
  assert(snapshot.vertices == polygon);
  snapshot.vertices.clear();
  snapshot.boundaries.clear();
  assert(view.polygon().data() == points_data);
  assert(view.boundary_ids().data() == ids_data);
  assert(area(view.polygon()) == HPI::Fraction(9));
  auto copy = hpi;
  const HPI const_copy = hpi;
  assert(const_copy.polygon() == polygon);
  assert(const_copy.boundary_ids() == ids);
  hpi.add(1, 0, 1);
  assert(view.boundary_ids().empty());
  assert(view.is_bounded());
  assert(view.polygon().empty());
  assert(area(copy.polygon()) == HPI::Fraction(9));

  copy.add(1, 0, -2);
  assert(area(copy.polygon()) == HPI::Fraction(6));
  auto copy_ids = copy.boundary_ids();
  assert(set<int>(ALL(copy_ids)) == set<int>({2, 3, 4, 37}));
  HPI assigned;
  assert(!assigned.polyhedron().polygon());
  assigned = copy;
  assert(assigned.polygon() == copy.polygon());
  assert(assigned.boundary_ids() == copy_ids);
  auto *self = &assigned;
  assigned = *self;
  assert(area(assigned.polygon()) == HPI::Fraction(6));
  HPI moved(std::move(assigned));
  assert(moved.polygon() == copy.polygon());
  assert(moved.boundary_ids() == copy_ids);
  assigned.clear();
  assert(!assigned.is_bounded());
  assert(!assigned.polyhedron().polygon());
  HPI move_assigned;
  assert(!move_assigned.polyhedron().polygon());
  move_assigned = std::move(moved);
  assert(move_assigned.polygon() == copy.polygon());
  assert(move_assigned.boundary_ids() == copy_ids);
  auto *move_self = &move_assigned;
  move_assigned = std::move(*move_self);
  assert(area(move_assigned.polygon()) == HPI::Fraction(6));
  moved.clear();
  moved.add(0, 0, -1);
  moved.add(1, 0, 0);
  assert(moved.boundary_ids() == vc<int>({1}));
  local(dump(move_assigned));

  hpi.clear();
  assert(!view.polyhedron().polygon());
  assert(!view.is_bounded());
  assert(view.boundary_ids().empty());
  hpi.add(0, 1, 0);
  hpi.add(0, -1, 0);
  assert(!view.is_bounded());
  assert(!view.polyhedron().polygon());
  assert(view.polyhedron().contains(HPI::Point(0, 0)) == Location::Boundary);
  assert(view.intersection().vertices.empty());
  hpi.add(-1, 0, 0);
  assert(!view.polyhedron().polygon());
  assert(!view.is_bounded());
  assert(view.intersection().vertices == vc<HPI::Point>({{0, 0}}));
  hpi.add(1, 0, 0);
  assert(view.polygon() == vc<HPI::Point>({{0, 0}}));
  assert(view.is_bounded());
  hpi.add(0, 0, 1);
  assert(view.polygon().empty());
  assert(view.is_bounded());
  assert(view.boundary_ids().empty());

  HPI labels;
  labels.add(-1, 0, 0, -1);
  labels.add(0, -1, 0, -1);
  assert(labels.boundary_ids() == vc<int>({-1, -1}));
  assert(labels.polyhedron().finite_vertices() == vc<HPI::Point>({{0, 0}}));
  assert(!labels.polyhedron().polygon());
  assert(!labels.is_bounded());
  labels.add(1, 0, -2, 9);
  labels.add(0, 1, -3, 8);
  auto label_ids = labels.boundary_ids();
  sort(ALL(label_ids));
  assert(label_ids == vc<int>({-1, -1, 8, 9}));
  assert(labels.is_bounded());
}

template <class I> void test_geometry_type()
{
  using H = HalfPlaneIntersection<I, i128>;
  using P = Point<Rational<i128>>;
  static_assert(is_same_v<typename H::Point, P>);
  static_assert(is_same_v<decltype(declval<typename H::Result>().vertices), Polygon<Rational<i128>>>);
  H hpi;
  hpi.add(1, 0, -1);
  hpi.add(-1, 0, 0);
  hpi.add(0, 1, -1);
  hpi.add(0, -1, 0);
  auto res = hpi.intersection();
  assert(res.status == H::Status::Bounded);
  assert(area(res.vertices) == Rational<i128>(1));
  assert(contains_convex(res.vertices, P({1, 2}, {1, 2})) == Location::Inside);
  auto copied = res;
  auto moved = std::move(copied);
  assert(moved.vertices == res.vertices);
  local(dump(moved));
}

void test_int_whole_plane()
{
  HalfPlaneIntersection<int> hpi;
  assert(hpi.intersection().status == HalfPlaneIntersection<int>::Status::Unbounded);
}

void test_translated_region()
{
  HPI hpi;
  hpi.add(-1, 0, 3, 31);
  assert(!hpi.empty() && !hpi.is_bounded());
  assert(!hpi.polyhedron().polygon());
  assert(hpi.boundary_ids() == vc<int>({31}));
  assert(hpi.polyhedron().minimize(1, 0)->first == HPI::Fraction(3));
  hpi.add(1, 0, -4); hpi.add(0, -1, 2); hpi.add(0, 1, -3);
  assert(!hpi.empty() && hpi.is_bounded() && hpi.polygon().size() == 4);
  assert(area(hpi.polygon()) == HPI::Fraction(1));
  assert(hpi.polyhedron().polygon()->size() == 4);
  assert(hpi.intersection().vertices.size() == 4);
}

int main()
{
  test_bounded_and_id();
  test_unbounded();
  test_empty_and_redundant();
  test_rational_vertices();
  test_degenerate();
  test_exact_random();
  test_lazy_queries();
  test_geometry_type<int>();
  test_geometry_type<ll>();
  test_geometry_type<i128>();
  test_random();
  test_int_whole_plane();
  test_translated_region();
  test_default_calculation_type<signed char>(); test_default_calculation_type<short>();
  test_default_calculation_type<int>(); test_default_calculation_type<ll>();
  cout << "Hello World" << endl;
}
