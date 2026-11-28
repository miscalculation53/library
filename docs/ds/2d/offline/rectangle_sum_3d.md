このドキュメントには AI による作成・変更が含まれています。

## 概要

空間上の重み付きの点に対し、軸に平行な直方体に含まれる点の重み和をオフラインで求める。
`RectangleSum3D<G, I>` は可換群、`LowerLeftSum3D<M, I>` は可換モノイドに対応する。`I` は座標の型。

点とクエリの登録順序によらず、登録したすべての点が各クエリの対象になる。
各軸の上端を含まない。
同じ座標への複数の `point_add` は、それぞれの重みを加える。

$x$ 座標で走査し、残りの $2$ 軸の処理に既存の `PointAddRectangleSum` / `PointAddLowerLeftSum` を使う。
点数を $n$、クエリ数を $q$ とすると、全体の時間計算量は $O((n+q)\log^2(n+q))$、空間計算量は $O(n+q)$。
群・モノイドの演算と座標の比較は $O(1)$ としている。

## 使用例

```cpp
#include "algebra/algebra_basic_ops.hpp"
#include "ds/2d/offline/rectangle_sum_3d.hpp"

RectangleSum3D<GroupAddSub<ll>, ll> queries;
queries.point_add(1, 2, 3, 4);
queries.point_add(3, 2, 1, 7);
queries.rectangle_sum(0, 3, 0, 4, 0, 4);
queries.rectangle_sum(0, 4, 0, 4, 0, 4);
assert(queries.run() == (vc<ll>{4, 11}));

LowerLeftSum3D<MonoidAdd<ll>, ll> prefixes;
prefixes.point_add(1, 2, 3, 4);
prefixes.point_add(3, 2, 1, 7);
prefixes.rectangle_sum(3, 4, 4);
assert(prefixes.run() == (vc<ll>{4}));
```

## 詳細なドキュメント

### RectangleSum3D / LowerLeftSum3D

#### コンストラクタ

```cpp
RectangleSum3D<G, I>()
LowerLeftSum3D<M, I>()
```

点とクエリが空の状態で初期化する。

##### 制約

- `G` は可換群、`M` は可換モノイド。
- `I` は `<` と `==` で比較できる座標型。`RectangleSum3D` では `<=` も使う。

##### 計算量

- $O(1)$

#### point_add

```cpp
void point_add(I x, I y, I z, const S &w)
```

点 $(x,y,z)$ に重み $w$ を追加する。`S` は `G::S` または `M::S`。

##### 計算量

- 償却 $O(1)$

#### rectangle_sum

```cpp
void RectangleSum3D::rectangle_sum(I lx, I rx, I ly, I ry, I lz, I rz)
void LowerLeftSum3D::rectangle_sum(I rx, I ry, I rz)
```

`RectangleSum3D` は $[\mathrm{lx},\mathrm{rx})\times[\mathrm{ly},\mathrm{ry})\times[\mathrm{lz},\mathrm{rz})$ の重み和を求めるクエリを追加する。
`LowerLeftSum3D` は $(-\infty,\mathrm{rx})\times(-\infty,\mathrm{ry})\times(-\infty,\mathrm{rz})$ の重み和を求めるクエリを追加する。
空の直方体の答えは単位元。

##### 制約

- `RectangleSum3D` では $\mathrm{lx}\leq\mathrm{rx}$、$\mathrm{ly}\leq\mathrm{ry}$、$\mathrm{lz}\leq\mathrm{rz}$。

##### 計算量

- 償却 $O(1)$

#### run

```cpp
vc<S> run()
```

すべてのクエリに答え、`rectangle_sum` を呼んだ順に返す。
点を含まないクエリの答えは単位元。
繰り返し呼べる。実行後に点やクエリを追加して再実行することもできる。

##### 計算量

- $O((n+q)\log^2(n+q))$

#### clear

```cpp
void clear()
```

登録した点とクエリをすべて削除する。

##### 計算量

- $O(n+q)$

#### 制約を緩めた区間操作

```cpp
rectangle_sum_relaxed(lx, rx, ly, ry, lz, rz)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../../../utils/relaxed_range.md) に従い、保持範囲との共通部分を処理する。逆転区間は空として扱う。通常版の区間検査は維持する。

各軸の順序を独立に扱う。空の取得クエリも回答の枠を残す。

##### 計算量

端点の正規化は $O(1)$。正規化後の処理は対応する通常版と同じ。複数区間をまとめて受け取る関数は各区間を正規化する。
