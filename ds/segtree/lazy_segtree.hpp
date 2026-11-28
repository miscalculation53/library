#pragma once

#include "../../utils/relaxed_range.hpp"

/*!
 * Portions corresponding to AtCoder Library (CC0-1.0): iterative lazy propagation and range products.
 * Upstream: atcoder/lazysegtree.hpp
 * https://github.com/atcoder/ac-library/tree/864245a00b00dd008d1abfdc239618fdb7d139da
 * License: https://github.com/atcoder/ac-library/blob/864245a00b00dd008d1abfdc239618fdb7d139da/LICENSE
 */

#include "../../template/template_all_but_modint.hpp"
#include "segtree_range.hpp"

/**
 * @brief 遅延セグメント木
 * @docs docs/ds/segtree/lazy_segtree.md
 */

template <class AM, bool enable_beats = false>
struct LazySegmentTree
{
  using S = typename AM::S;
  using F = typename AM::F;

private:
  int n = 0, siz = 0, lg = 0;
  vc<S> dat;
  vc<F> lazy;
  void update(int i) { dat[i] = AM::op(dat[2 * i], dat[2 * i + 1]); }
  void all_apply(int i, const F &f)
  {
    dat[i] = AM::mapping(f, dat[i]);
    if (i < siz)
    {
      lazy[i] = AM::composition(f, lazy[i]);
      if constexpr (enable_beats)
        if (dat[i].fail)
          push(i), update(i);
    }
  }
  void push(int i)
  {
    all_apply(2 * i, lazy[i]);
    all_apply(2 * i + 1, lazy[i]);
    lazy[i] = AM::id();
  }

public:
  LazySegmentTree() {}
  LazySegmentTree(int n) : LazySegmentTree(vc<S>(n, AM::e())) {}
  template <class Iter>
  LazySegmentTree(const Iter &bg, const Iter &ed) : LazySegmentTree(vc<S>(bg, ed)) {}
  template <class T>
  LazySegmentTree(const vc<T> &vec)
      : n(vec.size()), siz(bit_ceil(vec.size())), lg(countr_zero(siz))
  {
    dat.resize(2 * siz, AM::e()), lazy.resize(siz, AM::id());
    repi(i, vec.size()) dat[siz + i] = vec[i];
    repi(i, siz - 1, 0, -1) update(i);
  }

  void set(int p, const S &x)
  {
    assert(0 <= p && p < n);
    p += siz;
    repi(i, lg, 0, -1) push(p >> i);
    dat[p] = x;
    repi(i, 1, lg + 1) update(p >> i);
  }
  S get(int p)
  {
    assert(0 <= p && p < n);
    p += siz;
    repi(i, lg, 0, -1) push(p >> i);
    return dat[p];
  }
  void apply(int p, const F &f)
  {
    assert(0 <= p && p < n);
    p += siz;
    repi(i, lg, 0, -1) push(p >> i);
    dat[p] = AM::mapping(f, dat[p]);
    repi(i, 1, lg + 1) update(p >> i);
  }
  void apply(int l, int r, const F &f)
  {
    assert(0 <= l && l <= r && r <= n);
    if (l == r)
      return;
    l += siz, r += siz;
    repi(i, lg, 0, -1)
    {
      if (((l >> i) << i) != l)
        push(l >> i);
      if (((r >> i) << i) != r)
        push((r - 1) >> i);
    }
    int ml = l, mr = r;
    while (l < r)
    {
      if (l & 1)
        all_apply(l++, f);
      if (r & 1)
        all_apply(--r, f);
      l >>= 1, r >>= 1;
    }
    l = ml, r = mr;
    repi(i, 1, lg + 1)
    {
      if (((l >> i) << i) != l)
        update(l >> i);
      if (((r >> i) << i) != r)
        update((r - 1) >> i);
    }
  }
  template <class L, class R>
  void apply_relaxed(L l, R r, const F &f)
  {
    auto [a, b] = relaxed_range(l, r, n);
    if (a < b) apply(a, b, f);
  }

  S prod(int l, int r)
  {
    assert(0 <= l && l <= r && r <= n);
    if (l == r)
      return AM::e();
    l += siz, r += siz;
    repi(i, lg, 0, -1)
    {
      if (((l >> i) << i) != l)
        push(l >> i);
      if (((r >> i) << i) != r)
        push((r - 1) >> i);
    }
    S sml = AM::e(), smr = AM::e();
    while (l < r)
    {
      if (l & 1)
        sml = AM::op(sml, dat[l++]);
      if (r & 1)
        smr = AM::op(dat[--r], smr);
      l >>= 1, r >>= 1;
    }
    return AM::op(sml, smr);
  }
  template <class L, class R>
  S prod_relaxed(L l, R r)
  {
    auto [a, b] = relaxed_range(l, r, n);
    return a == b ? AM::e() : prod(a, b);
  }

  S all_prod() const { return dat[1]; }

  // i = l, ..., r-1 について x ← apply(x, get(i))
  // 行列ベクトル積など
  template <class X, class G>
  X prod_apply(int l, int r, X x, G &&apply)
  {
    assert(0 <= l && l <= r && r <= n);
    if (l == r) return x;
    int left = l + siz, right = r + siz;
    repi(i, lg, 0, -1)
    {
      if (((left >> i) << i) != left) push(left >> i);
      if (((right >> i) << i) != right) push((right - 1) >> i);
    }
    for (auto i : SegmentTreeRange(n).range_to_nodes_from_left(l, r))
      x = apply(x, as_const(dat[i]));
    return x;
  }
  template <class X, class L, class R, class G>
  X prod_apply_relaxed(L l, R r, X x, G &&apply)
  {
    auto [a, b] = relaxed_range(l, r, n);
    if (a == b) return x;
    return prod_apply<X>(a, b, std::forward<X>(x), apply);
  }

  local(vc<S> content() const
  {
    auto copy = *this;
    return copy.content();
  })

  vc<S> content()
  {
    vc<S> res(n);
    repi(i, n) res[i] = get(i);
    return res;
  }

  // g(prod(l, r)) が true となる最大の r を返す
  template <class G>
  int max_right_ok(int l, const G &g)
  {
    assert(0 <= l && l <= n);
    assert(g(AM::e()));
    if (l == n)
      return n;
    l += siz;
    repi(i, lg, 0, -1) push(l >> i);
    S sm = AM::e();
    do
    {
      while (l % 2 == 0)
        l >>= 1;
      if (!g(AM::op(sm, dat[l])))
      {
        while (l < siz)
        {
          push(l);
          l *= 2;
          if (g(AM::op(sm, dat[l])))
          {
            sm = AM::op(sm, dat[l]);
            l++;
          }
        }
        return l - siz;
      }
      sm = AM::op(sm, dat[l]);
      l++;
    } while ((l & -l) != l);
    return n;
  }

  // g(prod(l, r)) が true となる最小の l を返す
  template <class G>
  int min_left_ok(int r, const G &g)
  {
    assert(0 <= r && r <= n);
    assert(g(AM::e()));
    if (r == 0)
      return 0;
    r += siz;
    repi(i, lg, 0, -1) push((r - 1) >> i);
    S sm = AM::e();
    do
    {
      r--;
      while (r > 1 && (r % 2))
        r >>= 1;
      if (!g(AM::op(dat[r], sm)))
      {
        while (r < siz)
        {
          push(r);
          r = 2 * r + 1;
          if (g(AM::op(dat[r], sm)))
          {
            sm = AM::op(dat[r], sm);
            r--;
          }
        }
        return r + 1 - siz;
      }
      sm = AM::op(dat[r], sm);
    } while ((r & -r) != r);
    return 0;
  }
};
