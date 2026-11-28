このドキュメントには AI による作成・変更が含まれています。

## 概要

閉半平面 $ax+by+c\leq0$ の係数と識別用の ID を保持する。[凸多面集合](convex_polyhedron_2d.md) と [半平面交差](../convex/halfplane_intersection.md) で共通に使う。

## 使用例

```cpp
#include "geometry/halfplane.hpp"

HalfPlane2D<ll> h{1, 0, -3, 7};  // x <= 3, id = 7
auto g = left_halfplane<i128>(Line<ll>{{0, 0}, {1, 0}}); // y >= 0
```

## 詳細なドキュメント

### HalfPlane2D

```cpp
template<class T> struct HalfPlane2D {
  T a{}, b{}, c{};
  int id = -1;
};
```

`a,b,c` が半平面の係数、`id` が利用者の付ける識別子。$a=b=0$ の場合は、$c\leq0$ なら全平面、$c>0$ なら空集合を表す。`dump(h)` で各メンバを確認できる。

### left_halfplane

```cpp
template<class Calc, class T>
HalfPlane2D<Calc> left_halfplane(const Line<T>& line, int id = -1);
```

`line.a` から `line.b` に向かう直線の左側を表す半平面を返す。直線上を含む。端点を `Calc` に変換してから差を取り、係数を作る。

##### 制約

- 端点は異なる。
- `T` は端点の座標型、`Calc` は差・積・返す係数の型。
- `T` には符号なし整数も使える。`Calc` は符号付き整数型、それらの `Rational`、または実数型を使い、負の差・係数を表現できるようにする。
- 整数端点の座標の絶対値が $L$ 以下なら、$2L^2+2L$ が `Calc` に収まれば十分。
- 有理数では、分子・分母と演算途中の値も計算型に収まること。

##### 計算量

- $O(1)$ 回の算術演算
