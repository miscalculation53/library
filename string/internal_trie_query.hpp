#pragma once

#include "internal_trie.hpp"
#include "../ds/bbst/ordered_map.hpp"
#include "../tree/rooted_tree.hpp"
#include "../utils/identity.hpp"

namespace internal_trie
{
template <class C>
struct ChildCompare
{
  bool operator()(C a, C b) const
  {
    return less(symbol_value(a), symbol_value(b));
  }
};

template <class Derived, class M, class Symbol, bool Sparse>
struct Dictionary
{
  using S = typename M::S;

private:
  using Index = OrderedMapTree<Symbol, M, ChildCompare<Symbol>>;
  struct Data
  {
    deque<S> values;
    vc<S> sums;
    mutable unique_ptr<vc<Index>> index;
    vc<int> modifying;
    explicit Data(int n) : values(n, M::e()), sums(n, M::e()) {}
    Data(const Data &other) : values(other.values), sums(other.sums) {}
    CPP_DUMP_DEFINE_DATA(values, sums, index, modifying);
  };
  unique_ptr<Data> data;

  const Derived &self() const { return static_cast<const Derived &>(*this); }
  Derived &self() { return static_cast<Derived &>(*this); }
  int vertices() const { return self().template num_of_vertices<int>(); }
  void check_vertex(int v) const { assert(0 <= v && v < vertices()); }
  void check_mutation(int v) const
  {
    assert(!data || find(data->modifying.begin(), data->modifying.end(), v) == data->modifying.end());
  }
  void check_idle() const { assert(!data || data->modifying.empty()); }
  Data &value_data()
  {
    if (!data) data = make_unique<Data>(vertices());
    return *data;
  }
  Index &ordered_children(int v) const
  {
    assert(data);
    if (!data->index)
    {
      auto index = make_unique<vc<Index>>(vertices());
      for (int u = 1; u < vertices(); ++u)
        (*index)[self().parent_id(u)].insert(self().incoming(u), data->sums[u]);
      data->index = std::move(index);
    }
    return (*data->index)[v];
  }
  pair<int, int> child_span(int v) const { return {0, ordered_children(v).size()}; }
  template <class C>
  int child_rank(int v, C c, bool inclusive) const
  {
    auto [l, r] = child_span(v);
    using V = decltype(symbol_value(Symbol{}));
    const auto value = symbol_value(c);
    if (less(value, numeric_limits<V>::lowest())) return l;
    if (less(numeric_limits<V>::max(), value)) return r;
    Symbol key = *convert<Symbol>(c);
    auto &index = ordered_children(v);
    return inclusive ? index.upper_order_of_key(key) : index.order_of_key(key);
  }
  template <class C>
  pair<int, int> child_range(int v, int side, C c) const
  {
    auto [l, r] = child_span(v);
    if (side < 0) r = child_rank(v, c, false);
    if (side > 0) l = child_rank(v, c, true);
    return {l, r};
  }
  template <class C>
  S children_sum(int v, int side, C c) const
  {
    if (!data) return M::e();
    if constexpr (Sparse)
    {
      auto [l, r] = child_range(v, side, c);
      return ordered_children(v).prod_by_order(l, r);
    }
    else
    {
      S result = M::e();
      self().query_each_child(v, true, [&](auto label, int u)
      {
        if (side == 0 || (side < 0 ? less(symbol_value(label), symbol_value(c))
                                  : less(symbol_value(c), symbol_value(label))))
          result = M::op(result, data->sums[u]);
        return true;
      });
      return result;
    }
  }
  void refresh_edge(int v)
  {
    if constexpr (Sparse)
      if (v != 0 && data->index)
      {
        auto &index = (*data->index)[self().parent_id(v)];
        Symbol key = self().incoming(v);
        if (!index.insert(key, data->sums[v])) index.set(key, data->sums[v]);
      }
  }
  void repair(int v)
  {
    if constexpr (Sparse) ordered_children(v);
    while (v != -1)
    {
      data->sums[v] = M::op(data->values[v], children_sum(v, 0, Symbol{}));
      refresh_edge(v);
      v = self().parent_id(v);
    }
  }
  template <class F>
  static auto projected(const S &value, const F &cnt)
  {
    using Count = decay_t<decltype(cnt(value))>;
    static_assert(is_integral_ext<Count>);
    return Count(cnt(value));
  }
  template <class Sequence>
  S lexical_sum(const Sequence &input, bool smaller, bool inclusive) const
  {
    if (!data) return M::e();
    auto &&s = sequence(input);
    int v = 0;
    S result = M::e();
    for (auto c : s)
    {
      if (smaller) result = M::op(result, data->values[v]);
      result = M::op(result, children_sum(v, smaller ? -1 : 1, c));
      int next = self().query_child_id(v, c);
      if (next == -1) return result;
      v = next;
    }
    if (smaller)
    {
      if (inclusive) result = M::op(result, data->values[v]);
    }
    else result = M::op(result, inclusive ? data->sums[v] : children_sum(v, 0, Symbol{}));
    return result;
  }
  template <class C, class F>
  int scan_children(int v, int side, C c, bool right, const F &f, S &aggregate) const
  {
    if constexpr (Sparse)
    {
      auto [l, r] = child_range(v, side, c);
      auto &index = ordered_children(v);
      S next = M::op(aggregate, index.prod_by_order(l, r));
      if (f(next))
      {
        aggregate = std::move(next);
        return -1;
      }
      if (right)
      {
        int p = index.max_right_ok(l, [&](const S &part) { return f(M::op(aggregate, part)); });
        assert(p < r);
        aggregate = M::op(aggregate, index.prod_by_order(l, p));
        return self().query_child_id(v, index.get_by_order(p).first);
      }
      int p = index.min_left_ok(r, [&](const S &part) { return f(M::op(aggregate, part)); });
      assert(l < p);
      aggregate = M::op(aggregate, index.prod_by_order(p, r));
      return self().query_child_id(v, index.get_by_order(p - 1).first);
    }
    else
    {
      int result = -1;
      self().query_each_child(v, right, [&](auto label, int u)
      {
        if (side != 0 && !(side < 0 ? less(symbol_value(label), symbol_value(c))
                                   : less(symbol_value(c), symbol_value(label)))) return true;
        S next = M::op(aggregate, data->sums[u]);
        if (!f(next))
        {
          result = u;
          return false;
        }
        aggregate = std::move(next);
        return true;
      });
      return result;
    }
  }
  template <class F>
  int descend_failure(int v, bool right, const F &f, S &aggregate) const
  {
    while (true)
    {
      if (right)
      {
        S next = M::op(aggregate, data->values[v]);
        if (!f(next)) return v;
        aggregate = std::move(next);
      }
      int u = scan_children(v, 0, Symbol{}, right, f, aggregate);
      if (u != -1)
      {
        v = u;
        continue;
      }
      assert(!right);
      return v;
    }
  }
  template <class Sequence, class F>
  pair<int, S> boundary(const Sequence &input, bool right, const F &f) const
  {
    S aggregate = M::e();
    assert(f(aggregate));
    if (!data) return {-1, std::move(aggregate)};
    auto &&s = sequence(input);
    using C = decay_t<decltype(symbol_value(*begin(s)))>;
    vc<pair<int, C>> path;
    path.reserve(size(s));
    int v = 0;
    for (auto c : s)
    {
      path.emplace_back(v, symbol_value(c));
      v = self().query_child_id(v, c);
      if (v == -1) break;
    }
    if (v != -1)
    {
      S next = M::op(aggregate, right ? data->sums[v] : data->values[v]);
      if (!f(next))
        return {right ? descend_failure(v, true, f, aggregate) : v, std::move(aggregate)};
      aggregate = std::move(next);
    }
    while (!path.empty())
    {
      auto [p, c] = path.back();
      path.pop_back();
      int u = scan_children(p, right ? 1 : -1, c, right, f, aggregate);
      if (u != -1) return {descend_failure(u, right, f, aggregate), std::move(aggregate)};
      if (!right)
      {
        S next = M::op(aggregate, data->values[p]);
        if (!f(next)) return {p, std::move(aggregate)};
        aggregate = std::move(next);
      }
    }
    return {-1, std::move(aggregate)};
  }

protected:
  void append_dictionary_node()
  {
    if (data)
    {
      data->values.push_back(M::e());
      data->sums.push_back(M::e());
      if (data->index) data->index->emplace_back();
    }
  }
  void reserve_dictionary(int n) { if (data) data->sums.reserve(n); }
  void clear_dictionary() { check_idle(); data.reset(); }
  const auto &dictionary_data() const { return data; }

public:
  CPP_DUMP_DEFINE_DATA(data);
  Dictionary() = default;
  Dictionary(const Dictionary &other)
  {
    other.check_idle();
    if (other.data) data = make_unique<Data>(*other.data);
  }
  Dictionary &operator=(const Dictionary &other)
  {
    check_idle();
    other.check_idle();
    if (this != &other) data = other.data ? make_unique<Data>(*other.data) : nullptr;
    return *this;
  }
  Dictionary(Dictionary &&other) noexcept
  {
    other.check_idle();
    data = std::move(other.data);
  }
  Dictionary &operator=(Dictionary &&other) noexcept
  {
    check_idle();
    other.check_idle();
    if (this != &other) data = std::move(other.data);
    return *this;
  }

  // s の経路が存在すれば終点を返す。空列では始点 v を返す。
  template <class I = ll, class Sequence>
  optional<I> get_node(const Sequence &input, int v = 0) const
  {
    check_vertex(v);
    for (auto c : sequence(input))
    {
      v = self().query_child_id(v, c);
      if (v == -1) return nullopt;
    }
    return I(v);
  }

  // 頂点番号を保ち、trie の親を使った根 0 の木を返す。
  RootedTree to_rooted_tree() const
  {
    vc<int> parents(vertices());
    for (int v = 0; v < vertices(); ++v) parents[v] = self().parent_id(v);
    return RootedTree(vertices(), parents);
  }

  // 頂点 v の文字列そのものに対応する値を返す。
  S get_at(int v) const { check_vertex(v); return data ? data->values[v] : M::e(); }
  // 頂点 v の部分木に対応する値の和を返す。
  S subtree_sum(int v) const { check_vertex(v); return data ? data->sums[v] : M::e(); }
  // すべての文字列に対応する値の和を返す。
  S all_sum() const { return subtree_sum(0); }
  // s の値を返す。未更新なら M::e() を返す。
  template <class Sequence>
  S get(const Sequence &s) const
  {
    auto v = get_node<int>(s);
    return v ? get_at(*v) : M::e();
  }
  // s を接頭辞に持つ文字列の値の和を返す。
  template <class Sequence>
  S prefix_sum(const Sequence &s) const
  {
    auto v = get_node<int>(s);
    return v ? subtree_sum(*v) : M::e();
  }
  // 頂点 v の値を x に置き換える。
  void set_at(int v, const S &x)
  {
    check_vertex(v);
    check_mutation(v);
    S value = x;
    value_data().values[v] = std::move(value);
    repair(v);
  }
  // 頂点 v の値を M::op(現在値, x) に置き換える。
  void add_at(int v, const S &x)
  {
    check_vertex(v);
    check_mutation(v);
    S value = x;
    auto &d = value_data();
    d.values[v] = M::op(d.values[v], value);
    for (int u = v; u != -1; u = self().parent_id(u))
    {
      d.sums[u] = M::op(d.sums[u], value);
      refresh_edge(u);
    }
  }
  // 頂点 v の値への参照を f に渡し、終了後に集約値を更新する。
  template <class F>
  void modify_at(int v, const F &f)
  {
    check_vertex(v);
    check_mutation(v);
    auto &d = value_data();
    d.modifying.push_back(v);
    f(d.values[v]);
    d.modifying.pop_back();
    repair(v);
  }
  // s の値を x に置き換える。必要な経路を作る。
  template <class Sequence>
  void set(const Sequence &s, const S &x) { set_at(self().template ensure_node<int>(s), x); }
  // s の値に x を加える。必要な経路を作る。
  template <class Sequence>
  void add(const Sequence &s, const S &x) { add_at(self().template ensure_node<int>(s), x); }
  // s の値への参照を f に渡し、終了後に集約値を更新する。
  template <class Sequence, class F>
  void modify(const Sequence &s, const F &f) { modify_at(self().template ensure_node<int>(s), f); }

  // cnt が正である登録文字列の完全一致を判定する。
  template <class Sequence, class F = Identity>
  bool contains(const Sequence &s, const F &cnt = F()) const { return projected(get(s), cnt) > 0; }
  // s そのものの登録個数を返す。
  template <class Sequence, class F = Identity>
  auto count(const Sequence &s, const F &cnt = F()) const { return projected(get(s), cnt); }
  // s を接頭辞に持つ登録文字列の個数を返す。
  template <class Sequence, class F = Identity>
  auto prefix_count(const Sequence &s, const F &cnt = F()) const { return projected(prefix_sum(s), cnt); }

  // s の接頭辞である登録文字列のうち、最長のものの頂点を返す。
  template <class I = ll, class Sequence, class F = Identity>
  optional<I> longest_prefix(const Sequence &input, const F &cnt = F()) const
  {
    if (!data) return nullopt;
    int v = 0;
    optional<I> result;
    if (projected(data->values[0], cnt) > 0) result = I(0);
    for (auto c : sequence(input))
    {
      v = self().query_child_id(v, c);
      if (v == -1 || projected(data->sums[v], cnt) == 0) break;
      if (projected(data->values[v], cnt) > 0) result = I(v);
    }
    return result;
  }
  // 登録文字列との LCP 長の最大値を返す。登録が空なら nullopt。
  template <class I = ll, class Sequence, class F = Identity>
  optional<I> max_lcp(const Sequence &input, const F &cnt = F()) const
  {
    if (!data || projected(data->sums[0], cnt) == 0) return nullopt;
    int v = 0;
    I length = 0;
    for (auto c : sequence(input))
    {
      v = self().query_child_id(v, c);
      if (v == -1 || projected(data->sums[v], cnt) == 0) break;
      ++length;
    }
    return length;
  }
  // 各登録文字列との LCP 長を登録個数で重み付けした総和を返す。
  template <class Sequence, class F = Identity>
  auto sum_lcp(const Sequence &input, const F &cnt = F()) const
  {
    using Count = decay_t<decltype(cnt(M::e()))>;
    static_assert(is_integral_ext<Count>);
    Count result = 0;
    if (!data) return result;
    int v = 0;
    for (auto c : sequence(input))
    {
      v = self().query_child_id(v, c);
      if (v == -1) break;
      Count current = projected(data->sums[v], cnt);
      if (current == 0) break;
      result += current;
    }
    return result;
  }

  // 辞書順で s 未満の文字列の値の和を返す。
  template <class Sequence>
  S lt_sum(const Sequence &s) const { return lexical_sum(s, true, false); }
  // 辞書順で s 以下の文字列の値の和を返す。
  template <class Sequence>
  S leq_sum(const Sequence &s) const { return lexical_sum(s, true, true); }
  // 辞書順で s 以上の文字列の値の和を返す。
  template <class Sequence>
  S geq_sum(const Sequence &s) const { return lexical_sum(s, false, true); }
  // 辞書順で s より大きい文字列の値の和を返す。
  template <class Sequence>
  S gt_sum(const Sequence &s) const { return lexical_sum(s, false, false); }

  // cnt を個数として辞書順の 0-indexed k 番目の頂点を返す。
  template <class I = ll, class Count, class F = Identity>
  optional<I> kth_by(Count k, const F &cnt = F()) const
  {
    static_assert(is_integral_ext<Count>);
    if (!data || less(k, 0) || !less(k, projected(data->sums[0], cnt))) return nullopt;
    S aggregate = M::e();
    return I(descend_failure(0, true, [&](const S &part) { return !less(k, projected(part, cnt)); }, aggregate));
  }
  // cnt が正である辞書順最小の文字列の頂点を返す。
  template <class I = ll, class F = Identity>
  optional<I> min_element_by(const F &cnt = F()) const { return kth_by<I>(0, cnt); }
  // cnt が正である辞書順最大の文字列の頂点を返す。
  template <class I = ll, class F = Identity>
  optional<I> max_element_by(const F &cnt = F()) const
  {
    auto n = projected(all_sum(), cnt);
    return n == 0 ? nullopt : kth_by<I>(n - 1, cnt);
  }
  // cnt が正かつ s 未満である辞書順最大の文字列の頂点を返す。
  template <class I = ll, class Sequence, class F = Identity>
  optional<I> lt_max_by(const Sequence &s, const F &cnt = F()) const
  {
    auto n = projected(lt_sum(s), cnt);
    return n == 0 ? nullopt : kth_by<I>(n - 1, cnt);
  }
  // cnt が正かつ s 以下である辞書順最大の文字列の頂点を返す。
  template <class I = ll, class Sequence, class F = Identity>
  optional<I> leq_max_by(const Sequence &s, const F &cnt = F()) const
  {
    auto n = projected(leq_sum(s), cnt);
    return n == 0 ? nullopt : kth_by<I>(n - 1, cnt);
  }
  // cnt が正かつ s 以上である辞書順最小の文字列の頂点を返す。
  template <class I = ll, class Sequence, class F = Identity>
  optional<I> geq_min_by(const Sequence &s, const F &cnt = F()) const
  {
    return kth_by<I>(projected(lt_sum(s), cnt), cnt);
  }
  // cnt が正かつ s より大きい辞書順最小の文字列の頂点を返す。
  template <class I = ll, class Sequence, class F = Identity>
  optional<I> gt_min_by(const Sequence &s, const F &cnt = F()) const
  {
    return kth_by<I>(projected(leq_sum(s), cnt), cnt);
  }
  // s 以上のキーを昇順に累積し、f を初めて満たさなくなる頂点を返す。
  template <class I = ll, class Sequence, class F>
  optional<I> max_right_ng(const Sequence &s, const F &f) const
  {
    int v = boundary(s, true, f).first;
    return v == -1 ? nullopt : optional<I>(I(v));
  }
  // s 以下のキーを降順に累積し、f を初めて満たさなくなる頂点を返す。
  template <class I = ll, class Sequence, class F>
  optional<I> min_left_ng(const Sequence &s, const F &f) const
  {
    int v = boundary(s, false, f).first;
    return v == -1 ? nullopt : optional<I>(I(v));
  }
  // s 以上で f を満たす間に累積した、cnt が正の最後の頂点を返す。
  template <class I = ll, class Sequence, class F, class Count = Identity>
  optional<I> max_right_ok_by(const Sequence &s, const F &f, const Count &cnt = Count()) const
  {
    auto result = boundary(s, true, f);
    auto passed = projected(result.second, cnt);
    if (passed == 0) return nullopt;
    return kth_by<I>(projected(lt_sum(s), cnt) + passed - 1, cnt);
  }
  // s 以下で f を満たす間に累積した、cnt が正の最後の頂点を返す。
  template <class I = ll, class Sequence, class F, class Count = Identity>
  optional<I> min_left_ok_by(const Sequence &s, const F &f, const Count &cnt = Count()) const
  {
    auto result = boundary(s, false, f);
    auto passed = projected(result.second, cnt);
    if (passed == 0) return nullopt;
    return kth_by<I>(projected(leq_sum(s), cnt) - passed, cnt);
  }

  template <class I = ll, class C = Symbol>
  optional<I> get_node(initializer_list<C> s, int v = 0) const
  { return get_node<I, initializer_list<C>>(s, v); }

  template <class C = Symbol>
  S get(initializer_list<C> s) const { return get<initializer_list<C>>(s); }

  template <class C = Symbol>
  S prefix_sum(initializer_list<C> s) const { return prefix_sum<initializer_list<C>>(s); }

  template <class C = Symbol>
  S lt_sum(initializer_list<C> s) const { return lt_sum<initializer_list<C>>(s); }

  template <class C = Symbol>
  S leq_sum(initializer_list<C> s) const { return leq_sum<initializer_list<C>>(s); }

  template <class C = Symbol>
  S geq_sum(initializer_list<C> s) const { return geq_sum<initializer_list<C>>(s); }

  template <class C = Symbol>
  S gt_sum(initializer_list<C> s) const { return gt_sum<initializer_list<C>>(s); }

  template <class C = Symbol>
  void set(initializer_list<C> s, const S &x) { set<initializer_list<C>>(s, x); }

  template <class C = Symbol>
  void add(initializer_list<C> s, const S &x) { add<initializer_list<C>>(s, x); }

  template <class C = Symbol, class F>
  void modify(initializer_list<C> s, const F &f) { modify<initializer_list<C>, F>(s, f); }

  template <class C = Symbol, class F = Identity>
  bool contains(initializer_list<C> s, const F &cnt = F()) const
  { return contains<initializer_list<C>, F>(s, cnt); }

  template <class C = Symbol, class F = Identity>
  auto count(initializer_list<C> s, const F &cnt = F()) const
  { return count<initializer_list<C>, F>(s, cnt); }

  template <class C = Symbol, class F = Identity>
  auto prefix_count(initializer_list<C> s, const F &cnt = F()) const
  { return prefix_count<initializer_list<C>, F>(s, cnt); }

  template <class C = Symbol, class F = Identity>
  auto sum_lcp(initializer_list<C> s, const F &cnt = F()) const
  { return sum_lcp<initializer_list<C>, F>(s, cnt); }

  template <class I = ll, class C = Symbol, class F = Identity>
  optional<I> longest_prefix(initializer_list<C> s, const F &cnt = F()) const
  { return longest_prefix<I, initializer_list<C>, F>(s, cnt); }

  template <class I = ll, class C = Symbol, class F = Identity>
  optional<I> max_lcp(initializer_list<C> s, const F &cnt = F()) const
  { return max_lcp<I, initializer_list<C>, F>(s, cnt); }

  template <class I = ll, class C = Symbol, class F = Identity>
  optional<I> lt_max_by(initializer_list<C> s, const F &cnt = F()) const
  { return lt_max_by<I, initializer_list<C>, F>(s, cnt); }

  template <class I = ll, class C = Symbol, class F = Identity>
  optional<I> leq_max_by(initializer_list<C> s, const F &cnt = F()) const
  { return leq_max_by<I, initializer_list<C>, F>(s, cnt); }

  template <class I = ll, class C = Symbol, class F = Identity>
  optional<I> geq_min_by(initializer_list<C> s, const F &cnt = F()) const
  { return geq_min_by<I, initializer_list<C>, F>(s, cnt); }

  template <class I = ll, class C = Symbol, class F = Identity>
  optional<I> gt_min_by(initializer_list<C> s, const F &cnt = F()) const
  { return gt_min_by<I, initializer_list<C>, F>(s, cnt); }

  template <class I = ll, class C = Symbol, class F>
  optional<I> max_right_ng(initializer_list<C> s, const F &f) const
  { return max_right_ng<I, initializer_list<C>, F>(s, f); }

  template <class I = ll, class C = Symbol, class F>
  optional<I> min_left_ng(initializer_list<C> s, const F &f) const
  { return min_left_ng<I, initializer_list<C>, F>(s, f); }

  template <class I = ll, class C = Symbol, class F, class Count = Identity>
  optional<I> max_right_ok_by(initializer_list<C> s, const F &f, const Count &cnt = Count()) const
  { return max_right_ok_by<I, initializer_list<C>, F, Count>(s, f, cnt); }

  template <class I = ll, class C = Symbol, class F, class Count = Identity>
  optional<I> min_left_ok_by(initializer_list<C> s, const F &f, const Count &cnt = Count()) const
  { return min_left_ok_by<I, initializer_list<C>, F, Count>(s, f, cnt); }

};
}
