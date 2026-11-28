このドキュメントには AI による作成・変更が含まれています。

## 概要

非平行な2直線の交点を、その直線の係数で保持する。半平面への所属判定、座標比較、座標・一次式の床と天井、有理座標への変換を行う。

[ConvexPolyhedron2D](convex_polyhedron_2d.md) の `vertex_intersections()` と `minimizer()` もこの型を返す。

## 使用例

```cpp
#include "geometry/line_intersection_point.hpp"

HalfPlane2D<ll> a{2, 1, -5}, b{1, -1, -1};
LineIntersectionPoint2D<ll, ll> p(a, b);
assert(p.floor_x() == 2 && p.ceil_y() == 1);
assert(p.side(HalfPlane2D<ll>{1, 0, -3}) < 0);
assert(p.ceil_linear(3, -1) == 5);
auto q = p.point<Rational<i128>>();
assert(q == Point<Rational<i128>>(2, 1));
```

## 詳細なドキュメント

### 型と値域

```cpp
template<class T = ll, class Calc = /* 下記 */>
class LineIntersectionPoint2D;
```

`integer_type` は `Calc` の整数部分の型、`value_type` は整数の `Calc` なら `Rational<Calc>`、それ以外では `Calc`。

`T` は入力係数の型、`Calc` は保存する直線係数と法線の行列式を計算する型。整数・有理数の保存型では厳密に扱い、有理係数は整数係数へそろえて保持する。実数の保存型では、所属判定に `eps` を使う。

既定の `Calc` は整数係数では `larger_int_t` を1回適用して符号付きにした型で、`int` には `ll`、`ll` には `i128`。有理数係数では2回適用し、実数では元の型となる。拡張の上限は `i128`。有理数係数では、分母を払う計算も整数部分の型に収まること。

整数係数にそろえた法線の各成分の絶対値上限を $D\geq1$、定数項の上限を $E\geq1$ とする。所属判定には、問い合わせる半平面も含めて $\max(2D^2,E)$ が `Calc` の整数部分に収まれば十分。

座標・一次式を返すときは、保存型と出力型を含む符号付き整数型で計算し、既約化してから出力型へ変換する。型の拡張の上限は128 bit。整数・有理数出力には整数・有理数の保存型を使い、実数保存型には実数の出力型を使う。

### コンストラクタ・直線の取得

```cpp
template<class A, class B>
LineIntersectionPoint2D(const HalfPlane2D<A>& a, const HalfPlane2D<B>& b);
const HalfPlane& first_line() const;
const HalfPlane& second_line() const;
```

`ax+by+c=0` を表す非平行な2直線を与える。半平面の向きと ID は交点の位置に影響しない。

### side・compare_x・compare_y

```cpp
template<class U> int side(const HalfPlane2D<U>& h, ld eps = EPS) const;
int compare_x(const LineIntersectionPoint2D& q) const;
int compare_y(const LineIntersectionPoint2D& q) const;
```

`side()` は交点での $ax+by+c$ の符号を返す。座標比較は自分の座標から `q` の座標を引いた符号を返す。比較には座標の整数部も `Calc` の整数部分に収まることを仮定する。

### floor_x・floor_y・ceil_x・ceil_y・floor_linear・ceil_linear

```cpp
template<class Result = integer_type> Result floor_x() const;
template<class Result = integer_type> Result floor_y() const;
template<class Result = integer_type> Result ceil_x() const;
template<class Result = integer_type> Result ceil_y() const;
template<class Result = integer_type, class A, class B>
Result floor_linear(const A& p, const B& q) const;
template<class Result = integer_type, class A, class B>
Result ceil_linear(const A& p, const B& q) const;
```

整数・有理数の直線に使う。座標、または整数係数の一次式 $px+qy$ の床・天井を返す。`Result` は整数型で、結果が収まること。

$P=\lvert p\rvert+\lvert q\rvert$ とすると、法線との行列式は $DP$ 以下である。この行列式と返す値を作業型に収める。商・剰余の計算には [sum_products_divmod](../utils/sum_products_divmod.md) を使う。

### point・integer_point・linear

```cpp
template<class Result = value_type> Point<Result> point() const;
template<class Result = integer_type> optional<Point<Result>> integer_point() const;
template<class Result = value_type, class A, class B>
Result linear(const A& p, const B& q) const;
```

`point()` は座標へ変換する。`Result` は整数・有理数・実数型で、整数型の場合は交点が整数点であること。有理数型では返す既約分子・分母が収まること。

`integer_point()` は交点が整数点なら、その点を返す。

`linear()` は $px+qy$ を返す。整数・有理数の直線には整数目的係数を与える。法線との行列式が作業型に、結果の分子・分母が出力型に収まることを仮定する。

### 計算量

整数の大きさの上限を $G$ とする。整数・有理数の演算はそれぞれ $O(\log G)$、実数の演算は $O(1)$。直線の参照取得は $O(1)$。
