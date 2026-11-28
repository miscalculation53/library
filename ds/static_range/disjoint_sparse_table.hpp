#pragma once

#include "../../utils/relaxed_range.hpp"

#include "../../template/template_all_but_modint.hpp"

/**
 * @brief Disjoint Sparse Table
 * @docs docs/ds/static_range/disjoint_sparse_table.md
 */

template <class M>
struct DisjointSparseTable
{
  using S = typename M::S;

private:
  int n;
  // dat[j][i] は [i, mid) か [mid, i]
  vvc<S> dat;

public:
  DisjointSparseTable() {}
  DisjointSparseTable(const vc<S> &v) : n(v.size())
  {
    if (n == 0) return;
    const int lg = max(1, int(bit_width(n - 1)));
    dat.assign(lg, vc<S>(n));
    repi(j, lg)
    {
      const int len = 1 << j;
      repi(m, len, n + 1, 2 * len)
      {
        const int l = m - len, r = min(n, m + len);
        dat[j][m - 1] = v[m - 1];
        repi(i, m - 2, l - 1, -1) dat[j][i] = M::op(v[i], dat[j][i + 1]);
        if (m < n)
        {
          dat[j][m] = v[m];
          repi(i, m + 1, r) dat[j][i] = M::op(dat[j][i - 1], v[i]);
        }
      }
    }
  }

  S get(int p) const
  {
    assert(0 <= p && p < n);
    return dat[0][p];
  }
  S prod(int l, int r) const
  {
    auto [wl, wr] = prod_left_right(l, r);
    return M::op(wl, wr);
  }
  template <class L, class R>
  S prod_relaxed(L l, R r) const
  {
    auto [a, b] = relaxed_range(l, r, n);
    return a == b ? M::e() : prod(a, b);
  }

  // prod[l, r) = wl • wr となるような (wl, wr) を返す
  // 使用場面：最終的な答えとしては一般の元の積がいらない場合
  pair<S, S> prod_left_right(int l, int r) const
  {
    assert(0 <= l && l <= r && r <= n);
    if (l == r)
      return {M::e(), M::e()};
    if (l + 1 == r)
      return {dat[0][l], M::e()};
    const int j = msb_pos(l ^ (r - 1));
    return {dat[j][l], dat[j][r - 1]};
  }
  template <class L, class R>
  pair<S, S> prod_left_right_relaxed(L l, R r) const
  {
    auto [a, b] = relaxed_range(l, r, n);
    return prod_left_right(a, b);
  }

  vc<S> content() const { return dat.empty() ? vc<S>{} : dat[0]; }
};
