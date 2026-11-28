#pragma once

#include "../graph/internal_leaf_pruning.hpp"

/**
 * @brief 木と Prüfer 符号の相互変換
 * @docs docs/tree/prufer_code.md
 */

// 頂点 [0, n) の無向木を、最小番号の葉から削除する Prüfer 符号に変換する。
// n >= 1。es は端点の組の列、I は出力する頂点番号の整数型。
template <class I = ll, class P = pair<ll, ll>>
vc<I> prufer_encode(int n, const vc<P> &es)
{
  static_assert(is_integral_ext<I>);
  assert(n >= 1 && int(es.size()) == n - 1);
  vc<int> degree(n), adjacent(n);
  internal::build_leaf_pruning(es, degree, adjacent);
  if (n <= 2) return {};

  vc<I> code;
  code.reserve(n - 2);
  int scan = 0;
  while (scan < n && degree[scan] != 1) ++scan;
  int leaf = scan;
  for (int i = 0; i < n - 2; ++i)
  {
    assert(leaf < n && degree[leaf] == 1 && "The edges must form a tree");
    const int v = internal::remove_leaf<true>(leaf, degree, adjacent);
    code.push_back(v);
    if (degree[v] == 1 && v < scan) leaf = v;
    else
    {
      do { ++scan; } while (scan < n && degree[scan] != 1);
      leaf = scan;
    }
  }
  return code;
}

// 頂点 [0, n) の Prüfer 符号から無向辺の列を返す。I は出力する頂点番号の整数型。
// n >= 1、code の長さは max(0, n - 2)、各要素は [0, n)。
template <class I = ll, class J = ll>
vc<pair<I, I>> prufer_decode(int n, const vc<J> &code)
{
  static_assert(is_integral_ext<I> && is_integral_ext<J>);
  assert(n >= 1 && int(code.size()) == max(0, n - 2));
  if (n == 1) return {};

  vc<int> degree(n, 1);
  for (const auto &v : code)
  {
    assert(u128(v) < unsigned(n));
    ++degree[int(v)];
  }
  int scan = 0;
  while (degree[scan] != 1) ++scan;
  int leaf = scan;
  vc<pair<I, I>> es;
  es.reserve(n - 1);
  for (const auto &value : code)
  {
    const int v = value;
    es.emplace_back(leaf, v);
    degree[leaf] = 0;
    if (--degree[v] == 1 && v < scan) leaf = v;
    else
    {
      do { ++scan; } while (scan < n && degree[scan] != 1);
      leaf = scan;
    }
  }
  es.emplace_back(leaf, n - 1);
  return es;
}
