#define PROBLEM "https://atcoder.jp/contests/abc266/tasks/abc266_f"

#include "graph/leaf_pruning.hpp"
#include "ds/uf/uf.hpp"

int main()
{
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  vc<pair<int, int>> es(n);
  for (auto &[u, v] : es) { cin >> u >> v; --u, --v; }
  LeafPruning g(n, es);
  UnionFind<UFDataEmpty<>> uf(n);
  queue<int> que;
  for (int v = 0; v < n; ++v) if (g.degree(v) == 1) que.push(v);
  while (!que.empty())
  {
    int v = que.front();
    que.pop();
    if (!g.alive(v) || g.degree(v) != 1) continue;
    int p = *g.erase(v);
    uf.merge(v, p);
    if (g.degree(p) == 1) que.push(p);
  }
  int q;
  cin >> q;
  while (q--)
  {
    int u, v;
    cin >> u >> v;
    cout << (uf.same(u - 1, v - 1) ? "Yes" : "No") << '\n';
  }
}
