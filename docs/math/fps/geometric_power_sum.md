このドキュメントには AI による作成・変更が含まれています。

## 概要

多項式と等比数列の積の有限和と無限和を、形式的冪級数の逆元を使って求める。
各次数の累乗和をまとめて計算する関数と、昇冪順の係数列を渡して多項式に対する和を求める関数を持つ。$0^0=1$ とする。
多項式の値列 $P(0),\ldots,P(d)$ が与えられる場合には、補間による線形時間の関数も使える。

逆元を使わず有限和を計算する場合は [除算なし版](../geometric_power_sum.md) を使う。

以下の指数型母関数の式は標数 $0$ で導き、必要な次数で打ち切って利用する。

有限和では指数型母関数

$$
\sum_{k\ge0}\left(\sum_{i=0}^{n-1}i^kr^i\right)\frac{x^k}{k!}
=\frac{1-r^ne^{nx}}{1-re^x}
$$

を使う。$r=1$ では

$$
\frac{(e^{nx}-1)/x}{(e^x-1)/x}
$$

を計算する。
無限和には

$$
\sum_{k\ge0}\left(\sum_{i\ge0}i^kr^i\right)\frac{x^k}{k!}
=\frac{1}{1-re^x}
$$

を使う。無限和は、まず $r$ の有理式を作ってから指定した係数で評価する意味で扱う。
有限体上の数列の収束を利用するものとは区別する。
複素数上では $\lvert r\rvert<1$ のとき、通常の無限級数としても収束する。

$P(x)=1$ でも無限和は $1/(1-r)$ になるため、一般の係数型で値を求めるには $1-r$ の逆元が必要。
可換環上で分子・分母の組を返す場合は、分母を $(1-r)^{d+1}$ として、加減乗算だけで $O(d^2)$ 時間で構成できる。

## 使用例

```cpp
#include "math/fps/geometric_power_sum.hpp"

using mint = modint998244353;
auto a = geometric_power_sum_fps(4, mint(2), 2);
assert((a == vc<mint>{15, 34, 90}));
assert(polynomial_geometric_sum_fps(4, mint(2), {1, 2}) == mint(83));

auto b = geometric_power_sum_limit_fps(mint(2), 3);
assert((b == vc<mint>{-1, 2, -6, 26}));
assert(polynomial_geometric_sum_limit_fps(mint(2), {1, 2}) == mint(3));

// P(0)=1、P(1)=3 を満たす一次以下の多項式。
assert(polynomial_geometric_sum_from_values_fps(4, mint(2), {1, 3}) == mint(83));
assert(polynomial_geometric_sum_limit_from_values_fps(mint(2), {1, 3}) == mint(3));
```

## 詳細なドキュメント

以下では次数を $d$、法を $p$ とする。$M(d)$ は長さ $d$ の列の畳み込みにかかる時間。
NTT を利用できる場合は $M(d)=O(d\log d)$。既存の `FormalPowerSeries` と畳み込みの利用条件も満たすこと。
計算量では係数の四則演算を $O(1)$ とする。

#### geometric_power_sum_fps

```cpp
template <class I, class mint>
vc<mint> geometric_power_sum_fps(I n, mint r, int d)
```

$k=0,\ldots,d$ に対する $\sum_{i=0}^{n-1}i^kr^i$ を長さ $d+1$ の配列で返す。
$n=0$ では全成分 $0$。$r=0$ かつ $n>0$ では先頭成分だけ $1$。
$r=1$ にも対応する。

##### 制約

- `I` は `i128`・`u128` を含む整数型。$n\ge0$、$d\ge0$。
- `mint` は素数を法とする `modint`。
- $n>0$、$r\ne0,1$ の場合は $d<p$。
- $n>0$、$r=1$ の場合は $d+1<p$。

##### 計算量

- $O(M(d)+\log n)$。
- $r=1$ では $O(M(d))$。$n=0$ または $r=0$ では $O(d)$。
- 追加空間 $O(d)$。

#### geometric_power_sum_limit_fps

```cpp
template <class mint>
vc<mint> geometric_power_sum_limit_fps(mint r, int d)
```

$k=0,\ldots,d$ に対する $\sum_{i\ge0}i^kr^i$ を有理式として評価し、長さ $d+1$ の配列で返す。

##### 制約

- `mint` は素数を法とする `modint`。
- $0\le d<p$、$r\ne1$。

##### 計算量

- $O(M(d))$。
- 追加空間 $O(d)$。

#### polynomial_geometric_sum_fps

```cpp
template <class I, class mint>
mint polynomial_geometric_sum_fps(I n, mint r, const vc<mint>& c)
```

昇冪順の係数列 `c` が表す $P(x)$ に対する $\sum_{i=0}^{n-1}P(i)r^i$ を返す。
空の係数列は零多項式で、結果は $0$。

##### 制約

- 空の係数列以外は、$d=\lvert c\rvert-1$ として `geometric_power_sum_fps` と同じ条件を満たす。
- $n\ge0$。

##### 計算量

- $O(M(d)+\log n)$。空の係数列では $O(1)$。

#### polynomial_geometric_sum_limit_fps

```cpp
template <class mint>
mint polynomial_geometric_sum_limit_fps(mint r, const vc<mint>& c)
```

昇冪順の係数列 `c` が表す $P(x)$ に対する $\sum_{i\ge0}P(i)r^i$ を有理式として評価する。
空の係数列は零多項式で、結果は $0$。

##### 制約

- $r\ne1$。
- 空の係数列以外は、$d=\lvert c\rvert-1$ として `geometric_power_sum_limit_fps` と同じ条件を満たす。

##### 計算量

- $O(M(d))$。空の係数列では $O(1)$。

#### polynomial_geometric_sum_from_values_fps

```cpp
template <class I, class mint>
mint polynomial_geometric_sum_from_values_fps(I n, mint r, vc<mint> values)
```

`values[i] = P(i)` を満たす長さ $d+1$ の値列を受け取り、$\sum_{i=0}^{n-1}P(i)r^i$ を返す。$P$ の次数は $d$ 以下とする。
空の値列は零多項式として扱う。値列は値渡しで、不要になった配列は `std::move` で渡せる。

$r\ne0,1$ の場合、ある次数 $d$ 以下の多項式 $Q$ によって有限和は $C+r^nQ(n)$ と表せる。
無限和の値 $C$ と先頭の有限和から $Q$ の値列を求め、既存の [評価点シフト](shift_of_sampling_points.md) で補間する。
$r=1$ では有限和そのものが次数 $d+1$ 以下の多項式になるので、同じ補間を使う。

##### 制約

- `I` は `i128`・`u128` を含む整数型。$n\ge0$。
- `mint` は素数を法とする `modint`。
- 補間を使う $n>d+1$、$r\ne0,1$ の場合は $d<p$。
- 補間を使う $n>d+1$、$r=1$ の場合は $d+1<p$。

##### 計算量

- $O(d+\log n)$。
- $r=1$ では $O(d)$。
- 追加空間 $O(d)$。

#### polynomial_geometric_sum_limit_from_values_fps

```cpp
template <class mint>
mint polynomial_geometric_sum_limit_from_values_fps(mint r, vc<mint> values)
```

`values[i] = P(i)` を満たす長さ $d+1$ の値列を受け取り、$\sum_{i\ge0}P(i)r^i$ を有理式として評価する。$P$ の次数は $d$ 以下とする。
空の値列は零多項式として扱う。値列は値渡しで、不要になった配列は `std::move` で渡せる。

$a_i=r^iP(i)$、$T_k=\sum_{i=0}^{k}a_i$、$q_j=(-r)^j\binom{d+1}{j}$ とすると、求める値は

$$
\frac{\sum_{j=0}^{d}q_jT_{d-j}}{(1-r)^{d+1}}
$$

である。次数 $d+1$ の有限差分が $0$ になることから、$a_i$ の母関数の分母を $(1-rx)^{d+1}$、分子を次数 $d$ 以下にできる。この分子を $x=1$ で評価したものが上の分子になる。

##### 制約

- `mint` は素数を法とする `modint`。$r\ne1$。
- 空の値列以外では $d<p$。

##### 計算量

- $O(d)$。空の値列では $O(1)$。
- 追加空間 $O(d)$。

## 関連問題

- [Library Checker: Sum of Exponential times Polynomial](https://judge.yosupo.jp/problem/sum_of_exponential_times_polynomial)
- [Library Checker: Sum of Exponential times Polynomial Limit](https://judge.yosupo.jp/problem/sum_of_exponential_times_polynomial_limit)
