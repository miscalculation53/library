#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "ds/segtree/segtree.hpp"
#include "ds/segtree/lazy_segtree.hpp"
#include "ds/segtree/dual_segtree.hpp"
#include "ds/segtree/range_assign_segtree.hpp"
#include "ds/segtree/sparse_segtree.hpp"
#include "ds/segtree/sparse_lazy_segtree.hpp"
#include "ds/segtree/sparse_dual_segtree.hpp"
#include "ds/segtree/meldable_sparse_segtree.hpp"
#include "ds/static_range/linear_rmq.hpp"
#include "ds/static_range/dc_range_prod.hpp"
#include "ds/cumulative_sum/cumulative_sum_dynamic.hpp"
#include "ds/cumulative_sum/sparse_cumulative_sum.hpp"
#include "ds/cumulative_sum/imos.hpp"
#include "ds/cumulative_sum/imos_dynamic.hpp"
#include "ds/cumulative_sum/sparse_imos.hpp"
#include "ds/fenwick_tree/fenwick_tree_01.hpp"
#include "ds/fenwick_tree/range_add_point_get.hpp"
#include "ds/sqrt_decomposition/range_sum.hpp"
#include "ds/sqrt_decomposition/sqrt_decomposition.hpp"
#include "ds/bbst/lazy_sequence.hpp"
#include "ds/bbst/lazy_ordered_map.hpp"
#include "ds/bbst/ordered_multiset.hpp"
#include "ds/dynamic_bitset.hpp"
#include "ds/fast_integer_set.hpp"
#include "ds/meldable_integer_set.hpp"
#include "ds/interval_map.hpp"
#include "string/rolling_hash.hpp"
#include "algebra/acted_monoid/add_sum.hpp"

struct RangeConcat {
  using S = string;
  using F = char;
  static S e() { return {}; }
  static S op(const S &a, const S &b) { return a + b; }
  static S mapping(F f, const S &s) { return f ? S(s.size(), f) : s; }
  static F composition(F f, F g) { return f ? f : g; }
  static F id() { return 0; }
};
struct RangeMin : MonoidMin<int> {
  static inline int calls = 0;
  static int op(int a, int b) { ++calls; return min(a, b); }
};

template <class F> void each_range(int n, F f) {
  for (int l = -3; l <= n + 3; ++l)
    for (int r = -3; r <= n + 3; ++r) f(l, r);
}
string naive_concat(const vc<string> &v, int l, int r) {
  string s;
  for (int i = 0; i < int(v.size()); ++i) if (l <= i && i < r) s += v[i];
  return s;
}

template <class Tree> void check_prod(const Tree &tree, const vc<string> &v) {
  each_range(v.size(), [&](int l, int r) {
    assert(tree.prod_relaxed(l, r) == naive_concat(v, l, r));
  });
  assert(tree.prod_relaxed(-(i128(1) << 100), u128(1) << 100) == naive_concat(v, 0, v.size()));
  assert(tree.prod_relaxed(u128(1) << 100, -(i128(1) << 100)).empty());
}

template <class Tree> void check_action(Tree &tree, const vc<string> &v) {
  each_range(v.size(), [&](int l, int r) {
    int calls = 0;
    struct Callback {
      int &calls;
      Callback(int &calls) : calls(calls) {}
      Callback(const Callback &) = delete;
      unique_ptr<string> operator()(const unique_ptr<string> &x, const string &s) {
        ++calls;
        return make_unique<string>(*x + s);
      }
    } action(calls);
    auto result = tree.prod_apply_relaxed(l, r, make_unique<string>("!"), action);
    string wanted = naive_concat(v, l, r);
    assert(*result == "!" + wanted);
    if (wanted.empty()) assert(calls == 0);
  });
}

void test_products() {
  for (int n : {0, 1, 7, 17}) {
    vc<string> v(n);
    for (int i = 0; i < n; ++i) v[i] = string(1, 'a' + i % 20);
    SegmentTree<RangeConcat> seg(v);
    LazySegmentTree<RangeConcat> lazy(v);
    RangeAssignSegmentTree<RangeConcat> assigned(v);
    SparseSegmentTree<RangeConcat> sparse(n, ""), fallback(n, "#");
    SparseLazySegmentTree<RangeConcat> sparse_lazy(n, "#");
    MeldableSparseSegmentTreePool<RangeConcat> pool(n);
    auto meld = pool.make_tree();
    SequenceTree<RangeConcat> sequence(v);
    LazySequenceTree<RangeConcat> lazy_sequence(v);
    for (int i = 0; i < n; ++i) {
      sparse.set(i, v[i]); fallback.set(i, v[i]); sparse_lazy.set(i, v[i]); meld.set(i, v[i]);
    }
    check_prod(seg, v); check_prod(assigned, v); check_prod(sparse, v); check_prod(fallback, v);
    check_prod(sparse_lazy, v); check_prod(meld, v); check_prod(sequence, v); check_prod(lazy_sequence, v);
    each_range(n, [&](int l, int r) { assert(lazy.prod_relaxed(l, r) == naive_concat(v, l, r)); });
    check_action(seg, v); check_action(lazy, v); check_action(assigned, v);
    check_action(sparse, v); check_action(fallback, v); check_action(sparse_lazy, v); check_action(meld, v);
    DisjointSparseTable<RangeConcat> dst(v);
    BlockDisjointSparseTable<RangeConcat, 4> block(v);
    check_prod(dst, v); check_prod(block, v);
    vc<pair<i128, i128>> ranges;
    each_range(n, [&](int l, int r) {
      auto [a, b] = dst.prod_left_right_relaxed(l, r);
      assert(a + b == naive_concat(v, l, r));
      ranges.eb(l, r);
    });
    auto result = dc_range_prod_relaxed<RangeConcat>(v, ranges);
    auto parts = dc_range_prod_left_right_relaxed<RangeConcat>(v, ranges);
    for (int i = 0; i < int(ranges.size()); ++i) {
      auto [l, r] = ranges[i];
      assert(result[i] == naive_concat(v, int(l), int(r)));
      assert(parts[i].first + parts[i].second == result[i]);
    }
    vc<int> numbers(n);
    for (int i = 0; i < n; ++i) numbers[i] = (i * 7 + 3) % 11;
    SparseTable<RangeMin> st(numbers);
    BlockSparseTable<RangeMin, 4> bst(numbers);
    LinearRMQ<RangeMin> rmq(numbers);
    each_range(n, [&](int l, int r) {
      int expected = RangeMin::e();
      for (int i = 0; i < n; ++i) if (l <= i && i < r) expected = min(expected, numbers[i]);
      assert(st.prod_relaxed(l, r) == expected);
      assert(bst.prod_relaxed(l, r) == expected);
      assert(rmq.prod_relaxed(l, r) == expected);
    });
    if (n == 17) {
      RangeMin::calls = 0;
      assert(rmq.prod_relaxed(3, 12) == *min_element(numbers.begin() + 3, numbers.begin() + 12));
      assert(RangeMin::calls == 0);
    }
    mt19937 rng(716 + n);
    for (int step = 0; step < 100; ++step) {
      int l = int(rng() % (n + 7)) - 3, r = int(rng() % (n + 7)) - 3;
      char c = 'A' + step % 20;
      lazy.apply_relaxed(l, r, c); sparse_lazy.apply_relaxed(l, r, c);
      lazy_sequence.apply_relaxed(l, r, c); assigned.set_relaxed(l, r, string(1, c));
      for (int i = 0; i < n; ++i) if (l <= i && i < r) v[i] = string(1, c);
      assert(lazy.prod_relaxed(-5, n + 5) == naive_concat(v, 0, n));
      check_prod(sparse_lazy, v); check_prod(lazy_sequence, v); check_prod(assigned, v);
    }
  }
}

void test_sums() {
  using G = GroupAddSub<ll>;
  for (int n : {0, 1, 12}) {
    vl v(n);
    iota(v.begin(), v.end(), 1);
    CumulativeSum<G> cs(v); CumulativeSumDynamic<G> dynamic(v);
    FenwickTree<G> fw(v); SqrtDecompositionRangeSum<G, 4> sq(v);
    vc<pair<ll, ll>> points;
    for (int i = 0; i < n; ++i) points.eb(i - 5, v[i]);
    SparseCumulativeSum<G> sparse(points);
    each_range(n, [&](int l, int r) {
      ll expected = 0;
      for (int i = 0; i < n; ++i) if (l <= i && i < r) expected += v[i];
      assert(cs.sum_relaxed(l, r) == expected && dynamic.sum_relaxed(l, r) == expected);
      assert(fw.sum_relaxed(l, r) == expected && sq.sum_relaxed(l, r) == expected);
      assert(sparse.sum_relaxed(l - 5, r - 5) == expected);
      assert(cs.sum_relaxed(r) == cs.sum_relaxed(0, r));
      assert(dynamic.sum_relaxed(r) == dynamic.sum_relaxed(0, r));
      assert(fw.sum_relaxed(r) == fw.sum_relaxed(0, r));
    });
    Imos<G> imos(n); ImosDynamic<G> imos_dynamic(n); SparseImos<G> sparse_imos(n);
    RangeAddPointGet<G> range_add(n);
    using AM = ActedMonoidAddSum<ll>;
    DualSegmentTree<AM> dual(vc<AM::S>(n, AM::S(0)));
    SparseDualSegmentTree<AM> sparse_dual(n, AM::S(0));
    vl expected(n);
    mt19937 rng(183 + n);
    for (int step = 0; step < 120; ++step) {
      int l = int(rng() % (n + 7)) - 3, r = int(rng() % (n + 7)) - 3;
      ll x = int(rng() % 17) - 8;
      imos.add_relaxed(l, r, x); imos_dynamic.add_relaxed(l, r, x);
      sparse_imos.add_relaxed(l, r, x); range_add.add_relaxed(l, r, x);
      dual.apply_relaxed(l, r, x); sparse_dual.apply_relaxed(l, r, x);
      for (int i = 0; i < n; ++i) if (l <= i && i < r) expected[i] += x;
      assert(imos.content() == expected && imos_dynamic.content() == expected);
      vl restored(n);
      for (auto [a, b, value] : sparse_imos.content()) for (int i = a; i < b; ++i) restored[i] = value;
      assert(restored == expected);
      for (int i = 0; i < n; ++i) {
        assert(range_add.get(i) == expected[i]);
        assert(dual.get(i).val == expected[i] && sparse_dual.get(i).val == expected[i]);
      }
    }
  }
  CumulativeSumDynamic<G> cs(vl{1, 2, 3});
  assert(cs.sum_relaxed(9, -2) == 0); cs.set(0, 5);
  ImosDynamic<G> imos(vl{1, 2, 3});
  imos.get(2);
  volatile int boundary = 3;
  imos.add_relaxed(boundary, -3, 10);
  assert(imos.content() == vl({1, 2, 3}));
  FenwickTree<MonoidMin<int>> prefix(vc<int>{3, 2, 5});
  assert(prefix.sum_relaxed(100) == 2 && prefix.sum_relaxed(-100) == MonoidMin<int>::e());
}

void test_range_enumeration() {
  for (int n : {0, 1, 17}) {
    SegmentTreeRange tree(n);
    each_range(n, [&](int l, int r) {
      vc<int> expected(n), left(n), bottom(n), blocks(n), callbacks(n);
      for (int i = 0; i < n; ++i) expected[i] = l <= i && i < r;
      for (auto node : tree.range_to_nodes_from_left_relaxed(l, r)) {
        auto [a, b] = tree.node_to_range(node);
        for (int i = a; i < b; ++i) ++left[i];
      }
      for (auto node : tree.range_to_nodes_from_bottom_relaxed(l, r)) {
        auto [a, b] = tree.node_to_range(node);
        for (int i = a; i < b; ++i) ++bottom[i];
      }
      for (auto part : sqrt_decomposition_blocks_relaxed<4>(n, l, r))
        for (int i = part.l; i < part.r; ++i) ++blocks[i];
      sqrt_decomposition_relaxed<4>(n, l, r, [&](int i) { ++callbacks[i]; }, [&](int b) {
        for (int i = 4 * b; i < min(n, 4 * b + 4); ++i) ++callbacks[i];
      });
      assert(left == expected && bottom == expected && blocks == expected && callbacks == expected);
    });
  }
}

void test_maps_and_sets() {
  OrderedMapTree<int, RangeConcat> map;
  LazyOrderedMapTree<int, RangeConcat> lazy;
  OrderedMultisetTree<ll, MonoidAdd<ll>> multiset;
  for (int i = 0; i < 6; ++i) {
    map.insert(2 * i, string(1, 'a' + i)); lazy.insert(2 * i, string(1, 'a' + i)); multiset.insert(i);
  }
  each_range(6, [&](int l, int r) {
    string want; ll total = 0;
    for (int i = 0; i < 6; ++i) if (l <= i && i < r) want += char('a' + i), total += i;
    assert(map.prod_by_order_relaxed(l, r) == want);
    assert(lazy.prod_by_order_relaxed(l, r) == want);
    assert(multiset.prod_by_order_relaxed(l, r) == total);
    assert(multiset.prod_by_key_relaxed(l, r) == total);
    string keyed;
    for (int i = 0; i < 6; ++i) if (l <= 2 * i && 2 * i < r) keyed += char('a' + i);
    assert(map.prod_by_key_relaxed(l, r) == keyed);
  });
  lazy.apply_by_order_relaxed(-10, 2, 'X'); lazy.apply_by_key_relaxed(4, 99, 'Y');
  lazy.apply_by_key_relaxed(8, 4, 'Z');
  assert(lazy.all_prod() == "XXYYYY");
  SequenceTree<RangeConcat> sequence(vc<string>{"a", "b", "c", "d"});
  sequence.reverse_relaxed(-10, 2); assert(sequence.all_prod() == "bacd");
  sequence.rotate_relaxed(-10, 1, 100); assert(sequence.all_prod() == "acdb");
  sequence.move_relaxed(-10, 2, 2); assert(sequence.all_prod() == "dbac");
  auto extracted = sequence.extract_relaxed(2, 100); assert(extracted.all_prod() == "ac");
  sequence.erase_relaxed(5, -2); assert(sequence.all_prod() == "db");
  FastIntegerSet fast(10);
  MeldableIntegerSetPool pool(10); auto meld = pool.make_set();
  for (int i : {1, 3, 7}) fast.insert(i), meld.insert(i);
  each_range(10, [&](int l, int r) {
    vc<ll> expected, got, got_fast;
    for (int i : {1, 3, 7}) if (l <= i && i < r) expected.eb(i);
    meld.enumerate_relaxed(l, r, [&](ll i) { got.eb(i); });
    fast.enumerate_relaxed(l, r, [&](int i) { got_fast.eb(i); });
    assert(got == expected && got_fast == expected && meld.count_relaxed(l, r) == ll(expected.size()));
  });
  IntervalMap<int> intervals;
  int calls = 0;
  auto callback = [&](auto...) { ++calls; };
  intervals.set_relaxed(4, 2, 1, callback, callback);
  intervals.erase_relaxed(4, 2, callback, callback);
  assert(calls == 0);
  intervals.set_relaxed(-2, 2, 7); assert(intervals.get(-1) == 7);
  intervals.erase_relaxed(-1, 3); assert(intervals.get(-2) == 7);
  GroupIndex grp(vc<int>{2, 1, 2});
  assert(grp.range_cnt(2, -100, 100) == 2 && grp.range_cnt_relaxed(2, 2, 1) == 0);
  vc<int> desc{7, 5, 5, 1};
  assert(range_cnt(desc, 7, 1, greater<int>{}) == 3);
  assert(range_cnt_relaxed(desc, 1, 7, greater<int>{}) == 0);
}

void test_bits_and_hashes() {
  mt19937 rng(42627);
  for (int n : {0, 1, 7, 65, 131}) {
    DynamicBitset bits(n); FenwickTree01<int> fw(n); vc<int> v(n);
    for (int step = 0; step < 150; ++step) {
      int l = int(rng() % (n + 9)) - 4, r = int(rng() % (n + 9)) - 4;
      int op = rng() % 3;
      if (op == 0) bits.set_range_relaxed(l, r);
      if (op == 1) bits.reset_range_relaxed(l, r);
      if (op == 2) bits.flip_range_relaxed(l, r);
      for (int i = 0; i < n; ++i) {
        if (l <= i && i < r) v[i] = op == 2 ? !v[i] : op == 0;
        assert(bits.test(i) == bool(v[i])); fw.set(i, v[i]);
      }
      int count = 0, length = 0;
      for (int i = 0; i < n; ++i) if (l <= i && i < r) count += v[i], ++length;
      assert(bits.count_relaxed(l, r) == count && fw.sum_relaxed(l, r) == count);
      assert(bits.any_relaxed(l, r) == (count != 0));
      assert(bits.none_relaxed(l, r) == (count == 0));
      assert(bits.all_relaxed(l, r) == (count == length));
      DynamicBitset source(n);
      for (int i = 0; i < n; ++i) source.set(i, rng() % 2);
      int bl = rng() % (n + 1), operation = rng() % 4;
      auto old = bits;
      vc<int> notified;
      if (operation == 0) bits.assign_slice_relaxed(l, r, source, bl);
      if (operation == 1) bits.and_slice_relaxed(l, r, source, bl);
      if (operation == 2) bits.or_slice_relaxed(l, r, source, bl, [&](int i) { notified.eb(i); });
      if (operation == 3) bits.xor_slice_relaxed(l, r, source, bl);
      vc<int> expected_notifications;
      for (int i = 0; i < n; ++i) {
        int j = bl + i - l;
        if (l <= i && i < r && 0 <= j && j < n) {
          bool x = source.test(j), value = old.test(i);
          v[i] = operation == 0 ? x : operation == 1 ? value && x : operation == 2 ? value || x : value != x;
          if (operation == 2 && !value && v[i]) expected_notifications.eb(i);
        }
        assert(bits.test(i) == bool(v[i]));
      }
      assert(notified == expected_notifications);
    }
  }
  string s = "abcde";
  RollingHash rh(s); RollingHashDeque deque(s); RollingHashConcat concat(rh);
  auto view = rh.substr(1, 4); auto concatenated = view + rh.substr(0, 2);
  auto check = [&](const auto &hash, const string &text) {
    each_range(text.size(), [&](int l, int r) {
      string target;
      for (int i = 0; i < int(text.size()); ++i) if (l <= i && i < r) target += text[i];
      RollingHash wanted(target);
      assert(hash.hash_relaxed(l, r) == wanted.hash());
      assert(hash.hash_value_relaxed(l, r) == wanted.hash_value(0, target.size()));
      assert(hash.substr_relaxed(l, r).content() == target);
    });
  };
  check(rh, s); check(deque, s); check(concat, s); check(view, "bcd"); check(concatenated, "bcdab");
  assert(rh.substr_relaxed(99).size() == 0);
}

int main() {
  constexpr auto bounds = relaxed_range(-(i128(1) << 100), u128(1) << 100, 7);
  static_assert(bounds.first == 0 && bounds.second == 7);
  constexpr auto empty = relaxed_range(u128(1) << 100, -1, 7LL);
  static_assert(empty.first == 7 && empty.second == 7);
  test_products(); test_sums(); test_range_enumeration(); test_maps_and_sets(); test_bits_and_hashes();
  cout << "Hello World\n";
}
