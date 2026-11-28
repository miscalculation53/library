このドキュメントには AI による作成・変更が含まれています。

## 概要

大きい文字集合の文字列・数列を扱う trie。
全辺を1個の [HashMap](../ds/hash_map.md) に格納し、存在する子だけを保持する。文字種数や値の連続性を指定する必要はない。
根の頂点番号は $0$ で、頂点は作成順に番号を付ける。
頂点数を $N$、`reserve` に指定した頂点数の最大値を $R$（未使用なら $0$）とすると、使用領域は $O(N+R)$。

`SparseTrie<C = ll, M = MonoidAdd<ll>>` の `C` は文字・数列の要素を保持する整数型で、`i128`・`u128` も使える。
文字列には `SparseTrie<char>`、整数列には `SparseTrie<ll>` などを使う。
小さい連続した文字集合には [Trie](trie.md) を使う。方式の自動選択は行わない。

文字列・数列の入力形式と文字型のコード単位の扱いは [Trie](trie.md) と同じ。
`char` は $0$ から $255$ のコード単位を保持し、負の整数とは区別する。整数型の異なる入力も、値が `C` に収まればそのまま使える。

`M` は文字列ごとの値を集約する可換モノイド。標準の `MonoidAdd<ll>` では値を登録個数として扱える。
[共通の検索・集約 API](trie_query.md) に、`get_node`、値の更新、接頭辞・辞書順の集約、順位・近傍検索、LCP、`to_rooted_tree` をまとめている。
経路の確保には `ensure_node`・`ensure_path`、値の登録には `add`・`set`・`modify` を使う。

## 使用例

```cpp
#include "string/sparse_trie.hpp"

SparseTrie<char> words;
auto path = words.ensure_path("abc");
assert(words.to_string(path.back()) == "abc");
assert(words.child(path[1], 'b') == path[2]);
assert(!words.child(0, 'z'));
for (auto [c, u] : words.children(0))
  assert(c == 'a' && u == path[1]);

SparseTrie<i128> numbers;
vc<i128> a{-(i128(1) << 90), 7, i128(1) << 100};
int v = numbers.ensure_node<int>(a);
assert(numbers.to_vector(v) == a);
```

## 詳細なドキュメント

### SparseTrie

#### コンストラクタ

```cpp
template <class C = ll, class M = MonoidAdd<ll>>
SparseTrie()
```

根だけの trie を作る。

##### 制約

- `C` は整数型

##### 計算量

- $O(1)$

#### reserve

```cpp
void reserve(int len)
```

`len` 頂点分の頂点配列と辺のハッシュ表の領域を確保する。

##### 制約

- $0\leq\mathrm{len}$

##### 計算量

- 現在の頂点数を $N$ として期待 $O(N+\mathrm{len})$

#### num_of_vertices

```cpp
I num_of_vertices<I = ll>() const
```

頂点数を返す。

##### 計算量

- $O(1)$

#### parent

```cpp
optional<I> parent<I = ll>(int v) const
```

親の頂点番号を返す。根では `nullopt`。

##### 制約

- $0\leq v<N$

##### 計算量

- $O(1)$

#### child

```cpp
template <class I = ll, class D>
optional<I> child(int v, D c) const
```

値 `c` に対応する子の頂点番号を返す。存在しない場合や `c` を `C` で表せない場合は `nullopt`。
変換前の値を比較し、異なる整数値を同じキーとして扱わない。

##### 制約

- $0\leq v<N$
- `D` は整数型

##### 計算量

- 期待 $O(1)$

#### children

```cpp
ChildRange children(int v) const
```

子を `(文字・要素, 子の頂点番号)` の組としてたどる range を返す。列挙順は未規定。
各要素の型は `pair<C, int>`。`for (auto [c, u] : trie.children(v))` と書ける。
配列は作らず、trie を参照する。`begin()`・`end()` は input iterator を返し、組を値として取得する。
`empty()` で空かを調べ、`to_v()` で全要素を配列にコピーできる。
range を保持している間は trie を生存させる。走査中の値の更新と `reserve` は可能。
経路の追加・`clear`・代入・ムーブを行うと、取得済みの range とイテレータは無効になる。

##### 制約

- $0\leq v<N$
- 走査中は経路の追加・`clear`・代入・ムーブを行わない

##### 計算量

- range の取得・`begin()`・`end()`・`empty()`・イテレータの前進は $O(1)$
- 全走査と `to_v()` は子の個数を $d$ として $O(d)$

#### ensure_path・ensure_node

```cpp
template <class I = ll, class Sequence>
vc<I> ensure_path(const Sequence& s, int v = 0)
template <class I = ll, class D = C>
vc<I> ensure_path(initializer_list<D> s, int v = 0)

template <class I = ll, class Sequence>
I ensure_node(const Sequence& s, int v = 0)
template <class I = ll, class D = C>
I ensure_node(initializer_list<D> s, int v = 0)
```

頂点 `v` から `s` を挿入する。
`ensure_path` は最初の `v` を含む頂点列、`ensure_node` は終点だけを返す。
空列では、それぞれ `{v}` と `v` を返す。

##### 制約

- $0\leq v<N$
- 各要素を `C` で表せること
- `Sequence` はランダムアクセス可能で、要素数を取得できる文字列・数列。C 文字列も使用可能

##### 計算量

- 期待償却 $O(\lvert s\rvert)$

#### to_vector・to_string

```cpp
template <class D = C>
vc<D> to_vector(int v) const
template <class D = char>
basic_string<D> to_string(int v) const
```

根から頂点 `v` までの元の要素列を復元する。根では空の数列・文字列を返す。

##### 制約

- $0\leq v<N$
- 各要素を出力の要素型 `D` で表せること
- `to_string` の `D` は文字型

##### 計算量

- 復元する長さを $h$ として $O(h)$

#### コピー・ムーブ

コピーした trie への追加は、コピー元へ影響しない。ムーブでは頂点番号を引き継ぐ。

##### 計算量

- コピーは $O(N+R)$、ムーブは $O(1)$

## 共通の検索・集約 API

[文字列・数列をキーにした共通 API](trie_query.md) を参照。
値の配列は最初の更新時に確保する。構造だけを使う場合は、値の配列や辞書順検索用の索引を確保しない。
