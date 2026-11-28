#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "ds/cumulative_sum/cumulative_sum.hpp"
#include "ds/cumulative_sum/cumulative_sum_2d.hpp"
#include "ds/cumulative_sum/cumulative_sum_dynamic_2d.hpp"
#include "ds/cumulative_sum/imos_2d.hpp"
#include "ds/cumulative_sum/imos_dynamic_2d.hpp"
#include "ds/2d/sparse/fenwick_tree.hpp"
#include "ds/2d/sparse/segtree.hpp"
#include "ds/2d/offline/rectangle_sum.hpp"
#include "ds/2d/offline/rectangle_sum_3d.hpp"
#include "ds/2d/offline/point_add_rectangle_sum.hpp"
#include "ds/2d/offline/static_rectangle_add_rectangle_sum.hpp"
#include "ds/2d/offline/static_rectangle_add_point_get.hpp"
#include "ds/2d/offline/rectangle_add_point_get.hpp"
#include "ds/2d/offline/area_of_union_of_rectangles.hpp"
#include "ds/query/point_set_range_frequency.hpp"
#include "ds/offline_dynamic_connectivity.hpp"
#include "ds/interval_crossing.hpp"
#include "ds/mo/mo.hpp"
#include "ds/mo/mo_rollback.hpp"
#include "convex/li_chao_tree.hpp"

using G = GroupAddSub<ll>;

void test_dense_2d() {
  for (int n : {0, 1, 4}) for (int m : {0, 1, 3}) {
    vvl values(n, vl(m));
    for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j) values[i][j] = 3 * i + j + 1;
    CumulativeSum2D<G> sums(values);
    CumulativeSumDynamic2D<G> dynamic(values);
    for (int l = -1; l <= n + 1; ++l) for (int r = -1; r <= n + 1; ++r)
      for (int b = -1; b <= m + 1; ++b) for (int t = -1; t <= m + 1; ++t) {
        ll expected = 0;
        for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j)
          if (l <= i && i < r && b <= j && j < t) expected += values[i][j];
        assert(sums.sum_relaxed(l, r, b, t) == expected);
        assert(dynamic.sum_relaxed(l, r, b, t) == expected);
      }
    assert(sums.sum_relaxed(100, 100) == sums.sum_relaxed(0, 100, 0, 100));
    assert(dynamic.sum_relaxed(100, 100) == dynamic.sum_relaxed(0, 100, 0, 100));
    Imos2D<G> imos(n, m); ImosDynamic2D<G> idynamic(n, m);
    vvl expected(n, vl(m));
    mt19937 rng(1000 + n * 10 + m);
    for (int step = 0; step < 100; ++step) {
      int l = int(rng() % 9) - 2, r = int(rng() % 9) - 2;
      int b = int(rng() % 7) - 2, t = int(rng() % 7) - 2;
      ll v = int(rng() % 9) - 4;
      imos.add_relaxed(l, r, b, t, v); idynamic.add_relaxed(l, r, b, t, v);
      for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j)
        if (l <= i && i < r && b <= j && j < t) expected[i][j] += v;
      assert(imos.content() == expected && idynamic.content() == expected);
    }
  }
  CumulativeSumDynamic2D<G> dynamic(3, 4);
  assert(dynamic.sum_relaxed(-10, 10, 3, -1) == 0);
  dynamic.set(0, 0, 7);
  assert(dynamic.sum_relaxed(-10, 10, -10, 10) == 7);
}

void test_point_queries() {
  mt19937 rng(202611);
  vc<tuple<ll, ll, ll>> points;
  for (int i = 0; i < 30; ++i) points.eb(int(rng() % 9) - 4, int(rng() % 9) - 4, int(rng() % 15) - 7);
  FenwickTree2DSparse<G, ll> fw(points);
  SegmentTree2DSparse<G, ll> seg(points);
  SegmentTree2DSparse<G, ll, CumulativeSum> static_seg(points);
  RectangleSum<G, ll> offline;
  PointAddRectangleSum<G, ll> temporal;
  RectangleSum3D<G, ll> three;
  for (auto [x, y, w] : points) {
    offline.point_add(x, y, w); temporal.point_add(x, y, w); three.point_add(x, y, x + y, w);
  }
  vl expected, expected_three;
  for (int q = 0; q < 300; ++q) {
    ll l = int(rng() % 15) - 7, r = int(rng() % 15) - 7;
    ll b = int(rng() % 15) - 7, t = int(rng() % 15) - 7;
    ll z = int(rng() % 15) - 7, zz = int(rng() % 15) - 7;
    ll want = 0, want3 = 0, at_x = 0, prefix = 0;
    for (auto [x, y, w] : points) {
      if (l <= x && x < r && b <= y && y < t) {
        want += w;
        if (z <= x + y && x + y < zz) want3 += w;
      }
      if (x == l && b <= y && y < t) at_x += w;
      if (x < l && b <= y && y < t) prefix += w;
    }
    expected.eb(want); expected_three.eb(want3);
    assert(fw.sum_relaxed(l, r, b, t) == want);
    assert(seg.sum_relaxed(l, r, b, t) == want && static_seg.sum_relaxed(l, r, b, t) == want);
    assert(seg.sum_relaxed(l, b, t) == at_x && static_seg.sum_relaxed(l, b, t) == at_x);
    assert(fw.sum_relaxed(l, b, t) == prefix);
    offline.rectangle_sum_relaxed(l, r, b, t); temporal.rectangle_sum_relaxed(l, r, b, t);
    three.rectangle_sum_relaxed(l, r, b, t, z, zz);
  }
  assert(offline.run() == expected && temporal.run() == expected && three.run() == expected_three);
  PointAddRectangleSum<G, ll> dependent;
  dependent.rectangle_sum_relaxed(3, 1, 0, 2);
  dependent.point_add_fn(0, 0, 0, [](ll x) { assert(x == 0); return x + 7; });
  dependent.rectangle_sum_relaxed(-1, 1, -1, 1);
  assert(dependent.run() == vl({0, 7}));
  PointSetRangeFrequency<int> frequency(vc<int>{1, 2, 1});
  frequency.range_frequency_relaxed(2, 1, 1);
  frequency.point_set(1, 1);
  frequency.range_frequency_relaxed(-(i128(1) << 80), u128(1) << 80, 1);
  frequency.range_frequency_relaxed(3, 99, 1);
  assert(frequency.run() == vl({0, 3, 0}));
}

void test_rectangle_updates() {
  StaticRectangleAddRectangleSum<G, ll> area_sum;
  StaticRectangleAddPointGet<G, ll> static_points;
  RectangleAddPointGet<G, ll> temporal;
  AreaOfUnionOfRectangles<ll> area;
  vc<array<ll, 5>> rectangles;
  mt19937 rng(13716);
  for (int i = 0; i < 40; ++i) {
    ll l = int(rng() % 9) - 4, r = int(rng() % 9) - 4;
    ll b = int(rng() % 9) - 4, t = int(rng() % 9) - 4, w = int(rng() % 9) - 4;
    area_sum.rectangle_add_relaxed(l, r, b, t, w);
    static_points.rectangle_add_relaxed(l, r, b, t, w);
    temporal.rectangle_add_relaxed(l, r, b, t, w);
    area.rectangle_add_relaxed(l, r, b, t);
    rectangles.push_back({l, r, b, t, w});
  }
  auto value = [&](ll x, ll y) {
    ll total = 0;
    for (auto [l, r, b, t, w] : rectangles) if (l <= x && x < r && b <= y && y < t) total += w;
    return total;
  };
  vl point_results;
  for (int x = -5; x <= 5; ++x) for (int y = -5; y <= 5; ++y) {
    static_points.point_get(x, y); temporal.point_get(x, y); point_results.eb(value(x, y));
  }
  assert(static_points.run() == point_results && temporal.run() == point_results);
  vl expected;
  for (int i = 0; i < 200; ++i) {
    ll l = int(rng() % 13) - 6, r = int(rng() % 13) - 6;
    ll b = int(rng() % 13) - 6, t = int(rng() % 13) - 6, want = 0;
    for (int x = -5; x <= 5; ++x) for (int y = -5; y <= 5; ++y)
      if (l <= x && x < r && b <= y && y < t) want += value(x, y);
    area_sum.rectangle_sum_relaxed(l, r, b, t); expected.eb(want);
  }
  assert(area_sum.run() == expected);
  ll covered = 0;
  for (int x = -5; x <= 5; ++x) for (int y = -5; y <= 5; ++y) {
    bool found = false;
    for (auto [l, r, b, t, w] : rectangles) if (l <= x && x < r && b <= y && y < t) found = true;
    covered += found;
  }
  assert(area.run() == covered);
}

void test_time_ranges_and_mo() {
  for (int n : {0, 1, 17}) {
    vl values(n); iota(values.begin(), values.end(), 1);
    vc<pair<i128, i128>> ranges;
    for (int l = -2; l <= n + 2; ++l) for (int r = -2; r <= n + 2; ++r) ranges.eb(l, r);
    vl expected;
    for (auto [l, r] : ranges) {
      ll sum = 0;
      for (int i = 0; i < n; ++i) if (l <= i && i < r) sum += values[i];
      expected.eb(sum);
    }
    ll sum = 0; vl result(ranges.size());
    auto add = [&](int i, bool) { sum += values[i]; };
    auto del = [&](int i, bool) { sum -= values[i]; };
    auto rem = [&](int q) { result[q] = sum; };
    mo_relaxed(n, ranges, add, del, rem); assert(result == expected);
    sum = 0; ll saved = 0;
    mo_rollback_relaxed(n, ranges, add, [&] { saved = sum; }, [&] { sum = saved; }, [&] { sum = 0; }, rem);
    assert(result == expected);
    struct Slider {
      const vl &v; int l = 0, r = 0; ll sum = 0;
      void set(int a, int b) { l = a; r = b; sum = accumulate(v.begin() + a, v.begin() + b, 0LL); }
    } slider{values};
    mo_relaxed(n, ranges, slider, [&](int q) { result[q] = slider.sum; }); assert(result == expected);
    mo_relaxed(n, ranges, slider, [token = make_unique<int>(7), &result, &slider](int q) {
      assert(*token == 7); result[q] = slider.sum;
    });
    assert(result == expected);
    OfflineDynamicConnectivity<int> intervals(n);
    for (int i = 0; i < int(ranges.size()); ++i) intervals.add_span_relaxed(ranges[i].first, ranges[i].second, i % 7);
    vc<int> stack; ll active = 0;
    intervals.run([&](int x) { stack.eb(x); active += x; }, [&] { active -= stack.back(); stack.pop_back(); }, [&](int t) {
      ll want = 0;
      for (int i = 0; i < int(ranges.size()); ++i) if (ranges[i].first <= t && t < ranges[i].second) want += i % 7;
      assert(active == want);
    });
  }
  IntervalCrossing<int> crossing({{0, 3}});
  crossing.insert(0);
  assert(!crossing.find_crossing_relaxed(4, 2) && crossing.can_insert_relaxed(4, 2));
  assert(crossing.find_crossing_relaxed(2, 4));
}

void test_li_chao() {
  LiChaoTree<ll> tree(-3, 4);
  LiChaoTreeCompressed<ll> compressed(vc<ll>{-3, -1, 0, 3});
  tree.add_segment_relaxed(5, -5, 1, 100);
  compressed.add_segment_relaxed(5, -5, 1, 100);
  assert(!tree.query(0) && !compressed.query(0));
  tree.add_segment_relaxed(-100, 100, 1, 2);
  compressed.add_segment_relaxed(-100, 100, 1, 2);
  assert(tree.query(0)->second.id == 1 && compressed.query(0)->second.id == 1);
  compressed.add_segment_index_relaxed(-(i128(1) << 90), u128(1) << 90, 0, -10);
  assert(compressed.query(0)->first == -10 && compressed.query(0)->second.id == 2);
}

int main() {
  test_dense_2d(); test_point_queries(); test_rectangle_updates(); test_time_ranges_and_mo(); test_li_chao();
  cout << "Hello World\n";
}
