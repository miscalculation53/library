#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "ds/segtree/segtree.hpp"
#include "ds/segtree/lazy_segtree.hpp"
#include "ds/segtree/range_assign_segtree.hpp"
#include "ds/segtree/sparse_segtree.hpp"
#include "ds/segtree/sparse_lazy_segtree.hpp"
#include "ds/segtree/meldable_sparse_segtree.hpp"
#include "ds/interval_map.hpp"
#include "ds/fenwick_tree/range_add_point_get.hpp"
#include "ds/pbds_set.hpp"
#include "ds/group_index.hpp"
#include "ds/2d/offline/point_add_rectangle_sum.hpp"
#include "ds/2d/offline/area_of_union_of_rectangles.hpp"
#include "ds/2d/sparse/segtree.hpp"
#include "ds/cumulative_sum/cumulative_sum_2d.hpp"
#include "ds/static_range/dc_range_prod.hpp"
#include "ds/mo/mo.hpp"
#include "string/rolling_hash.hpp"

struct ReferenceSum {
  using S = ll;
  using F = ll;
  static S e() { return 0; }
  static S op(S a, S b) { return a + b; }
  static F id() { return 1; }
  static F composition(F f, F g) { return f * g; }
  static S mapping(F f, S x) { return f * x; }
};
struct CopyOnlyRangeValue {
  int value;
  explicit CopyOnlyRangeValue(int value = 0) : value(value) {}
  CopyOnlyRangeValue(const CopyOnlyRangeValue &) = default;
  CopyOnlyRangeValue(CopyOnlyRangeValue &&) = delete;
  CopyOnlyRangeValue &operator=(const CopyOnlyRangeValue &) = default;
  friend bool operator==(const CopyOnlyRangeValue &a, const CopyOnlyRangeValue &b) { return a.value == b.value; }
};
struct CopyOnlyRangeGroup {
  using S = CopyOnlyRangeValue;
  static S e() { return S(0); }
  static S op(const S &a, const S &b) { return S(a.value + b.value); }
  static S inv(const S &a) { return S(-a.value); }
};
struct LessOnlyCoordinate {
  int value;
  friend bool operator<(LessOnlyCoordinate a, LessOnlyCoordinate b) { return a.value < b.value; }
  friend bool operator==(LessOnlyCoordinate a, LessOnlyCoordinate b) { return a.value == b.value; }
#if __cplusplus >= 202002L
  friend bool operator!=(LessOnlyCoordinate a, LessOnlyCoordinate b) { return !(a == b); }
  friend bool operator>(LessOnlyCoordinate a, LessOnlyCoordinate b) { return b < a; }
  friend bool operator<=(LessOnlyCoordinate a, LessOnlyCoordinate b) { return !(b < a); }
  friend bool operator>=(LessOnlyCoordinate a, LessOnlyCoordinate b) { return !(a < b); }
#endif
};

template <class Tree> void check_reference(Tree &tree) {
  ll x = 4;
  auto f = [](ll &a, ll b) { return a + b; };
  ll &result = tree.template prod_apply_relaxed<ll &>(i128(-10), u128(10), x, f);
  assert(&result == &x && x == 9);
  ll &empty = tree.template prod_apply_relaxed<ll &>(4, -1, x, std::ref(f));
  assert(&empty == &x && x == 9);
}

template <class T, class = void> struct AllowsTemporaryRange : false_type {};
template <class T> struct AllowsTemporaryRange<T, void_t<decltype(declval<T &&>().substr_relaxed(0, 1))>> : true_type {};

void test_type_conditions() {
  SegmentTree<ReferenceSum> seg(vl{2, 3}); check_reference(seg);
  LazySegmentTree<ReferenceSum> lazy(vl{2, 3}); check_reference(lazy);
  RangeAssignSegmentTree<ReferenceSum> assign(vl{2, 3}); check_reference(assign);
  SparseSegmentTree<ReferenceSum> sparse(2, 0), fallback(2, 1);
  sparse.set(0, 2); sparse.set(1, 3); check_reference(sparse);
  fallback.set(0, 2); fallback.set(1, 3); check_reference(fallback);
  SparseLazySegmentTree<ReferenceSum> sparse_lazy(2, 0);
  sparse_lazy.set(0, 2); sparse_lazy.set(1, 3); check_reference(sparse_lazy);
  MeldableSparseSegmentTreePool<ReferenceSum> pool(2); auto tree = pool.make_tree();
  tree.set(0, 2); tree.set(1, 3); check_reference(tree);
  CopyOnlyRangeValue value(7);
  IntervalMap<CopyOnlyRangeValue> intervals;
  int callbacks = 0;
  auto callback = [&](ll, ll, const CopyOnlyRangeValue &) { ++callbacks; };
  intervals.set_relaxed(0, 2, value, callback, callback);
  assert(intervals.get(1).value == 7 && callbacks == 1);
  RangeAddPointGet<CopyOnlyRangeGroup> range(4);
  range.add_relaxed(-3, 2, value);
  assert(range.get(0).value == 7 && range.get(2).value == 0);
  auto products = dc_range_prod_relaxed<CopyOnlyRangeGroup>(
      vc<CopyOnlyRangeValue>(3, value), vc<pair<int, int>>{{-1, 5}, {2, 1}});
  assert(products[0].value == 21 && products[1].value == 0);
  RectangleSum<GroupAddSub<ll>, LessOnlyCoordinate> coordinates;
  coordinates.point_add({0}, {0}, 5);
  coordinates.rectangle_sum({-1}, {1}, {-1}, {1});
  coordinates.rectangle_sum_relaxed({2}, {1}, {-1}, {1});
  assert(coordinates.run() == vl({5, 0}));
  PointAddRectangleSum<GroupAddSub<ll>, LessOnlyCoordinate> temporal;
  temporal.point_add({0}, {0}, 5);
  temporal.rectangle_sum({-1}, {1}, {-1}, {1});
  temporal.rectangle_sum_relaxed({2}, {1}, {-1}, {1});
  assert(temporal.run() == vl({5, 0}));
  pbds_set<int, greater<int>> set;
  pbds_multiset<int, greater<int>> multiset;
  for (int i : {7, 5, 1}) set.insert(i), multiset.insert(i);
  assert(set.count_relaxed(7, 1) == 2 && set.count_relaxed(1, 7) == 0);
  assert(multiset.count_relaxed(7, 1) == 2 && multiset.count_relaxed(1, 7) == 0);
  GroupIndex grp(vc<int>{2, 1, 2});
  assert(grp.range_cnt_relaxed(2, -(i128(1) << 100), u128(1) << 100) == 2);
  assert(grp.range_cnt_relaxed(2, u128(1) << 100, -1) == 0);
  static_assert(!AllowsTemporaryRange<RollingHash<string>>::value);
  static_assert(!AllowsTemporaryRange<RollingHashDeque<string>>::value);
  static_assert(relaxed_range(true, false, 5).first == 1);
  static_assert(relaxed_range(true, false, 5).second == 1);
}

int main(int argc, char **argv) {
  if (argc > 1) {
    string name = argv[1];
    SegmentTree<MonoidAdd<ll>> seg(vl{1, 2});
    if (name == "segment_reversed") seg.prod(2, 1);
    if (name == "segment_left") seg.prod(-1, 1);
    if (name == "segment_right") seg.prod(0, 3);
    if (name == "group_reversed") GroupIndex(vc<int>{1}).range_cnt(1, 2, 1);
    if (name == "count_reversed") range_cnt(vc<int>{1, 2}, 2, 1);
    if (name == "rectangle_reversed") RectangleSum<GroupAddSub<ll>, int>().rectangle_sum(2, 1, 0, 1);
    if (name == "point_rectangle_reversed") PointAddRectangleSum<GroupAddSub<ll>, int>().rectangle_sum(2, 1, 0, 1);
    if (name == "area_reversed") AreaOfUnionOfRectangles<int>().rectangle_add(2, 1, 0, 1);
    if (name == "dc_reversed") dc_range_prod<MonoidAdd<ll>>(vl{1, 2}, vc<pair<int, int>>{{2, 1}});
    if (name == "matrix_empty_bounds") CumulativeSum2D<GroupAddSub<ll>>().sum(-1, 0, 0, 0);
    if (name == "missing_x_reversed_y") SegmentTree2DSparse<GroupAddSub<ll>, int>(vc<tuple<int, int, ll>>{}).sum(5, 2, 1);
    if (name == "mo_reversed") mo(2, vc<pair<int, int>>{{2, 1}}, [](int, bool) {}, [](int, bool) {}, [](int) {});
    return 0;
  }
  test_type_conditions();
  cout << "Hello World\n";
}
