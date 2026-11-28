このドキュメントには AI による作成・変更が含まれています。

## 概要

頂点番号が $0,\ldots,n-1$ の無向木と Prüfer 符号を相互変換する。符号は、最小番号の葉を削除してその隣接頂点を記録する操作を、残りが2頂点になるまで繰り返して得る列。$n\geq 2$ では長さ $n-2$ となり、$[0,n)$ の要素からなる長さ $n-2$ の列と木が一対一に対応する。

1頂点の木の符号は空の列とする。1頂点と2頂点はともに空の符号を持つため、復号時にも頂点数を指定する。

符号化・復号はともに時間 $O(n)$、使用メモリ $O(n)$。入力の辺・符号の整数型には `i128`・`u128` も使え、出力する頂点番号の整数型も選べる。既定の出力型は `ll`。

頂点 $v$ の次数は、符号中の $v$ の出現回数に1を加えた値となる。この性質は $n\geq 2$ で成り立つ。

## 使用例

```cpp
#include "tree/prufer_code.hpp"
#include "tree/rooted_tree.hpp"
#include "graph/graph.hpp"

vc<pair<int, int>> es{{0, 3}, {1, 3}, {2, 3}, {3, 4}};
auto code = prufer_encode(5, es);
assert(code == vc<ll>({3, 3, 3}));

auto restored = prufer_decode(5, code);
assert((restored == vc<pair<ll, ll>>({{0, 3}, {1, 3}, {2, 3}, {3, 4}})));
RootedTree tree(5, restored, 0);
GraphUndirected<> graph(5, restored);

auto singleton = prufer_decode(1, {});
assert(singleton.empty());
auto two_vertices = prufer_decode<int>(2, {});
assert((two_vertices == vc<pair<int, int>>({{0, 1}})));

vc<u128> wide_code{3, 3, 3};
auto wide_edges = prufer_decode<i128>(5, wide_code);
assert(prufer_encode<u128>(5, wide_edges) == wide_code);
```

## 詳細なドキュメント

#### prufer_encode

```cpp
template <class I = ll, class P = pair<ll, ll>>
vc<I> prufer_encode(int n, const vc<P>& es)
```

無向辺の列 `es` が表す木を Prüfer 符号に変換する。辺の順序・各辺の向きによらず同じ符号を返す。入力を変更しない。

`P` は整数型の端点2個を持つ `pair`、2要素の `tuple`、2要素の `array` など。`pair<i128, u128>` のように端点の整数型が異なる場合にも対応する。`prufer_encode(3, {{0, 1}, {1, 2}})` のように初期化リストで渡せる。

##### 制約

- $n\geq 1$
- `es` は $n-1$ 本の辺を持ち、頂点 $0,\ldots,n-1$ の無向木を表す
- `I` は $[0,n)$ の頂点番号を表せる整数型

##### 計算量

- $O(n)$

#### prufer_decode

```cpp
template <class I = ll, class J = ll>
vc<pair<I, I>> prufer_decode(int n, const vc<J>& code)
```

Prüfer 符号 `code` に対応する無向木の辺を $n-1$ 本返す。入力を変更しない。

$n\geq 2$ では先頭の $n-2$ 本を、符号の順に `(削除する最小番号の葉, 符号の要素)` として返す。最後の辺は `(残った小さい頂点, n-1)`。1頂点の木では空の列を返す。

元の木と復号後の木は接続関係が一致する。辺の列の順序と各辺の向きは、上記の規則で定まる。

##### 制約

- $n\geq 1$
- `code` の長さは $\max(0,n-2)$
- `J` は整数型で、各要素は $[0,n)$
- `I` は $[0,n)$ の頂点番号を表せる整数型

##### 計算量

- $O(n)$

### 線形時間の葉の選択

各削除で新たに葉となり得る頂点は、削除した葉の隣接頂点だけ。その頂点が走査位置より小さければ次に選び、それ以外の場合は走査位置を右へ進めて葉を探す。走査位置は単調に増え、全体の走査回数は $O(n)$ となる。

符号化では各頂点について次数と隣接頂点番号の XOR を持つ。次数1の頂点では、この XOR が唯一の隣接頂点の番号になる。辺の削除ごとに隣接側の次数と XOR を更新できるため、辺の処理も全体で $O(n)$。

初期化と葉1個の削除の内部処理は [LeafPruning](../graph/leaf_pruning.md)・[RootedTree](rooted_tree.md)・[EulerTour](euler_tour.md) と共有する。最小番号の葉を選ぶ処理は符号化側で行う。

ランダムな木の生成は [random_tree](random_tree.md) を参照。
