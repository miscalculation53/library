このドキュメントには AI による作成・変更が含まれています。

## 概要

値つきの半開区間 $[l, r)$ を `set` で管理する。区間代入・削除、点の値の取得、点を含む区間や左右の区間の検索ができる。
保持する区間は互いに重ならず、接する同値の区間は自動的に併合する。

未登録の点の値は `dflt`。`dflt` を明示的に代入した区間も登録区間として保持する。
値なしの区間集合として使うときは、一定の値を `set` で登録し、`erase` で削除する。

更新時には、保持区間の追加・削除を `add` / `del` へ通知する形式と、実際に値が変わる部分だけを `change(l,r,old,now)` へ通知する形式を使える。両方の通知を併用する形式もある。

更新時に同値の隣接区間まで範囲を広げ、重なる区間を取り除いて、左右に残る部分と新しい区間を挿入する。
端点には比較だけを使うため、負の座標や整数型の最小値・最大値も扱える。

## 使用例

```cpp
#include "ds/interval_map.hpp"

IntervalMap<int> mp(-1);  // 値は int、座標は既定で ll、未登録の値は -1
mp.set(2, 5, 7);
mp.set(5, 8, 7);       // [2, 8): 7 に併合
assert(mp[3] == 7 && mp[8] == -1);

mp.erase(4, 6);          // [2, 4): 7 と [6, 8): 7 が残る
auto it = mp.get_it(3);
assert(it && (*it)->l == 2 && (*it)->r == 4 && (*it)->x == 7);
it = mp.geq_min_it(4);
assert(it && (*it)->l == 6);
assert((*mp.leq_max_it(3))->l == 2 && (*mp.geq_min_it(3))->l == 2);
assert(!mp.lt_max_it(3) && (*mp.gt_min_it(3))->l == 6);
assert((*mp.lt_max_it(4))->l == 2);  // 右端が 4 の区間は点 4 より左側。
dump(mp);               // 各区間を l, r, x の名前付きで表示

for (const auto &[l, r, x] : mp)
  cout << l << ' ' << r << ' ' << x << '\n';

IntervalMap<int, int> from_array(vc<int>{1, 1, 2, 2, 1});
// [0, 2): 1, [2, 4): 2, [4, 5): 1
```

コールバックで値ごとの総延長と区間数を管理する例。

```cpp
IntervalMap<int> mp;
map<int, i128> lengths;
ll segments = 0;
auto add = [&](ll l, ll r, int x) {
  lengths[x] += i128(r) - l;
  ++segments;
};
auto del = [&](ll l, ll r, int x) {
  lengths[x] -= i128(r) - l;
  --segments;
};
mp.set(0, 10, 3, add, del);
mp.set(4, 6, 5, add, del);
assert(lengths[3] == 8 && lengths[5] == 2 && segments == 3);
mp.erase(4, 6, add, del);
assert(lengths[5] == 0 && segments == 2);
```

最初はすべて0とし、0から1に変わる添字だけを列挙する例。

```cpp
IntervalMap<int> bits;
vc<ll> changed;
auto change = [&](ll l, ll r, int old, int now) {
  assert(old == 0 && now == 1);
  for (ll i = l; i < r; ++i) changed.eb(i);
};
bits.set(2, 5, 1, change);
bits.set(4, 7, 1, change);
bits.set(3, 6, 1, change);
assert((changed == vc<ll>{2, 3, 4, 5, 6}));
```

## 詳細なドキュメント

### IntervalMap

`T` は値の型、`I` は端点の型。以降、$m$ は保持する区間数とする。
計算量は端点・値の比較とコピー、およびコールバック1回を $O(1)$ として記す。

#### コンストラクタ

```cpp
template <class T, class I = ll>
explicit IntervalMap(const T& dflt = T())
IntervalMap(const vc<T>& a, const T& dflt = T())
```

- 第1形式：空の区間集合を作る。
- 第2形式：各 $[i, i+1)$ に `a[i]` を登録し、連続する同値の区間を併合する。登録範囲は $[0, \lvert a\rvert)$。

`dflt` は未登録の点を `get` / `operator[]` で取得した際の値。

##### 制約

- `I` はコピー・代入ができ、`operator<` が端点に全順序を与える。
- `T` はコピーができ、`operator==` が同値関係を与える。
- `dflt` を省略するときは `T()` が有効である。
- 配列から作るときは、`I` への変換で $0, \ldots, \lvert a\rvert$ の添字を正確に表現できる。

##### 計算量

- 第1形式：$O(1)$
- 第2形式：$O(\lvert a\rvert)$

#### get / operator[]

```cpp
T get(const I p) const
T operator[](const I p) const
```

点 `p` の値をコピーして返す。未登録なら `dflt` を返す。

##### 計算量

- $O(\log m)$

#### get_it / leq_max_it / geq_min_it / lt_max_it / gt_min_it

```cpp
optional<iterator> get_it(const I p) const
optional<iterator> leq_max_it(const I p) const
optional<iterator> geq_min_it(const I p) const
optional<iterator> lt_max_it(const I p) const
optional<iterator> gt_min_it(const I p) const
```

区間 $[l, r)$ と点 `p` の位置関係で検索し、該当する区間のイテレータを返す。各条件は次のとおり。最初・最後は左端の昇順を基準にする。

| メソッド | 返す区間 |
| --- | --- |
| `get_it(p)` | $l \leq p < r$ を満たす区間 |
| `leq_max_it(p)` | $l \leq p$ を満たす最後の区間 |
| `geq_min_it(p)` | $p < r$ を満たす最初の区間 |
| `lt_max_it(p)` | $r \leq p$ を満たす最後の区間 |
| `gt_min_it(p)` | $p < l$ を満たす最初の区間 |

各メソッドは、該当する区間がなければ `nullopt` を返す。
`leq_max_it` / `geq_min_it` は `p` を含む区間を優先し、未登録の点ではそれぞれ左側の最後・右側の最初の区間を返す。
`lt_max_it` / `gt_min_it` は区間全体が `p` より左側・右側にあるものを返す。半開区間なので、`r == p` の区間は左側に含める。
これらは区間の検索であり、区間内部の `p` より小さい点や大きい点を取得する操作とは区別する。

要素は公開メンバ `I l, r; T x;` を持つ `Segment`。
`iterator` は `set` の `const_iterator` で、値ありの検索結果 `result` に対し、`(*result)->l`, `(*result)->r`, `(*result)->x` から区間と値を取得できる。

##### 計算量

- $O(\log m)$

#### set

```cpp
void set(I l, I r, T x)
template <class Add, class Del>
void set(I l, I r, T x, Add&& add, Del&& del)
```

$[l, r)$ の値を `x` にし、左右で接する同値の区間と併合する。
`x == dflt` の場合も区間を登録する。`l == r` の場合は状態を保ち、コールバックも呼ばない。
`x` は値渡しなので、`mp.set(l, r, it->x)` の形でも使える。

コールバック付きの形式は、削除する区間全体に `del(l, r, x)`、追加する区間全体に `add(l, r, x)` を呼ぶ。
部分的な上書きでは元の区間全体を削除扱いにし、左右に残る部分を追加扱いにする。併合相手も削除扱いにする。
たとえば `[0, 10): A` のうち `[3, 7)` を `B` に変えると、`del(0, 10, A)` と、`add(0, 3, A)`, `add(7, 10, A)`, `add(3, 7, B)` を呼ぶ。

これにより、更新完了後には任意の区間ごとの寄与 $\sum f(l, r, x)$ を維持できる。
同値の再代入でも追加・削除を通知することがある。通知順序への依存を避け、各通知を差分として処理する。
構築済みのオブジェクトに外部集計を付けるときは、最初に全区間を走査して集計を初期化する。

##### 制約

- $l \leq r$
- `add`, `del` は `(const I&, const I&, const T&)` で呼び出せる。引数の参照は呼び出し中に使用する。
- コールバックは正常に戻り、その中で同じ `IntervalMap` を変更しない。

##### 計算量

$k$ を削除扱いにする既存区間数として、

- 償却 $O(\log m + k)$

1回の操作で作る区間は高々3個。空の状態から $q$ 回の `set` / `erase` を行う合計時間は $O(q \log q)$。

#### erase

```cpp
void erase(I l, I r)
template <class Add, class Del>
void erase(I l, I r, Add&& add, Del&& del)
```

$[l, r)$ を未登録に戻す。外側の部分は元の値のまま保持する。
部分的な削除で残る区間があるため、コールバック付きの形式は `add` と `del` の両方を受け取る。
コールバックの規約と空区間の扱いは `set` と同じ。

##### 制約

- `set` と同じ。

##### 計算量

- 削除扱いにする既存区間数を $k$ として、償却 $O(\log m + k)$

#### set / erase（値変更通知）

```cpp
template <class Change>
void set(I l, I r, T x, Change&& change)
template <class Change>
void erase(I l, I r, Change&& change)

template <class Add, class Del, class Change>
void set(I l, I r, T x, Add&& add, Del&& del, Change&& change)
template <class Add, class Del, class Change>
void erase(I l, I r, Add&& add, Del&& del, Change&& change)
```

対応する `set` / `erase` と同じ更新を行い、実際に値が変わる部分区間を `change(L,R,old,now)` へ渡す。`set` の `now` は代入する `x`、`erase` の `now` は既定値 `dflt`。未登録部分の `old` も `dflt` とする。

- 各通知は $l\leq L<R\leq r$ と `!(old == now)` を満たす。
- 通知する区間は互いに重ならず、左から順に渡す。各通知内の旧値と新値は一定。同じ旧値を持つ隣接部分が複数の通知に分かれることがある。
- 同値の再代入、分割後も元の値を維持する部分、併合によって元の更新範囲の外側に広がった部分は、値変更通知の対象から除く。
- `dflt` の明示的な登録や、その区間の削除も通常どおり行う。その前後で値が等しければ、`change` の呼び出しは省く。
- 空区間では、いずれのコールバックも呼ばない。

`add` / `del` を併用する形式では、保持区間の追加・削除も従来の規約で通知する。昇順の保証は `change` 同士の順序についてのものとする。

コールバックはコピーせず、渡されたオブジェクトを参照して呼び出す。同じオブジェクトを複数の通知に渡すこともできる。
通知は更新の途中に行うため、更新内容は通知引数から取得する。区間構成と各点の値が確定するのは、更新操作から戻った時点とする。

##### 制約

- $l\leq r$
- `change` は `(const I&, const I&, const T&, const T&)` で呼び出せる。引数の参照は呼び出し中に使用する。
- `add` / `del` の条件は、対応する既存の形式と同じ。
- コールバックは正常に戻り、その中で同じ `IntervalMap` を変更しない。

##### 計算量

- 削除扱いにする既存区間数を $k$ として、償却 $O(\log m+k)$

構築後の初期区間数を $m_0$、更新回数を $q$ とすると、更新処理の合計時間は $O(m_0+q\log(m_0+q))$、値変更通知の総数は $O(m_0+q)$。1回の更新が追加する区間は高々3個で、削除する区間の総数は高々 $m_0+3q$。未登録部分の通知数も、削除する区間数と更新回数に比例する。

コールバックで各添字を列挙する場合や、別のデータ構造を更新する場合は、その実行時間を加える。

#### empty / begin / end

```cpp
bool empty() const
iterator begin() const
iterator end() const
```

`empty` は区間集合が空かを返す。`begin` / `end` で左端の昇順に列挙できる。
更新時に削除扱いになった区間のイテレータ・参照は無効になる。それ以外の区間を指すものは有効。

##### 計算量

- 各操作 $O(1)$。全区間の列挙は $O(m)$。

#### content

```cpp
vc<tuple<I, I, T>> content() const
```

登録区間を `(l, r, x)` の列にして、左端の昇順に返す。デバッグ出力用。
返り値はコピーなので、取得後も保持できる。空の区間集合には空の列を返す。

`LOCAL` 時の `dump(mp)` は、各区間を `Interval{ l= ..., r= ..., x= ... }` と表示する。`x` は区間内の各点の値。

##### 計算量

- $O(m)$

#### 制約を緩めた区間操作

```cpp
erase_relaxed(l, r)
erase_relaxed(l, r, change)
erase_relaxed(l, r, add, del)
erase_relaxed(l, r, add, del, change)
set_relaxed(l, r, x)
set_relaxed(l, r, x, change)
set_relaxed(l, r, x, add, del)
set_relaxed(l, r, x, add, del, change)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../utils/relaxed_range.md) に従い、保持範囲との共通部分を処理する。逆転区間は空として扱う。通常版の区間検査は維持する。

`IntervalMap` の座標には有限の上下限を設けないため、端点の切り詰めは行わない。$l<r$ なら指定区間全体を処理し、それ以外はコールバックも呼ばず状態を維持する。通知の内容と条件は対応する通常版と同じ。

##### 計算量

端点の正規化は $O(1)$。正規化後の処理は対応する通常版と同じ。複数区間をまとめて受け取る関数は各区間を正規化する。
