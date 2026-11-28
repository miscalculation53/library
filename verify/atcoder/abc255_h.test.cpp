#define PROBLEM "https://atcoder.jp/contests/abc255/tasks/abc255_h"

#include "ds/interval_map.hpp"
#include "math/modint/modint.hpp"

int main()
{
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  ll n;
  int q;
  cin >> n >> q;
  (void)n;
  using mint = modint998244353;
  const mint half = mint(2).inv();
  IntervalMap<ll> last;
  while (q--)
  {
    ll day, l, r;
    cin >> day >> l >> r;
    mint answer = 0;
    last.set(l, r + 1, day, [&](ll L, ll R, ll old, ll now) {
      const mint weight = (mint(L) + mint(R - 1)) * mint(R - L) * half;
      answer += mint(now - old) * weight;
    });
    cout << answer.val() << '\n';
  }
}
