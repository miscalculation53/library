#define PROBLEM "https://judge.yosupo.jp/problem/point_set_range_composite"

#include "ds/segtree/persistent_segtree.hpp"
#include "algebra/affine_function.hpp"
#include "math/modint/modint.hpp"

using mint = modint998244353;
using M = OppositeMonoid<MonoidAffineFunction<mint>>;

int main()
{
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, q;
  cin >> n >> q;
  vc<M::S> a;
  repi(i, n)
  {
    ll x, y;
    cin >> x >> y;
    a.push_back({x, y});
  }
  PersistentSegmentTree<M> seg(a);
  while (q--)
  {
    int type;
    cin >> type;
    if (type == 0)
    {
      int p;
      ll x, y;
      cin >> p >> x >> y;
      seg.set(p, {x, y});
    }
    else
    {
      int l, r;
      ll x;
      cin >> l >> r >> x;
      auto [c, d] = seg.prod(l, r);
      cout << c * x + d << '\n';
    }
  }
}
