このドキュメントには AI による作成・変更が含まれています。

## 概要

等比数列で重み付けした添字の累乗和を、区間の連結で扱うモノイド。
通常の総和計算には [geometric_power_sum](../math/geometric_power_sum.md) を使う。

公比 $r$、長さ $n$ の区間について、$n$ を係数型で表した値 `length`、$r^n$ を表す `power`、$\sum_{i=0}^{n-1}i^kr^i$ を表す `sum[k]` を保持する。
`D >= 0` なら `array<T, D + 1>`、`D = -1` なら `vector<T>` を使う。

長さ $a,b$ の区間の連結には

$$
S_k(a+b)=S_k(a)+r^a\sum_{j=0}^{k}\binom{k}{j}a^{k-j}S_j(b)
$$

を使う。二項展開の係数は加算・乗算で生成する。
異なる公比から構築した要素も連結でき、その場合は後半の重み全体に前半の `power` を掛ける。

## 使用例

```cpp
#include "algebra/geometric_power_sum.hpp"
#include "math/modint/modint.hpp"

using mint = modint998244353;
using M = MonoidGeometricPowerSum<mint, 2>;
auto a = pow_monoid<M>(M::single(mint(2)), 4);
assert(a.length == 4 && a.power == 16);
assert((a.sum == array<mint, 3>{15, 34, 90}));

using V = MonoidGeometricPowerSum<mint>;
auto b = pow_monoid<V>(V::single(mint(2), 2), 4);
assert((b.sum == vc<mint>{15, 34, 90}));
```

## 詳細なドキュメント

### MonoidGeometricPowerSum

```cpp
MonoidGeometricPowerSum<T, D = -1>
```

`S` は `T length`、`T power`、配列 `sum` を持つ。`LOCAL` の `dump` で各メンバを表示できる。

##### 制約

- $D\ge-1$。
- 係数型と整数型の値域は [geometric_power_sum](../math/geometric_power_sum.md) と同じ。

#### e

```cpp
S e()
```

`length = 0`、`power = 1` の空区間を返す。
固定次数の `sum` は全成分 $0$、動的次数の `sum` は空配列。
動的次数でも、`single` から正の回数だけ反復した結果の配列長は指定した次数に対応する。

##### 計算量

- 固定次数では $O(D)$、動的次数では $O(1)$。

#### single

```cpp
S single(T r, int d = D)
```

長さ $1$、公比 $r$ の区間を返す。`sum[0] = 1`、他の成分は $0$。
`D = -1` の場合は実行時次数 $d$ を指定する。

##### 制約

- $d\ge0$。
- 固定次数では $d=D$。

##### 計算量

- $O(d)$。

#### op

```cpp
S op(const S& a, const S& b)
```

`a` の後ろに `b` を連結する。
返す長さは長さの和、`power` は `a.power * b.power`。
`b` の添字を `a.length` だけ平行移動し、その重みを `a.power` 倍して、`a` の累乗和に加える。

##### 制約

- 動的次数では、空配列を持つ単位元以外の要素の配列長を揃える。

##### 計算量

- $O(D^2)$、動的次数では実際の次数に対して $O(d^2)$。
- 次数 $0$ では $O(1)$。
