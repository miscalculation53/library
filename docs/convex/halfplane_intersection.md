このドキュメントには AI による作成・変更が含まれています。

## 概要

整数係数の閉半平面 $a_i x+b_i y+c_i\leq0$ を追加し、その共通部分を [ConvexPolyhedron2D](../geometry/convex_polyhedron_2d.md) として取得する。空集合・一点・線分・直線・半直線・全平面に対応する。

有界領域の頂点列、有界性、境界半平面の ID も取得できる。

## 使用例

```cpp
#include "convex/halfplane_intersection.hpp"

HalfPlaneIntersection<ll> hpi;
hpi.add(1, 0, -3);  // x <= 3
hpi.add(-1, 0, -2); // x >= -2
assert(!hpi.is_bounded());
assert(hpi.polyhedron().minimize(1, 0)->first == Rational<i128>(-2));
hpi.add(0, 1, -5);  // y <= 5
hpi.add(0, -1, -4); // y >= -4
assert(hpi.polygon().size() == 4);
assert(hpi.boundary_ids().size() == 4);
```

## 詳細なドキュメント

### 型・コンストラクタ

```cpp
template<class T = ll, class Calc = larger_int_t<T>>
struct HalfPlaneIntersection;
using Polyhedron = ConvexPolyhedron2D<T, Calc>;
using HalfPlane = HalfPlane2D<T>;
using Fraction = Rational<Calc>;
using Point = ::Point<Fraction>;

HalfPlaneIntersection();
```

`T` は入力係数、`Calc` は保存する境界係数と法線の行列式を計算する型。既定の座標型は `Rational<Calc>`。両方とも符号付き整数型を使う。既定の `Calc` は `larger_int_t<T>` で、`int` に対して `ll`、`ll` に対して `i128`。拡張の上限は `i128`。

全平面から始める。

整数化した法線の各成分の絶対値上限を $D\geq1$、定数項の上限を $E\geq1$ とすると、構築・分類には $\max(2D^2,E)$ が `Calc` に収まれば十分。全係数が絶対値 $H\geq1$ 以下なら $2H^2$ を使える。頂点を座標へ変換するときは、出力型に分子・分母が収まること。分子は $2DE$、分母は $2D^2$ を上界に使える。

### add・clear

```cpp
void add(T a, T b, T c);
void add(T a, T b, T c, int id);
void clear();
```

$ax+by+c\leq0$ を追加する。ID 省略時は `clear()` 以降の追加順。定数制約も受け付ける。`clear()` は半平面と取得結果を消去し、自動採番を0へ戻す。

##### 計算量

- 追加：償却 $O(1)$。計算済み結果の破棄費用を加える
- 消去：$O(N+V)$

### polyhedron・分類

```cpp
const Polyhedron& polyhedron() const;
bool empty() const;
bool is_bounded() const;
```

共通部分とその分類を返す。空集合・一点・線分は有界、直線・半直線は非有界として扱う。取得関数は `const` オブジェクトにも使える。

##### 計算量

以下では半平面数を $N$、境界の大きさを $V$、整数の大きさの上限を $G$ とする。

- 初回の構築：共通に $O(N\log N+N\log G)$
- 分類の初回取得：さらに $O(V\log G)$
- 計算済みなら $O(1)$

### polygon・boundary_ids

```cpp
const vector<Point>& polygon() const;
template<class Coordinate> Polygon<Coordinate> polygon() const;
const vector<int>& boundary_ids() const;
```

`polygon()` は有界な領域の反時計回りの頂点列を返す。型を指定した `polygon<Coordinate>()` は、その座標型へ変換してコピーを返す。一点・線分・空集合は1点・両端の2点・空配列となる。

非有界な可能性がある領域には `polyhedron().polygon()` を使える。非有界は `nullopt`、空集合は値ありの空配列となる。

`boundary_ids()` は境界半平面の ID を、方向 $(-b,a)$ の偏角順に返す。同方向は最も強い制約を1つ選ぶ。次元1以下では領域に接する制約も含む。

##### 計算量

- 領域が未構築ならその費用を加える
- 頂点列の初回取得：$O(V\log G)$
- ID の初回取得：次元2で $O(V\log G)$、次元1以下で $O(N\log N+N\log G)$
- 取得済みなら $O(1)$

### intersection

```cpp
enum class Status { Empty, Unbounded, Bounded };
struct Result {
  Status status;
  vector<HalfPlane> boundaries;
  vector<Point> vertices;
};
Result intersection() const;
```

領域の分類・境界半平面・有限頂点をコピーして返す。有限頂点は境界順で、半直線は端点の1点、直線・帯・半平面・全平面は空配列となる。取得費用に加えてコピー $O(N+V)$。

取得した参照は、`add()`・`clear()`・代入・ムーブ・破棄まで有効。
