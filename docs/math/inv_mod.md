このドキュメントには AI による作成・変更が含まれています。

## 概要

整数 $a$ の法 $m$ に対する逆元を、既存の拡張ユークリッド互除法 `extgcd` で求める。

動的 modint の法や ID は変更しない。逆元が存在する必要十分条件は $\gcd(a,m)=1$。

## 使用例

```cpp
#include "math/inv_mod.hpp"

assert(inv_mod(3, 7) == 5);
assert(inv_mod(-3, 7u) == 2);
assert(!inv_mod(6, 9));
assert(inv_mod(0, 1) == 0);

// C++20 以降では定数式評価も可能。
constexpr auto inverse = inv_mod(17, 31);
static_assert(inverse && *inverse == 11);
```

## 詳細なドキュメント

#### inv_mod

```cpp
template <class T = ll, class A, class M>
constexpr optional<T> inv_mod(A a, M m)
```

$ax\equiv1\pmod m$ を満たす $0\leq x<m$ を返す。逆元が存在しなければ `nullopt` を返す。

$m=1$ のときは、任意の $a$ に対して値 `0` を返す。

`a` と `m` には異なる整数型を使える。`a` は絶対値の剰余を求めてから `T` に変換するため、`T` より広い型の値も受け取れる。

##### 制約

- `T` は符号付き整数型。`a`, `m` は `bool` を除く整数型で、`i128`, `u128` も使える。
- $m\geq1$ で、$m$ は `T` に収まる。
- 拡張ユークリッド互除法の中間値が `T` に収まること。保守的な十分条件として $4m$ が `T` に収まればよい。

##### 計算量

- $O(\log m)$
