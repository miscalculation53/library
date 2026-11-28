このドキュメントには AI による作成・変更が含まれています。

## 概要

ACL とだいたい同じだが、次の点が異なる：

- コンストラクタに作用つきモノイドを構造体として渡す（重要）
- コンストラクタにイテレータを渡すこともできる（必須ではないが便利）
  - たとえば（作用つき）モノイドにするときに列の要素に加えて長さなどを持っておかなければならないという場面がある。このような場合でも、列の要素を `S` のコンストラクタに渡せるように実装すれば、もとの vector をイテレータとしてセグメント木のコンストラクタに渡すことができる。

二分探索の名前は、区間積が条件を満たす境界を返すことを明示するため、ACL の `max_right`, `min_left` に `_ok` を付けている。返り値は要素の添字ではなく半開区間の境界である。

## 使用例

```cpp
vc<ll> a = {2, 1, 3, 2};
LazySegmentTree<ActedMonoidAddSum<ll>> seg(a);
auto g = [](const auto& s) { return s.val <= 4; };

assert(seg.max_right_ok(1, g) == 3);
assert(seg.min_left_ok(4, g) == 3);
```

## 詳細なドキュメント

### LazySegmentTree

#### prod_apply

```cpp
template <class X, class G>
X prod_apply(int l, int r, X x, G&& apply)
```

区間 $[l,r)$ の値を左から順に初期値 `x` へ作用させる。[SegmentTree::prod_apply](segtree.md#prod_apply) と同じ作用の条件を満たすものとし、単位元と結合演算は `AM::e`、`AM::op` を使う。
空区間では初期値を返し、コールバックの呼び出しは $0$ 回。コールバックは同じオブジェクトを参照で使い、第 $2$ 引数に `const S&` を渡す。

問い合わせの境界に必要な遅延作用を伝播してから処理する。コールバック内ではこの木の論理的な値を維持する。`SegmentTreeBeats` でも利用できる。

##### 制約

- $0\leq l\leq r\leq n$

##### 計算量

- 作用と代入が $O(T)$、遅延作用の伝播が $O(1)$ として $O(T\log n)$
- Beats では、遅延作用の失敗に伴う再構築の時間を加える

#### max_right_ok

```cpp
template <class G>
int max_right_ok(int l, const G& g)
```

次の $R$ を返す。

$$
R = \max\left\lbrace x \in \mathbb{Z} \middle\vert l \leq x \leq n,\ g(\operatorname{prod}(l, x)) = \mathrm{true}\right\rbrace
$$

すなわち、$[l, R)$ は条件を満たし、$R=n$ でなければ $[l, R+1)$ は条件を満たさない。

##### 制約

- $0 \leq l \leq n$
- `g(AM::e()) == true`
- $x$ を $l$ から $n$ へ増やしたとき、`g(prod(l, x))` は `true` から `false` へ高々 $1$ 回だけ変化する

##### 計算量

- $O(\log n)$

#### min_left_ok

```cpp
template <class G>
int min_left_ok(int r, const G& g)
```

次の $L$ を返す。

$$
L = \min\left\lbrace x \in \mathbb{Z} \middle\vert 0 \leq x \leq r,\ g(\operatorname{prod}(x, r)) = \mathrm{true}\right\rbrace
$$

すなわち、$[L, r)$ は条件を満たし、$L=0$ でなければ $[L-1, r)$ は条件を満たさない。

##### 制約

- $0 \leq r \leq n$
- `g(AM::e()) == true`
- $x$ を $r$ から $0$ へ減らしたとき、`g(prod(x, r))` は `true` から `false` へ高々 $1$ 回だけ変化する

##### 計算量

- $O(\log n)$

#### 制約を緩めた区間操作

```cpp
apply_relaxed(l, r, f)
prod_apply_relaxed(l, r, x, apply)
prod_relaxed(l, r)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../../utils/relaxed_range.md) に従い、保持範囲との共通部分を処理する。逆転区間は空として扱う。通常版の区間検査は維持する。
`prod_apply_relaxed` は空区間で初期値を返し、コールバックを呼ばない。初期値の型を明示する場合は最初の型引数に指定できる。

##### 計算量

端点の正規化は $O(1)$。正規化後の処理は対応する通常版と同じ。複数区間をまとめて受け取る関数は各区間を正規化する。
