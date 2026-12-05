このドキュメントには AI による作成・変更が含まれています。

## 概要

非負の一次式の床関数に沿って、モノイドの要素を順に結合する。
$h_i=\lfloor(ai+b)/m\rfloor$ とすると、返す積は次になる。

$$
y^{h_0}x\ y^{h_1-h_0}x\cdots y^{h_{n-1}-h_{n-2}}x.
$$

`x` は水平方向の一歩、`y` は垂直方向の一歩に対応する。各高さの差は非負なので、結合演算と単位元から計算できる。
非可換モノイドでも、式の左から右への順序を保つ。
$n=0$ の積は単位元。

各入力の整数型を独立に推論し、`int`・`ll`・`ull`・`i128`・`u128` を混在させられる。
$a(n-1)+b$ や各高さを整数として直接構築しないため、それらが 128 bit を超える場合も扱える。
モノイド側では、計算中の積を表現できる必要がある。

[`MonoidLatticePathPowerSum`](../../algebra/lattice_path_power_sum.md) と組み合わせると、添字と床関数の値の混合累乗和を得られる。
負の係数や負の添字を含む場合は、正規化を行う [`floor_sum_polynomial`](floor_sum_polynomial.md) を使える。

## 使用例

```cpp
#include "math/mod_of_linear/floor_monoid_product.hpp"
#include "algebra/lattice_path_power_sum.hpp"

using M = MonoidLatticePathPowerSum<ll, 1, 2>;
auto path = floor_monoid_product<M>(4, 5, 3, 2, M::horizontal(), M::vertical());
// i = 0,1,2,3 における高さは 0,1,1,2。
assert(path.sum.at({0, 0}) == 4);
assert(path.sum.at({0, 1}) == 4);
assert(path.sum.at({1, 1}) == 9);
assert(path.sum.at({0, 2}) == 6);
```

## 詳細なドキュメント

#### floor_monoid_product

```cpp
template <class M, class N, class D, class A, class B>
M::S floor_monoid_product(N n, D m, A a, B b,
                         const M::S& x, const M::S& y)
```

上記の積を返す。`M` には要素型 `S`、結合演算 `op`、単位元 `e()` を指定する。
べき乗は [`pow_monoid`](../../algebra/monoid_power.md) と同じ形式で、対応する整数型の `M::pow` があればそれを使い、それ以外は二分累乗を使う。

##### 制約

- $n,a,b\ge0$、$m>0$。
- 各入力は `bool` を除く組み込み整数型。`i128`・`u128` にも対応する。
- `M::op` は結合的で、`M::e()` はその単位元。
- `M::S` をコピー・ムーブできる。
- 高速な `M::pow` を指定する場合、内部で選ばれる unsigned の計算幅の指数にも対応する。

##### 計算量

入力値の最大値を $K=\max(n,m,a,b)$ とする。

- ユークリッド互除法の反復は $O(\log m)$ 回。
- べき乗が $O(1)$ なら、モノイドの演算は $O(\log m)$ 回。
- 二分累乗を使う場合、モノイドの演算は全体で $O(\log K)$ 回。
- 整数の商・剰余の計算は、64 bit 以下の値では反復ごとに $O(1)$。128 bit 入力ではビット幅を $w=128$ として反復ごとに $O(w)$。
- モノイドの要素を定数個保持する。

#### 経路の縮小

$G(n,m,a,b;x,y)$ を、水平辺を $n$ 本たどり、最後に高さ $\lfloor(an+b)/m\rfloor$ までの垂直辺も含めた積とする。
$0\le a,b<m$ の場合、始点の高さは $0$。
$n>0$ の場合、求める積は、商 $q_a=\lfloor a/m\rfloor$、$q_b=\lfloor b/m\rfloor$ と剰余 $r_a,r_b$ を使って

$$
y^{q_b}G(n-1,m,r_a,r_b;xy^{q_a},y)x
$$

と書ける。

正規化された $G$ について、$an+b=qm+r$ とする。$q=0$ なら $G=x^n$。
$q>0$ の場合、最初の垂直辺をたどる水平座標は

$$
c=\left\lceil\frac{m-b}{a}\right\rceil
=\left\lfloor\frac{m-b-1}{a}\right\rfloor+1.
$$

最後の垂直辺の後に残る水平辺は $\lfloor r/a\rfloor$ 本。
両端の辺を取り出し、残りの経路の水平・垂直方向を入れ替えると

$$
\begin{aligned}
G(n,m,a,b;x,y)
={}&x^c\ G\left(q-1,a,m\bmod a,(m-b-1)\bmod a;\ yx^{\lfloor m/a\rfloor},x\right)\\
&\quad yx^{\lfloor r/a\rfloor}
\end{aligned}
$$

を得る。法はユークリッド互除法と同じ順序で縮小する。
各反復のべき乗の指数は $\lfloor m/a\rfloor+1$ 以下。ユークリッド互除法の商に対するこれらの対数の和は $O(\log m)$ なので、二分累乗の演算回数の和も $O(\log m)$ となる。入口と終端のべき乗を含めると $O(\log K)$。
実装は先頭側と末尾側の積を別々に累積する。

商・剰余には [`mul_add_divmod`](../../utils/mul_add_divmod.md) を使う。
正規化後の入力の大きさに応じて 64 bit の積、128 bit の積、128 bit の bit ごとの処理を選ぶ。

#### 高さの総和の評価

[`floor_sum`](floor_sum.md) は同じ縮小処理に、高さの総和を計算する評価器を渡す。
正規化した $N$ 項の和を $T(N,m,a,b)$ とし、$n=N-1$ とした上記の $q,r,c$ および $d=\lfloor m/a\rfloor$ を使うと

$$
T(N,m,a,b)
=q(N-c)-d\binom q2
-T\left(q,a,m\bmod a,(m-b-1)\bmod a\right).
$$

$q=0$ では $T=0$。
この式は、各高さを初めて超える水平座標を数えることでも得られる。
各水準 $1\le j\le q$ の寄与は $N-\lceil(mj-b)/a\rceil$ で、最初の座標 $c$ を取り出すと残りの座標が縮小後の床関数で表される。
通常版では経路の各モノイド要素を構築せず、この式の各項だけを集約する。

## 参考文献

- [MMNMM「モノイドの積を求めるやつ」](https://259-momone.hatenablog.com/entry/2025/04/28/232456)：モノイド版の定式化と計算量の解説。経路の終端はこの API の定義に従う。
