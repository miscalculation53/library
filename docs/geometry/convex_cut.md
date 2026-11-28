このドキュメントには AI による作成・変更が含まれています。

## 概要

[凸多面集合](convex_polyhedron_2d.md) を保持し、向き付き直線の左半平面との共通部分へ繰り返し更新する。全平面から開始でき、非有界な途中結果も保持する。整数・有理数入力では厳密に計算する。

半平面を一括して与える [半平面交差](../convex/halfplane_intersection.md) に対し、`ConvexCut` は切断ごとに現在の境界を更新する。

## 使用例

```cpp
#include "geometry/convex_cut.hpp"

ConvexCut<ll> region;  // 全平面
region.cut(Point<ll>{0, -1}, Point<ll>{0, 1}); // x <= 0
region.cut(Line<ll>{{-1, 0}, {1, 0}});         // y >= 0
assert(!region.is_bounded());
assert(!region.polygon());

region.cut(Line<ll>{{-3, 1}, {-3, 0}});        // x >= -3
region.cut(Line<ll>{{1, 2}, {-1, 2}});         // y <= 2
auto polygon = region.polygon();
assert(polygon && area(*polygon) == Rational<i128>(6));
dump(region, polygon);
```

## 詳細なドキュメント

### ConvexCut

```cpp
template<class T = ld, class Calc = /* ConvexPolyhedron2D と同じ */>
class ConvexCut;
```

`T` は入力直線の端点・初期多角形の座標型。`Calc` は保存する半平面係数と法線の行列式を計算する型。既定の型と値域条件は [ConvexPolyhedron2D](convex_polyhedron_2d.md) と同じである。整数端点の座標の絶対値が $L$ 以下なら、生成する係数の絶対値は $2L^2+2L$ 以下となる。

整数座標の絶対値と1の最大を $H$ とすれば、構築・切断・分類には $8H^2$ が収まれば十分。法線係数は $2H$ 以下、定数項は初期線分の端点制約も含めて $4H^2$ 以下となる。座標への変換には、出力する既約分子・分母が収まること。

出力座標の分子には $16H^3$、分母には $8H^2$ を上界に使える。既定型はこの座標出力も含めて選ぶ。

```cpp
using Polyhedron = ConvexPolyhedron2D<T, Calc>;
using value_type = typename Polyhedron::value_type;
using P = typename Polyhedron::P;
```

以下では現在の境界の大きさを $V$、保存した半平面数を $N$、計算に現れる整数の大きさの上限を $H$ とする。実数型では $\log H$ の因子を省く。

#### コンストラクタ

```cpp
ConvexCut();
explicit ConvexCut(const vector<Point<T>>& p, ld eps = EPS);
explicit ConvexCut(const Polyhedron& p);
```

順に全平面、与えた凸多角形、与えた凸多面集合を初期状態にする。

点列は空・一点・線分、両方の巡回方向、辺上の中間点・重複を許す。コピー・ムーブ先は元の領域を引き継ぎ、独立して更新できる。

##### 制約

- 内部を持つ `p` は凸多角形の境界順。同一直線上の点列は最小・最大の点を結ぶ線分を表す。
- すべての値と中間値が計算型に収まること。

##### 計算量

- 全平面：$O(1)$
- 点列：$O(N\log H)$
- 凸多面集合のコピー：$O(N+V)$

#### cut

```cpp
void cut(const Line<T>& line, ld eps = EPS);
void cut(const Point<T>& a, const Point<T>& b, ld eps = EPS);
```

向き付き直線の左側を残す。直線上を含む。空集合も更新できる。非有界な結果も保持する。

##### 制約

- 切断直線を定める二点は異なる。

##### 計算量

- 償却 $O(V\log H)$

#### polyhedron・polygon・nw_poly

```cpp
const Polyhedron& polyhedron() const;
template<class Coordinate = value_type> optional<Polygon<Coordinate>> polygon() const;
template<class Coordinate = value_type> vector<Point<Coordinate>> nw_poly() const;
```

`polyhedron()` は現在の領域への参照を返す。所属判定・実数上の最小化・後退方向などを取得できる。参照は `cut()`・代入・ムーブ・破棄まで有効。

`Coordinate` は出力する座標型。`polygon()` は有界なら頂点列をコピーして返し、非有界なら `nullopt`。空集合は値ありの空配列、一点・線分は1点・両端の2点となる。

`nw_poly()` は有界な領域の頂点列を、始点が `(y,x)` 最小となるように返す。内部を持つ場合の巡回方向は反時計回り。

##### 計算量

- `polyhedron()`：$O(1)$
- `polygon()`・`nw_poly()`：初回の有限頂点取得が $O(V\log H)$、取得済みならコピーに $O(V)$

#### empty・is_bounded・size・content

```cpp
bool empty() const;
bool is_bounded() const;
size_t size() const;
auto content() const;
```

`size()` は有限頂点数を返す。非有界領域では、帯・半平面・全平面のように有限頂点数が0でも非空な場合がある。空かどうかは `empty()` で取得する。

`content()` は表示用に、有界性・有限頂点の支持対・後退方向・保存した半平面の組を返す。`dump(region)` でも取得できる。

##### 計算量

- `empty()`：$O(1)$
- `is_bounded()`・`size()`：初回は共通に $O(V\log H)$、計算済みなら $O(1)$
- `content()`：上記に加えてコピー $O(N+V)$
