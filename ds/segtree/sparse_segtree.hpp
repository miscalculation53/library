#pragma once

#include "../../utils/relaxed_range.hpp"

#include "internal_sparse_point_fold.hpp"

/**
 * @brief 必要なところだけ作るセグメント木
 * @docs docs/ds/segtree/sparse_segtree.md
 */

template <class M>
struct SparseSegmentTree {
    using S = typename M::S;
private:
    ll n;
    std::optional<internal_sparse_point_fold::unit_avl<M>> fast;
    std::optional<internal_sparse_point_fold::general_initial_tree<M>> fallback;
public:
    SparseSegmentTree(ll n, const S& initial_value) : n(n) {
        assert(n >= 0);
        if (internal_sparse_point_fold::identity_value<M>::test(initial_value))
            fast.emplace();
        else
            fallback.emplace(n, initial_value);
    }
    void reserve(int count) {
        if (fast) fast->reserve(count);
        else fallback->reserve(count);
    }
    template <class F>
    void modify(ll p, const F& f) {
        if (fast) {
            assert(0 <= p && p < n);
            fast->modify(p, f);
        } else fallback->modify(p, f);
    }
    void set(ll p, const S& value) {
        modify(p, [&](S& current) { current = value; });
    }
    S get(ll p) const {
        if (fast) {
            assert(0 <= p && p < n);
            return fast->get(p);
        }
        return fallback->get(p);
    }
    S prod(ll l, ll r) const {
        if (fast) {
            assert(0 <= l && l <= r && r <= n);
            return fast->prod(l, r);
        }
        return fallback->prod(l, r);
    }
    template <class L, class R>
    S prod_relaxed(L l, R r) const
    {
      auto [a, b] = relaxed_range(l, r, n);
      return a == b ? M::e() : prod(a, b);
    }

    S all_prod() const { return fast ? fast->all_prod() : fallback->all_prod(); }
    // i = l, ..., r-1 について x ← apply(x, get(i))
    template <class X, class F>
    X prod_apply(ll l, ll r, X x, F&& apply) const {
        assert(0 <= l && l <= r && r <= n);
        if (fast) return fast->template prod_apply<X>(l, r, std::forward<X>(x), apply);
        return fallback->template prod_apply<X>(l, r, std::forward<X>(x), apply);
    }
    template <class X, class L, class R, class G>
    X prod_apply_relaxed(L l, R r, X x, G &&apply) const
    {
      auto [a, b] = relaxed_range(l, r, n);
      if (a == b) return x;
      return prod_apply<X>(a, b, std::forward<X>(x), apply);
    }

    template <class G>
    ll max_right_ok(ll l, const G& g) const {
        if (fast) {
            assert(0 <= l && l <= n);
            assert(g(M::e()));
            return fast->max_right_ok(l, n, g);
        }
        return fallback->max_right_ok(l, g);
    }
    template <class G>
    ll min_left_ok(ll r, const G& g) const {
        if (fast) {
            assert(0 <= r && r <= n);
            assert(g(M::e()));
            return fast->min_left_ok(r, g);
        }
        return fallback->min_left_ok(r, g);
    }
    std::map<ll, S> content() const { return fast ? fast->content() : fallback->content(); }
};
