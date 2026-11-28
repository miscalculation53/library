#pragma once

#include "../../utils/relaxed_range.hpp"

#include "../../template/template_all_but_modint.hpp"

#include "../../algebra/algebra_basic_ops.hpp"

/**
 * @brief $2$ 次元 imos 法
 * @docs docs/ds/cumulative_sum/imos_2d.md
 */

// G は可換
template <class G>
struct Imos2D
{
  using S = typename G::S;

private:
  int n = 0, m = 0;
  vvc<S> d;

public:
  Imos2D() {}
  Imos2D(int n, int m) : n(n), m(m), d(n, vc<S>(m, G::e())) {}
  Imos2D(const vvc<S> &a) : Imos2D(SZ<int>(a), a.empty() ? 0 : SZ<int>(a[0]))
  {
    repi(i, n) repi(j, m) add(i, i + 1, j, j + 1, a[i][j]);
  }

  // [li, ri) × [lj, rj) に v を足す
  void add(int li, int ri, int lj, int rj, const S &v)
  {
    assert(0 <= li && li <= ri && ri <= n);
    assert(0 <= lj && lj <= rj && rj <= m);
    if (li >= ri || lj >= rj)
      return;
    d[li][lj] = G::op(d[li][lj], v);
    S iv = G::inv(v);
    if (ri >= n)
    {
      if (rj < m)
        d[li][rj] = G::op(d[li][rj], iv);
      return;
    }
    d[ri][lj] = G::op(d[ri][lj], iv);
    if (rj >= m)
      return;
    d[li][rj] = G::op(d[li][rj], iv);
    d[ri][rj] = G::op(d[ri][rj], v);
  }
  template <class LI, class RI, class LJ, class RJ>
  void add_relaxed(LI li, RI ri, LJ lj, RJ rj, const S &v)
  {
    auto [a, b] = relaxed_range(li, ri, n);
    auto [c, d] = relaxed_range(lj, rj, m);
    if (a < b && c < d) add(a, b, c, d, v);
  }

  // 現状の vector を返す
  vvc<S> content() { return std::as_const(*this).content(); }
  vvc<S> content() const
  {
    if (d.empty())
      return {};
    const int n = d.size(), m = d[0].size();
    vvc<S> a(d);
    repi(i, n) repi(j, m - 1) a[i][j + 1] = G::op(a[i][j + 1], a[i][j]);
    repi(j, m) repi(i, n - 1) a[i + 1][j] = G::op(a[i + 1][j], a[i][j]);
    return a;
  }
};
