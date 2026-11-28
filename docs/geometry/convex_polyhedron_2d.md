このドキュメントには AI による作成・変更が含まれています。

## 概要

平面内の有限個の閉半平面の共通部分を扱う。全平面・半平面・帯・凸多角形・直線・半直線・線分・一点・空集合に対応する。

半平面による切断、所属判定、有界性・アフィン次元・後退方向の取得、実数上の一次式の最小化を行う。有界な領域は幾何ライブラリ共通の `Polygon<value_type>` に変換できる。

格子点の計数・存在判定・取得には [lattice_points.hpp](lattice_points.md) を使う。本体にも、非空・非有界な有理係数領域の格子点の存在判定を持つ。

## 使用例

```cpp
#include "geometry/convex_polyhedron_2d.hpp"

ConvexPolyhedron2D<ll> p;
p.cut(-1, 0, 1); // x >= 1
p.cut(1, 0, -3); // x <= 3
assert(!p.is_bounded());
assert(p.has_lattice_point_unbounded());
assert(p.minimize(1, 0)->first == Rational<i128>(1));
p.cut(0, -1, 0); // y >= 0
p.cut(0, 1, -2); // y <= 2
auto polygon = p.polygon();
assert(polygon && area(*polygon) == Rational<i128>(4));
```

## 詳細なドキュメント

### 型・計算条件

```cpp
template<class T = ld, class Calc = /* 下記 */>
class ConvexPolyhedron2D;
using coefficient_type = Calc;
using value_type = conditional_t<is_integral_ext<Calc>, Rational<Calc>, Calc>;
using P = Point<value_type>;
using Direction = Point<Calc>;
using HalfPlane = HalfPlane2D<Calc>;
using IntersectionPoint = LineIntersectionPoint2D<Calc, Calc>;
using Solution = pair<value_type, P>;
```

`T` は入力係数・座標の型。`Calc` は保存する境界係数と法線の行列式を計算する型。既定値は `larger_int_t` を2回適用し、整数部分を符号付きにした型で、`int`・`ll` では `i128`、それらの `Rational` では `Rational<i128>`、実数では元の型となる。拡張の上限は `i128`。実数の保存型には実数の出力型を使う。

有理数は整数型を分子・分母に持つ有限値で、分母は正。浮動小数点数は有限値を使う。整数・有理数の判定は厳密、実数の判定には `eps` を使う。

整数係数にそろえた法線の各成分の絶対値上限を $D\geq1$、定数項の上限を $E\geq1$ とする。構築・切断・領域の分類には、$\max(2D^2,E)$ が `Calc` の整数部分に収まれば十分。全係数の絶対値が $H\geq1$ 以下なら $2H^2$ を上界に使える。

頂点は、それを決める2本の直線として保持する。頂点列への変換には、返す既約分子・分母が出力型に収まること。座標の分子には $2DE$、分母には $2D^2$ を十分な上界に使える。

点列や直線の端点を整数座標で入力し、その絶対値と1の最大を $H$ とする場合、出力座標の分子には $16H^3$、分母には $8H^2$ を上界に使える。既定型はこの座標出力も含めて選ぶ。

一次式の最小化では、原始整数目的係数の絶対値の和を $P$ とする。`minimizer()` は最適点を2直線で返す。最小値を分数で返す `minimize()` は、保存型と出力型を含む作業型で原始目的値を求め、目的係数のスケールを掛ける。作業型には $2DEP$ が収まれば十分。最終結果も各出力型に収まること。

有理数では、半平面・目的係数の分母を払う計算も整数部分の型に収まること。点列の初期化・点の所属判定には、そこで扱う座標と各演算の中間値も収まること。

以下では入力半平面数を $N$、現在の境界の大きさを $V$、計算に現れる整数の大きさの上限を $G$ とする。$V$ は無限遠の境界も含めて数える。実数型では $\log G$ の因子を省く。

### コンストラクタ・from_halfplanes

```cpp
explicit ConvexPolyhedron2D(ld eps = EPS);
template<class U>
explicit ConvexPolyhedron2D(const vector<Point<U>>& p,
                           ld eps = EPS);
template<class U>
static ConvexPolyhedron2D from_halfplanes(
    const vector<HalfPlane2D<U>>& input, ld eps = EPS);
```

順に全平面、凸多角形、半平面列の共通部分を作る。点列は空・一点・線分、両方の巡回方向、辺上の中間点・重複を許す。内部を持つ点列は凸多角形の境界順で与える。

整数の判定には、法線の行列式と [compare_fraction](../math/compare_fraction.md) による積の比較を使う。

##### 計算量

- 全平面：$O(1)$
- 点列：$O(N\log G)$
- 半平面列：$O(N\log N+N\log G)$

### cut

```cpp
void cut(const HalfPlane& h);
void cut(const HalfPlane& h, ld eps);
template<class U> void cut(const HalfPlane2D<U>& h);
template<class A, class B, class C>
void cut(const A& a, const B& b, const C& c, int id = -1);
template<class U> void cut(const Line<U>& line);
```

半平面との共通部分に更新する。係数形式は $ax+by+c\leq0$、直線形式は向き付き直線の左側を残す。境界を含む。直線の端点は異なるものとする。

`eps` 省略時は保持する値を使い、明示した場合は以降の問い合わせにもその値を使う。

##### 計算量

- 償却 $O(V\log G)$

### empty・is_bounded・dimension

```cpp
bool empty() const;
bool is_bounded() const;
int dimension() const;
```

空か、有界か、アフィン次元を返す。

| 領域 | 次元 | 有界性 |
| --- | --- | --- |
| 空集合 | -1 | 有界 |
| 一点 | 0 | 有界 |
| 線分 | 1 | 有界 |
| 直線・半直線 | 1 | 非有界 |
| 内部を持つ凸領域 | 2 | 領域による |

`empty()` は $O(1)$。分類・有限頂点・後退方向の初回取得は共通に $O(V\log G)$、計算済みなら $O(1)$。

### polygon・頂点・後退方向

```cpp
template<class Coordinate = value_type> optional<Polygon<Coordinate>> polygon() const;
auto vertex_intersections() const;
size_t finite_vertex_count() const;
const vector<P>& finite_vertices() const;
const vector<Direction>& recession_directions() const;
```

`polygon()` は有界な領域の頂点列をコピーして返す。`Coordinate` は返す座標型。空集合は値ありの空配列、一点・線分は1点・両端の2点、内部を持つ場合は反時計回り。非有界なら `nullopt`。

`vertex_intersections()` は有限頂点を [LineIntersectionPoint2D](line_intersection_point.md) の view として境界順に返す。各要素から所属判定、座標の床・天井、有理座標への変換を行える。`finite_vertex_count()` はその頂点数を返す。

`finite_vertices()` は有限な頂点を座標へ変換し、`value_type` の配列として返す。半直線は端点の1点、直線・帯・半平面・全平面は空配列となる。

`recession_directions()` は後退錐を非負結合で生成する非零方向の列を返す。整数 `Calc` では原始整数ベクトルとなる。有界領域・空集合では空配列。生成列は冗長な方向を含む場合がある。

分類・後退方向の初回取得は $O(V\log G)$。分類後の view・頂点数・参照の取得は $O(1)$。座標列の初回生成と `polygon()` は $O(V\log G)$、生成済みの座標列のコピーは $O(V)$。

### 半平面の取得

```cpp
const vector<HalfPlane>& halfplanes() const;
const vector<HalfPlane>& boundary_halfplanes() const;
vector<HalfPlane> polygon_halfplanes() const;
```

`halfplanes()` は保存した全半平面を返す。初期点列から作った制約の ID は `-1`。

`boundary_halfplanes()` は境界に残る半平面を、境界方向 $(-b,a)$ の偏角順に返す。同方向は最も強い制約を1つ選ぶ。次元1以下では領域に接する制約も含める。有理係数は同値な整数係数にそろえ、ID を保つ。

`polygon_halfplanes()` は有界な場合に使う。頂点 $i$ へ入る辺の支持直線を表す半平面を、`finite_vertices()` と対応する添字でコピーして返す。空・一点・線分にも対応する。

##### 計算量

- `halfplanes()`：$O(1)$
- `boundary_halfplanes()`：初回は次元2で $O(V)$、次元1以下で $O(N\log N+N\log G)$。分類が未計算ならその費用を加える。取得済みなら $O(1)$
- `polygon_halfplanes()`：分類が取得済みなら $O(V)$

### contains・feasible_point

```cpp
template<class U> Location contains(const Point<U>& p) const;
template<class Coordinate = value_type> optional<Point<Coordinate>> feasible_point() const;
```

所属判定は `Outside`・`Boundary`・`Inside` を返す。次元1以下の領域に属する点は `Boundary`、全平面の各点は `Inside`。

`feasible_point()` は領域内の実数点を1つ返す。空集合なら `nullopt`。

##### 計算量

- 所属判定：$O(N\log G)$。分類が未計算ならその費用を加える
- 点の取得：$O(V\log G)$

### is_unbounded・minimizer・minimize

```cpp
template<class A, class B> bool is_unbounded(const A& p, const B& q) const;
template<class A, class B> optional<IntersectionPoint> minimizer(const A& p, const B& q) const;
template<class Value = value_type, class Coordinate = value_type, class A, class B>
optional<pair<Value,Point<Coordinate>>> minimize(const A& p, const B& q) const;
```

実数上で $px+qy$ を最小化する。`is_unbounded()` は下に非有界なら `true`、空集合では `false`。`minimizer()` は最適点を2直線の交点として返す。`minimize()` は有限な最小値と座標へ変換した最適点を返す。`Value` は最小値、`Coordinate` は座標の型。空集合・下に非有界なら `nullopt`。

零の目的関数は非空領域で値ありの最小値0を返す。最大化には係数と取得した値の符号を反転する。

##### 計算量

- 非有界性：分類取得後は $O(\log G)$
- 最小化：$O(V\log G)$

### has_lattice_point_unbounded

```cpp
template<class I = /* Calc の整数部分の型 */>
bool has_lattice_point_unbounded() const;
```

非空・非有界な有理係数領域の格子点の有無を返す。`I` は整数方向・射影区間を計算する符号付き整数型。

後退方向に垂直な原始整数法線を選び、整数点の射影が取りうる整数区間を求める。この区間が非空なら、対応する整数点を後退方向へ十分移動させて実行可能点を得られる。

##### 計算量

- 整数係数：$O(N+\log G)$
- 有理係数：$O(N\log G)$
- 分類・後退方向が未取得ならその費用を加える

### clear・参照の有効期間

```cpp
void clear();
```

全平面へ戻す。計算量は $O(N+V)$。コピーした領域は独立して更新できる。

取得した参照と view は、`cut()`・`clear()`・代入・ムーブ・破棄まで有効。
