#pragma once

#include "internal_trie_query.hpp"
#include "../ds/hash_map.hpp"

/**
 * @brief 大きい文字集合の文字列・数列を扱う trie
 * @docs docs/string/sparse_trie.md
 */

// C は文字・数列の要素を保持する整数型。
// M は文字列ごとの値を集約する可換モノイド。
template <class C = ll, class M = MonoidAdd<ll>>
struct SparseTrie : internal_trie::Dictionary<SparseTrie<C, M>, M, C, true>
{
  static_assert(is_integral_ext<C>);

private:
  friend struct internal_trie::Operations;
  friend class internal_trie::ChildRange<SparseTrie, C>;
  template <class, class, class, bool> friend struct internal_trie::Dictionary;
  template <class> friend struct SparseAhoCorasick;
  struct Node
  {
    int parent, first_child, sibling;
    C value;
    CPP_DUMP_DEFINE_DATA(parent, first_child, sibling, value);
  };
  vc<Node> nodes = {{-1, -1, -1, C{}}};
  HashMap<pair<int, C>, int> edges;

  template <class D>
  int child_id(int v, D c) const
  {
    auto value = internal_trie::convert<C>(c);
    if (!value) return -1;
    auto found = edges.find_ptr({v, *value});
    return found ? found->get() : -1;
  }

  template <class D>
  int query_child_id(int v, D c) const { return child_id(v, c); }

  void reserve_append(int count)
  {
    int required = num_of_vertices<int>() + count;
    if (required <= int(nodes.capacity())) return;
    int capacity = nodes.capacity();
    while (capacity < required) capacity *= 2;
    nodes.reserve(capacity);
  }

  template <class D>
  int append_child(int v, D c)
  {
    auto value = internal_trie::convert<C>(c);
    assert(value);
    int next = num_of_vertices<int>();
    edges.insert({v, *value}, next);
    nodes.push_back({v, -1, nodes[v].first_child, *value});
    nodes[v].first_child = next;
    this->append_dictionary_node();
    return next;
  }

  int parent_id(int v) const { return nodes[v].parent; }
  C incoming(int v) const { return nodes[v].value; }
  int first_child_position(int v) const { return nodes[v].first_child; }
  int next_child_position(int, int pos) const { return nodes[pos].sibling; }
  auto child_entry(int, int pos) const { return pair{nodes[pos].value, pos}; }

public:
  CPP_DUMP_DEFINE_DATA(nodes, edges, this->dictionary_data());

  // len 頂点分の領域を確保する。
  void reserve(int len)
  {
    assert(len >= 0);
    nodes.reserve(len);
    edges.reserve(len > 0 ? len - 1 : 0);
    this->reserve_dictionary(len);
  }

  // すべての経路と登録値を消去し、根だけにする。
  void clear()
  {
    this->clear_dictionary();
    nodes.assign(1, Node{-1, -1, -1, C{}});
    edges.clear();
  }

  // 頂点数を返す。
  template <class I = ll>
  I num_of_vertices() const { return nodes.size(); }

  // 頂点 v の親を返す。根では nullopt。
  template <class I = ll>
  optional<I> parent(int v) const
  {
    assert(0 <= v && v < num_of_vertices());
    if (nodes[v].parent == -1) return nullopt;
    return I(nodes[v].parent);
  }

  // 頂点 v の文字・要素 c に対応する子を返す。存在しなければ nullopt。
  template <class I = ll, class D>
  optional<I> child(int v, D c) const
  {
    assert(0 <= v && v < num_of_vertices());
    int next = child_id(v, c);
    if (next == -1) return nullopt;
    return I(next);
  }

  using ChildRange = internal_trie::ChildRange<SparseTrie, C>;
  using ChildIterator = typename ChildRange::Iterator;

  // 頂点 v の子を (文字・要素, 子の頂点番号) の組でたどる range を返す。列挙順は未規定。
  ChildRange children(int v) const
  {
    assert(0 <= v && v < num_of_vertices());
    return {this, v};
  }

  // 頂点 v から s を挿入し、最初の v を含む頂点列を返す。各要素は C に収まること。
  template <class I = ll, class Sequence>
  vc<I> ensure_path(const Sequence &s, int v = 0)
  {
    vc<I> result;
    result.reserve(size(internal_trie::sequence(s)) + 1);
    internal_trie::Operations::insert(*this, s, v, [&](int u) { result.eb(u); });
    return result;
  }

  template <class I = ll, class D = C>
  vc<I> ensure_path(initializer_list<D> s, int v = 0) { return ensure_path<I, initializer_list<D>>(s, v); }

  // 頂点 v から s を挿入し、終点を返す。各要素は C に収まること。
  template <class I = ll, class Sequence>
  I ensure_node(const Sequence &s, int v = 0)
  {
    return internal_trie::Operations::insert(*this, s, v, [](int) {});
  }

  template <class I = ll, class D = C>
  I ensure_node(initializer_list<D> s, int v = 0) { return ensure_node<I, initializer_list<D>>(s, v); }

  // 頂点 v が表す数列を返す。各要素が D の範囲に収まること。
  template <class D = C>
  vc<D> to_vector(int v) const { return internal_trie::Operations::restore<vc<D>>(*this, v); }

  // 頂点 v が表す文字列を返す。各要素が文字型 D の範囲に収まること。
  template <class D = char>
  basic_string<D> to_string(int v) const
  {
    static_assert(internal_trie::is_character<D>);
    return internal_trie::Operations::restore<basic_string<D>>(*this, v);
  }
};
