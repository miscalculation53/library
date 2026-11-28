#pragma once

#include "../template/template_all_but_modint.hpp"
#include "internal_dump_content.hpp"

/**
 * @brief 値つき区間の管理（区間代入・削除）
 * @docs docs/ds/interval_map.md
 */

template <class T, class I = ll>
struct IntervalMap
{
  struct Segment
  {
    I l, r;
    T x;
  };

private:
  struct Compare
  {
    using is_transparent = void;
    bool operator()(const Segment &a, const Segment &b) const { return a.l < b.l; }
    bool operator()(const Segment &a, const I b) const { return a.l < b; }
    bool operator()(const I a, const Segment &b) const { return a < b.l; }
  };
  std::set<Segment, Compare> segs;
  T dflt;

  template <class Add, class Del>
  void replace(I l, I r, const T *x, Add &add, Del &del)
  {
    assert(!(r < l));
    if (!(l < r)) return;

    if (x)
    {
      auto it = segs.lower_bound(l);
      if (it != segs.begin())
      {
        --it;
        if (!(it->r < l) && it->x == *x) l = it->l;
      }
      it = segs.upper_bound(r);
      if (it != segs.begin())
      {
        --it;
        if (r < it->r && it->x == *x) r = it->r;
      }
    }

    auto it = geq_min_it(l).value_or(segs.end());
    while (it != segs.end() && it->l < r)
    {
      const Segment a = *it;
      del(a.l, a.r, a.x);
      it = segs.erase(it);
      if (a.l < l)
      {
        segs.insert(it, Segment{a.l, l, a.x});
        add(a.l, l, a.x);
      }
      if (r < a.r)
      {
        it = segs.insert(it, Segment{r, a.r, a.x});
        add(r, a.r, a.x);
        break;
      }
    }
    if (x)
    {
      segs.insert(it, Segment{l, r, *x});
      add(l, r, *x);
    }
  }

  template <class Add, class Del, class Change>
  void replace_with_change(I l, I r, const T *x, Add &add, Del &del, Change &change)
  {
    I cursor = l;
    const T &missing = dflt, &now = x ? *x : missing;
    const bool default_changes = !(missing == now);
    auto del_with_change = [&](const I &L, const I &R, const T &old)
    {
      const I a = l < L ? L : l, b = r < R ? r : R;
      if (a < b)
      {
        if (cursor < a && default_changes) change(as_const(cursor), a, missing, now);
        if (!(old == now)) change(a, b, old, now);
        cursor = b;
      }
      del(L, R, old);
    };
    replace(l, r, x, add, del_with_change);
    if (cursor < r && default_changes) change(as_const(cursor), as_const(r), missing, now);
  }

public:
  using iterator = typename std::set<Segment, Compare>::const_iterator;

  explicit IntervalMap(const T &dflt = T()) : dflt(dflt) {}
  IntervalMap(const vc<T> &a, const T &dflt = T()) : dflt(dflt)
  {
    const int n = a.size();
    for (int l = 0, r; l < n; l = r)
    {
      for (r = l + 1; r < n && a[l] == a[r]; ++r) {}
      segs.insert(segs.end(), Segment{I(l), I(r), a[l]});
    }
  }

  // l <= p < r を満たす区間 [l, r) のイテレータ。該当する区間がなければ nullopt。
  optional<iterator> get_it(const I p) const
  {
    auto it = segs.upper_bound(p);
    if (it == segs.begin()) return nullopt;
    --it;
    if (p < it->r) return it;
    return nullopt;
  }
  // l <= p を満たす区間 [l, r) のうち、l が最大の区間のイテレータ。該当する区間がなければ nullopt。
  optional<iterator> leq_max_it(const I p) const
  {
    auto it = segs.upper_bound(p);
    if (it == segs.begin()) return nullopt;
    return prev(it);
  }
  // p < r を満たす区間 [l, r) のうち、l が最小の区間のイテレータ。該当する区間がなければ nullopt。
  optional<iterator> geq_min_it(const I p) const
  {
    auto it = segs.upper_bound(p);
    if (it != segs.begin() && p < prev(it)->r) return prev(it);
    if (it != segs.end()) return it;
    return nullopt;
  }
  // r <= p を満たす区間 [l, r) のうち、l が最大の区間のイテレータ。該当する区間がなければ nullopt。
  optional<iterator> lt_max_it(const I p) const
  {
    auto it = leq_max_it(p);
    if (!it || !(p < (*it)->r)) return it;
    if (*it == segs.begin()) return nullopt;
    return prev(*it);
  }
  // p < l を満たす区間 [l, r) のうち、l が最小の区間のイテレータ。該当する区間がなければ nullopt。
  optional<iterator> gt_min_it(const I p) const
  {
    auto it = segs.upper_bound(p);
    if (it == segs.end()) return nullopt;
    return it;
  }
  T get(const I p) const
  {
    auto it = get_it(p);
    return it ? (*it)->x : dflt;
  }
  T operator[](const I p) const { return get(p); }

  // [l, r) を x にする
  // 区間 [L, R), 値 X が追加されるとき add(L, R, X) を呼ぶ
  // 区間 [L, R), 値 X が削除されるとき del(L, R, X) を呼ぶ
  template <class Add, class Del>
  void set(I l, I r, T x, Add &&add, Del &&del)
  {
    replace(l, r, &x, add, del);
  }
  template <class Add, class Del>
  void set_relaxed(I l, I r, T x, Add &&add, Del &&del)
  {
    if (l < r) replace(l, r, &x, add, del);
  }

  // [l, r) を x にし、値が変わる部分区間だけ change(L, R, old, now) に昇順で渡す。
  template <class Change>
  void set(I l, I r, T x, Change &&change)
  {
    auto ignore = [](const I &, const I &, const T &) {};
    replace_with_change(l, r, &x, ignore, ignore, change);
  }
  template <class Change>
  void set_relaxed(I l, I r, T x, Change &&change)
  {
    auto ignore = [](const I &, const I &, const T &) {};
    if (l < r) replace_with_change(l, r, &x, ignore, ignore, change);
  }

  // 区間の追加・削除通知と、値が変わる部分区間の通知を併用する。
  template <class Add, class Del, class Change>
  void set(I l, I r, T x, Add &&add, Del &&del, Change &&change)
  {
    replace_with_change(l, r, &x, add, del, change);
  }
  template <class Add, class Del, class Change>
  void set_relaxed(I l, I r, T x, Add &&add, Del &&del, Change &&change)
  {
    if (l < r) replace_with_change(l, r, &x, add, del, change);
  }

  // [l, r) を x にする
  // 区間 [L, R), 値 X が追加されるとき add(L, R, X) を呼ぶ
  // 区間 [L, R), 値 X が削除されるとき del(L, R, X) を呼ぶ
  void set(I l, I r, T x)
  {
    set(l, r, move(x), [](const I, const I, const T &) {},
           [](const I, const I, const T &) {});
  }
  void set_relaxed(I l, I r, T x)
  {
    auto ignore = [](const I, const I, const T &) {};
    if (l < r) replace(l, r, &x, ignore, ignore);
  }

  // [l, r) を未登録にする
  // 区間 [L, R), 値 X が追加されるとき add(L, R, X) を呼ぶ
  // 区間 [L, R), 値 X が削除されるとき del(L, R, X) を呼ぶ
  template <class Add, class Del>
  void erase(I l, I r, Add &&add, Del &&del)
  {
    replace(l, r, nullptr, add, del);
  }
  template <class Add, class Del>
  void erase_relaxed(I l, I r, Add &&add, Del &&del)
  {
    if (l < r) erase(l, r, add, del);
  }

  // [l, r) を未登録にし、値が変わる部分区間だけ change(L, R, old, now) に昇順で渡す。
  template <class Change>
  void erase(I l, I r, Change &&change)
  {
    auto ignore = [](const I &, const I &, const T &) {};
    replace_with_change(l, r, nullptr, ignore, ignore, change);
  }
  template <class Change>
  void erase_relaxed(I l, I r, Change &&change)
  {
    auto ignore = [](const I &, const I &, const T &) {};
    if (l < r) replace_with_change(l, r, nullptr, ignore, ignore, change);
  }

  // 区間の追加・削除通知と、値が変わる部分区間の通知を併用する。
  template <class Add, class Del, class Change>
  void erase(I l, I r, Add &&add, Del &&del, Change &&change)
  {
    replace_with_change(l, r, nullptr, add, del, change);
  }
  template <class Add, class Del, class Change>
  void erase_relaxed(I l, I r, Add &&add, Del &&del, Change &&change)
  {
    if (l < r) replace_with_change(l, r, nullptr, add, del, change);
  }

  // [l, r) を未登録にする
  // 区間 [L, R), 値 X が追加されるとき add(L, R, X) を呼ぶ
  // 区間 [L, R), 値 X が削除されるとき del(L, R, X) を呼ぶ
  void erase(I l, I r)
  {
    erase(l, r, [](const I, const I, const T &) {},
          [](const I, const I, const T &) {});
  }
  void erase_relaxed(I l, I r)
  {
    if (l < r) erase(l, r);
  }

  bool empty() const { return segs.empty(); }
  iterator begin() const { return segs.begin(); }
  iterator end() const { return segs.end(); }
  
  vc<tuple<I, I, T>> content() const
  {
    vc<tuple<I, I, T>> res;
    res.reserve(segs.size());
    for (const auto &[l, r, x] : segs) res.eb(l, r, x);
    return res;
  }
};

#ifdef LOCAL
namespace cpp_dump::_detail
{
  template <class T, class I>
  inline constexpr bool is_container<IntervalMap<T, I>> = false;

  template <class T, class I>
  inline string export_object_generic(
      const IntervalMap<T, I> &value, const string &indent,
      size_t last_line_length, size_t current_depth, bool fail_on_newline,
      const export_command &command)
  {
    return export_named_content<library_dump_detail::IntervalMapFields>(
        value, [&]() -> decltype(auto) { return (value); },
        indent, last_line_length, current_depth, fail_on_newline, command);
  }

}
#endif
