このドキュメントには AI による作成・変更が含まれています。

## 概要

整数係数の不等式 $a_i x+b_i y+c_i\leq0$ を満たす整数点について、一次式 $px+qy$ を最小化する。実行可能性、整数点の取得、目的関数の非有界性も問い合わせられる。

[凸多面集合](../geometry/convex_polyhedron_2d.md) の一括構築と [格子点の存在判定](../geometry/lattice_points.md) を使う。実数上の最小値を下界にして、目的値上限を追加した領域の整数実行可能性を指数探索・二分探索で判定する。

## 使用例

```cpp
#include "convex/integer_linear_programming_2d.hpp"

IntegerLinearProgramming2D<int> ip;
ip.add(-1, 0, 0);   // x >= 0
ip.add(0, -1, 0);   // y >= 0
ip.add(-2, -3, 7);  // 2x+3y >= 7
auto answer = ip.minimize<ll, ll>(1, 1);
assert(answer && answer->first == 3);
assert(answer->second.x + answer->second.y == 3);
assert(ip.is_unbounded(-1, 0));
```

## 詳細なドキュメント

### 型と値域

```cpp
template<class T = ll, class Calc = larger_int_t<larger_int_t<T>>>
struct IntegerLinearProgramming2D;
using Point = ::Point<Calc>;
using Solution = pair<Calc, Point>;
```

`T` は制約係数の型。`Calc` は目的係数、交点、判定、整数点の構成に使う型で、両方とも符号付き整数型を指定する。既定値は `int`・`ll` に対して `i128`。整数型の拡張は `i128` が上限となる。

返却型は取得関数の型引数で指定する。整数の返却型には実際の結果が収まること。目的値には剰余型も指定でき、その場合は最小値の像を返す。

入力値が `Calc` に収まることに加え、次の量で計算型の値域を評価する。

| 量 | 定義 |
| --- | --- |
| $D$ | 正規化後の法線係数 $a_i,b_i$ の絶対値と1の最大 |
| $E$ | 正規化後の定数項 $c_i$ の絶対値と1の最大 |
| $P$ | 零以外の目的関数を $\gcd(p,q)$ で割った係数の絶対値の和。零なら1 |
| $M$ | 正規化後の実数実行可能領域全体で保証される座標の絶対値の上限。$M\geq1$ |

座標上限 $M$ が分かる場合は、

$$
\max\left\lbrace 2D^2,\ 2E,\ 4D(M+P),\ 4MP\right\rbrace
$$

が `Calc` に収まれば十分。返す整数座標は $M$、整数目的値は $M(\lvert p\rvert+\lvert q\rvert)$ を上界に使える。型の選択では十分な定数倍の余裕を持たせる。

この $M$ は実数領域全体の上限として使う。変数の範囲が制約から保証されていれば、解析にその上限を使える。

有界な領域には $M=2DE$ を使える。全入力係数の絶対値と1の最大を $H$ とすると、有界な場合は計算型に $16H^3$ が収まれば十分。

一般の有限な最小化には、計算型 $256DEP(D+P)$、返す座標 $4DE$、整数目的値 $4DE(\lvert p\rvert+\lvert q\rvert)$ という保守的な十分条件を使える。全入力係数の絶対値と1の最大を $H$ とすると、計算型には $2048H^4$ が収まれば十分である。

### コンストラクタ・add

```cpp
IntegerLinearProgramming2D();
void add(T a, T b, T c);
```

全整数平面から始め、$ax+by+c\leq0$ を追加する。変数 $x,y$ の符号は自由。定数制約では $c\leq0$ が恒真、$c>0$ が矛盾を表す。

$g=\gcd(a,b)>0$ の場合は、整数点で同値な制約

$$
\frac ag x+\frac bg y+\left\lceil\frac cg\right\rceil\leq0
$$

に正規化して保持する。

##### 計算量

- 構築：$O(1)$
- 追加：償却 $O(\log G)$。計算済み結果の破棄費用を加える

### is_feasible・feasible_point

```cpp
bool is_feasible() const;
template<class Coordinate = Calc>
optional<::Point<Coordinate>> feasible_point() const;
```

制約を満たす整数点が存在するか、およびその点を1つ返す。点が存在しなければ `nullopt`。`Coordinate` は返す座標の型。

##### 計算量

以下では制約数を $N$、計算に現れる整数の大きさの上限を $G$ とする。

- 実行可能性の初回判定：$O(N\log N+N\log G)$、計算済みなら $O(1)$
- 点の初回取得：上記に加えて [find_lattice_point](../geometry/lattice_points.md) の費用。取得済みなら $O(1)$

### is_unbounded・minimize

```cpp
bool is_unbounded(Calc p, Calc q) const;
template<class Value = Calc, class Coordinate = Calc>
optional<pair<Value, ::Point<Coordinate>>> minimize(Calc p, Calc q) const;
```

`is_unbounded()` は整数点上で $px+qy$ が下に非有界なら `true`。整数点が存在しない場合と零の目的関数は `false`。

`minimize()` は有限な最小値と最適整数点を返す。整数点なし・下に非有界の場合は `nullopt`。零の目的関数は、整数点が存在すれば値ありの最小値0を返す。`Value` は目的値、`Coordinate` は座標の返却型。

最大化には `minimize(-p,-q)` を使い、得た目的値の符号を反転する。

##### 計算量

- 実行可能性が未計算なら、その判定費用を加える
- 非有界性の判定：$O(\log G)$
- 有限な最小化：$O(N\log G\log\Delta)$。原始目的関数の整数最小値を $K$、実数最小値の天井を $k_0$ として $\Delta=\max(2,K-k_0)$
- 最後の目的関数の計算済み結果：$O(1)$

### clear・コピー

```cpp
void clear();
```

全制約と計算済み結果を消去する。計算量は $O(N)$。コピーしたオブジェクトは独立して更新できる。取得関数は `const` オブジェクトにも使える。

### 計算型の評価について

座標上限 $M$ を使う評価の各項は、次の計算を覆う。

| 計算する量 | 上界 |
| --- | --- |
| 元の法線の行列式・内積 | $2D^2$ |
| 元の定数項 | $E$ |
| 指数探索のステップ幅 | $4MP$ |
| 復元で制約を評価する値 | $D(2M+P)+E$ |
| 復元に使う特解の座標絶対値の和 | $2M+P$ |

支持直線の対から原始目的値の天井と頂点座標の床・天井を取得する。復元では絶対値の大きい目的係数を法として特解を作る。復元時の制約評価は $D(2M+P)+E\leq\max(4D(M+P),2E)$ で覆える。

検査付きの積の比較と、床和の符号なし剰余計算には各演算の値域条件を適用する。
