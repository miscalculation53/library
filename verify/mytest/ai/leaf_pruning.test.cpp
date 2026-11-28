#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "template/template_all_but_modint.hpp"
#include "graph/leaf_pruning.hpp"
#include "graph/graph.hpp"
#include "tree/random_tree.hpp"

void check(const LeafPruning &g, const vc<set<int>> &adj, const vc<bool> &alive)
{
  const int n = adj.size();
  assert(g.size() == n);
  const auto [degree, neighbor_xor] = g.content();
  for (int v = 0; v < n; ++v)
  {
    assert(g.alive(v) == alive[v]);
    if (!alive[v])
    {
      assert(degree[v] == -1 && neighbor_xor[v] == 0 && !g.unique_neighbor(v));
      continue;
    }
    assert(g.degree(v) == int(adj[v].size()));
    assert(degree[v] == int(adj[v].size()));
    int x = 0;
    for (int p : adj[v]) { assert(alive[p]); x ^= p; }
    assert(neighbor_xor[v] == x);
    const optional<int> expected = adj[v].size() == 1 ? optional<int>(*adj[v].begin()) : nullopt;
    assert(g.unique_neighbor(v) == expected);
  }
}

void run_deletions(int n, const vc<pair<int, int>> &es, mt19937_64 &rng, bool from_summaries)
{
  vc<set<int>> adj(n);
  vc<int> degree(n), neighbor_xor(n);
  for (auto [u, v] : es)
  {
    adj[u].insert(v), adj[v].insert(u);
    ++degree[u], ++degree[v];
    neighbor_xor[u] ^= v, neighbor_xor[v] ^= u;
  }
  LeafPruning g = from_summaries ? LeafPruning(degree, neighbor_xor) : LeafPruning(n, es);
  vc<bool> alive(n, true);
  GraphUndirected<void, true> erasable(n, es);
  while (true)
  {
    check(g, adj, alive);
    vc<int> candidates;
    for (int v = 0; v < n; ++v) if (alive[v] && adj[v].size() <= 1) candidates.push_back(v);
    if (candidates.empty()) break;
    const int v = candidates[rng() % candidates.size()];
    optional<int> p;
    if (!adj[v].empty()) p = *adj[v].begin();
    assert(g.erase(v) == p);
    if (p)
    {
      const auto e = erasable.out_edges(v).front();
      assert(e.to == *p);
      erasable.erase_edge(e.index);
      adj[*p].erase(v);
    }
    adj[v].clear();
    alive[v] = false;
    for (int u = 0; u < n; ++u) if (alive[u])
      assert(erasable.out_edges(u).size() == g.degree(u));
  }
}

void test_examples_and_types()
{
  static_assert(is_copy_constructible_v<LeafPruning> && is_copy_assignable_v<LeafPruning>);
  static_assert(is_nothrow_move_constructible_v<LeafPruning> && is_nothrow_move_assignable_v<LeafPruning>);
  static_assert(is_same_v<decltype(declval<LeafPruning &>().erase(0)), optional<int>>);
  static_assert(is_same_v<decltype(declval<const LeafPruning &>().unique_neighbor(0)), optional<int>>);
  assert(LeafPruning().size() == 0);
  assert(LeafPruning(0, {}).size() == 0);
  assert(LeafPruning(vc<int>{}, vc<int>{}).size() == 0);
  assert(LeafPruning({}, {}).size() == 0);
  assert(LeafPruning({0}, {0}).size() == 1);
  assert(LeafPruning({u128(1), u128(1)}, {i128(1), i128(0)}).degree(0) == 1);
  LeafPruning singleton(1, {});
  assert(singleton.alive(0) && singleton.degree(0) == 0 && !singleton.unique_neighbor(0));
  assert(!singleton.erase(0) && !singleton.alive(0));
  assert(singleton.size() == 1);

  LeafPruning pair_graph(2, {{0, 1}});
  assert(pair_graph.unique_neighbor(1) == 0);
  assert(pair_graph.erase(1) == 0);
  assert(pair_graph.alive(0) && pair_graph.degree(0) == 0);
  assert(!pair_graph.erase(0));

  const vc<pair<i128, u128>> mixed{{0, 1}, {0, 4}};
  const LeafPruning edge_graph(5, mixed);
  const auto expected = edge_graph.content();
  assert(expected.first == vc<int>({2, 1, 0, 0, 1}));
  assert(expected.second[0] == 5);
  assert(LeafPruning(5, vc<tuple<short, unsigned>>{{0, 1}, {0, 4}}).content() == expected);
  assert(LeafPruning(5, vc<array<u128, 2>>{{0, 1}, {0, 4}}).content() == expected);
  assert(LeafPruning(5, vc<pair<const int, unsigned>>{{0, 1}, {0, 4}}).content() == expected);
  const vc<i128> wide_degree{2, 1, 0, 0, 1};
  const vc<u128> wide_xor{5, 0, 0, 0, 0};
  LeafPruning from_wide(wide_degree, wide_xor);
  assert(from_wide.content() == expected);
  assert(from_wide.erase(1) == 0 && from_wide.unique_neighbor(0) == 4);
  assert(from_wide.erase(4) == 0 && from_wide.degree(0) == 0);
  assert(!from_wide.erase(0));
  assert(LeafPruning(wide_degree, expected.second).content() == expected);
  assert(LeafPruning(expected.first, wide_xor).content() == expected);
  assert((LeafPruning({1, 1}, {1, 0}).content() == pair{vc<int>{1, 1}, vc<int>{1, 0}}));
  assert(LeafPruning(vc<bool>{true, true}, vc<bool>{true, false}).degree(0) == 1);

  vc<int> alias(4);
  LeafPruning shared(alias, alias);
  assert(!shared.erase(0));
  assert(alias == vc<int>(4));
  auto copy = edge_graph;
  assert(copy.erase(1) == 0);
  assert(edge_graph.content() == expected);
  LeafPruning moved(move(copy));
  assert(!moved.alive(1) && moved.degree(0) == 1);
  copy = edge_graph;
  moved = move(copy);
  assert(moved.content() == expected);
  auto changed_content = moved.content();
  changed_content.first[0] = 0;
  assert(moved.degree(0) == 2);
  vc<int> owned_degree = expected.first, owned_xor = expected.second;
  LeafPruning owned(move(owned_degree), move(owned_xor));
  assert(owned.content() == expected);

  const int n = 300;
  vc<unsigned char> narrow_degree(n);
  vc<u128> neighbor_xor(n);
  for (int v = 1; v < n; ++v)
  {
    ++narrow_degree[v - 1], ++narrow_degree[v];
    neighbor_xor[v - 1] ^= v, neighbor_xor[v] ^= v - 1;
  }
  LeafPruning narrow(narrow_degree, neighbor_xor);
  for (int v = 0; v < n - 1; ++v) assert(narrow.erase(v) == v + 1);
  assert(!narrow.erase(n - 1));
}

void test_all_small_graphs()
{
  mt19937_64 rng(50241);
  for (int n = 0; n <= 6; ++n)
  {
    vc<pair<int, int>> complete;
    for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v) complete.emplace_back(u, v);
    for (unsigned mask = 0; mask < (1U << complete.size()); ++mask)
    {
      vc<pair<int, int>> es;
      for (int i = 0; i < int(complete.size()); ++i) if (mask >> i & 1) es.push_back(complete[i]);
      run_deletions(n, es, rng, mask & 1);
    }
  }
}

void test_random_graphs()
{
  mt19937_64 rng(71854);
  for (int trial = 0; trial < 250; ++trial)
  {
    const int n = 1 + rng() % 100;
    vc<pair<int, int>> es;
    if (trial & 1)
    {
      es = random_tree<int>(n);
      if (n >= 3 && trial % 3 == 0)
      {
        set<pair<int, int>> used;
        for (auto [u, v] : es) used.insert(minmax(u, v));
        for (int u = 0; u < n; ++u)
        {
          bool added = false;
          for (int v = u + 1; v < n; ++v) if (!used.count({u, v}))
          {
            es.emplace_back(u, v);
            added = true;
            break;
          }
          if (added) break;
        }
      }
    }
    else for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v)
      if (rng() % (trial % 3 ? n : 3) == 0) es.emplace_back(u, v);
    shuffle(es.begin(), es.end(), rng);
    for (auto &[u, v] : es) if (rng() & 1) swap(u, v);
    run_deletions(n, es, rng, trial & 1);
  }
}

void test_simultaneous_rounds()
{
  mt.seed(4914);
  for (int n : {1, 2, 3, 4, 5, 30, 100}) for (int trial = 0; trial < 20; ++trial)
  {
    const auto es = random_tree<int>(n);
    LeafPruning g(n, es);
    vc<set<int>> adj(n);
    for (auto [u, v] : es) adj[u].insert(v), adj[v].insert(u);
    vc<bool> alive(n, true);
    vc<int> current;
    for (int v = 0; v < n; ++v) if (g.degree(v) <= 1) current.push_back(v);
    for (int round = 0; round <= n; ++round)
    {
      check(g, adj, alive);
      vc<int> expected, next;
      for (int v = 0; v < n; ++v) if (alive[v] && adj[v].size() <= 1) expected.push_back(v);
      sort(current.begin(), current.end());
      assert(current == expected);
      if (current.empty()) break;
      for (int v : expected)
      {
        for (int p : adj[v]) adj[p].erase(v);
        adj[v].clear();
        alive[v] = false;
      }
      for (int v : current)
        if (const auto p = g.erase(v); p && g.degree(*p) == 1) next.push_back(*p);
      current = move(next);
    }
  }
}

void test_large_graph()
{
  const int n = 300000;
  vc<pair<int, int>> es{{0, 1}, {1, 2}, {2, 0}};
  for (int v = 3; v < n; ++v) es.emplace_back(v - 1, v);
  LeafPruning g(n, es);
  for (int v = n - 1; v >= 3; --v) assert(g.erase(v) == v - 1);
  for (int v = 0; v < 3; ++v) assert(g.alive(v) && g.degree(v) == 2 && !g.unique_neighbor(v));
}

int main()
{
  test_examples_and_types();
  test_all_small_graphs();
  test_random_graphs();
  test_simultaneous_rounds();
  test_large_graph();
  cout << "Hello World\n";
}
