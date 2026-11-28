#pragma once

#include "internal_trie_query.hpp"

/**
 * @brief trie
 * @docs docs/string/trie.md
 */

// 文字・数列の要素は FIRST から始まる CHAR_NUM 種類の連続した整数値とする。
// M は文字列ごとの値を集約する可換モノイド。
template <int CHAR_NUM, auto FIRST = 0, class M = MonoidAdd<ll>>
struct Trie : internal_trie::Dictionary<Trie<CHAR_NUM, FIRST, M>, M, decltype(FIRST), false>
{
  static_assert(CHAR_NUM > 0 && is_integral_ext<decltype(FIRST)>);
  using SymbolValue = decltype(internal_trie::symbol_value(FIRST));
  static_assert(u128(CHAR_NUM - 1) <= u128(numeric_limits<SymbolValue>::max()) -
                                            u128(internal_trie::symbol_value(FIRST)));

private:
  friend struct internal_trie::Operations;
  friend class internal_trie::ChildRange<Trie, decltype(FIRST)>;
  template <class, class, class, bool> friend struct internal_trie::Dictionary;
  template <int, auto> friend struct AhoCorasick;
  vc<int> par;
  struct ChildRow : array<int, CHAR_NUM>
  {
    ChildRow() { this->fill(-1); }
  };
  vc<ChildRow> chi;

  template <class C>
  static optional<int> locate(C c)
  {
    const auto value = internal_trie::symbol_value(c);
    constexpr auto first = internal_trie::symbol_value(FIRST);
    if constexpr (sizeof(value) < sizeof(i128) && sizeof(first) < sizeof(i128))
    {
      u128 offset = u128(i128(value) - i128(first));
      if (offset >= u128(CHAR_NUM)) return nullopt;
      return int(offset);
    }
    else
    {
      if (internal_trie::less(value, first) || internal_trie::less(first + (CHAR_NUM - 1), value)) return nullopt;
      return int(u128(value) - u128(first));
    }
  }

  template <class C>
  static int index(C c)
  {
    assert(locate(c));
    return int(u128(internal_trie::symbol_value(c)) - u128(internal_trie::symbol_value(FIRST)));
  }

  static auto character(int c)
  {
    return *internal_trie::convert<decltype(FIRST)>(internal_trie::symbol_value(FIRST) + c);
  }

  template <class C>
  int child_id(int v, C c) const { return chi[v][index(c)]; }

  template <class C>
  int query_child_id(int v, C c) const
  {
    auto i = locate(c);
    return i ? chi[v][*i] : -1;
  }

  int next_child_position(int v, int pos) const
  {
    if constexpr (CHAR_NUM <= 2)
    {
      if (pos < 0 && chi[v][0] != -1) return 0;
      if constexpr (CHAR_NUM == 2)
        if (pos < 1 && chi[v][1] != -1) return 1;
      return -1;
    }
    else
    {
      do { ++pos; } while (pos < CHAR_NUM && chi[v][pos] == -1);
      return pos == CHAR_NUM ? -1 : pos;
    }
  }
  int first_child_position(int v) const { return next_child_position(v, -1); }
  auto child_entry(int v, int pos) const { return pair{character(pos), chi[v][pos]}; }

  template <class F>
  void query_each_child(int v, bool ascending, const F &f) const
  {
    for (int i = 0; i < CHAR_NUM; ++i)
    {
      int c = ascending ? i : CHAR_NUM - 1 - i;
      if (chi[v][c] != -1 && !f(character(c), chi[v][c])) break;
    }
  }

  void reserve_append(int count)
  {
    int required = num_of_vertices<int>() + count;
    if (required <= int(chi.capacity())) return;
    int capacity = chi.capacity();
    while (capacity < required) capacity *= 2;
    reserve(capacity);
  }

  template <class C>
  int append_child(int v, C c)
  {
    int next = num_of_vertices<int>();
    chi[v][index(c)] = next;
    par.eb(v);
    chi.eb();
    this->append_dictionary_node();
    return next;
  }

  int parent_id(int v) const { return par[v]; }
  auto incoming(int v) const
  {
    int p = par[v], c = 0;
    while (chi[p][c] != v) ++c;
    return character(c);
  }

public:
  CPP_DUMP_DEFINE_DATA(par, chi, this->dictionary_data());

  Trie()
  {
    par = {-1};
    chi.resize(1);
  }

  void reserve(int len)
  {
    assert(len >= 0);
    par.reserve(len), chi.reserve(len);
    this->reserve_dictionary(len);
  }

  // すべての経路と登録値を消去し、根だけにする。
  void clear()
  {
    this->clear_dictionary();
    par.assign(1, -1);
    chi.assign(1, ChildRow());
  }

  // 頂点数を返す
  template <class I = ll>
  I num_of_vertices() const { return par.size(); }

  // 頂点 v の親を返す。根では nullopt。
  template <class I = ll>
  optional<I> parent(int v) const
  {
    assert(0 <= v && v < num_of_vertices());
    if (par[v] == -1) return nullopt;
    return I(par[v]);
  }
  // 頂点 v の文字 c 方向への子を返す。存在しなければ nullopt。
  template <class I = ll, class C>
  optional<I> child(int v, C c) const
  {
    assert(0 <= v && v < num_of_vertices());
    int next = child_id(v, c);
    if (next == -1) return nullopt;
    return I(next);
  }

  using ChildRange = internal_trie::ChildRange<Trie, decltype(FIRST)>;
  using ChildIterator = typename ChildRange::Iterator;

  // 頂点 v の子を (文字・要素, 子の頂点番号) の組でたどる range を返す。要素の昇順。
  ChildRange children(int v) const
  {
    assert(0 <= v && v < num_of_vertices());
    return {this, v};
  }

  // 頂点 v (デフォルトでは根) から始めて s を挿入
  // 途中で訪れた頂点列を返す (長さ |s| + 1, 最初は v)
  // もともと s があるなら中身は変化しない (s に行くための関数として使える)
  template <class I = ll, class Sequence>
  vc<I> ensure_path(const Sequence &s, int v = 0)
  {
    vc<I> res;
    res.reserve(size(internal_trie::sequence(s)) + 1);
    internal_trie::Operations::insert(*this, s, v, [&](int u) { res.eb(u); });
    return res;
  }

  template <class I = ll, class C = ll>
  vc<I> ensure_path(initializer_list<C> s, int v = 0) { return ensure_path<I, initializer_list<C>>(s, v); }

  // 挿入後の終点だけを返す。
  template <class I = ll, class Sequence>
  I ensure_node(const Sequence &s, int v = 0)
  {
    return internal_trie::Operations::insert(*this, s, v, [](int) {});
  }

  template <class I = ll, class C = ll>
  I ensure_node(initializer_list<C> s, int v = 0) { return ensure_node<I, initializer_list<C>>(s, v); }

  // 頂点 v が表す文字列 (vector) を返す
  template <class C = ll>
  vc<C> to_vector(int v) const { return internal_trie::Operations::restore<vc<C>>(*this, v); }

  // 頂点 v が表す文字列を返す。各要素が文字型 C の範囲に収まること。
  template <class C = char>
  basic_string<C> to_string(int v) const
  {
    static_assert(internal_trie::is_character<C>);
    return internal_trie::Operations::restore<basic_string<C>>(*this, v);
  }
};
