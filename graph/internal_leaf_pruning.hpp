#pragma once

#include "../utils/is_integral_ext.hpp"

//! XOR Linked Tree の考え方: https://codeforces.com/blog/entry/135239

namespace internal
{
// es から次数と隣接頂点番号の XOR を構築する。degree と adjacent は別々の、同じ長さのゼロ配列とする。
template <class P>
void build_leaf_pruning(const vc<P> &es, vc<int> &degree, vc<int> &adjacent)
{
  assert(degree.size() == adjacent.size());
  for (const auto &[u, v] : es)
  {
    static_assert(is_integral_ext<decay_t<decltype(u)>> && is_integral_ext<decay_t<decltype(v)>>);
    assert(u128(u) < degree.size() && u128(v) < degree.size());
    const int a = u, b = v;
    assert(a != b);
    ++degree[a], ++degree[b];
    adjacent[a] ^= b, adjacent[b] ^= a;
  }
}

// 葉 v を削除し、隣接頂点・親 p を返す。f(p) は p の次数を減らす前に呼ぶ。
// xor_edges = true では次数1、false では子が0個の非根頂点を指定する。
template <bool xor_edges, class Adjacent, class F>
int remove_leaf(int v, vc<int> &degree, Adjacent &adjacent, const F &f)
{
  assert(degree[v] == (xor_edges ? 1 : 0));
  --degree[v];
  const int p = adjacent[v];
  if constexpr (xor_edges) adjacent[p] ^= v;
  f(p);
  --degree[p];
  return p;
}

// xor_edges = true では次数1の葉、false では子が0個の非根頂点 v を削除し、隣接頂点・親を返す。
template <bool xor_edges, class Adjacent>
int remove_leaf(int v, vc<int> &degree, Adjacent &adjacent)
{
  return remove_leaf<xor_edges>(v, degree, adjacent, [](int) {});
}
}
