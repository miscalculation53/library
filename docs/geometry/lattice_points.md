このドキュメントには AI による作成・変更が含まれています。

## 概要

整数・有理数座標の凸多角形と、有理係数の [凸多面集合](convex_polyhedron_2d.md) の格子点を扱う。境界を含めた個数・存在判定・1点の取得に対応する。

点列は [Polygon](polygon.md) と共通の `vector<Point<T>>`。空・一点・線分、両方の巡回方向、辺上の中間点、隣接する同一点、末尾と始点の重複を許す。内部を持つ入力は凸多角形の境界順で与える。同一直線上の入力は最小・最大の点を結ぶ線分を表す。

## 使用例

```cpp
#include "geometry/lattice_points.hpp"
#include "math/modint/modint.hpp"

vector<Point<ll>> p{{0, 0}, {3, 0}, {0, 3}};
assert(count_lattice_points(p) == 10);
auto mod_count = count_lattice_points<modint998244353, i128>(p);
assert(mod_count == 10);
auto point = find_lattice_point<ll, i128>(p);
assert(point);

ConvexPolyhedron2D<ll> region;
region.cut(-2, 0, 1); // x >= 1/2
region.cut(2, 0, -3); // x <= 3/2
assert(has_lattice_point(region));
assert(!count_lattice_points(region)); // 無限個
assert(find_lattice_point(region)->x == 1);
```

## 詳細なドキュメント

### 型の指定

`Result` は返す個数・座標の型、`Calc` は辺係数・法線の行列式・商と剰余を計算する符号付き整数型。点列では同次座標もこの型で表す。個数の `Result` には整数型・剰余型を使える。座標の `Result` は整数型を使う。

点列に対する `Calc` の既定値は、整数座標では整数型を `larger_int_t` で1回、有理数座標では分子・分母型を2回拡張して符号付きにした型。凸多面集合では、その計算型の整数部分を使う。拡張の上限は `i128`。

`Rational<ll>` など、既定型の選択で `larger_int_t<i128>` に達すると、型の拡張が上限に達したことを示す警告が出る。実際の入力に必要な値域は、下の十分条件や入力の性質から確認する。`count_lattice_points<i128, i128>(p)` のように `Calc` を明示する場合は、指定した型で計算する。

`Result` の既定値は、凸多面集合の計数では選択した `Calc` に `larger_int_t` を1回適用した型。それ以外の計数・座標取得では `Calc` と同じ型となる。

整数の返却型には実際の個数・座標が収まること。剰余型による個数は、その型への像を返す。

### 点列に対する関数

```cpp
template<class Result = void, class Calc = void, class T>
R count_lattice_points(const vector<Point<T>>& p);
template<class Calc = void, class T>
bool has_lattice_point(const vector<Point<T>>& p);
template<class Result = void, class Calc = void, class T>
optional<Point<R>> find_lattice_point(const vector<Point<T>>& p);
```

`R` は選択した返却型。`count_lattice_points()` は個数を返し、空集合は0、一点は0または1となる。`has_lattice_point()` は格子点の有無、`find_lattice_point()` は格子点を1つ返す。取得できなければ `nullopt`。

存在判定は剰余型による計数と独立して行う。

##### 制約と値域

- 座標型は整数型、または整数型を係数とする `Rational`。`i128`・`u128` に対応する。
- 有理数は有限値で分母は正。
- 入力の整数値と計算途中の値が `Calc` に収まること。
- 整数座標の絶対値と1の最大を $H$ とすると、整数の個数を返す経路は $8H^2$ が収まれば十分。
- 有理数座標の分子の絶対値・分母と1の最大を $H$ とすると、計数・存在判定・取得には定数倍の $H^4$ が収まれば十分。剰余型による集計は `Result` で行う。

##### 計算量

頂点数を $N$、整数の大きさの上限を $G$、含まれる整数列数と2の最大を $W$ とする。

- 整数座標の計数：$O(N\log G)$
- 整数座標の存在判定・取得：$O(1)$
- 有理数座標の計数・存在判定：$O(N\log G)$
- 有理数座標の取得：$O(N\log G+\log G\log W)$

### 凸多面集合に対する関数

```cpp
template<class Result = void, class Calc = void, class T, class C>
optional<R> count_lattice_points(const ConvexPolyhedron2D<T,C>& p);
template<class Calc = void, class T, class C>
bool has_lattice_point(const ConvexPolyhedron2D<T,C>& p);
template<class Result = void, class Calc = void, class T, class C>
optional<Point<R>> find_lattice_point(const ConvexPolyhedron2D<T,C>& p);
```

有界なら有限な個数、非有界なら0または無限個を扱う。`count_lattice_points()` の `nullopt` は無限個を表し、有限な0も値ありとして返す。空集合は個数0・存在 `false`・取得 `nullopt`。

##### 制約と計算量

`C` は符号付き整数型、またはそれらの `Rational`。分母を払う計算と各中間値が `Calc` に収まること。

有界な場合は、各頂点を決める支持直線から座標の床・天井を求め、元の辺係数とともに使う。整数化した法線・定数の絶対値と1の最大を $D,E$、実数領域全体の座標の絶対値上限を $M\geq1$ とすると、$\max(2D^2,E,4M)$ が計算型に収まれば十分。$M=2DE$ を使えば、$\max(2D^2,8DE)$ も十分条件となる。整数の計数型には、実際の個数が収まること。

非有界な場合は、原始整数後退方向に垂直な射影区間を求める。整数係数なら $O(N+\log G)$、有理係数なら $O(N\log G)$。1点の取得には、その射影を持つ整数点を作り、後退方向に移動させる。

非有界な領域で1点を取得するときは、$\max(4D^2,5DE)$ が計算型に収まれば十分。取得する座標には $2DE+D$ を上界に使える。領域の分類が未計算なら、その取得費用を加える。

### 計数・存在判定の方法

整数座標の計数には Pick の定理を使う。有理数座標では、整数列における上端・下端を $U(x),L(x)$ とすると、その列の格子点数は

$$
\lfloor U(x)\rfloor+\lfloor-L(x)\rfloor+1
$$

となる。各境界が一次式となる区間に分け、[floor_sum](../math/mod_of_linear/floor_sum.md) で集計する。

存在判定・取得では各区間の端の整数列を先に調べる。端に格子点がなければ全区間の縦幅は1未満なので、各列の個数は0または1となる。取得時は、その区間内を床和差で二分探索する。
