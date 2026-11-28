このドキュメントには AI による作成・変更が含まれています。

## 概要

整数 $a,b,c,d$ と正の整数 $m$ に対し、$ab+cd=qm+r$、$0\leq r<m$ を満たす商・剰余を求める。

各積や個々の商が大きい場合も、返す商が計算型に収まれば使える。[mul_add_divmod](mul_add_divmod.md) を利用する。

## 使用例

```cpp
#include "utils/sum_products_divmod.hpp"

constexpr auto qr = sum_products_divmod(7, -11, 5, 3, 9);
static_assert(qr.first == -7 && qr.second == 1);
```

## 詳細なドキュメント

```cpp
template<class I>
constexpr pair<I,I> sum_products_divmod(I a, I b, I c, I d, I m);
```

`I` は入力と商・剰余を表す符号付き整数型で、`i128` まで対応する。`m > 0`、返す商が `I` に収まることを仮定する。商は負の無限大方向へ丸める。

##### 計算量

入力整数の大きさの上限を $G$ として $O(\log G)$。64 bit 以下の型では $O(1)$。
