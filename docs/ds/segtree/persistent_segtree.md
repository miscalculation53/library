このドキュメントには AI による作成・変更が含まれています。

## 概要

一点更新と区間積を扱う全永続セグメント木。コピーで現在の版を保存し、保存した任意の版から更新を分岐できる。各オブジェクトへの `set`・`modify` は、そのオブジェクトの版を更新する。

モノイド `M` は値型 `S`、積 `op`、単位元 `e` を持つ。積は添字の小さい順に計算する。通常の [SegmentTree](segtree.md) と同じ `set`・`get`・`prod`・`all_prod`・二分探索・`prod_apply` を使える。

コピーした版同士でノードプールを共有し、更新経路だけを複製する。コピー構築は $O(1)$、一点更新は償却 $O(\log n)$。長さだけを指定して構築した場合、各点は `M::e()` で、更新が必要になった部分だけにノードを作る。

配列から構築し、全版を通じて $q$ 回更新し、$v$ 個の版を保持する場合、使用メモリは $O(n+q\log n+v)$。長さだけを指定した構築では、初期配列の $O(n)$ の領域を使わない。一部の版を破棄しても共有プールのノードは保持し、最後の版の破棄時に全ノードを解放する。

以下の計算量は `S` のコピー・代入と `M::op`・`M::e` が $O(1)$ の場合を示す。

## 使用例

```cpp
#include "ds/segtree/persistent_segtree.hpp"
#include "algebra/min_max_sum.hpp"

using Seg = PersistentSegmentTree<MonoidAdd<ll>>;
Seg initial(vc<ll>{1, 2, 3});

auto a = initial;
a.set(1, 10);

auto b = initial;
b.modify(2, [](ll& x) { x += 5; });

assert(initial.prod(0, 3) == 6);
assert(a.prod(0, 3) == 14);
assert(b.prod(0, 3) == 11);

vc<Seg> versions;
versions.push_back(initial);
versions.push_back(a);
versions.push_back(b);
versions.push_back(versions[1]);
versions.back().set(0, 4);
assert(versions[1].get(0) == 1);
assert(versions.back().all_prod() == 17);
```

## 詳細なドキュメント

### PersistentSegmentTree

#### コンストラクタ

```cpp
explicit PersistentSegmentTree(int n = 0)
template <class T>
PersistentSegmentTree(const vc<T>& a)
PersistentSegmentTree(initializer_list<S> a)
template <class Iter>
PersistentSegmentTree(const Iter& bg, const Iter& ed)
```

長さだけを指定した場合は、各点を `M::e()` とする。引数を省略した場合は長さ $0$ とする。配列・初期化リスト・イテレータを指定した場合は、各要素を `S` に変換して構築する。

##### 制約

- $0\leq n$
- `M::op` は結合則を満たし、`M::e()` はその単位元
- `S` はコピー構築・コピー代入できる
- 配列・イテレータからの構築では、各要素から `S` を構築できる

`S` のデフォルト構築と等値比較は使わない。

##### 計算量

- 長さを指定した構築は $O(1)$
- 配列・初期化リスト・イテレータからの構築は $O(n)$

#### コピー・ムーブ

```cpp
auto next = current;
next = current;
auto moved = std::move(next);
```

コピーした時点の値を引き継ぎ、その後は各版を独立に更新できる。各版は共有プールの所有権を持つため、コピー元の破棄後も使える。単なる参照の別名は同じオブジェクトを参照するため、版を保存するときは値としてコピーする。

ムーブ元は破棄または代入に使える。

##### 計算量

- コピー構築・ムーブ構築は $O(1)$
- 代入は $O(1)$。代入先が以前のプールの最後の所有者の場合、そのノード数 $V$ に対して解放に $O(V)$ を加える
- 破棄は $O(1)$。共有プールの最後の所有者の破棄は $O(V)$

#### size・node_count・reserve

```cpp
int size() const
size_t node_count() const
void reserve(size_t count)
```

`size` は列の長さを返す。`node_count` は共有プール全体のノード数を返し、他の版の更新で追加されたノードも含む。`reserve` は共有プールに少なくとも `count` ノード分の領域を確保する。

配列からの構築では、$n>0$ のとき $2n-1$ ノードを作る。一点更新で追加するノード数は高々 $\lceil\log_2 n\rceil+1$。必要な全ノード数を事前に確保すると、更新中のプールの再確保を避けられる。

##### 計算量

- `size`・`node_count` は $O(1)$
- `reserve` は現在のノード数 $V$ に対して最悪 $O(V)$

#### set・modify

```cpp
void set(int p, const S& value)
template <class F>
void modify(int p, const F& f)
```

`set` はこの版の `p` 番目の値を `value` にする。`modify` は現在の値のコピーへの参照を `f` にちょうど $1$ 回渡し、変更後の値で置き換える。他の版の値は保持する。

##### 制約

- $0\leq p<n$
- `modify` のコールバック内で、更新対象のオブジェクトに代入・更新を行わない
- コールバックへ渡された値への参照は、コールバックの実行中に使う

##### 計算量

- 償却 $O(\log n)$。`modify` は `f` の実行時間を加える
- プールの再確保が生じる場合、その時点のノード数 $V$ に対して $O(V)$ を加える

#### get・prod・all_prod

```cpp
S get(int p) const
S prod(int l, int r) const
S all_prod() const
```

`get` は `p` 番目の値、`prod` は $[l,r)$ の積、`all_prod` は列全体の積を返す。空区間の積は `M::e()`。問い合わせによるノードの追加は $0$ 個。

##### 制約

- `get` は $0\leq p<n$
- `prod` は $0\leq l\leq r\leq n$

##### 計算量

- `get`・`prod` は $O(\log n)$
- `all_prod` は $O(1)$

#### prod_apply

```cpp
template <class X, class F>
X prod_apply(int l, int r, X x, F&& apply) const
```

初期値 `x` に $[l,r)$ の積を左から順に作用させる。[SegmentTree::prod_apply](segtree.md#prod_apply) と同じ作用・型の条件に従う。空区間では初期値を返し、コールバックの呼び出しは $0$ 回。各点が単位元の未構築部分は飛ばす。

コールバックの実行中は、このオブジェクトと、プールを共有する全ての版を更新・代入・`reserve` の対象にしない。

##### 制約

- $0\leq l\leq r\leq n$
- `apply(x, M::e()) == x`
- `apply(apply(x, a), b) == apply(x, M::op(a, b))`

##### 計算量

- 作用と結果の代入を $O(T)$ として $O(T\log n)$。引数の受け渡しと結果の返却にかかる時間を加える

#### max_right_ok・min_left_ok

```cpp
template <class G>
int max_right_ok(int l, const G& g) const
template <class G>
int min_left_ok(int r, const G& g) const
```

`max_right_ok` は `g(prod(l, R))` が `true` となる最大の $R\in[l,n]$ を返す。`min_left_ok` は `g(prod(L, r))` が `true` となる最小の $L\in[0,r]$ を返す。

##### 制約

- `max_right_ok` は $0\leq l\leq n$、`min_left_ok` は $0\leq r\leq n$
- `g(M::e()) == true`
- 固定した `l` から右へ端点を増やす、または固定した `r` から左へ端点を減らすとき、判定結果は `true` から `false` へ高々 $1$ 回だけ変わる
- 同じ値に対する判定結果は一定であり、判定中にこのオブジェクトを変更しない

##### 計算量

- `g` が $O(1)$ の場合 $O(\log n)$

#### 制約を緩めた区間操作

```cpp
prod_relaxed(l, r)
prod_apply_relaxed(l, r, x, apply)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../../utils/relaxed_range.md) に従う。端点は `i128`・`u128` を含む異なる整数型で渡せる。保持範囲との共通部分を処理し、逆転区間は空として扱う。

`prod_apply_relaxed` は空区間で初期値を返し、コールバックを呼ばない。初期値の型を明示する場合は、最初の型引数に指定する。

##### 計算量

- 端点の正規化は $O(1)$。その後の処理は対応する通常版と同じ

#### content

```cpp
vc<S> content() const
```

この版の列を返す。`LOCAL` の `dump(seg)` からも確認できる。

##### 計算量

- $O(n)$
