このドキュメントには AI による作成・変更が含まれています。

## 概要

矩形加算 → 点取得（オフライン）と同様に点加算 → 矩形和（オフライン）に帰着させる。時間計算量は $O((N + Q) \log^2 (N + Q))$。

## 使用例

```cpp
#include "algebra/algebra_basic_ops.hpp"
#include "ds/2d/offline/rectangle_add_point_get.hpp"

RectangleAddPointGet<GroupAddSub<ll>, int> queries;
queries.rectangle_add(0, 4, 1, 3, 5);
queries.point_get(2, 2);
queries.rectangle_add(1, 3, 0, 4, 2);
queries.point_get(2, 2);
assert(queries.run() == (vc<ll>{5, 7}));
```

## 詳細なドキュメント

### RectangleAddPointGet

#### コンストラクタ

```cpp
RectangleAddPointGet<G, I>
```

`G` は可換群、`I` は座標の型

#### rectangle_add

```cpp
void rectangle_add(I lx, I rx, I ly, I ry, G::S w)
```

「矩形領域 $[\mathrm{lx}, \mathrm{rx}) \times [\mathrm{ly}, \mathrm{ry})$ に重み $w$ を加える」というクエリを追加する。

##### 制約

- $\mathrm{lx} \leq \mathrm{rx}$
- $\mathrm{ly} \leq \mathrm{ry}$

##### 計算量

- $O(1)$

#### point_get

```cpp
void point_get(I x, I y)
```

「点 $(x, y)$ の重みの和を求める」というクエリを追加する。

##### 計算量

- $O(1)$

#### run

```cpp
vc<G::S> run()
```

すべてのクエリにまとめて答える。答えは `point_get` を呼んだ順に格納される。

##### 計算量

`rectangle_add` を $n$ 回、`point_get` を $q$ 回呼んだとして

- $O((n+q) \log^2 (n+q))$

#### 制約を緩めた区間操作

```cpp
rectangle_add_relaxed(lx, rx, ly, ry, w)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../../../utils/relaxed_range.md) に従い、保持範囲との共通部分を処理する。逆転区間は空として扱う。通常版の区間検査は維持する。

各軸の順序を独立に扱い、空矩形は登録しない。

##### 計算量

端点の正規化は $O(1)$。正規化後の処理は対応する通常版と同じ。複数区間をまとめて受け取る関数は各区間を正規化する。
