このドキュメントには AI による作成・変更が含まれています。

## 概要

列の添字を値ごとに分類し、各添字列を昇順に保持する。内部では CSR を使う。

`GroupIndex grp(a)` は座標圧縮を行い、負数、大きい整数、文字列などをそのまま扱える。検索には元の値を指定する。`GroupIndexRaw grp(a)` は、小さい非負整数を直接 CSR の行番号に使う非圧縮版。どちらも値の型を引数から推論する。

どちらの版も、範囲 for で「値と添字列」の組を値の昇順に列挙できる。列挙するのは入力に出現した値だけ。

用途：

- 値ごとの処理（例：連結成分の番号から、頂点を成分ごとにまとめる）。
- ある値の出現位置の前後検索、出現回数の計算。

値の整数型には `i128`・`u128` も使える。

## 使用例

```cpp
vl a = {10000000000LL, -3, 10000000000LL, 7};
GroupIndex grp(a);
for (auto [value, indices] : grp)
{
  // (-3, {1}), (7, {3}), (10000000000, {0, 2}) の順
  for (auto i : indices) { /* a[i] == value */ }
}
auto is = grp.idxs(10000000000LL); // {0, 2}
ll count = grp.range_cnt(10000000000LL, 1, 4); // 1

vc<int> ids = {0, 2, 2, 5};
GroupIndexRaw dense(ids);
for (auto [value, indices] : dense)
{
  // (0, {0}), (2, {1, 2}), (5, {3}) の順
}
```

## 詳細なドキュメント

### GroupIndex

`GroupIndex<T = ll, bool compress = true, I = ll>` の `T` は値の型、`I` は添字列の要素と検索結果の型。`GroupIndex grp(a)` では `T` が自動で推論される。添字を `int` で保持する場合は `GroupIndex<T, compress, int>` と指定する。

`GroupIndexRaw<T = ll, I = ll>` は `GroupIndex<T, false, I>` を継承した非圧縮版。`GroupIndexRaw grp(a)` で `T` を推論でき、以下の関数をすべて同じように使える。添字を `int` で保持する場合は `GroupIndexRaw<T, int>` と指定する。

以降、入力の長さを $n$、値の種類数を $k$ とする。非圧縮版では $m = \max(a)+1$ とし、空列なら $m = 0$ とする。計算量は値の比較・コピーを $O(1)$ として記す。

#### コンストラクタ

```cpp
(1) GroupIndex()
(2) GroupIndex(const vc<T>& a)
```

- (1)：空の構造を作る。
- (2)：列 $a$ の添字を値ごとに分類する。

圧縮版は、値で安定ソートした添字列から CSR を直接構築する。整数型（`bool` を除き、`i128`, `u128` を含む）は基数ソートを使い、小さい列とその他の型は比較ソートを使う。

圧縮版の整数型（`bool` を除く）では、値域を分けた区間表で検索範囲を絞る。値の種類が少ない長い列では、出現位置のビット列と累積個数も併用する。これらの補助領域は全体で $O(n)$。

##### 制約

- `I` は符号付き整数型。
- `compress = true`：`T` は `<` と等値比較を使え、それらが整合する全順序を持つ。
- `compress = false`：`T` は整数型で、各要素は非負。$m$ に比例する配列を確保・走査できること。

##### 計算量

- (1)：$O(1)$
- (2)、圧縮版、固定ビット幅の整数型（`bool` を除く）：$O(n)$
- (2)、圧縮版、その他の型：$O(n \log n)$
- (2)、非圧縮版：$O(n+m)$

#### idxs

```cpp
auto idxs(const T& val) const
```

$a_i = \mathrm{val}$ である添字 $i$ を昇順に並べた、読み取り専用の CSR の行を返す。該当する添字がなければ空。`begin`, `end`, `size`, `empty`, `[]`, `front`, `back`, `content`, `to_v` を使える。

返された行は元の `GroupIndex` のデータを参照する。行を使う間は元のオブジェクトを保持する。

##### 計算量

- 圧縮版：$O(\log k)$
- 非圧縮版：$O(1)$

#### lt, leq, gt, geq

```cpp
(1) I lt_max(const T& val, int i) const
(2) I leq_max(const T& val, int i) const
(3) I gt_min(const T& val, int i) const
(4) I geq_min(const T& val, int i) const
(5) I lt_cnt(const T& val, int i) const
(6) I leq_cnt(const T& val, int i) const
(7) I gt_cnt(const T& val, int i) const
(8) I geq_cnt(const T& val, int i) const
(9) I range_cnt(const T& val, int l, int r) const
```

それぞれ次の値を返す。

- (1)：$\max \lbrace j < i \mid a_j = \mathrm{val} \rbrace$、左番兵は `-1`
- (2)：$\max \lbrace j \leq i \mid a_j = \mathrm{val} \rbrace$、左番兵は `-1`
- (3)：$\min \lbrace j > i \mid a_j = \mathrm{val} \rbrace$、右番兵は元の配列長 `n`
- (4)：$\min \lbrace j \geq i \mid a_j = \mathrm{val} \rbrace$、右番兵は元の配列長 `n`
- (5)：$\\# \lbrace j < i \mid a_j = \mathrm{val} \rbrace$
- (6)：$\\# \lbrace j \leq i \mid a_j = \mathrm{val} \rbrace$
- (7)：$\\# \lbrace j > i \mid a_j = \mathrm{val} \rbrace$
- (8)：$\\# \lbrace j \geq i \mid a_j = \mathrm{val} \rbrace$
- (9)：$\\# \lbrace l \leq j < r \mid a_j = \mathrm{val} \rbrace$

「$a_i = \mathrm{val}$ は何番目の $\mathrm{val}$ か」は (5) と一致する。

##### 制約

- (9)：$l \leq r$

左側の検索には `-1` を表せる符号付き整数型 `I` を使う。

##### 計算量

$\mathrm{val}$ の出現回数を $c$ として、

- 圧縮版：$O(\log k+\log c)$
- 非圧縮版：$O(\log c)$

#### size, empty

```cpp
I size() const
bool empty() const
```

`size()` は値の種類数 $k$、`empty()` は入力が空かを返す。

##### 計算量

- $O(1)$

#### begin, end

```cpp
Iterator begin() const
Iterator end() const
```

範囲 for で `for (auto [value, indices] : grp)` と書ける。入力に出現した値を昇順に列挙し、`indices` は `idxs(value)` と同じ読み取り専用の行を参照する。

イテレータと行を使う間は元の `GroupIndex` を保持する。代入により保持データを置き換えると、それまでのイテレータと行は無効になる。

##### 計算量

- `begin`, `end`、イテレータの参照・インクリメント：$O(1)$
- すべての組の列挙：$O(k)$
- 各添字列の中身も含めた全走査：$O(n+k)$

#### content

```cpp
vc<pair<T, vc<I>>> content() const
```

出現した値と、その値を持つ添字の列を返す。値・各添字列とも昇順となる。`GroupIndexRaw` でも出現した値だけを含む。

`LOCAL` 時の `dump(grp)` は、各組を `Group{ value= ..., indices= ... }` と表示する。`GroupIndexRaw` も同じ形式。

##### 計算量

- $O(n+k)$

#### to_csr, to_vv

```cpp
const CSR<I>& to_csr() const
vvc<I> to_vv() const
```

`to_csr()` は内部の CSR への参照、`to_vv()` はその内容のコピーを返す。

- 圧縮版：値を昇順に並べたときの $j$ 番目の値が第 $j$ 行に対応し、行数は $k$。
- 非圧縮版：値 $v$ が第 $v$ 行に対応し、行数は $m$。入力に出現しない値の行は空。

値と添字列の対応を扱う場合は、範囲 for が使える。

##### 計算量

- `to_csr()`：$O(1)$
- `to_vv()`、圧縮版：$O(n+k)$
- `to_vv()`、非圧縮版：$O(n+m)$

#### 制約を緩めた区間操作

```cpp
range_cnt_relaxed(val, l, r)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../utils/relaxed_range.md) に従い、保持範囲との共通部分を処理する。逆転区間は空として扱う。通常版の区間検査は維持する。

`range_cnt_relaxed(val, l, r)` は逆転区間で `0` を返す。通常版と同じく負の境界や元の配列長を超える境界も検索境界として受け取れる。

##### 計算量

端点の正規化は $O(1)$。正規化後の処理は対応する通常版と同じ。複数区間をまとめて受け取る関数は各区間を正規化する。
