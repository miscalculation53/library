このドキュメントには AI による作成・変更が含まれています。

## 概要

水平辺 $(x,y)\to(x+1,y)$ と垂直辺 $(x,y)\to(x,y+1)$ を連結した経路について、水平辺の始点の混合累乗和を保持するモノイド。
`MonoidLatticePathPowerSum<T, P, Q>` の要素は、垂直方向の変位 `dy` と、[混合累乗和](multivariate_power_sum.md) `sum` を持つ。

$$
\mathrm{sum}.\mathrm{at}(\lbrace p,q\rbrace)
=\sum_{\text{水平辺の始点 }(x,y)}x^p y^q
\qquad(0\le p\le P,\ 0\le q\le Q).
$$

原点から経路をたどった座標で集計し、$0^0=1$ とする。水平変位は `sum.at({0, 0})`。
垂直辺の変位を負に設定することで、下向きの辺も扱える。
[床関数に沿うモノイド積](../math/mod_of_linear/floor_monoid_product.md) に水平辺・垂直辺の要素を渡すと、添字と床関数の値の混合累乗和を求められる。

経路 $A$ の後に $B$ を連結するとき、$B$ の始点座標を $A$ の変位 $(d_x,d_y)$ だけ平行移動する。
二項展開により、連結後の成分は次になる。

$$
S_{AB}[p,q]
=S_A[p,q]
+\sum_{u=0}^{p}\sum_{v=0}^{q}
\binom pu\binom qv d_x^{p-u}d_y^{q-v}S_B[u,v].
$$

この平行移動には、既存の[混合累乗和への加算作用](acted_monoid/add_multivariate_power_sum.md)を使う。
係数型での除算を使わないため、合成数を法とする `modint` にも対応する。
成分数を $L=(P+1)(Q+1)$ とする。

## 使用例

```cpp
#include "algebra/lattice_path_power_sum.hpp"

using M = MonoidLatticePathPowerSum<ll, 2, 2>;
auto x = M::horizontal();
auto y = M::vertical();
auto path = M::op(M::op(x, y), x);  // (0,0) から右、上、右
assert(path.dy == 1);
assert(path.sum.at({0, 0}) == 2);
assert(path.sum.at({1, 0}) == 1);
assert(path.sum.at({0, 1}) == 1);
assert(path.sum.at({1, 1}) == 1);
```

## 詳細なドキュメント

### MonoidLatticePathPowerSum

```cpp
MonoidLatticePathPowerSum<T, P, Q>
```

`M = MonoidMultivariatePowerSum<T, P, Q>`、`AM = ActedMonoidAddMultivariatePowerSum<T, P, Q>`。

##### 制約

- $P,Q\ge0$。
- `T` は $0$、$1$、加算、乗算、等値比較を持つ可換半環で、`T{}` は $0$。
- 負の変位を使う場合は、必要な加法逆元も `T` で表せる。
- 符号付き整数型では、変位、保持する各混合累乗和、連結後の各混合累乗和が `T` に収まる。
- 整数型以外では、平行移動の二項展開を `T` で計算できる。

#### S

```cpp
struct S {
  T dy;
  M::S sum;
};
```

既定構築で垂直変位と全成分が $0$ となる。
`LOCAL` の `dump` で `dy` と `sum` を表示できる。

#### horizontal / vertical / e

```cpp
S horizontal()
S vertical()
S e()
```

それぞれ原点から右向きの水平辺、上向きの垂直辺、空の経路を返す。
`horizontal()` は `sum.at({0, 0}) == 1`、その他の成分と `dy` が $0$。
`vertical()` は `dy == 1`、混合累乗和の全成分が $0$。

##### 計算量

- $O(L)$。

#### op

```cpp
S op(const S& a, const S& b)
```

先に `a`、次に `b` をたどる経路を返す。

##### 計算量

- $O(L(P+Q+2))$。
- $(P,Q)=(0,1)$ の場合は $O(1)$。

#### pow

```cpp
template <class I>
S pow(const S& x, I k)
```

同じ経路を $k$ 回連結する。$k$ は `i128`・`u128` を含む非負整数で、$k=0$ では空の経路を返す。

$(P,Q)=(0,1)$ では、水平変位・垂直変位・高さの総和を $(d_x,d_y,s)$ と書くと、結果は

$$
\left(kd_x,\ kd_y,\ ks+\binom{k}{2}d_xd_y\right)
$$

となる。$k(k-1)/2$ の偶数の因子を整数として先に $2$ で割り、各因子による整数倍を既存の `scale` で計算する。係数型での $2$ の逆元は使わない。
その他の次数では二分累乗を使う。
整数倍の型と条件は [pow の共通仕様](monoid_power.md)を参照。

##### 計算量

- $O(L(P+Q+2)\log k)$。
- $(P,Q)=(0,1)$ の場合、整数倍を $O(1)$ とすると $O(1)$。
- `T` の加算・乗算を $O(1)$ とする。
