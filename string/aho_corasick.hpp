#pragma once

#include "../template/template_all_but_modint.hpp"
#include "trie.hpp"
#include "../ds/my_queue.hpp"
#include "../tree/rooted_tree.hpp"

/**
 * @brief Aho Corasick
 * @docs docs/string/aho_corasick.md
 */

template <int CHAR_NUM, auto FIRST = 0>
struct AhoCorasick
{
private:
  struct TransitionRow : array<int, CHAR_NUM>
  {
    TransitionRow() {}
  };
  vc<TransitionRow> nxt;
  vc<int> fail;

  void build()
  {
    int n = trie.template num_of_vertices<int>();
    fail.assign(n, -1);
    nxt.resize(n);
    MyQueue<int> que;
    que.reserve(n);
    repi(c, CHAR_NUM)
    {
      int v = trie.chi[0][c];
      nxt[0][c] = v == -1 ? 0 : v;
      if (v != -1)
      {
        fail[v] = 0;
        que.push(v);
      }
    }
    while (!que.empty())
    {
      int p = que.front();
      que.pop();
      const auto &fallback = nxt[fail[p]];
      repi(c, CHAR_NUM)
      {
        int v = trie.chi[p][c];
        if (v != -1)
        {
          nxt[p][c] = v;
          fail[v] = fallback[c];
          que.push(v);
        }
        else nxt[p][c] = fallback[c];
      }
    }
  }

public:
  Trie<CHAR_NUM, FIRST> trie;
  CPP_DUMP_DEFINE_DATA(trie, fail, nxt);

  AhoCorasick() { build(); }

  // 文字列・数列の集合から構築する。
  template <class Collection, class = decltype(begin(declval<const Collection &>()))>
  AhoCorasick(const Collection &strs)
  {
    for (const auto &s : strs) trie.template ensure_node<int>(s);
    build();
  }

  template <class Sequence = vc<ll>>
  AhoCorasick(initializer_list<Sequence> strs)
  {
    for (const auto &s : strs) trie.template ensure_node<int>(s);
    build();
  }

  // 既存の trie から構築する。頂点番号を引き継ぐ。
  explicit AhoCorasick(Trie<CHAR_NUM, FIRST> source) : trie(std::move(source)) { build(); }

  // v の failure link の行き先。根 0 に対しては nullopt。
  // これは v の最長 suffix
  template <class I = ll>
  optional<I> failure(int v) const
  {
    assert(0 <= v && v < int(fail.size()));
    if (fail[v] == -1) return nullopt;
    return I(fail[v]);
  }

  // 根を 0 とし、各頂点の親を failure link の行き先とする木を返す。
  RootedTree failure_tree() const { return RootedTree(int(fail.size()), fail); }

  // 文字 c を追加できない限り failure link を辿る → 初めて追加できたときにいる頂点
  template <class I = ll, class C>
  I next(int v, C c) const
  {
    assert(0 <= v && v < int(fail.size()));
    return nxt[v][Trie<CHAR_NUM, FIRST>::index(c)];
  }
};
