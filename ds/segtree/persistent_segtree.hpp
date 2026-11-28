#pragma once

#include "../../template/template_all_but_modint.hpp"
#include "../../utils/relaxed_range.hpp"

/**
 * @brief コピーと分岐更新ができる永続セグメント木
 * @docs docs/ds/segtree/persistent_segtree.md
 */

template <class M>
struct PersistentSegmentTree
{
  using S = typename M::S;

private:
  struct Node
  {
    S prod;
    array<int, 2> child;
    CPP_DUMP_DEFINE_DATA(prod, child);
  };

  int n, root = -1;
  shared_ptr<vc<Node>> nodes = make_shared<vc<Node>>();

  S node_prod(int i) const { return i == -1 ? M::e() : (*nodes)[i].prod; }

  int make_node(S value, int left = -1, int right = -1)
  {
    int i = nodes->size();
    nodes->push_back({std::move(value), {left, right}});
    return i;
  }

  template <class T>
  int build(const vc<T> &a, int l, int r)
  {
    if (r - l == 1) return make_node(S(a[l]));
    int m = l + (r - l) / 2;
    int left = build(a, l, m), right = build(a, m, r);
    return make_node(M::op(node_prod(left), node_prod(right)), left, right);
  }

  template <class F>
  int modify_impl(int i, int p, const F &f, int l, int r)
  {
    if (r - l == 1)
    {
      S value = node_prod(i);
      f(value);
      return make_node(std::move(value));
    }
    auto child = i == -1 ? array<int, 2>{-1, -1} : (*nodes)[i].child;
    int m = l + (r - l) / 2;
    if (p < m) child[0] = modify_impl(child[0], p, f, l, m);
    else child[1] = modify_impl(child[1], p, f, m, r);
    return make_node(M::op(node_prod(child[0]), node_prod(child[1])), child[0], child[1]);
  }

public:
  explicit PersistentSegmentTree(int n = 0) : n(n) { assert(n >= 0); }

  template <class T>
  PersistentSegmentTree(const vc<T> &a) : PersistentSegmentTree(int(a.size()))
  {
    if (n > 0)
    {
      nodes->reserve(2 * a.size() - 1);
      root = build(a, 0, n);
    }
  }

  PersistentSegmentTree(initializer_list<S> a) : PersistentSegmentTree(vc<S>(a)) {}

  template <class Iter>
  PersistentSegmentTree(const Iter &bg, const Iter &ed) : PersistentSegmentTree(vc<S>(bg, ed)) {}

  int size() const { return n; }
  size_t node_count() const { return nodes->size(); }
  void reserve(size_t count) { nodes->reserve(count); }

  // p 番目の値のコピーに f をちょうど1回適用し、この版の値を置き換える。
  template <class F>
  void modify(int p, const F &f)
  {
    assert(0 <= p && p < n);
    root = modify_impl(root, p, f, 0, n);
  }

  void set(int p, const S &value)
  {
    modify(p, [&](S &current) { current = value; });
  }

  S get(int p) const
  {
    assert(0 <= p && p < n);
    int i = root, l = 0, r = n;
    while (i != -1 && r - l > 1)
    {
      int m = l + (r - l) / 2;
      if (p < m) i = (*nodes)[i].child[0], r = m;
      else i = (*nodes)[i].child[1], l = m;
    }
    return node_prod(i);
  }

  // 区間 [l, r) の積を左から順に x へ作用させる。
  template <class X, class F>
  X prod_apply(int l, int r, X x, F &&apply) const
  {
    assert(0 <= l && l <= r && r <= n);
    const auto &data = *nodes;
    auto dfs = [&](auto &&self, int i, int a, int b) -> void
    {
      if (i == -1 || b <= l || r <= a) return;
      if (l <= a && b <= r)
      {
        x = apply(x, data[i].prod);
        return;
      }
      int m = a + (b - a) / 2;
      self(self, data[i].child[0], a, m);
      self(self, data[i].child[1], m, b);
    };
    if (l < r) dfs(dfs, root, 0, n);
    return x;
  }

  template <class X, class L, class R, class F>
  X prod_apply_relaxed(L l, R r, X x, F &&apply) const
  {
    auto [a, b] = relaxed_range(l, r, n);
    return prod_apply<X>(a, b, std::forward<X>(x), apply);
  }

  S prod(int l, int r) const
  {
    return prod_apply<S>(l, r, M::e(), [](const S &x, const S &y) { return M::op(x, y); });
  }

  template <class L, class R>
  S prod_relaxed(L l, R r) const
  {
    auto [a, b] = relaxed_range(l, r, n);
    return prod(a, b);
  }

  S all_prod() const { return node_prod(root); }

  // g(prod(l, r)) が true となる最大の r を返す。
  template <class G>
  int max_right_ok(int l, const G &g) const
  {
    assert(0 <= l && l <= n);
    assert(g(M::e()));
    S sum = M::e();
    auto dfs = [&](auto &&self, int i, int a, int b) -> int
    {
      if (i == -1 || b <= l) return n;
      if (l <= a)
      {
        S next = M::op(sum, (*nodes)[i].prod);
        if (g(next))
        {
          sum = std::move(next);
          return n;
        }
        if (b - a == 1) return a;
      }
      int m = a + (b - a) / 2;
      int res = self(self, (*nodes)[i].child[0], a, m);
      return res == n ? self(self, (*nodes)[i].child[1], m, b) : res;
    };
    return dfs(dfs, root, 0, n);
  }

  // g(prod(l, r)) が true となる最小の l を返す。
  template <class G>
  int min_left_ok(int r, const G &g) const
  {
    assert(0 <= r && r <= n);
    assert(g(M::e()));
    S sum = M::e();
    auto dfs = [&](auto &&self, int i, int a, int b) -> int
    {
      if (i == -1 || r <= a) return 0;
      if (b <= r)
      {
        S next = M::op((*nodes)[i].prod, sum);
        if (g(next))
        {
          sum = std::move(next);
          return 0;
        }
        if (b - a == 1) return b;
      }
      int m = a + (b - a) / 2;
      int res = self(self, (*nodes)[i].child[1], m, b);
      return res == 0 ? self(self, (*nodes)[i].child[0], a, m) : res;
    };
    return dfs(dfs, root, 0, n);
  }

  vc<S> content() const
  {
    vc<S> res(n, M::e());
    auto dfs = [&](auto &&self, int i, int l, int r) -> void
    {
      if (i == -1) return;
      if (r - l == 1)
      {
        res[l] = (*nodes)[i].prod;
        return;
      }
      int m = l + (r - l) / 2;
      self(self, (*nodes)[i].child[0], l, m);
      self(self, (*nodes)[i].child[1], m, r);
    };
    dfs(dfs, root, 0, n);
    return res;
  }
};
