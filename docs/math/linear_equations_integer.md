このドキュメントには AI による作成・変更が含まれています。

## 概要

二元一次方程式 $ax+by=c$、または次の二元一次連立方程式を扱う。

二元一次連立方程式

$$
ax+by=c,\qquad dx+ey=f
$$

の整数解全体を、1つの解と整数係数の基底で表す。

行列式が $0$ でなければクラメルの公式を使い、行列式が $0$ なら拡張ユークリッド互除法で一次不定方程式を解く。

## 使用例

```cpp
auto res = linear_equations_integer(2, 3, 7, 1, -1, 1);
assert(res && res->dim == 0);
assert((res->sol == pair<ll, ll>{2, 1}));

auto line = linear_equations_integer(2, 4, 6, 1, 2, 3);
assert(line && line->dim == 1);
// すべての解は line->sol + k * line->basis[0] (k は整数)

auto equation = linear_equations_integer(6, 9, 12);
assert(equation && equation->dim == 1);
// 特解 (-4, 4) と基底 (3, -2) により全解を表す。
assert((equation->sol == pair<ll, ll>{-4, 4}));
assert((equation->basis[0] == pair<ll, ll>{3, -2}));

assert(!linear_equations_integer(6, 9, 1));
assert(linear_equations_integer(0, 0, 0)->dim == 2);
```

## 詳細なドキュメント

#### linear_equations_integer（3 引数）

```cpp
template <class T = ll, class U = larger_int_t<T>, class A, class B, class C>
constexpr optional<LinearEquationsIntegerResult<T>>
linear_equations_integer(A a, B b, C c)
```

$ax+by=c$ の整数解全体を返す。解がなければ `nullopt` を返す。`T` は返す特解 `sol` と基底 `basis` の各成分、`U` は入力係数と中間計算の型。

- $(a,b)\ne(0,0)$ のとき、$g=\gcd(a,b)$ とする。$g$ が $c$ を割り切れば `dim == 1` となり、全解は `sol + k * basis[0]` $(k\in\mathbb Z)$。
- `basis[0]` は $(b/g,-a/g)$。`sol` は `extgcd` のベズー係数を $c/g$ 倍したもの。
- $a=b=c=0$ のとき、`dim == 2`、`sol == (0,0)`、基底は $(1,0),(0,1)$ となり、全整数対を表す。
- $a=b=0$, $c\ne0$ のときは `nullopt`。

`U=i128` で各引数が 64 bit 以下の符号付き整数型の場合、すべての係数が $[-2^{31},2^{31})$ に入れば `ll` で計算する。6 引数版の従属な方程式も、この 3 引数版で解く。

拡張ユークリッド互除法を使う定数式評価は C++20 以降で利用できる。

##### 制約

- `T`, `U` は符号付き整数型。
- 入力係数は `U`、返す特解と基底は `T` に収まる。
- 中間値は `U` に収まる。$M=\max(1,\lvert a\rvert,\lvert b\rvert)$、$C=\max(1,\lvert c\rvert)$ とすると、$4MC$ が `U` に収まることは保守的な十分条件となる。

##### 計算量

- $O(\log\max(\lvert a\rvert,\lvert b\rvert))$

#### linear_equations_integer

```cpp
optional<LinearEquationsIntegerResult<T>>
linear_equations_integer<T=ll, U=larger_int_t<T>>(a, b, c, d, e, f)
```

$ax+by=c$, $dx+ey=f$ の整数解全体を返す。解がなければ `nullopt` を返す。値がある返り値を `res` とすると、各メンバは次の意味を持つ。

- `res->dim == 0`：整数解は `res->sol` の1つだけ
- `res->dim == 1`：整数解は `res->sol + k * res->basis[0]` $(k\in\mathbb Z)$
- `res->dim == 2`：整数解は `res->sol + k_0 * res->basis[0] + k_1 * res->basis[1]` $(k_0,k_1\in\mathbb Z)$

積や行列式の計算には `U` を使い、解と基底は `T` に格納する。

`U=i128` で各引数が 64 bit 以下の符号付き整数型の場合、すべての係数が $[-2^{31},2^{31})$ に入れば、入口で `ll` に切り替える。

##### 制約

- `T`, `U` は符号つき整数型
- $a,b,c,d,e,f$ および返す解と基底は `T` に収まる
- 積や拡張ユークリッド互除法の計算途中の値は `U` に収まる

全係数の絶対値と $1$ の最大値を $M$ とすると、$4M^2$ が `U` に収まることは、中間値の値域に関する保守的な十分条件となる。

##### 計算量

- 係数行列の行列式が $0$ でないとき $O(1)$
- 行列式が $0$ のとき $O(\log\min(\lvert p\rvert,\lvert q\rvert))$
  - $(p,q)$ は採用した非零な方程式の係数
