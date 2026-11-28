このドキュメントには AI による作成・変更が含まれています。

## 概要

頂点番号が $0,\ldots,n-1$ の無向木全体から、一様ランダムに1つ選び、辺の列を返す。[Prüfer 符号](prufer_code.md) の各要素を独立に $[0,n)$ から一様に選んで復号する。

$n\geq 2$ では $n^{n-2}$ 本の符号と頂点番号付きの木が一対一に対応するため、各木の生成確率は $n^{-(n-2)}$。1頂点の木では空の辺の列を返す。頂点番号を区別する木についての一様分布であり、同型類ごとの確率は同型類に属する頂点番号付きの木の個数に比例する。

乱数源はテンプレート共通の `mt`。`mt.seed(seed)` で再現できる。時間 $O(n)$、使用メモリ $O(n)$。

## 使用例

```cpp
#include "tree/random_tree.hpp"
#include "tree/rooted_tree.hpp"
#include "graph/graph.hpp"

mt.seed(12345);
int n = 10;
auto es = random_tree(n);  // vc<pair<ll, ll>>
RootedTree tree(n, es, 0);
GraphUndirected<> graph(n, es);

auto int_edges = random_tree<int>(n);
auto wide_edges = random_tree<i128>(n);
auto singleton = random_tree(1);
assert(singleton.empty());
```

## 詳細なドキュメント

#### random_tree

```cpp
template <class I = ll>
vc<pair<I, I>> random_tree(int n)
```

頂点 $0,\ldots,n-1$ の無向木を一様に選び、$n-1$ 本の辺を返す。辺の順序と向きは `prufer_decode` と同じ規則で定まる。

`I` は端点の整数型で、既定は `ll`。`i128`・`u128` も使える。$n=1,2$ では木が1通りなので、乱数源を進めずに返す。

##### 制約

- $n\geq 1$
- `I` は $[0,n)$ の頂点番号を表せる整数型

##### 計算量

- $O(n)$
