#define PROBLEM "https://atcoder.jp/contests/abc368/tasks/abc368_d"

#include "graph/leaf_pruning.hpp"

int main()
{
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, k;
  cin >> n >> k;
  vc<pair<int, int>> es(n - 1);
  for (auto &[u, v] : es) { cin >> u >> v; --u, --v; }
  vc<bool> keep(n);
  for (int i = 0; i < k; ++i) { int v; cin >> v; keep[v - 1] = true; }
  LeafPruning g(n, es);
  queue<int> que;
  for (int v = 0; v < n; ++v) if (!keep[v] && g.degree(v) == 1) que.push(v);
  int remaining = n;
  while (!que.empty())
  {
    int v = que.front();
    que.pop();
    if (!g.alive(v) || keep[v] || g.degree(v) != 1) continue;
    int p = *g.erase(v);
    --remaining;
    if (!keep[p] && g.degree(p) == 1) que.push(p);
  }
  cout << remaining << '\n';
}
