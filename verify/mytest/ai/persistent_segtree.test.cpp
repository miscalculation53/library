#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "ds/segtree/persistent_segtree.hpp"
#include "algebra/min_max_sum.hpp"

using SumTree = PersistentSegmentTree<MonoidAdd<ll>>;

void check_sum(const SumTree &seg, const vc<ll> &a, mt19937_64 &rng)
{
  int n = a.size();
  size_t count = seg.node_count();
  assert(seg.size() == n);
  assert(seg.all_prod() == accumulate(a.begin(), a.end(), 0LL));
  assert(seg.content() == a);
  int l = rng() % (n + 1), r = rng() % (n + 1);
  if (l > r) swap(l, r);
  assert(seg.prod(l, r) == accumulate(a.begin() + l, a.begin() + r, 0LL));
  assert(seg.prod(l, l) == 0);
  if (n > 0)
  {
    int p = rng() % n;
    assert(seg.get(p) == a[p]);
  }
  ll limit = rng() % 100, sum = 0;
  int want_r = l, want_l = r;
  while (want_r < n && sum + a[want_r] <= limit) sum += a[want_r++];
  sum = 0;
  while (want_l > 0 && sum + a[want_l - 1] <= limit) sum += a[--want_l];
  auto pred = [&](ll value) { return value <= limit; };
  assert(seg.max_right_ok(l, pred) == want_r);
  assert(seg.min_left_ok(r, pred) == want_l);
  assert(seg.node_count() == count);
}

void test_constructors()
{
  mt19937_64 rng(20261128);
  SumTree empty;
  check_sum(empty, {}, rng);
  check_sum(SumTree(0), {}, rng);
  check_sum(SumTree(vc<ll>{}), {}, rng);
  check_sum(SumTree(initializer_list<ll>{}), {}, rng);
  assert(empty.node_count() == 0);
  assert(empty.prod_relaxed(i128(-100), u128(1) << 100) == 0);

  vc<int> a{1, 2, 3, 4};
  check_sum(SumTree(a), {1, 2, 3, 4}, rng);
  check_sum(SumTree({1, 2, 3, 4}), {1, 2, 3, 4}, rng);
  list<ll> values{2, 4, 6};
  check_sum(SumTree(values.begin(), values.end()), {2, 4, 6}, rng);
  istringstream input("5 7 9");
  SumTree iterated{istream_iterator<ll>(input), istream_iterator<ll>()};
  check_sum(iterated, {5, 7, 9}, rng);
  check_sum(SumTree(vc<bool>{true, false, true}), {1, 0, 1}, rng);

  i128 large = i128(1) << 85;
  PersistentSegmentTree<MonoidAdd<i128>> wide(vc<i128>{large, 2, large + 3});
  auto old_wide = wide;
  wide.modify(1, [&](i128 &value) { value += large; });
  assert(wide.all_prod() == 3 * large + 5);
  assert(old_wide.all_prod() == 2 * large + 5);
  PersistentSegmentTree<MonoidAdd<u128>> unsigned_wide(vc<u128>{u128(large), 7});
  auto unsigned_old = unsigned_wide;
  unsigned_wide.set(1, u128(large));
  assert(unsigned_old.prod(0, 2) == u128(large) + 7);
  assert(unsigned_wide.all_prod() == u128(large) * 2);
}

void test_random_versions()
{
  mt19937_64 rng(7123456789);
  for (int n : {0, 1, 2, 3, 7, 8, 9, 31, 32, 33, 63, 64, 65, 257})
    for (bool dense : {false, true})
    {
      vc<ll> initial(n);
      if (dense) for (auto &x : initial) x = rng() % 8;
      vc<SumTree> versions{dense ? SumTree(initial) : SumTree(n)};
      vc<vc<ll>> expected{initial};
      check_sum(versions[0], initial, rng);
      assert(versions[0].node_count() == (dense && n ? size_t(2 * n - 1) : 0));
      if (n == 0) continue;

      repi(iter, 1500)
      {
        int from = rng() % versions.size();
        size_t count = versions[from].node_count();
        auto next = versions[from];
        auto a = expected[from];
        assert(next.node_count() == count);
        int p = rng() % n;
        if (iter % 7 == 0) p = 0;
        if (iter % 11 == 0) p = n - 1;
        if (iter % 3 == 0)
        {
          ll value = rng() % 10;
          next.set(p, value);
          a[p] = value;
        }
        else
        {
          ll add = rng() % 5;
          int calls = 0;
          next.modify(p, [&](ll &value)
          {
            calls++;
            assert(value == a[p]);
            assert(versions[from].get(p) == a[p]);
            value += add;
          });
          assert(calls == 1);
          a[p] += add;
        }
        assert(next.node_count() > count);
        assert(next.node_count() - count <= 1 + size_t(bit_width(ull(n - 1))));
        assert(versions[from].node_count() == next.node_count());
        versions.push_back(std::move(next));
        expected.push_back(std::move(a));
        check_sum(versions.back(), expected.back(), rng);
        int old = rng() % versions.size();
        check_sum(versions[old], expected[old], rng);
        if (iter % 101 == 0)
        {
          int target = rng() % versions.size();
          versions[target] = versions[from];
          expected[target] = expected[from];
          check_sum(versions[target], expected[target], rng);
        }
      }
      repi(i, versions.size()) check_sum(versions[i], expected[i], rng);
    }
}

struct StringMonoid
{
  using S = string;
  static S e() { return {}; }
  static S op(const S &x, const S &y) { return x + y; }
};

void test_noncommutative()
{
  using Tree = PersistentSegmentTree<StringMonoid>;
  vc<string> a(17);
  repi(i, a.size()) a[i] = "a" + to_string(i) + ";";
  Tree original(a), branch = original;
  branch.set(0, "first;");
  branch.set(8, "middle;");
  branch.set(16, "last;");
  vc<string> b = a;
  b[0] = "first;", b[8] = "middle;", b[16] = "last;";

  for (const auto &[tree, expected] : vc<pair<Tree, vc<string>>>{{original, a}, {branch, b}})
  {
    assert(tree.content() == expected);
    repi(l, 18) repi(r, l, 18)
    {
      string target = accumulate(expected.begin() + l, expected.begin() + r, string());
      assert(tree.prod(l, r) == target);
      auto prefix = [&](const string &x)
      {
        return x.size() <= target.size() && equal(x.begin(), x.end(), target.begin());
      };
      auto suffix = [&](const string &x)
      {
        return x.size() <= target.size() && equal(x.begin(), x.end(), target.end() - x.size());
      };
      assert(tree.max_right_ok(l, prefix) == r);
      assert(tree.min_left_ok(r, suffix) == l);

      int calls = 0;
      auto apply = [&calls, token = make_unique<int>(1)](string &x, const string &value) -> string &
      {
        calls += *token;
        x += value;
        return x;
      };
      string x = "start;";
      string &result = tree.prod_apply<string &>(l, r, x, apply);
      assert(&result == &x && result == "start;" + target);
      if (l == r) assert(calls == 0);
      auto moved = tree.prod_apply(l, r, make_unique<string>("start;"),
        [](unique_ptr<string> &value, const string &part)
        {
          return make_unique<string>(*value + part);
        });
      assert(*moved == "start;" + target);
    }
  }

  Tree sparse(17);
  sparse.set(3, "left;");
  auto old_sparse = sparse;
  sparse.set(15, "right;");
  assert(old_sparse.prod(0, 17) == "left;");
  assert(sparse.prod(0, 17) == "left;right;");
  assert(sparse.max_right_ok(0, [](const string &x) { return x.size() <= 5; }) == 15);
  assert(sparse.min_left_ok(17, [](const string &x) { return x.size() <= 6; }) == 4);
}

void test_relaxed()
{
  const SumTree tree({2, 3, 5, 7});
  i128 negative = -(i128(1) << 100);
  u128 positive = u128(1) << 110;
  assert(tree.prod_relaxed(negative, positive) == 17);
  assert(tree.prod_relaxed(positive, negative) == 0);
  assert(tree.prod_relaxed(-4, 2) == 5);
  assert(tree.prod_relaxed(3, positive) == 7);
  assert(tree.prod_relaxed(3, 1) == 0);
  ll x = 10;
  int calls = 0;
  auto apply = [&](ll &value, const ll &part) -> ll &
  {
    calls++;
    value += part;
    return value;
  };
  ll &result = tree.prod_apply_relaxed<ll &>(negative, positive, x, std::ref(apply));
  assert(&result == &x && x == 27 && calls > 0);
  calls = 0;
  ll &empty = tree.prod_apply_relaxed<ll &>(positive, negative, x, apply);
  assert(&empty == &x && x == 27 && calls == 0);
}

struct Value
{
  ll value;
  inline static int copies = 0;
  Value() = delete;
  explicit Value(ll value) : value(value) {}
  Value(const Value &other) : value(other.value) { copies++; }
  Value(Value &&) = default;
  Value &operator=(const Value &) = default;
  Value &operator=(Value &&) = default;
  CPP_DUMP_DEFINE_DATA(value);
};

struct ValueMonoid
{
  using S = Value;
  static S e() { return S(0); }
  static S op(const S &x, const S &y) { return S(x.value + y.value); }
};

void test_value_requirements_and_lifetimes()
{
  using Tree = PersistentSegmentTree<ValueMonoid>;
  static_assert(is_copy_constructible_v<Tree> && is_copy_assignable_v<Tree>);
  static_assert(is_nothrow_move_constructible_v<Tree> && is_nothrow_move_assignable_v<Tree>);
  Tree a(10);
  a.set(2, Value(5));
  a.set(9, Value(7));
  Value::copies = 0;
  auto b = a;
  assert(Value::copies == 0);
  Tree c = std::move(b);
  assert(Value::copies == 0);
  c.set(2, Value(11));
  assert(a.get(2).value == 5 && c.get(2).value == 11);
  assert(a.content()[0].value == 0 && c.all_prod().value == 18);
  b = a;
  auto &alias = b;
  b = alias;
  assert(b.all_prod().value == 12);

  Tree retained = []
  {
    Tree source(vc<Value>{Value(2), Value(3)});
    auto result = source;
    result.set(0, Value(8));
    return result;
  }();
  assert(retained.all_prod().value == 11);
  swap(retained, c);
  assert(retained.size() == 10 && c.size() == 2);
  assert(retained.all_prod().value == 18 && c.all_prod().value == 11);
  b = std::move(c);
  assert(b.size() == 2 && b.get(0).value == 8);
  c = Tree(1);
  assert(c.all_prod().value == 0);

  auto previous = a;
  auto other = a;
  int calls = 0;
  a.modify(2, [&](Value &value)
  {
    calls++;
    for (int i = 0; i < 100; ++i) other.set(i % 10, Value(i));
    assert(value.value == 5 && previous.get(2).value == 5);
    value.value = 13;
  });
  assert(calls == 1 && a.get(2).value == 13 && previous.get(2).value == 5);

  SumTree sum({1, 2, 3});
  try
  {
    sum.modify(1, [](ll &value)
    {
      if (value == 2)
      {
        value = 100;
        throw 1;
      }
    });
    assert(false);
  }
  catch (int) {}
  assert((sum.content() == vc<ll>{1, 2, 3}));
  dump(a, previous, retained);
}

int main()
{
  test_constructors();
  test_random_versions();
  test_noncommutative();
  test_relaxed();
  test_value_requirements_and_lifetimes();
  cout << "Hello World" << endl;
}
