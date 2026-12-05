このドキュメントには AI による作成・変更が含まれています。

## 概要

置換 $p$ に対して $q^k=p$ を満たす置換 $q$ を 1 つ求める。平方根は `perm_sqrt`、一般の正整数 $k$ に対する冪根は `perm_kth_root` を使う。

サイクル分解には `PermCycle`、長さごとの分類には `GroupIndexRaw`、合同式の逆元には `inv_mod` を使う。$k$ の素因数分解は行わない。

## 使用例

```cpp
#include "algo/perm_root.hpp"

vc<int> p{1, 0, 3, 2};
auto q = perm_sqrt(p);
assert(q && perm_pow(*q, 2) == p);
assert(!perm_sqrt({1, 0}));

vc<unsigned> r{1, 2, 0};
auto s = perm_kth_root(r, 5);
assert(s && perm_pow(*s, 5) == r);

auto empty = perm_sqrt(vc<int>{});
assert(empty && empty->empty());
```

## 詳細なドキュメント

#### perm_kth_root

```cpp
template <class I = int, class K = ll>
optional<vc<I>> perm_kth_root(const vc<I>& p, K k)
```

$q^k=p$ を満たす置換 $q$ を 1 つ返す。存在しなければ `nullopt` を返す。解が複数あるとき、どれを返すかは未規定。

空の置換にも値のある空配列を返す。入力配列は変更しない。

##### 制約

- `I`, `K` は `bool` を除く整数型。`i128`, `u128` も使える。
- $p$ は $0,1,\dots,n-1$ の置換。
- $k\geq1$。

##### 計算量

- $O(n)$。固定ビット幅の整数演算を $O(1)$ とする。

#### perm_sqrt

```cpp
template <class I = int>
optional<vc<I>> perm_sqrt(const vc<I>& p)
```

`perm_kth_root(p, 2)` を返す。存在条件は、$p$ の偶数長のサイクルが長さごとに偶数個あること。

##### 制約

- `I` は `bool` を除く整数型。
- $p$ は $0,1,\dots,n-1$ の置換。

##### 計算量

- $O(n)$

## 解法と存在条件

長さ $L$ のサイクルを $k$ 乗すると、$\gcd(L,k)$ 個の長さ $L/\gcd(L,k)$ のサイクルに分かれる。

したがって長さ $\ell$ のサイクルを $g$ 個まとめて冪根の 1 サイクルにするとき、条件は

$$
\gcd(\ell g,k)=g
\quad\Longleftrightarrow\quad
g\mid k\ \text{かつ}\ \gcd(\ell,k/g)=1
$$

となる。$\nu_r(k)$ を素数 $r$ に関する $k$ の指数とし、

$$
g_{\ell}=\prod_{\substack{r\mid\ell\\r\text{ は素数}}}r^{\nu_r(k)}
$$

とおく。条件を満たす $g$ は $g_{\ell}$ の倍数であり、$g=g_{\ell}$ 自身も条件を満たす。長さ $\ell$ のサイクル数を $c_{\ell}$ とすると、冪根が存在する必要十分条件は、出現するすべての長さについて $g_{\ell}\mid c_{\ell}$ が成り立つこと。

$g_{\ell}$ は、$g=1$, $h=k$ から始めて $d=\gcd(\ell,h)>1$ の間 $g\gets gd$, $h\gets h/d$ と繰り返して求める。$g>c_{\ell}$ が判明した時点で解なしとする。

$g=g_{\ell}$ 個のサイクルを $C_0,\dots,C_{g-1}$ とする。各 $C_j[i]$ は $p(C_j[i])=C_j[(i+1)\bmod\ell]$ を満たすように並べる。$h=k/g$ とし、$ht\equiv1\pmod\ell$ を満たす $0\leq t<\ell$ を `inv_mod` で求める。$\ell=1$ のときは $t=0$ とする。

$$
\begin{aligned}
q(C_j[i])&=C_{j+1}[i] &&(0\leq j<g-1),\\
q(C_{g-1}[i])&=C_0[(i+t)\bmod\ell]
\end{aligned}
$$

と定めると、$q^g$ は各サイクル内で $t$ 個先へ進む。よって $q^k=(q^g)^h$ は各サイクル内で $ht\equiv1\pmod\ell$ 個先へ進み、$p$ と一致する。

長さ $\ell$ の処理では、$g$ が更新ごとに 2 倍以上になるため更新回数は $O(\log c_{\ell})$。各最大公約数の計算と逆元計算は $O(\log\ell)$ であり、終了判定とサイクルを結合する処理も含めて $O(\ell c_{\ell})$ に収まる。全体では $\sum_{\ell}\ell c_{\ell}=n$ より $O(n)$。

## 参考文献

- Nicolas Pouyanne, “On the number of permutations admitting an m-th root”, The Electronic Journal of Combinatorics 9(1), R3 (2002), [Section 2 の Lemma と Proposition](https://www.combinatorics.org/ojs/index.php/eljc/article/download/v9i1r3/pdf/), [DOI: 10.37236/1620](https://doi.org/10.37236/1620)。サイクルの冪と冪根の存在条件に関する数学的参考文献。
