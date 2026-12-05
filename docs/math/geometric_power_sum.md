このドキュメントには AI による作成・変更が含まれています。

## 概要

多項式と等比数列の積の有限和

$$
\sum_{i=0}^{n-1}P(i)r^i
$$

を、係数の加算・乗算・等値比較だけで求める。$0^0=1$ とする。
合成数を法とする `modint` や、階乗の逆元を持たない係数型にも使える。
$r=0$、$r=1$、$n=0$ にも対応する。

固定次数の `array` 版と、実行時に次数を指定する `vector` 版を持つ。
中では [MonoidGeometricPowerSum](../algebra/geometric_power_sum.md) と [pow_monoid](../algebra/monoid_power.md) を使う。
二項展開は、既存の累乗和への一次関数作用と共有する。

係数の逆元を利用できる場合は、[FPS 版](fps/geometric_power_sum.md) で次数に関する計算を高速化できる。

## 使用例

```cpp
#include "math/geometric_power_sum.hpp"
#include "math/modint/modint.hpp"

using mint = static_modint32<6>;
auto a = geometric_power_sum<2>(4, mint(2));
assert((a == array<mint, 3>{3, 4, 0}));

auto b = geometric_power_sum(4, mint(2), 2);
assert((b == vc<mint>{3, 4, 0}));

// P(x)=1+2x、1+3*2+5*4+7*8=83。
assert(polynomial_geometric_sum(4, mint(2), array<mint, 2>{1, 2}) == mint(83));
assert(polynomial_geometric_sum(4, mint(2), vc<mint>{1, 2}) == mint(83));
```

## 詳細なドキュメント

#### geometric_power_sum

```cpp
template <int D, class I, class T>
array<T, D + 1> geometric_power_sum(I n, T r)

template <class I, class T>
vc<T> geometric_power_sum(I n, T r, int d)
```

$k=0,\ldots,D$ または $k=0,\ldots,d$ に対する $\sum_{i=0}^{n-1}i^kr^i$ を返す。
返す配列の長さは次数の上限に $1$ を加えたもの。$n=0$ なら全成分が $0$。
`array` 版は、係数型の演算が定数式で使える場合に定数式評価できる。

##### 制約

- `I` は `i128`・`u128` を含む整数型。$n\ge0$。
- $D\ge0$、$d\ge0$。
- `T` は $0$、$1$、加算、乗算、等値比較を持つ可換半環。`T{}` は $0$。
- 整数としての答えを求める場合、必要な値を `T` で表せる。

$n\ge1$ とし、$R=\max(1,\lvert r\rvert)$ と置く。整数型に対しては

$$
n^{D+1}R^n
$$

が `T` に十分な余裕で収まることを、保持する値と計算に必要な値域の保守的な十分条件にできる。動的次数では $D$ を $d$ に置き換える。
符号付き整数型の中間演算は対応する符号なし整数型で行う。

##### 計算量

- $O(D^2\log n)$、動的次数では $O(d^2\log n)$。
- 次数 $0$ では $O(\log n)$。
- 追加空間は $O(D)$ または $O(d)$。

#### polynomial_geometric_sum

```cpp
template <class I, class T, size_t N>
T polynomial_geometric_sum(I n, T r, const array<T, N>& c)

template <class I, class T>
T polynomial_geometric_sum(I n, T r, const vc<T>& c)
```

昇冪順の係数列 `c` が表す $P(x)=\sum_k c_kx^k$ に対する $\sum_{i=0}^{n-1}P(i)r^i$ を返す。
空の係数列は零多項式として扱う。$n=0$ や零多項式の結果は $0$。

##### 制約

- `geometric_power_sum` と同じ係数型・項数の条件を満たす。
- 整数型では、係数と累乗和の内積の中間値も `T` に収まる。

次数を $D$、$C=\max(1,\sum_k\lvert c_k\rvert)$ とすると、$n\ge1$ で $Cn^{D+1}R^n$ が `T` に十分な余裕で収まることは、保守的な十分条件になる。

##### 計算量

- $O(D^2\log n)$。定数多項式では $O(\log n)$。
- 空の係数列では $O(1)$。
