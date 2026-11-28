#pragma once

#include "../../utils/relaxed_range.hpp"

#include "../../template/template_all_but_modint.hpp"

#include "fenwick_tree.hpp"

/**
 * @brief 区間加算一点取得
 * @docs docs/ds/fenwick_tree/range_add_point_get.md
 */

template <class G>
struct RangeAddPointGet
{
  using S = typename G::S;

private:
  int n = 0;
  FenwickTree<G> fw;

public:
  RangeAddPointGet() {}
  RangeAddPointGet(int n) : n(n), fw(n + 1) {}
  RangeAddPointGet(const vc<S> &v) : RangeAddPointGet(v.size())
  {
    repi(i, n) add(i, v[i]);
  }

  void add(int l, int r, S x)
  {
    assert(0 <= l && l <= r && r <= n);
    fw.add(l, x);
    fw.add(r, G::inv(x));
  }
  template <class L, class R>
  void add_relaxed(L l, R r, S x)
  {
    auto [a, b] = relaxed_range(l, r, n);
    if (a < b) add(a, b, std::move_if_noexcept(x));
  }

  void add(int p, S x) { add(p, p + 1, x); }
  void set(int p, S x) { add(p, p + 1, G::op(G::inv(get(p)), x)); }
  S get(int p) { return std::as_const(*this).get(p); }
  S get(int p) const
  {
    assert(0 <= p && p < n);
    return fw.sum(0, p + 1);
  }

  vc<S> content() { return std::as_const(*this).content(); }
  vc<S> content() const
  {
    vc<S> res(n);
    repi(i, n) res[i] = get(i);
    return res;
  }
};
