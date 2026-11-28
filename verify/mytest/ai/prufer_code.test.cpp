#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "tree/random_tree.hpp"
#include "tree/rooted_tree.hpp"
#include "graph/graph.hpp"
#include "ds/uf/uf.hpp"

template <class P>
vc<pair<int, int>> normalized(const vc<P> &es)
{
  vc<pair<int, int>> res;
  for (const auto &[u, v] : es) res.emplace_back(min(int(u), int(v)), max(int(u), int(v)));
  sort(res.begin(), res.end());
  return res;
}

vc<int> reference_encode(int n, const vc<pair<int, int>> &es)
{
  vc<set<int>> adj(n);
  for (auto [u, v] : es) adj[u].insert(v), adj[v].insert(u);
  vc<int> code;
  for (int i = 0; i < n - 2; ++i)
  {
    int leaf = 0;
    while (leaf < n && adj[leaf].size() != 1) ++leaf;
    assert(leaf < n);
    int v = *adj[leaf].begin();
    code.push_back(v);
    adj[leaf].clear();
    adj[v].erase(leaf);
  }
  return code;
}

vc<pair<int, int>> reference_decode(int n, const vc<int> &code)
{
  if (n == 1) return {};
  multiset<int> remaining(code.begin(), code.end());
  set<int> alive;
  for (int v = 0; v < n; ++v) alive.insert(v);
  vc<pair<int, int>> es;
  for (int v : code)
  {
    auto it = find_if(alive.begin(), alive.end(), [&](int x) { return remaining.count(x) == 0; });
    assert(it != alive.end());
    es.emplace_back(*it, v);
    alive.erase(it);
    remaining.erase(remaining.find(v));
  }
  assert(alive.size() == 2);
  es.emplace_back(*alive.begin(), *alive.rbegin());
  return es;
}

void check_tree(int n, const vc<pair<int, int>> &es)
{
  assert(int(es.size()) == n - 1);
  UnionFind<UFDataEmpty<>> uf(n);
  for (auto [u, v] : es)
  {
    assert(0 <= u && u < n && 0 <= v && v < n);
    assert(!uf.same(u, v));
    uf.merge(u, v);
  }
  assert(uf.size(0) == n);
}

void check_code(int n, const vc<int> &code)
{
  const auto original = code;
  const auto es = prufer_decode<int>(n, code);
  assert(code == original);
  assert(es == reference_decode(n, code));
  check_tree(n, es);
  assert(prufer_encode<int>(n, es) == code);
  assert(reference_encode(n, es) == code);
  if (n >= 2)
  {
    vc<int> degree(n), expected(n, 1);
    for (auto [u, v] : es) ++degree[u], ++degree[v];
    for (int v : code) ++expected[v];
    assert(degree == expected);
  }
}

void test_examples_and_types()
{
  static_assert(is_same_v<decltype(prufer_encode(1, {})), vc<ll>>);
  static_assert(is_same_v<decltype(prufer_decode(1, {})), vc<pair<ll, ll>>>);
  static_assert(is_same_v<decltype(random_tree(1)), vc<pair<ll, ll>>>);
  static_assert(is_same_v<decltype(random_tree<u128>(1)), vc<pair<u128, u128>>>);

  assert(prufer_encode(1, {}).empty());
  assert(prufer_encode(2, {{1, 0}}).empty());
  assert(prufer_decode(1, {}).empty());
  assert((prufer_decode(2, {}) == vc<pair<ll, ll>>{{0, 1}}));
  assert((prufer_decode<int>(2, {}) == vc<pair<int, int>>{{0, 1}}));
  assert((prufer_encode(3, {{1, 2}, {0, 1}}) == vc<ll>{1}));
  const vc<pair<int, int>> es{{0, 3}, {1, 3}, {2, 3}, {3, 4}};
  const vc<ll> expected{3, 3, 3};
  assert(prufer_encode(5, es) == expected);
  assert(prufer_decode<int>(5, expected) == es);

  vc<pair<i128, u128>> mixed;
  vc<tuple<unsigned char, short>> tuples;
  vc<array<u128, 2>> arrays;
  for (auto [u, v] : es)
  {
    mixed.emplace_back(u, v);
    tuples.emplace_back(v, u);
    arrays.push_back({u128(v), u128(u)});
  }
  assert(prufer_encode(5, as_const(mixed)) == expected);
  assert(prufer_encode(5, tuples) == expected);
  assert(prufer_encode(5, arrays) == expected);
  const vc<pair<const int, unsigned>> const_endpoints{{0, 3}, {1, 3}, {2, 3}, {3, 4}};
  assert(prufer_encode(5, const_endpoints) == expected);

  const vc<i128> signed_code{3, 3, 3};
  const vc<u128> unsigned_code{3, 3, 3};
  assert(prufer_encode<i128>(5, prufer_decode<u128>(5, signed_code)) == signed_code);
  assert(prufer_encode<u128>(5, prufer_decode<i128>(5, unsigned_code)) == unsigned_code);
  assert(normalized(prufer_decode<unsigned char>(5, signed_code)) == es);
  const vc<bool> bool_code{true, false, true};
  assert(prufer_encode<int>(5, prufer_decode<int>(5, bool_code)) == vc<int>({1, 0, 1}));

  const vc<unsigned char> narrow_code(298, 0);
  const auto narrow_edges = prufer_decode<int>(300, narrow_code);
  check_tree(300, narrow_edges);
  assert(prufer_encode<int>(300, narrow_edges) == vc<int>(298, 0));

  RootedTree tree(5, es, 0);
  GraphUndirected<> graph(5, prufer_decode(5, expected));
  assert(tree.size() == 5 && tree.lca(1, 2) == 3);
  assert(graph.size() == 5 && graph.num_of_edges() == 4);
  for (int v = 0; v < 5; ++v) assert(graph.outdegs()[v] == (v == 3 ? 4 : 1));
}

void test_all_codes()
{
  for (int n = 1; n <= 7; ++n)
  {
    const int length = max(0, n - 2);
    int count = 1;
    for (int i = 0; i < length; ++i) count *= n;
    for (int mask = 0; mask < count; ++mask)
    {
      vc<int> code(length);
      int x = mask;
      for (int &v : code) v = x % n, x /= n;
      check_code(n, code);
    }
  }
}

void test_all_small_trees()
{
  for (int n = 1; n <= 6; ++n)
  {
    vc<pair<int, int>> complete;
    for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v) complete.emplace_back(u, v);
    set<vc<int>> codes;
    for (unsigned mask = 0; mask < (1U << complete.size()); ++mask)
    {
      if (__builtin_popcount(mask) != n - 1) continue;
      UnionFind<UFDataEmpty<>> uf(n);
      vc<pair<int, int>> es;
      bool tree = true;
      for (int i = 0; i < int(complete.size()); ++i) if (mask >> i & 1)
      {
        const auto [u, v] = complete[i];
        if (uf.same(u, v)) { tree = false; break; }
        uf.merge(u, v);
        es.emplace_back(u, v);
      }
      if (!tree) continue;
      auto code = prufer_encode<int>(n, es);
      assert(code == reference_encode(n, es));
      assert(normalized(prufer_decode<int>(n, code)) == es);
      assert(codes.insert(code).second);
    }
    int expected = 1;
    for (int i = 0; i < n - 2; ++i) expected *= n;
    assert(int(codes.size()) == expected);
  }
}

void test_random_inputs()
{
  mt19937_64 rng(882769);
  for (int trial = 0; trial < 400; ++trial)
  {
    int n = 1 + rng() % 80;
    vc<int> labels(n);
    iota(labels.begin(), labels.end(), 0);
    shuffle(labels.begin(), labels.end(), rng);
    vc<pair<int, int>> es;
    for (int i = 1; i < n; ++i) es.emplace_back(labels[i], labels[rng() % i]);
    const auto expected = reference_encode(n, es);
    shuffle(es.begin(), es.end(), rng);
    for (auto &[u, v] : es) if (rng() & 1) swap(u, v);
    const auto copy = es;
    assert(prufer_encode<int>(n, as_const(es)) == expected);
    assert(es == copy);
    assert(normalized(prufer_decode<int>(n, expected)) == normalized(es));
  }
}

void test_random_generation()
{
  for (int n : {1, 2, 3, 4, 5, 100, 1000})
  {
    mt.seed(712919 + n);
    const auto before = mt;
    const auto es = random_tree<int>(n);
    const auto after = mt;
    check_tree(n, es);
    mt = before;
    vc<int> expected(max(0, n - 2));
    for (int &v : expected) v = randrange<int>(0, n);
    assert(prufer_encode<int>(n, es) == expected);
    assert(mt == after);
    mt = before;
    assert(normalized(random_tree<u128>(n)) == normalized(es));
    assert(mt == after);
    if (n <= 2) assert(before == after);
  }

  mt.seed(62711);
  array<int, 16> count{};
  for (int trial = 0; trial < 64000; ++trial)
  {
    const auto code = prufer_encode<int>(4, random_tree<int>(4));
    ++count[4 * code[0] + code[1]];
  }
  for (int c : count) assert(3500 <= c && c <= 4500);
}

void test_large_trees()
{
  const int n = 200000;
  vc<pair<int, int>> path;
  for (int v = 1; v < n; ++v) path.emplace_back(v - 1, v);
  const auto code = prufer_encode<int>(n, path);
  for (int i = 0; i < n - 2; ++i) assert(code[i] == i + 1);
  assert(prufer_decode<int>(n, code) == path);
  for (int center : {0, n / 2, n - 1})
  {
    vc<pair<int, int>> star;
    for (int v = 0; v < n; ++v) if (v != center) star.emplace_back(v, center);
    const auto star_code = prufer_encode<int>(n, star);
    assert(star_code == vc<int>(n - 2, center));
    assert(normalized(prufer_decode<int>(n, star_code)) == normalized(star));
  }
  mt.seed(2881681);
  const auto random_edges = random_tree<int>(n);
  check_tree(n, random_edges);
  assert(prufer_decode<int>(n, prufer_encode<int>(n, random_edges)) == random_edges);
}

int main()
{
  test_examples_and_types();
  test_all_codes();
  test_all_small_trees();
  test_random_inputs();
  test_random_generation();
  test_large_trees();
  cout << "Hello World\n";
}
