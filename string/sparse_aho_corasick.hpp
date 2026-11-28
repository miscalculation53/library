#pragma once

#include "sparse_trie.hpp"
#include "../algebra/bit.hpp"
#include "../ds/coordinate_compression.hpp"
#include "../ds/my_queue.hpp"
#include "../tree/rooted_tree.hpp"
#include "../ds/segtree/persistent_segtree.hpp"

/**
 * @brief 大きい文字集合の文字列・数列を扱う Aho Corasick
 * @docs docs/string/sparse_aho_corasick.md
 */

// C は文字・数列の要素を保持する整数型。
template <class C = ll>
struct SparseAhoCorasick
{
private:
  using Table = PersistentSegmentTree<MonoidOr<int>>;
  CoordinateCompression<C> alphabet;
  vc<Table> nxt;
  vc<int> fail, root_nxt;

  void build()
  {
    int n = trie.template num_of_vertices<int>();
    {
      set<C> characters;
      for (int v = 1; v < n; ++v) characters.insert(trie.nodes[v].value);
      alphabet.vals.assign(characters.begin(), characters.end());
    }
    int sigma = alphabet.template size<int>();
    root_nxt.assign(sigma, 0);
    int updates = n - 1;
    for (auto [c, v] : trie.children(0))
    {
      root_nxt[*alphabet.template get_id<int>(c)] = v;
      --updates;
    }
    Table initial(sigma);
    int height = 0;
    for (int len = sigma; len > 1; len = (len + 1) / 2) ++height;
    initial.reserve(size_t(updates) * (height + 1));
    nxt.assign(n, initial);
    fail.assign(n, -1);
    MyQueue<int> que;
    que.reserve(n);
    que.push(0);
    while (!que.empty())
    {
      int p = que.front();
      que.pop();
      if (p != 0) nxt[p] = nxt[fail[p]];
      for (auto [c, v] : trie.children(p))
      {
        if (p == 0) fail[v] = 0;
        else
        {
          int code = *alphabet.template get_id<int>(c);
          nxt[p].set(code, v);
          int next = nxt[fail[p]].get(code);
          fail[v] = next == 0 ? root_nxt[code] : next;
        }
        que.push(v);
      }
    }
  }

public:
  SparseTrie<C> trie;
  CPP_DUMP_DEFINE_DATA(trie, alphabet, fail, root_nxt, nxt);

  SparseAhoCorasick() { build(); }

  // 文字列・数列の集合から構築する。各要素は C に収まること。
  template <class Collection, class = decltype(begin(declval<const Collection &>()))>
  SparseAhoCorasick(const Collection &strs)
  {
    for (const auto &s : strs) trie.template ensure_node<int>(s);
    build();
  }

  template <class Sequence = vc<C>>
  SparseAhoCorasick(initializer_list<Sequence> strs)
  {
    for (const auto &s : strs) trie.template ensure_node<int>(s);
    build();
  }

  // 既存の trie から構築する。頂点番号を引き継ぐ。
  explicit SparseAhoCorasick(SparseTrie<C> source) : trie(std::move(source)) { build(); }

  // 頂点 v の最長の真の接尾辞を表す頂点を返す。根では nullopt。
  template <class I = ll>
  optional<I> failure(int v) const
  {
    assert(0 <= v && v < int(fail.size()));
    if (fail[v] == -1) return nullopt;
    return I(fail[v]);
  }

  // 根を 0 とし、各頂点の親を failure link の行き先とする木を返す。
  RootedTree failure_tree() const { return RootedTree(int(fail.size()), fail); }

  // 頂点 v で文字・要素 c を読んだ後の頂点を返す。未登録の要素では根へ移る。
  template <class I = ll, class D>
  I next(int v, D c) const
  {
    assert(0 <= v && v < int(fail.size()));
    auto value = internal_trie::convert<C>(c);
    if (!value) return I(0);
    auto code = alphabet.template get_id<int>(*value);
    if (!code) return I(0);
    int next = nxt[v].get(*code);
    return I(next == 0 ? root_nxt[*code] : next);
  }
};
