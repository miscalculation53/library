このドキュメントには AI による作成・変更が含まれています。

## 概要

整数比 $a/b$ と $c/d$ を比較する。拡張型に交差積が収まる場合は乗算で比較し、オーバーフローを検出した場合は連分数による比較を使う。`i128`・`u128` と、符号付き・符号なし整数型の組合せに対応する。

## 使用例

```cpp
#include "math/compare_fraction.hpp"

static_assert(compare_fraction(1, 3, 2, 5) == -1);
static_assert(compare_fraction(1, -2, -2, 4) == 0);
const i128 h = i128(1) << 100;
assert(compare_fraction(h + 1, h, h, h - 1) == -1);
```

## 詳細なドキュメント

### compare_fraction

```cpp
template<class A, class B, class C, class D>
constexpr int compare_fraction(A a, B b, C c, D d);
```

$a/b<c/d$ なら `-1`、等しければ `0`、大きければ `1` を返す。分子・分母の符号は自由。符号付き型の最小値にも対応する。

比較には入力の共通符号なし型を `larger_int_t` で拡張した型を使う。拡張の上限は `u128`。乗算のオーバーフローは検査付き演算で検出する。共通型が `u128` の場合はその型のまま検査し、必要なら連分数による比較を使うため、より広い整数型を要求しない。

##### 制約

- `A,B,C,D` は `bool` を除く組み込み整数型。`i128`・`u128` を含む。
- $b,d\ne0$。

##### 計算量

- 拡張型の乗算で決まる場合：$O(1)$
- 連分数を使う場合：入力の絶対値と2の最大を $M$ として、最悪 $O(\log M)$ 回の除算・剰余演算
