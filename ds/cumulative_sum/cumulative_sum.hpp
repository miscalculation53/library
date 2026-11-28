#pragma once

#include "../../utils/relaxed_range.hpp"

#include "../../template/template_all_but_modint.hpp"

#include "../../algebra/algebra_basic_ops.hpp"

/**
 * @brief $1$ 次元累積和
 * @docs docs/ds/cumulative_sum/cumulative_sum.md
 */

template <class G>
struct CumulativeSum
{
  using S = typename G::S;

private:
  vc<S> s;

public:
  CumulativeSum() {}
  CumulativeSum(const vc<S> &a)
  {
    const int n = a.size();
    s.resize(n + 1, G::e());
    repi(i, n) s[i + 1] = G::op(s[i], a[i]);
  }
  // [0, r)
  S sum(int r) const
  {
    const int n = SZ<int>(s) - 1;
    assert(0 <= r && r <= n);
    return s[r];
  }
  template <class R>
  S sum_relaxed(R r) const
  {
    auto [a, b] = relaxed_range(0, r, max(0, SZ<int>(s) - 1));
    return b == 0 ? G::e() : sum(b);
  }

  // [l, r)
  S sum(int l, int r) const
  {
    const int n = SZ<int>(s) - 1;
    assert(0 <= l && l <= r && r <= n);
    return G::op(G::inv(s[l]), s[r]);
  }
  template <class L, class R>
  S sum_relaxed(L l, R r) const
  {
    auto [a, b] = relaxed_range(l, r, max(0, SZ<int>(s) - 1));
    return a == b ? G::e() : sum(a, b);
  }

  vc<S> content() const
  {
    if (s.empty()) return {};
    vc<S> res;
    const int n = SZ<int>(s) - 1;
    res.reserve(n);
    repi(i, n) res.eb(G::op(G::inv(s[i]), s[i + 1]));
    return res;
  }
};
