#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "ds/fast_integer_set.hpp"

void check(const FastIntegerSet &st, const set<int> &expected)
{
  assert(st.size() == int(expected.size()) && st.empty() == expected.empty());
  assert(st.content() == vc<int>(ALL(expected)));
  assert(vc<int>(st.begin(), st.end()) == vc<int>(ALL(expected)));
  int n = st.universe_size();
  for (int x : {numeric_limits<int>::min(), -1, 0, 1, 63, 64, 65, n - 1, n, numeric_limits<int>::max()})
  {
    auto lower = expected.lower_bound(x), upper = expected.upper_bound(x);
    assert(st.geq_min(x) == (lower == expected.end() ? n : *lower));
    assert(st.gt_min(x) == (upper == expected.end() ? n : *upper));
    assert(st.leq_max(x) == (upper == expected.begin() ? -1 : *prev(upper)));
    assert(st.lt_max(x) == (lower == expected.begin() ? -1 : *prev(lower)));
    if (0 <= x && x < n) assert(st[x] == (expected.count(x) != 0));
  }
  assert(st.min_element() == (expected.empty() ? n : *expected.begin()));
  assert(st.max_element() == (expected.empty() ? -1 : *expected.rbegin()));
  vc<int> excluded;
  auto it = expected.begin();
  repi(x, n)
  {
    if (it != expected.end() && *it == x) ++it;
    else excluded.eb(x);
  }
  assert(st.content(false) == excluded);
  auto included_range = st.range(0, n), excluded_range = st.range(0, n, false);
  assert(vc<int>(included_range.begin(), included_range.end()) == vc<int>(ALL(expected)));
  assert(vc<int>(excluded_range.begin(), excluded_range.end()) == excluded);
  for (int x : {numeric_limits<int>::min(), -1, 0, 1, 63, 64, 65, n - 1, n, numeric_limits<int>::max()})
  {
    auto lower = lower_bound(ALL(excluded), x), upper = upper_bound(ALL(excluded), x);
    assert(st.geq_min(x, false) == (lower == excluded.end() ? n : *lower));
    assert(st.gt_min(x, false) == (upper == excluded.end() ? n : *upper));
    assert(st.leq_max(x, false) == (upper == excluded.begin() ? -1 : *prev(upper)));
    assert(st.lt_max(x, false) == (lower == excluded.begin() ? -1 : *prev(lower)));
  }
  assert(st.min_element(false) == (excluded.empty() ? n : excluded.front()));
  assert(st.max_element(false) == (excluded.empty() ? -1 : excluded.back()));
}

// Test focus: exhaustive small universes and all neighbor/range boundaries match std::set.
void test_exhaustive()
{
  repi(n, 9) repi(mask, 1 << n)
  {
    FastIntegerSet st(n, [&](int key) { return (mask >> key) & 1; });
    set<int> expected;
    repi(key, n) if ((mask >> key) & 1) expected.insert(key);
    check(st, expected);
    repi(x, -2, n + 3)
    {
      auto lo = expected.lower_bound(x), hi = expected.upper_bound(x);
      assert(st.geq_min(x) == (lo == expected.end() ? n : *lo));
      assert(st.leq_max(x) == (hi == expected.begin() ? -1 : *prev(hi)));
    }
    repi(l, n + 1) repi(r, l, n + 1) for (bool included : {false, true})
    {
      vc<int> actual, want;
      repi(key, l, r) if ((expected.count(key) != 0) == included) want.eb(key);
      st.enumerate(l, r, [&](int key) { actual.eb(key); }, included);
      assert(actual == want);
      auto range = st.range(l, r, included);
      assert(vc<int>(range.begin(), range.end()) == want);
    }
    repi(l, -2, n + 3) repi(r, -2, n + 3) for (bool included : {false, true})
    {
      vc<int> want, actual;
      repi(key, n) if (l <= key && key < r && (expected.count(key) != 0) == included) want.eb(key);
      auto range = st.range_relaxed(l, r, included);
      assert(vc<int>(range.begin(), range.end()) == want);
      st.enumerate_relaxed(l, r, [&](int key) { actual.eb(key); }, included);
      assert(actual == want);
    }
  }
}

void test_excluded_random()
{
  mt19937 rng(20261128);
  for (int n : {1, 63, 64, 65, 4095, 4096, 4097, 262143, 262144, 262145, 16777217})
  {
    FastIntegerSet st(n, [](int) { return true; });
    FastIntegerSet stored(n);
    set<int> excluded;
    repi(step, 10000)
    {
      int x = step < 5 ? min(n - 1, int(array{0, 63, 64, 4096, 262144}[step])) : int(rng() % n);
      if (step % 3)
      {
        assert(st.erase(x) == excluded.insert(x).second);
        stored.insert(x);
      }
      else
      {
        assert(st.insert(x) == (excluded.erase(x) != 0));
        stored.erase(x);
      }
      x = int(rng() % (n + 4)) - 2;
      auto lo = excluded.lower_bound(x), hi = excluded.upper_bound(x);
      assert(st.geq_min(x, false) == (lo == excluded.end() ? n : *lo));
      assert(st.gt_min(x, false) == (hi == excluded.end() ? n : *hi));
      assert(st.leq_max(x, false) == (hi == excluded.begin() ? -1 : *prev(hi)));
      assert(st.lt_max(x, false) == (lo == excluded.begin() ? -1 : *prev(lo)));
      assert(stored.geq_min(x) == (lo == excluded.end() ? n : *lo));
      assert(stored.gt_min(x) == (hi == excluded.end() ? n : *hi));
      assert(stored.leq_max(x) == (hi == excluded.begin() ? -1 : *prev(hi)));
      assert(stored.lt_max(x) == (lo == excluded.begin() ? -1 : *prev(lo)));
      if (step % 97 == 0)
      {
        assert(st.content(false) == vc<int>(ALL(excluded)));
        int l = rng() % (n + 1), r = min(n, l + 130);
        auto range = st.range(l, r, false);
        assert(vc<int>(range.begin(), range.end()) == vc<int>(excluded.lower_bound(l), excluded.lower_bound(r)));
      }
    }
  }
}

// Test focus: hierarchy propagation across 64, 4096, and 262144, including partial last words.
void test_random()
{
  mt19937 rng(20261009);
  for (int n : {0, 1, 63, 64, 65, 127, 4095, 4096, 4097, 262143, 262144, 262145})
  {
    FastIntegerSet st(n);
    set<int> expected;
    check(st, expected);
    if (n == 0) continue;
    repi(iter, 10000)
    {
      int key = rng() % n;
      switch (rng() % 5)
      {
        case 0:
          assert(st.erase(key) == (expected.erase(key) != 0));
          break;
        case 1:
          assert(st.contains(key) == (expected.count(key) != 0));
          break;
        default:
          assert(st.insert(key) == expected.insert(key).second);
      }
      auto lo = expected.lower_bound(key), hi = expected.upper_bound(key);
      assert(st.geq_min(key) == (lo == expected.end() ? n : *lo));
      assert(st.leq_max(key) == (hi == expected.begin() ? -1 : *prev(hi)));
      if (iter % 257 == 0) check(st, expected);
      if (iter % 2000 == 1999)
      {
        st.clear(), expected.clear();
        check(st, expected);
      }
    }
    check(st, expected);
  }
}

// Test focus: a dense bottom level and state transfers preserve cardinality and iteration.
void test_dense_and_transfer()
{
  using Iter = FastIntegerSet::iterator;
  static_assert(is_same_v<decltype(*declval<Iter>()), int>);
  static_assert(is_nothrow_move_constructible_v<FastIntegerSet>);
#if __cplusplus >= 202002L
  static_assert(input_iterator<Iter>);
#endif
  assert(Iter{} == Iter{});
  FastIntegerSet st(4097, [](int) { return true; });
  set<int> expected;
  repi(key, st.universe_size()) expected.insert(key);
  check(st, expected);
  repi(key, st.universe_size())
  {
    assert(st.erase(key));
    expected.erase(key);
    if (key % 64 == 0) check(st, expected);
  }
  check(st, {});
  st.insert(4096);
  auto saved = st.begin(), it = saved;
  assert(*it == 4096 && it++ == saved && it == st.end());
  assert(*saved.operator->() == 4096);

  FastIntegerSet copied = st;
  copied.insert(0);
  check(st, {4096});
  check(copied, {0, 4096});
  FastIntegerSet moved = std::move(copied);
  check(moved, {0, 4096});
  check(copied, {});
  assert(copied.universe_size() == 0);
  FastIntegerSet assigned(1);
  assigned = moved;
  check(assigned, {0, 4096});
  assigned = std::move(st);
  check(assigned, {4096});
  check(st, {});
  auto &alias = assigned;
  assigned = std::move(alias);
  check(assigned, {4096});
  swap(assigned, moved);
  check(assigned, {0, 4096});
  check(moved, {4096});

  const FastIntegerSet selected(65, [](int key) { return key % 3 == 0; });
  auto whole = selected.range_relaxed(-(i128(1) << 100), u128(1) << 100, false);
  assert(vc<int>(whole.begin(), whole.end()) == selected.content(false));
  auto cursor = selected.range(1, 8, false).begin();
  assert(*cursor == 1);
  assert(*cursor++ == 1 && *cursor == 2);
  assert(*cursor.operator->() == 2);
  dump(selected, selected.range(1, 8), selected.range(1, 8, false));
}

void test_mutation_during_iteration()
{
  mt19937 rng(20261129);
  for (int n : {0, 1, 2, 63, 64, 65, 4097})
    for (bool included : {false, true}) repi(mode, 3) repi(trial, 20)
  {
    if (mode == 2 && !included) continue;
    vc<int> present(n);
    repi(i, n) present[i] = rng() & 1;
    FastIntegerSet st(n, [&](int i) { return present[i]; });
    int l = rng() % (n + 1), r = rng() % (n + 1);
    if (l > r) swap(l, r);
    if (mode == 2) l = 0, r = n;
    auto next_expected = [&](int start) {
      while (start < r && bool(present[start]) != included) ++start;
      return start;
    };
    int expected = next_expected(l);
    auto set_point = [&](int x, bool value) {
      if (value) assert(st.insert(x) == !present[x]);
      else assert(st.erase(x) == bool(present[x]));
      present[x] = value;
    };
    auto visit = [&](int x) {
      assert(x == expected && l <= x && x < r);
      set_point(x, !included);
      repi(_, 3) set_point(rng() % n, rng() & 1);
      if (rng() % 97 == 0) st.clear(), fill(ALL(present), 0);
      expected = next_expected(x + 1);
    };
    if (mode == 0)
    {
      for (int x : st.range(l, r, included))
      {
        visit(x);
        x = n;
        assert(x == n);
      }
    }
    else if (mode == 1) st.enumerate(l, r, visit, included);
    else
    {
      for (int x : st) visit(x);
    }
    assert(expected == r);
    vc<int> keys;
    repi(i, n) if (present[i]) keys.eb(i);
    assert(st.content() == keys);
  }
}

int main()
{
  test_exhaustive();
  test_random();
  test_excluded_random();
  test_dense_and_transfer();
  test_mutation_during_iteration();
  cout << "Hello World" << endl;
}
