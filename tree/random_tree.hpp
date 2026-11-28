#pragma once

#include "prufer_code.hpp"
#include "../template/template_random.hpp"

/**
 * @brief 一様ランダムな頂点番号付きの木
 * @docs docs/tree/random_tree.md
 */

// n >= 1。頂点 [0, n) の無向木を mt で一様に選び、端点の型が I の辺の列を返す。
template <class I = ll>
vc<pair<I, I>> random_tree(int n)
{
  assert(n >= 1);
  vc<int> code(max(0, n - 2));
  for (int &v : code) v = randrange<int>(0, n);
  return prufer_decode<I>(n, code);
}
