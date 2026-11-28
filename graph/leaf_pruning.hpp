#pragma once

#include "internal_leaf_pruning.hpp"

/**
 * @brief 次数0・1の頂点の削除
 * @docs docs/graph/leaf_pruning.md
 */

struct LeafPruning
{
private:
  vc<int> degrees, adjacent;

#ifndef NDEBUG
  template <class D, class X>
  static void validate(const vc<D> &degree, const vc<X> &neighbor_xor)
  {
    const int n = degree.size();
    assert(degree.size() == neighbor_xor.size());
    unsigned bound = 1;
    while (bound < unsigned(n)) bound *= 2;
    for (int v = 0; v < n; ++v)
    {
      assert(u128(degree[v]) < unsigned(n));
      assert(u128(neighbor_xor[v]) < bound);
      assert(degree[v] != 0 || neighbor_xor[v] == 0);
      if (degree[v] == 1)
        assert(u128(neighbor_xor[v]) < unsigned(n) && u128(neighbor_xor[v]) != unsigned(v));
    }
  }
#endif

public:
  LeafPruning() = default;

  // 頂点 [0, n) の単純無向グラフを辺の列 es から構築する。n >= 0。
  template <class P = pair<ll, ll>>
  LeafPruning(int n, const vc<P> &es)
  {
    assert(n >= 0);
    degrees.resize(n), adjacent.resize(n);
    internal::build_leaf_pruning(es, degrees, adjacent);
  }

  // 同じ単純無向グラフの次数 degree と隣接頂点番号の XOR neighbor_xor から構築する。
  LeafPruning(vc<int> degree, vc<int> neighbor_xor)
      : degrees(move(degree)), adjacent(move(neighbor_xor))
  {
#ifndef NDEBUG
    validate(degrees, adjacent);
#endif
  }

  // 同じ単純無向グラフの次数 degree と隣接頂点番号の XOR neighbor_xor から構築する。
  template <class D, class X, enable_if_t<!is_same_v<D, int> || !is_same_v<X, int>, int> = 0>
  LeafPruning(const vc<D> &degree, const vc<X> &neighbor_xor)
  {
    static_assert(is_integral_ext<D> && is_integral_ext<X>);
#ifndef NDEBUG
    validate(degree, neighbor_xor);
#endif
    degrees.assign(degree.begin(), degree.end());
    adjacent.assign(neighbor_xor.begin(), neighbor_xor.end());
  }

  // 次数と隣接頂点番号の XOR を初期化リストで受け取る。
  template <class D = int, class X = int>
  LeafPruning(initializer_list<D> degree, initializer_list<X> neighbor_xor)
      : LeafPruning(vc<D>(degree), vc<X>(neighbor_xor)) {}

  // 削除済み頂点も含めた、構築時の頂点数を返す。
  template <class I = ll>
  I size() const { return degrees.size(); }

  // 頂点 v が残っているかを返す。0 <= v < size()。
  bool alive(int v) const
  {
    assert(0 <= v && v < size<int>());
    return degrees[v] >= 0;
  }

  // 生存している頂点 v の現在の次数を返す。
  template <class I = ll>
  I degree(int v) const
  {
    assert(alive(v));
    return degrees[v];
  }

  // 生存していて次数1なら唯一の隣接頂点、それ以外なら nullopt を返す。
  optional<int> unique_neighbor(int v) const
  {
    assert(0 <= v && v < size<int>());
    if (degrees[v] != 1) return nullopt;
    const int p = adjacent[v];
    assert(0 <= p && p < size<int>() && p != v && alive(p));
    return p;
  }

  // 生存していて次数0・1の頂点 v を削除し、削除前の隣接頂点を返す。孤立頂点の削除では nullopt。
  optional<int> erase(int v)
  {
    assert(alive(v) && degrees[v] <= 1);
    const auto p = unique_neighbor(v);
    if (p) internal::remove_leaf<true>(v, degrees, adjacent);
    degrees[v] = -1, adjacent[v] = 0;
    return p;
  }

  // 次数と隣接頂点番号の XOR の配列のコピーを返す。削除済み頂点はそれぞれ -1 と 0。
  auto content() const { return pair{degrees, adjacent}; }
};
