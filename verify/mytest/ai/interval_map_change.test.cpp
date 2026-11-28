#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "ds/interval_map.hpp"
#include "ds/segtree/lazy_segtree.hpp"
#include "algebra/acted_monoid/add_sum.hpp"

using Event = tuple<int, int, int, int>;
using Row = tuple<int, int, int>;

void test_changes()
{
  IntervalMap<int, int> mp;
  vc<Event> events;
  auto change = [&](int l, int r, int old, int now) {
    assert(l < r && old != now);
    if (!events.empty()) assert(get<1>(events.back()) <= l);
    events.emplace_back(l, r, old, now);
  };
  mp.set(2, 6, 1, change);
  assert((events == vc<Event>{{2, 6, 0, 1}}));
  events.clear();
  mp.set(4, 9, 1, change);
  assert((events == vc<Event>{{6, 9, 0, 1}}));
  assert((mp.content() == vc<Row>{{2, 9, 1}}));
  events.clear();
  mp.set(3, 7, 1, change);
  assert(events.empty());
  mp.set(4, 6, 2, change);
  assert((events == vc<Event>{{4, 6, 1, 2}}));
  events.clear();
  mp.erase(3, 8, change);
  assert((events == vc<Event>{{3, 4, 1, 0}, {4, 6, 2, 0}, {6, 8, 1, 0}}));
  events.clear();
  mp.set(1, 10, 3, change);
  assert((events == vc<Event>{{1, 2, 0, 3}, {2, 3, 1, 3}, {3, 8, 0, 3},
                              {8, 9, 1, 3}, {9, 10, 0, 3}}));
  events.clear();
  mp.set(5, 5, 4, change);
  mp.erase(5, 5, change);
  mp.set_relaxed(8, 2, 4, change);
  mp.erase_relaxed(8, 2, change);
  assert(events.empty());
  mp.erase_relaxed(1, 10, change);
  assert((events == vc<Event>{{1, 10, 3, 0}}));
  events.clear();
  mp.set_relaxed(-2, 2, 0, change);
  assert(events.empty() && mp.get_it(0));
  mp.erase(-2, 2, change);
  assert(events.empty() && !mp.get_it(0));
}

void test_random()
{
  mt19937 rng(20261128);
  const int n = 40, offset = -20, missing = -2;
  for (int trial = 0; trial < 80; ++trial)
  {
    IntervalMap<int, int> plain(missing), changed(missing), combined(missing);
    vc<optional<int>> a(n);
    set<Row> rows;
    int deleted = 0, notifications = 0;
    auto add = [&](int l, int r, int x) { assert(rows.emplace(l, r, x).second); };
    auto del = [&](int l, int r, int x) {
      assert(rows.erase(Row{l, r, x}) == 1);
      ++deleted;
    };
    for (int step = 0; step < 500; ++step)
    {
      int l = rng() % (n + 1), r = rng() % (n + 1);
      bool relaxed = rng() & 1, erase = rng() % 4 == 0;
      if (!relaxed && l > r) swap(l, r);
      const int value = int(rng() % 5) - 2, target = erase ? missing : value;
      vc<int> seen(n), seen_combined(n);
      int last = l, last_combined = l;
      auto observer = [&](vc<int> &counts, int &previous) {
        return [&](int L, int R, int old, int now) {
          assert(l + offset <= L && L < R && R <= r + offset);
          assert(previous <= L - offset && old != now && now == target);
          previous = R - offset;
          for (int i = L - offset; i < R - offset; ++i)
          {
            assert(a[i].value_or(missing) == old && counts[i]++ == 0);
          }
          ++notifications;
        };
      };
      auto change = observer(seen, last), both_change = observer(seen_combined, last_combined);
      const int old_deleted = deleted, old_notifications = notifications;
      if (erase)
      {
        if (relaxed)
        {
          plain.erase_relaxed(l + offset, r + offset);
          changed.erase_relaxed(l + offset, r + offset, change);
          combined.erase_relaxed(l + offset, r + offset, add, del, both_change);
        }
        else
        {
          plain.erase(l + offset, r + offset);
          changed.erase(l + offset, r + offset, change);
          combined.erase(l + offset, r + offset, add, del, both_change);
        }
      }
      else
      {
        if (relaxed)
        {
          plain.set_relaxed(l + offset, r + offset, value);
          changed.set_relaxed(l + offset, r + offset, value, change);
          combined.set_relaxed(l + offset, r + offset, value, add, del, both_change);
        }
        else
        {
          plain.set(l + offset, r + offset, value);
          changed.set(l + offset, r + offset, value, change);
          combined.set(l + offset, r + offset, value, add, del, both_change);
        }
      }
      for (int i = 0; i < n; ++i)
      {
        const bool differs = l <= i && i < r && a[i].value_or(missing) != target;
        assert(seen[i] == int(differs) && seen_combined[i] == int(differs));
        if (l <= i && i < r) a[i] = erase ? optional<int>() : optional<int>(value);
        assert(changed.get(i + offset) == a[i].value_or(missing));
        assert(bool(changed.get_it(i + offset)) == bool(a[i]));
      }
      assert(plain.content() == changed.content() && plain.content() == combined.content());
      const auto actual_rows = combined.content();
      assert(rows == set<Row>(ALL(actual_rows)));
      assert(notifications - old_notifications <= 2 * (2 * (deleted - old_deleted) + 1));
      assert(deleted <= 3 * (step + 1));
    }
  }
}

void test_first_one()
{
  IntervalMap<int, int> mp;
  const int n = 130;
  vc<int> done(n), calls(n);
  mt19937 rng(117);
  for (int q = 0; q < 1000; ++q)
  {
    int l = rng() % (n + 1), r = rng() % (n + 1);
    if (l > r) swap(l, r);
    mp.set(l, r, 1, [&](int L, int R, int old, int now) {
      assert(old == 0 && now == 1);
      for (int i = L; i < R; ++i) assert(!done[i] && ++calls[i] == 1);
    });
    for (int i = l; i < r; ++i) done[i] = 1;
    for (int i = 0; i < n; ++i) assert(mp[i] == done[i] && calls[i] == done[i]);
  }
}

void test_callables()
{
  IntervalMap<int, int> mp;
  int calls = 0;
  auto change = [owner = make_unique<int>(0), &calls](auto &l, auto &r, auto &old, auto &now) {
    static_assert(is_const_v<remove_reference_t<decltype(l)>>);
    static_assert(is_const_v<remove_reference_t<decltype(r)>>);
    static_assert(is_const_v<remove_reference_t<decltype(old)>>);
    static_assert(is_const_v<remove_reference_t<decltype(now)>>);
    ++*owner;
    ++calls;
  };
  static_assert(!is_copy_constructible_v<decltype(change)>);
  mp.set(2, 4, 1, change);
  mp.set(1, 5, 2, move(change));
  mp.erase(1, 5, change);
  assert(calls == 5);

  int value_events = 0, segment_events = 0;
  const auto shared = [&](const auto &...args) {
    if constexpr (sizeof...(args) == 4) ++value_events;
    else ++segment_events;
  };
  mp.set(0, 2, 1, shared, shared, shared);
  mp.set_relaxed(1, 3, 1, shared, shared, shared);
  mp.erase(0, 3, shared, shared, shared);
  assert(value_events == 3 && segment_events == 4);
  mp.set_relaxed(3, 1, 1, shared, shared, shared);
  mp.erase_relaxed(3, 1, shared, shared, shared);
  assert(value_events == 3 && segment_events == 4);
}

struct ChangeKey
{
  int value;
  friend bool operator<(const ChangeKey &a, const ChangeKey &b) { return a.value < b.value; }
  CPP_DUMP_DEFINE_DATA(value);
};

struct ChangeValue
{
  string value;
  ChangeValue() = delete;
  explicit ChangeValue(string value) : value(move(value)) {}
  bool operator==(const ChangeValue &other) const { return value == other.value; }
  bool operator==(const ChangeValue &) = delete;
  CPP_DUMP_DEFINE_DATA(value);
};

void test_types()
{
  IntervalMap<ChangeValue, ChangeKey> generic(ChangeValue("empty"));
  vc<tuple<int, int, string, string>> events;
  auto change = [&](const ChangeKey &l, const ChangeKey &r,
                    const ChangeValue &old, const ChangeValue &now) {
    events.emplace_back(l.value, r.value, old.value, now.value);
  };
  generic.set(ChangeKey{1}, ChangeKey{4}, ChangeValue("a"), change);
  generic.set(ChangeKey{4}, ChangeKey{6}, ChangeValue("b"), change);
  events.clear();
  generic.set(ChangeKey{0}, ChangeKey{7}, generic.begin()->x, change);
  assert((events == vc<tuple<int, int, string, string>>{
      {0, 1, "empty", "a"}, {4, 6, "b", "a"}, {6, 7, "empty", "a"}}));
  events.clear();
  generic.erase(ChangeKey{2}, ChangeKey{5}, change);
  assert((events == vc<tuple<int, int, string, string>>{{2, 5, "a", "empty"}}));
  dump(generic);

  using WideEvent = tuple<u128, u128, i128, i128>;
  IntervalMap<i128, u128> wide;
  const u128 b = u128(1) << 100;
  const i128 x = -(i128(1) << 100), y = i128(1) << 100;
  vc<WideEvent> wide_events;
  const auto record = [&](const u128 &l, const u128 &r, const i128 &old, const i128 &now) {
    wide_events.emplace_back(l, r, old, now);
  };
  wide.set(b, b + 4, x, record);
  wide.set(b + 1, b + 3, y, record);
  assert((wide_events == vc<WideEvent>{{b, b + 4, 0, x}, {b + 1, b + 3, x, y}}));
  wide_events.clear();
  wide.erase(b - 1, b + 5, record);
  assert((wide_events == vc<WideEvent>{{b, b + 1, x, 0}, {b + 1, b + 3, y, 0}, {b + 3, b + 4, x, 0}}));

  IntervalMap<int, i128> signed_wide;
  signed_wide.set(-i128(b), i128(b), 1, [](const i128 &l, const i128 &r, int old, int now) {
    assert(l == -(i128(1) << 100) && r == (i128(1) << 100) && old == 0 && now == 1);
  });
  IntervalMap<int, double> real;
  real.set(-0.5, 1.5, 2);
  vc<tuple<double, double, int, int>> real_events;
  real.set(0.25, 2.0, 3, [&](double l, double r, int old, int now) {
    real_events.emplace_back(l, r, old, now);
  });
  assert((real_events == vc<tuple<double, double, int, int>>{{0.25, 1.5, 2, 3}, {1.5, 2.0, 0, 3}}));
}

void test_many_segments()
{
  const int n = 20000;
  IntervalMap<int, int> mp;
  for (int i = 0; i < n; ++i) mp.set(2 * i, 2 * i + 1, i % 2 + 1);
  int calls = 0, covered = 0, last = -1;
  mp.set(-1, 2 * n, 3, [&](int l, int r, int old, int now) {
    assert(last == l && l < r && old != now && now == 3);
    last = r;
    covered += r - l;
    ++calls;
  });
  assert(last == 2 * n && covered == 2 * n + 1 && calls == 2 * n + 1);
  assert(mp.content().size() == 1);
  mp.set(0, n, 3, [](int, int, int, int) { assert(false); });
}

void test_recolor_cost()
{
  using AM = ActedMonoidAddSum<ll>;
  mt19937 rng(444);
  const int n = 32;
  for (int trial = 0; trial < 20; ++trial)
  {
    vc<int> a(n);
    iota(ALL(a), 1);
    IntervalMap<int, int> colors(a);
    LazySegmentTree<AM> costs(vc<AM::S>(n, AM::S(1, 0)));
    vc<ll> expected(n);
    for (int step = 0; step < 300; ++step)
    {
      int l = rng() % (n + 1), r = rng() % (n + 1), x = rng() % 20;
      if (l > r) swap(l, r);
      colors.set(l, r, x, [&](int L, int R, int old, int now) {
        costs.apply(L, R, abs(ll(old) - now));
      });
      for (int i = l; i < r; ++i)
      {
        expected[i] += abs(a[i] - x);
        a[i] = x;
      }
      l = rng() % (n + 1), r = rng() % (n + 1);
      if (l > r) swap(l, r);
      assert(costs.prod(l, r).val == accumulate(expected.begin() + l, expected.begin() + r, 0LL));
    }
  }
}

int main()
{
  test_changes();
  test_random();
  test_first_one();
  test_callables();
  test_types();
  test_many_segments();
  test_recolor_cost();
  cout << "Hello World\n";
}
