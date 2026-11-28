このドキュメントには AI による作成・変更が含まれています。

## 概要

$2$ 次元 imos 法

更新と取得を混ぜ、取得した位置まで原点側の差分を順次展開する場合は [動的 imos 法](imos_dynamic_2d.md) を使う。

## 使用例

```cpp
#include "ds/cumulative_sum/imos_2d.hpp"

Imos2D<GroupAddSub<ll>> a(2, 3);
a.add(0, 2, 1, 3, 4); // [0, 2) × [1, 3) に 4 を加算
a.add(1, 2, 0, 2, 1);
assert(a.content() == (vvc<ll>{{0, 4, 4}, {1, 5, 4}}));
```

## 詳細なドキュメント

### Imos2D

#### コンストラクタ

```cpp
(1) Imos2D<G>()
(2) Imos2D<G>(int n, int m)
(3) Imos2D<G>(const vvc<G::S>& a)
```

- (1)：デフォルトコンストラクタ。
- (2)：単位元を $n \times m$ 個並べた配列で初期化する。
- (3)：$2$ 次元配列 `a` で初期化する。

##### 制約

- `G` は可換群
- (2)：$n, m \geq 0$
- (3)：`a` の各行の長さは等しい

##### 計算量

- (2), (3)：$O(nm)$

#### add

```cpp
void add(int li, int ri, int lj, int rj, const S& v)
```

$[\mathrm{li}, \mathrm{ri}) \times [\mathrm{lj}, \mathrm{rj})$ の各要素に $v$ を作用させる。

##### 制約

- $0 \leq \mathrm{li} \leq \mathrm{ri} \leq n$
- $0 \leq \mathrm{lj} \leq \mathrm{rj} \leq m$

##### 計算量

- $O(1)$

#### content

```cpp
vvc<S> content()
```

すべての矩形作用を反映した $n \times m$ の配列を返す。

##### 計算量

- 時間：$O(nm)$

#### 制約を緩めた区間操作

```cpp
add_relaxed(li, ri, lj, rj, v)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../../utils/relaxed_range.md) に従い、保持範囲との共通部分を処理する。逆転区間は空として扱う。通常版の区間検査は維持する。

各軸を独立に正規化し、空矩形は何も変更しない。

##### 計算量

端点の正規化は $O(1)$。正規化後の処理は対応する通常版と同じ。複数区間をまとめて受け取る関数は各区間を正規化する。
