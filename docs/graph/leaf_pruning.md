このドキュメントには AI による作成・変更が含まれています。

## 概要

単純無向グラフから、次数0・1の頂点を1個ずつ削除する。各頂点の次数と隣接頂点番号の XOR だけを持ち、辺の配列や隣接リストを保持しない。構築後の各操作は $O(1)$、保存領域は頂点ごとに `int` 2個。

木・森・閉路を含むグラフに対応する。削除候補のキュー、最小番号を選ぶ処理、削除するラウンド、保護する頂点、頂点の集約値は利用側で管理する。生存している孤立頂点と削除済み頂点は `alive` で区別する。

初期化と葉1個の削除の内部処理は [RootedTree](../tree/rooted_tree.md)・[EulerTour](../tree/euler_tour.md)・[Prüfer 符号化](../tree/prufer_code.md) と共有する。

任意の辺を削除して残る隣接辺・辺番号・重みを参照する用途には、[Graph](graph.md) の `is_erasable = true` を使う。こちらは有向グラフ・多重辺・自己ループも扱い、保存領域は $O(n+m)$。木では両者とも保存領域が $O(n)$ で、`LeafPruning` は次数と XOR の2配列だけを保存する。

## 使用例

保護する頂点を残し、それ以外の次数1の頂点を順に削除する。

```cpp
#include "template/template_all_but_modint.hpp"
#include "graph/leaf_pruning.hpp"

int n = 6;
vc<pair<int, int>> es{{0, 1}, {1, 2}, {1, 3}, {3, 4}, {3, 5}};
vc<bool> keep{true, false, false, false, true, false};
LeafPruning g(n, es);
queue<int> que;
for (int v = 0; v < n; ++v)
  if (!keep[v] && g.degree(v) == 1) que.push(v);
int remaining = n;
while (!que.empty()) {
  int v = que.front();
  que.pop();
  if (!g.alive(v) || keep[v] || g.degree(v) != 1) continue;
  int p = *g.erase(v);
  --remaining;
  if (!keep[p] && g.degree(p) == 1) que.push(p);
}
assert(remaining == 4);
```

次数と XOR の配列からも構築できる。頂点0の XOR は $1\mathbin{\mathtt{xor}}4=5$ なので、頂点数以上の値となる場合がある。

```cpp
vc<i128> degrees{2, 1, 0, 0, 1};
vc<u128> neighbor_xors{5, 0, 0, 0, 0};
LeafPruning g(degrees, neighbor_xors);
assert(g.erase(1) == 0);
assert(g.unique_neighbor(0) == 4);
assert(g.erase(4) == 0);
assert(g.alive(0) && g.degree(0) == 0);
assert(!g.erase(0));
assert(!g.alive(0));
```

## 詳細なドキュメント

### LeafPruning

入力は構築後に変更・破棄できる。コピーは状態を独立に複製し、ムーブもできる。入力配列の整数型は `i128`・`u128` を含む整数型に対応する。

`size<I>()`・`degree<I>()` の `I` には、返す値を表せる整数型を指定する。

#### コンストラクタ

```cpp
(1) LeafPruning()
(2) LeafPruning(int n, const vc<P>& es)
(3) LeafPruning(vc<int> degree, vc<int> neighbor_xor)
(4) LeafPruning(const vc<D>& degree, const vc<X>& neighbor_xor)
(5) LeafPruning(initializer_list<D> degree, initializer_list<X> neighbor_xor)
```

- (1)：頂点数0で構築する。
- (2)：頂点 $0,\ldots,n-1$ のグラフを辺の列から構築する。`P` は2要素の `pair`・`tuple`・`array` などで、端点の整数型は異なっていてもよい。`LeafPruning(3, {{0, 1}, {1, 2}})` のように渡せる。
- (3), (4), (5)：各頂点の次数と隣接頂点番号の XOR から構築する。頂点数は配列長。(3) に `move` した配列を渡すと保存領域を引き継ぐ。(4) は少なくとも一方の配列の型が `int` 以外の場合。(5) では `LeafPruning({0}, {0})` のように渡せる。

##### 制約

- (2)：$n\geq 0$。端点は $[0,n)$ の整数で、`es` は単純無向グラフを表す
- (3), (4), (5)：配列長が同じで、同じ単純無向グラフの次数・XOR を表す。整合するグラフの存在は利用側の前提
- (3), (4), (5)：`neighbor_xor[v]` は隣接頂点番号をすべて XOR した値。孤立頂点では0

##### 計算量

- (1)：$O(1)$
- (2)：辺数を $m$ として $O(n+m)$
- (3), (4), (5)：$O(n)$。`NDEBUG` を定義し、(3) に両方の配列をムーブする場合は $O(1)$

#### size

```cpp
I size<I = ll>() const
```

削除済み頂点を含む、構築時の頂点数を返す。削除後も頂点番号の範囲は $[0,n)$。

##### 計算量

- $O(1)$

#### alive, degree

```cpp
(1) bool alive(int v) const
(2) I degree<I = ll>(int v) const
```

- (1)：頂点が残っているかを返す。
- (2)：頂点の現在の次数を返す。

##### 制約

- $0\leq v<n$
- (2)：`alive(v)` が `true`

##### 計算量

- $O(1)$

#### unique_neighbor

```cpp
optional<int> unique_neighbor(int v) const
```

生存していて次数1なら、唯一の隣接頂点を返す。それ以外の場合は `nullopt`。削除済み頂点にも呼べる。

##### 制約

- $0\leq v<n$

##### 計算量

- $O(1)$

#### erase

```cpp
optional<int> erase(int v)
```

頂点と、その頂点につながる辺を削除する。削除前の次数が1ならその隣接頂点を返し、孤立頂点なら `nullopt` を返す。いずれの場合も削除は成功し、以降は `alive(v)` が `false` となる。

次数1の頂点の削除が他の頂点の次数を変えるのは、返した隣接頂点だけ。

##### 制約

- $0\leq v<n$
- `alive(v)` が `true` かつ `degree(v) <= 1`

##### 計算量

- $O(1)$

#### content

```cpp
auto content() const
```

次数と隣接頂点番号の XOR の配列のコピーを、ペアで返す。削除済み頂点はそれぞれ `-1` と `0`。`LOCAL` の `dump(g)` でも確認できる。

##### 計算量

- $O(n)$

## 利用できる問題

- [Codeforces 501C — Misha and Forest](https://codeforces.com/problemset/problem/501/C)：次数・XOR からの森の復元
- [ABC368 D — Minimum Steiner Tree](https://atcoder.jp/contests/abc368/tasks/abc368_d)：指定頂点を保護した葉の削除
- [ABC266 F — Well-defined Path Queries on a Namori](https://atcoder.jp/contests/abc266/tasks/abc266_f)：次数1の頂点を削除した後の閉路抽出
- [Codeforces 1593E — Gardener and Tree](https://codeforces.com/problemset/problem/1593/E)：全ての次数0・1の頂点の同時削除。今回のラウンドの候補を固定し、新しい候補を次のラウンドへ送る
- [Codeforces 1385F — Removing Leaves](https://codeforces.com/problemset/problem/1385/F)：隣接先ごとに葉を管理して、指定個数ずつ削除
