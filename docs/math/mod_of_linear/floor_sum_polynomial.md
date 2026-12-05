このドキュメントには AI による作成・変更が含まれています。

## 概要

一次式の床関数と添字の混合累乗和

$$
S_{p,q}=\sum_{i=l}^{r-1}i^p\left\lfloor\frac{ai+b}{m}\right\rfloor^q
\qquad(0\le p\le P,\ 0\le q\le Q)
$$

をまとめて求める。$0^0=1$ とし、$S_{0,0}=r-l$。
負の係数、負の端点、空区間を扱える。
各入力の整数型を独立に推論するため、signed・unsigned・`i128`・`u128` を混在させられる。

返す型は [`MonoidMultivariatePowerSum<R, P, Q>::S`](../../algebra/multivariate_power_sum.md)。
`result.at({p, q})` で各成分を取得できる。
添字と床関数の値の多項式で、各変数の次数が $P,Q$ 以下のものは、これらの成分の線形結合で総和を求められる。
床関数そのものの和には、軽量な [`floor_sum<R>`](floor_sum.md) も使える。

**整数型 `R` の各成分は、ビット幅 $w$ に対する $\bmod 2^w$ の値を返す。**
signed の戻り値は $[-2^{w-1},2^{w-1})$ の代表元となる。
`modint` ではその法で集約し、`BigInteger<>` では正確な整数の総和を得られる。
係数型での除算を使わないため、合成数を法とする `modint` にも対応する。

中では [`floor_monoid_product`](floor_monoid_product.md) に [`MonoidLatticePathPowerSum`](../../algebra/lattice_path_power_sum.md) を渡す。
混合累乗和の平行移動と符号変換には、既存の[一次関数作用](../../algebra/acted_monoid/affine_multivariate_power_sum.md)を使う。
$a l+b$、$r-l$、各高さを入力用の整数型で直接構築しないため、それらが 128 bit を超える場合も扱える。

## 使用例

```cpp
#include "math/mod_of_linear/floor_sum_polynomial.hpp"
#include "math/modint/modint.hpp"

auto s = floor_sum_polynomial<ll, 2, 2>(4, 5, 3, -2);
// i = 0,1,2,3 における床関数の値は -1,0,0,1。
assert(s.at({0, 0}) == 4);
assert(s.at({0, 1}) == 0);
assert(s.at({1, 1}) == 3);
assert(s.at({2, 2}) == 9);

auto t = floor_sum_polynomial<static_modint32<6>, 2, 3>(-2, 4u, 5ULL, -3, 2);
assert(t.at({0, 0}) == 0);  // 区間長 6 を mod 6 で集約
```

## 詳細なドキュメント

#### floor_sum_polynomial

```cpp
template <class R, int P, int Q, class N, class D, class A, class B>
MonoidMultivariatePowerSum<R, P, Q>::S
floor_sum_polynomial(N n, D m, A a, B b)

template <class R, int P, int Q, class L, class H, class D, class A, class B>
MonoidMultivariatePowerSum<R, P, Q>::S
floor_sum_polynomial(L l, H r, D m, A a, B b)
```

それぞれ $[0,n)$、$[l,r)$ で上記の混合累乗和を返す。
空区間では全成分が $0$。
格納順は `p * (Q + 1) + q` で、`power_sum` から配列としても参照できる。

##### 制約

- $P,Q\ge0$、$m>0$。
- 長さを指定する形式は $n\ge0$。区間を指定する形式は $l\le r$。
- 各入力は `bool` を除く組み込み整数型。`i128`・`u128` にも対応する。
- `R` は `bool` を除く整数型、または内部の unsigned 整数からの構築、加算、減算、乗算、等値比較を持つ可換環。
- 整数型以外では、必要な混合累乗和と一次関数作用の積和を `R` で計算できる。

##### 計算量

成分数を $L=(P+1)(Q+1)$、入力の絶対値の最大値を $K=\max(\lvert l\rvert,\lvert r\rvert,m,\lvert a\rvert,\lvert b\rvert)$ とする。

- $O(L(P+Q+2)\log K)$。
- $(P,Q)=(0,1)$ では $O(\log m)$。
- 128 bit 入力では、ビット幅を $w=128$ として、商・剰余の計算に $O(w\log m)$ を要する。
- `R` の加算・乗算を $O(1)$ とする。

#### 符号と区間の正規化

$b=q_bm+r_b$、$0\le r_b<m$ とする。負の傾き $a=-A$ は

$$
\left\lfloor\frac{-Ai+b}{m}\right\rfloor
=q_b-\left\lfloor\frac{Ai+(m-1-r_b)}{m}\right\rfloor
$$

と書ける。右辺の床関数は非負の傾きなので、垂直方向の変位を $-1$ とした経路積で求め、最後に高さへ $q_b$ を加える。

負の端点については $i=-j-1$ と置く。
傾きを $-a$、切片を $b-a$ とした非負の添字 $j$ の累乗和を求め、添字への一次関数作用 $j\mapsto-j-1$ を適用する。
切片の商・剰余は、$a=q_am+r_a$ として

$$
\begin{aligned}
b-a
&=\left(q_b-q_a-\boldsymbol{1}_{r_b<r_a}\right)m+r^{\prime},\\
r^{\prime}
&=\begin{cases}
r_b-r_a,&r_b\ge r_a,\\
m-(r_a-r_b),&r_b<r_a
\end{cases}
\end{aligned}
$$

から求める。
全成分を負にしたものを負の端点の累積和とし、右端と左端の累積和の差を返す。

## 参考文献

- [MMNMM「モノイドの積を求めるやつ」](https://259-momone.hatenablog.com/entry/2025/04/28/232456)：一般化 floor sum のモノイド版への帰着。
- [sounansya「floor sum アルゴリズムとその一般化」](https://qiita.com/sounansya/items/51b39e0d7bf5cc194081)：多項式の和を使う一般化 floor sum の導出。
