#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "convex/integer_linear_programming_2d.hpp"

using LP = IntegerLinearProgramming2D<>;
using P = LP::Point;
static_assert(is_same_v<IntegerLinearProgramming2D<int>::Point, Point<i128>>);
static_assert(is_same_v<IntegerLinearProgramming2D<ll>::Point, Point<i128>>);

template <class I> void verify_point(const vc<array<ll, 3>> &hs, Point<I> p)
{
  for (auto [a, b, c] : hs) assert(i128(a) * p.x + i128(b) * p.y + c <= 0);
}

void check(const vc<array<ll, 3>> &hs, ll p, ll q, optional<i128> value, bool unbounded = false)
{
  LP lp;
  for (auto h : hs) lp.add(h[0], h[1], h[2]);
  const LP &view = lp;
  auto answer = view.minimize(p, q);
  assert(answer.has_value() == value.has_value());
  assert(view.is_feasible() == (value.has_value() || unbounded));
  assert(view.is_unbounded(p, q) == unbounded);
  auto point = view.feasible_point();
  assert(point.has_value() == view.is_feasible());
  if (point) verify_point(hs, *point);
  if (answer)
  {
    assert(answer->first == *value);
    assert(answer->first == p * answer->second.x + q * answer->second.y);
    verify_point(hs, answer->second);
    assert(view.minimize(p, q) == answer);
  }
}

void test_examples()
{
  check({}, 0, 0, 0);
  check({}, 1, 0, nullopt, true);
  check({}, -3, 7, nullopt, true);
  check({{0, 0, 1}}, 0, 0, nullopt);
  check({{0, 0, -100}}, 1, 0, nullopt, true);
  check({{1, 0, 0}, {-1, 0, 1}}, 1, 1, nullopt);
  check({{2, 0, -1}, {-2, 0, 1}}, 0, 1, nullopt);
  check({{5, 0, -4}, {-5, 0, 1}}, 0, 0, nullopt);
  check({{-1, 0, 0}, {0, -1, 0}}, 1, 1, 0);
  check({{-1, 0, 0}, {0, -1, 0}}, -1, 1, nullopt, true);
  check({{-1, 0, 1}, {1, 0, -2}}, 1, 0, 1);
  check({{-1, 0, 1}, {1, 0, -2}}, -1, 0, -2);
  check({{-1, 0, 1}, {1, 0, -2}}, 0, 1, nullopt, true);
  check({{-1, 0, 0}, {0, 1, 0}, {0, -1, 0}}, 1, 0, 0);
  check({{-1, 0, 0}, {0, 1, 0}, {0, -1, 0}}, -1, 0, nullopt, true);
  check({{1, 1, -3}, {-1, -1, 3}}, 1, 1, 3);
  check({{1, 1, -3}, {-1, -1, 3}}, 1, -1, nullopt, true);
  check({{1, -2, 0}, {-1, 2, 0}, {-1, 0, 1}, {1, 0, -5}}, -1, -1, -6);
  check({{-1, 0, 0}, {0, -1, 0}, {-2, -3, 7}}, 1, 1, 3);
}

template <class Calc> void test_random()
{
  mt19937 rng(20261125);
  for (int trial = 0; trial < 1200; ++trial)
  {
    vc<array<ll, 3>> hs{{1, 0, -4}, {-1, 0, -4}, {0, 1, -4}, {0, -1, -4}};
    IntegerLinearProgramming2D<ll, Calc> lp;
    for (int i = 0, n = rng() % 9; i < n; ++i)
      hs.push_back({int(rng() % 13) - 6, int(rng() % 13) - 6, int(rng() % 17) - 8});
    for (auto h : hs) lp.add(h[0], h[1], h[2]);
    for (int objective = 0; objective < 3; ++objective)
    {
      ll p = int(rng() % 15) - 7, q = int(rng() % 15) - 7;
      optional<i128> expected;
      for (ll x = -4; x <= 4; ++x)
        for (ll y = -4; y <= 4; ++y)
        {
          bool ok = true;
          for (auto [a, b, c] : hs) ok &= a * x + b * y + c <= 0;
          if (ok && (!expected || p * x + q * y < *expected)) expected = p * x + q * y;
        }
      if (objective == 1) assert(!lp.is_unbounded(p, q));
      auto answer = lp.minimize(p, q);
      assert(answer.has_value() == expected.has_value());
      assert(lp.is_feasible() == expected.has_value());
      if (answer)
      {
        assert(answer->first == *expected);
        verify_point(hs, answer->second);
        assert(answer->first == p * answer->second.x + q * answer->second.y);
        auto point = lp.feasible_point();
        assert(point);
        verify_point(hs, *point);
      }
    }
  }
}

void test_time_machine()
{
  auto solve = [](ll t, ll a, ll c, ll b, ll d)
  {
    LP lp;
    lp.add(-1, 0, 0); lp.add(0, -1, 0); lp.add(c, -d, -t);
    auto answer = lp.minimize(a - c, b + d);
    assert(answer);
    return t + answer->first;
  };
  assert(solve(8, 2, 9, 3, 2) == 6);
  assert(solve(1, 50, 100, 100, 100) == 1);
  assert(solve(-2611, 21, 46, 26, 11) == 6195);
  assert(solve(-10000000, 1, 9999999, 9999999, 1) == i128(10000000) * 9999999);
  mt19937 rng(2099);
  for (int trial = 0; trial < 500; ++trial)
  {
    ll t = int(rng() % 61) - 30, c = rng() % 14 + 2, d = rng() % 15 + 1;
    ll a = rng() % (c - 1) + 1, b = rng() % 20 + 1;
    ll first = max(0LL, divceil<ll>(-t, d)), period = c / gcd(c, d);
    ll expected = numeric_limits<ll>::max();
    for (ll y = first; y < first + period; ++y)
    {
      ll x = (d * y + t) / c, z = t - c * x + d * y;
      chmin(expected, a * x + b * y + z);
    }
    assert(solve(t, a, c, b, d) == expected);
  }
  for (auto [t, a, c, b, d] : vc<array<ll, 5>>{
           {-9999997, 1, 9999991, 1, 9999989},
           {-9999997, 2, 9999991, 3, 9999989}})
  {
    ll first = max(0LL, divceil<ll>(-t, d)), period = c / gcd(c, d);
    ll expected = numeric_limits<ll>::max();
    for (ll y = first; y < first + period; ++y)
    {
      ll x = (d * y + t) / c, z = t - c * x + d * y;
      chmin(expected, a * x + b * y + z);
    }
    assert(solve(t, a, c, b, d) == expected);
  }
}

void test_unbounded_random()
{
  mt19937 rng(20262099);
  for (int trial = 0; trial < 500; ++trial)
  {
    ll k = int(rng() % 25) - 12, x = int(rng() % 21) - 10, y = int(rng() % 21) - 10;
    ll p = int(rng() % 19) - 9, q = int(rng() % 19) - 9;
    bool unbounded = p < 0 || p * k + q < 0;
    check({{-1, k, x - k * y}, {0, -1, y}}, p, q,
          unbounded ? nullopt : optional<i128>(p * x + q * y), unbounded);
    ll a = int(rng() % 21) - 10, b = int(rng() % 21) - 10, c = int(rng() % 41) - 20;
    if (a == 0 && b == 0) a = 1;
    ll g = gcd(a, b), mul = int(rng() % 15) - 7;
    check({{a, b, -c}, {-a, -b, c}}, mul * a, mul * b,
          c % g == 0 ? optional<i128>(mul * c) : nullopt);
  }
}

void test_frame_bound()
{
  for (ll h : {100LL, 1000000LL})
  {
    LP lp;
    lp.add(h, h - 1, -h);
    lp.add(-h, 1 - h, h);
    lp.add(h - 1, h - 2, h);
    lp.add(1 - h, 2 - h, -h);
    auto answer = lp.minimize(1, 1);
    assert(answer && answer->first == 2 * h);
    assert(answer->second == P(-2 * i128(h) * h + 3 * h, 2 * i128(h) * h - h));
    assert(lp.feasible_point() == optional<P>(answer->second));
  }
}

void test_wide()
{
  const i128 scale = i128(1) << 80, cost = i128(1) << 70;
  IntegerLinearProgramming2D<i128> lp;
  lp.add(-scale, 0, scale);
  lp.add(0, -scale, 2 * scale);
  auto answer = lp.minimize(cost, cost);
  assert(answer && answer->first == 3 * cost && answer->second == P(1, 2));
  assert(lp.is_unbounded(-cost, 0));
  IntegerLinearProgramming2D<ll> normalized;
  normalized.add(-1, 100000000, 0);
  normalized.add(0, -1, 0);
  const i128 common = i128(1) << 110;
  assert(!normalized.is_unbounded(common, common));
  auto origin = normalized.minimize(common, common);
  assert(origin && origin->first == 0 && origin->second == P(0, 0));
}

template <class Calc> void test_reduced_solution()
{
  Calc q = (Calc(1) << (sizeof(Calc) <= sizeof(ll) ? 48 : 90)) + 3;
  Calc p = 2 * q + 1;
  for (int sp : {-1, 1}) for (int sq : {-1, 1})
    for (ll x : {-1LL, 1LL})
    {
      ll y = -x;
      IntegerLinearProgramming2D<ll, Calc> lp;
      lp.add(1, 0, -x); lp.add(-1, 0, x);
      lp.add(0, 1, -y); lp.add(0, -1, y);
      auto answer = lp.minimize(sp * p, sq * q);
      assert(answer && answer->first == sp * p * x + sq * q * y);
      assert(answer->second == Point<Calc>(x, y));
    }
  for (ll h : {3LL, 6LL, 999LL, 99999LL, 299997LL, 30000000000LL})
  {
    if (sizeof(Calc) <= sizeof(ll) && h > 299997) continue;
    Calc H = h, a = 1 - H * H, b = -H * H + H + 3;
    IntegerLinearProgramming2D<ll, Calc> lp;
    lp.add(-1, 0, 0); lp.add(0, -1, 0); lp.add(h, h - 1, -h);
    auto answer = lp.minimize(a, b);
    assert(answer && answer->first == a && answer->second == Point<Calc>(1, 0));
  }
}

void test_large_objective_random()
{
  mt19937_64 rng(20261128);
  for (int trial = 0; trial < 500; ++trial)
  {
    vc<array<ll, 3>> hs{{1, 0, -4}, {-1, 0, -4}, {0, 1, -4}, {0, -1, -4}};
    IntegerLinearProgramming2D<ll, ll> lp;
    for (int i = 0, n = rng() % 7; i < n; ++i)
      hs.push_back({ll(rng() % 201) - 100, ll(rng() % 201) - 100, ll(rng() % 81) - 40});
    for (auto [a, b, c] : hs) lp.add(a, b, c);
    ll p = ll(rng() % 2000000000001ULL) - 1000000000000LL;
    ll q = ll(rng() % 2000000000001ULL) - 1000000000000LL;
    optional<ll> expected;
    for (ll x = -4; x <= 4; ++x) for (ll y = -4; y <= 4; ++y)
    {
      bool ok = true;
      for (auto [a, b, c] : hs) if (a * x + b * y + c > 0) ok = false;
      if (ok && (!expected || p * x + q * y < *expected)) expected = p * x + q * y;
    }
    auto answer = lp.minimize(p, q);
    assert(answer.has_value() == expected.has_value());
    if (answer)
    {
      assert(answer->first == *expected);
      verify_point(hs, answer->second);
      assert(answer->first == p * answer->second.x + q * answer->second.y);
    }
  }
}

template <class Calc> void test_balanced_particular_solution()
{
  const ll h = sizeof(Calc) <= sizeof(ll) ? 10000000LL : 100000000000000LL;
  for (int sx : {-1, 1}) for (int sy : {-1, 1})
    for (int sp : {-1, 1}) for (int sq : {-1, 1})
      for (bool swapped : {false, true})
      {
        ll x = sx * h, y = sy * h;
        IntegerLinearProgramming2D<Calc, Calc> ip;
        ip.add(1, 0, -x); ip.add(-1, 0, x);
        ip.add(0, 1, -y); ip.add(0, -1, y);
        ip.add(h, h - 1, -Calc(h) * x - Calc(h - 1) * y);
        Calc p = sp * Calc(h), q = sq;
        if (swapped) swap(p, q);
        auto answer = ip.minimize(p, q);
        assert(answer && answer->first == p * x + q * y);
        assert(answer->second == Point<Calc>(x, y));
      }
  Calc n = sizeof(Calc) <= sizeof(ll) ? 100000LL : 10000000000LL;
  IntegerLinearProgramming2D<Calc, Calc> ip;
  ip.add(n, n - 1, -n); ip.add(-n, 1 - n, n);
  ip.add(n - 1, n - 2, n); ip.add(1 - n, 2 - n, -n);
  Point<Calc> point{-2 * n * n + 3 * n, 2 * n * n - n};
  auto answer = ip.minimize(n, 1);
  assert(answer && answer->second == point);
  assert(answer->first == n * point.x + point.y);
}

template <class T, class Calc = larger_int_t<larger_int_t<T>>> void test_state()
{
  using TypedLP = IntegerLinearProgramming2D<T, Calc>;
  static_assert(is_same_v<typename TypedLP::Point, Point<Calc>>);
  static_assert(is_same_v<typename TypedLP::Solution, pair<Calc, Point<Calc>>>);
  TypedLP lp;
  static_assert(is_same_v<decltype(lp.feasible_point()), optional<Point<Calc>>>);
  static_assert(is_same_v<decltype(lp.minimize(1, 1)), optional<pair<Calc, Point<Calc>>>>);
  assert(lp.is_feasible());
  assert(lp.is_unbounded(1, 0));
  assert(!lp.minimize(1, 0));
  lp.add(-1, 0, 0); lp.add(0, -1, 0);
  assert(lp.minimize(1, 1)->first == 0);
  auto copy = lp;
  lp.add(-1, 0, 3);
  assert(lp.minimize(1, 1)->first == 3);
  assert(copy.minimize(1, 1)->first == 0);
  const auto const_copy = lp;
  assert(const_copy.minimize(1, 1)->first == 3);
  TypedLP assigned;
  assigned = lp;
  auto moved = std::move(assigned);
  assert(moved.minimize(1, 1)->first == 3);
  assigned.clear();
  assert(assigned.is_unbounded(-1, 0));
  assigned = std::move(moved);
  assert(assigned.minimize(1, 1)->first == 3);
  lp.add(1, 0, -2);
  assert(!lp.is_feasible());
  assert(!lp.is_unbounded(1, 1));
  assert(!lp.minimize(1, 1));
  local(dump(assigned));
  lp.clear();
  assert(lp.is_feasible());
}

template <class Calc> void test_calculation_type()
{
  IntegerLinearProgramming2D<i128, Calc> lp;
  lp.add(-1, 0, 0);
  lp.add(0, -1, 0);
  lp.add(-2, -3, 7);
  auto answer = lp.minimize(1, 1);
  assert(answer && answer->first == 3);
  auto point = answer->second;
  assert(point.x >= 0 && point.y >= 0 && 2 * point.x + 3 * point.y >= 7);
  assert(point.x + point.y == answer->first);
  assert(lp.is_unbounded(-1, 0));
  auto feasible = lp.feasible_point();
  assert(feasible && feasible->x >= 0 && feasible->y >= 0);
  assert(2 * feasible->x + 3 * feasible->y >= 7);
  lp.clear();
  lp.add(2, 3, -1);
  lp.add(-2, -3, 1);
  answer = lp.minimize(2, 3);
  assert(answer && answer->first == 1);
  assert(2 * answer->second.x + 3 * answer->second.y == 1);
  assert(lp.is_unbounded(1, 0));
  local(dump(lp));
}

int main()
{
  test_examples();
  test_random<i128>(); test_random<ll>();
  test_time_machine();
  test_unbounded_random();
  test_frame_bound();
  test_wide();
  test_reduced_solution<ll>(); test_reduced_solution<i128>();
  test_large_objective_random();
  test_balanced_particular_solution<ll>(); test_balanced_particular_solution<i128>();
  test_state<int>(); test_state<ll>(); test_state<i128>();
  test_state<signed char>();
  test_state<int, int>(); test_state<ll, ll>(); test_state<i128, ll>();
  test_calculation_type<int>(); test_calculation_type<ll>(); test_calculation_type<i128>();
  PRINT("Hello World");
}
