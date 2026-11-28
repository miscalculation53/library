このドキュメントには AI による作成・変更が含まれています。

## 概要

$[0,n)$ の整数集合を64分木で管理する。64個のキーの有無を1ワードにまとめ、登録済みキーと未登録キーを検索するための情報を上の階層に持つ。

存在判定は $O(1)$、挿入・削除・隣接要素の検索は $O(\log_{64} n)$。値域全体のビット配列を確保するため、単独の集合で更新と隣接検索を繰り返す用途に向く。複数の疎な集合を併合する用途には [MeldableIntegerSetPool](meldable_integer_set.md) を使える。

隣接要素は、まずキーと同じワードを調べる。該当するビットが空なら、近い上位ワードを固定した深さまで調べる。さらに遠い範囲は根から境界をたどり、候補を含む部分木の端へ降りる。

隣接検索・区間列挙・`content` は、`included=false` を指定すると未登録キーを対象にする。未登録キーも値域 $[0,n)$ の中から取得する。区間を range-based for で走査する `range(l,r,included)` も使える。

以下では $H$ を階層数、$C$ を全階層のワード数とする。$H=O(\log_{64} n)$、$C=O(n/64)$。使用メモリは $O(C)$。

## 使用例

```cpp
FastIntegerSet st(1000);
st.insert(3);
st.insert(70);
assert(st.contains(3));
assert(st.size() == 2);
assert(st.geq_min(4) == 70);
assert(st.leq_max(69) == 3);
assert(st.geq_min(71) == st.universe_size());
assert(st.geq_min(3, false) == 4);
assert(st.lt_max(3, false) == 2);

for (int key : st) cout << key << '\n';
for (int key : st.range(3, 71)) cout << key << '\n';
for (int key : st.range(0, 5, false)) cout << key << '\n';
st.enumerate(0, 64, [&](int key) { cout << key << '\n'; });
st.enumerate(0, 5, [&](int key) { cout << key << '\n'; }, false);
```

## 詳細なドキュメント

### FastIntegerSet

#### コンストラクタ

```cpp
FastIntegerSet()
explicit FastIntegerSet(int n)
template <class F> FastIntegerSet(int n, const F& f)
```

デフォルト構築では値域が空になる。`FastIntegerSet(n)` は $[0,n)$ の空集合を作る。`FastIntegerSet(n,f)` は `f(i)` が真であるキーを登録する。

コピーは独立した集合を作る。ムーブ後の元の集合は空の値域になる。

##### 制約

- $0\leq n$
- `f(i)` は `bool` に変換可能な値を返す

##### 計算量

- デフォルト構築：$O(1)$
- 空集合の構築：$O(C)$
- `f` による構築：$O(n+C)$（`f` の評価を $O(1)$ とする）
- コピー構築：$O(C)$
- ムーブ構築：$O(1)$

#### universe_size / size / empty

```cpp
int universe_size() const
int size() const
bool empty() const
```

値域の大きさ `n`、登録したキーの個数、集合が空かを返す。

##### 計算量

- $O(1)$

#### contains / operator[]

```cpp
bool contains(int x) const
bool operator[](int x) const
```

`x` が登録されていれば `true` を返す。

##### 制約

- $0\leq x<n$

##### 計算量

- $O(1)$

#### insert / erase

```cpp
bool insert(int x)
bool erase(int x)
```

`insert` は `x` を登録し、新規登録なら `true` を返す。`erase` は `x` を削除し、登録されていた場合に `true` を返す。

##### 制約

- $0\leq x<n$

##### 計算量

- $O(H)$

#### 隣接検索 / min_element / max_element

```cpp
int geq_min(int x, bool included = true) const
int gt_min(int x, bool included = true) const
int leq_max(int x, bool included = true) const
int lt_max(int x, bool included = true) const
int min_element(bool included = true) const
int max_element(bool included = true) const
```

| 関数 | 返すキー | 該当するキーがない場合 |
|---|---|---|
| `geq_min(x)` | `x` 以上で最小 | `n` |
| `gt_min(x)` | `x` より大きいキーの最小 | `n` |
| `leq_max(x)` | `x` 以下で最大 | `-1` |
| `lt_max(x)` | `x` より小さいキーの最大 | `-1` |
| `min_element()` | 全体の最小 | `n` |
| `max_element()` | 全体の最大 | `-1` |

`included=true` は登録済みキー、`included=false` は未登録キーを対象にする。表の番兵はどちらでも同じ。`x` は値域の外でもよい。

##### 計算量

- $O(H)$

#### enumerate

```cpp
template <class F> void enumerate(int l, int r, const F& f, bool included = true) const
```

$[l,r)$ のキーのうち、`included=true` なら登録済みキー、`included=false` なら未登録キーを昇順に `f(key)` へ渡す。

コールバックから同じ集合の `insert`・`erase`・`clear` を呼べる。次のキーは、コールバックから戻った時点の集合で、直前に通知したキーより大きい対象キーの最小とする。直前のキー以下への更新は、それ以降の列挙に影響しない。キー引数を参照で受け取る場合は、その値を維持する。コールバックの実行中は、集合への代入・`swap`・ムーブを行わない。

##### 制約

- $0\leq l\leq r\leq n$

##### 計算量

- $O(H+kH)$。$k$ は列挙するキーの個数（`f` の実行時間を除く）

#### range

```cpp
Range range(int l, int r, bool included = true) const
```

$[l,r)$ のキーのうち、`included=true` なら登録済みキー、`included=false` なら未登録キーを昇順に走査する range を返す。元の集合を参照し、キーの配列は作らない。

`Range::begin()` と `Range::end()` は `const_iterator` を返す。空区間や対象のキーが空の場合は `begin() == end()`。range-based for と、イテレータ対を受け取るアルゴリズムで使える。`LOCAL` の `dump(range)` では対象のキーを確認できる。

元の集合は range とイテレータの使用中に生存させる。`insert`・`erase`・`clear` の後も range とイテレータを使える。イテレータが保持する現在のキーは更新後も維持し、次の `++` で、その時点の集合から現在のキーより大きい対象キーの最小を取得する。右端以上のキーは終端にする。

走査済みのキー以下への更新は、それ以降の走査に影響しない。現在のキーより大きい範囲への更新は、それ以降の走査に反映する。集合への代入・`swap`・ムーブ後は range とイテレータを取得し直す。

例えば、未登録の位置を一度ずつ登録し、その位置に対する処理を行える。

```cpp
FastIntegerSet one(1000);
auto f = [](int i) { cout << i << '\n'; };
for (int i : one.range(10, 20, false)) {
  one.insert(i);
  f(i);
}
```

range-based for のループ変数 `i` はキーのコピーなので、その変数を書き換えてもイテレータの位置は維持される。

##### 制約

- $0\leq l\leq r\leq n$

##### 計算量

- range の構築と `end`：$O(1)$
- `begin` とイテレータの `++`：$O(H)$
- 全体の走査：$O(H+kH)$。$k$ は実際に走査したキーの個数。ループ内で利用者が行う更新や処理の時間は除く

#### begin / end / cbegin / cend

```cpp
iterator begin() const
iterator end() const
const_iterator cbegin() const
const_iterator cend() const
```

キーを昇順に走査する入力イテレータを返す。`iterator` と `const_iterator` は同じ型で、参照すると `int` の値を返す。前置・後置 `++` と等値比較に対応する。

`insert`・`erase`・`clear` の後もイテレータを使える。現在のキーは更新後も維持し、次の `++` は更新後の集合から現在のキーより大きい登録済みキーを取得する。代入・`swap`・ムーブはイテレータを無効化する。

##### 計算量

- `begin` / `cbegin` / `++`：$O(H)$
- `end` / `cend` / 参照 / 比較：$O(1)$
- 全体の走査：$O(H+kH)$。$k$ は実際に走査したキーの個数。ループ内で利用者が行う更新や処理の時間は除く

#### content

```cpp
vc<int> content(bool included = true) const
```

`included=true` なら全登録済みキー、`included=false` なら全未登録キーを昇順の配列で返す。

##### 計算量

- $O(H+kH)$。$k$ は返すキーの個数

#### clear

```cpp
void clear()
```

全キーを削除する。値域と確保した容量は維持する。

##### 計算量

- $O(C)$

#### swap

```cpp
void swap(FastIntegerSet& other)
void swap(FastIntegerSet& a, FastIntegerSet& b)
```

値域、要素、確保した容量を交換する。

##### 計算量

- $O(1)$

#### 制約を緩めた区間操作

```cpp
enumerate_relaxed(l, r, f, included = true)
range_relaxed(l, r, included = true)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../utils/relaxed_range.md) に従い、保持範囲との共通部分を処理する。逆転区間は空として扱う。通常版の区間検査は維持する。

##### 計算量

端点の正規化は $O(1)$。正規化後の処理は対応する通常版と同じ。複数区間をまとめて受け取る関数は各区間を正規化する。
