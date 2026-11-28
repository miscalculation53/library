このドキュメントには AI による作成・変更が含まれています。

## 概要

小さい文字集合の文字列・数列を扱う trie。各頂点の子を固定長配列で持つ。
根の頂点番号は $0$ で、新しい頂点は作成順に番号を付ける。問題ごとに付加する頂点属性は利用者側の配列などで管理できる。

`Trie<CHAR_NUM, FIRST = 0, M = MonoidAdd<ll>>` は、`FIRST` から始まる `CHAR_NUM` 種類の連続した値を扱う。
英小文字列には `Trie<26, 'a'>`、$0$ 始まりの数列には `Trie<sigma>` を使う。
大きい文字集合や疎な整数値には [SparseTrie](sparse_trie.md) を使う。方式の自動選択は行わない。

文字列・数列には `vector`、`array`、`basic_string`、`basic_string_view`、初期化リストなどを渡せる。要素型は `i128`・`u128` を含む整数型でよい。
`char`・`wchar_t`・`char16_t`・`char32_t`・`char8_t` は符号なしのコード単位値として扱う。`std::string` はバイト列として扱う。
文字型の C 配列は末尾の零を1個だけ除き、文字型のポインタは零終端文字列として扱う。`vector`・`array`・`string` に含まれる零は要素として保持する。

以前の数列を返す `to_string<C>` は `to_vector<C>` に変更した。`to_string` は文字列を返す。

`M` は文字列ごとの値を集約する可換モノイド。標準の `MonoidAdd<ll>` では値を登録個数として扱える。
[共通の検索・集約 API](trie_query.md) に、`get_node`、値の更新、接頭辞・辞書順の集約、順位・近傍検索、LCP、`to_rooted_tree` をまとめている。
経路の確保には `ensure_node`・`ensure_path`、値の登録には `add`・`set`・`modify` を使う。

## 使用例

```cpp
#include "string/trie.hpp"

Trie<26, 'a'> words;
auto path = words.ensure_path("abc");
assert(path.size() == 4 && path.front() == 0);
assert(words.to_string(path.back()) == "abc");
assert(words.ensure_node(string_view("ab")) == path[2]);
assert(words.child(path[1], 'b') == path[2]);
assert(!words.parent(0));
for (auto [c, u] : words.children(0))
  assert(c == 'a' && u == path[1]);

Trie<3> numbers;
int v = numbers.ensure_node<int>({2, 0, 1});
assert(numbers.to_vector<int>(v) == vc<int>({2, 0, 1}));
```

## 詳細なドキュメント

### Trie

#### コンストラクタ

```cpp
template <int CHAR_NUM, auto FIRST = 0, class M = MonoidAdd<ll>>
Trie()
```

根だけの trie を作る。

##### 制約

- `CHAR_NUM` は正
- `FIRST` は整数型の定数
- `FIRST` から始まる全要素を `FIRST` の型で表せること。文字型は符号なしのコード単位値で判定する

##### 計算量

- $O(\sigma)$。$\sigma$ は `CHAR_NUM`

#### reserve

```cpp
void reserve(int len)
```

`len` 頂点分の領域を確保する。頂点数・頂点番号は変わらない。

##### 制約

- $0\leq\mathrm{len}$

##### 計算量

- 現在の頂点数を $N$ として $O(N\sigma)$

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
template <class I = ll, class C>
optional<I> child(int v, C c) const
```

値 `c` に対応する子の頂点番号を返す。子が存在しなければ `nullopt`。
`c` には変換前の文字・整数をそのまま渡す。

##### 制約

- $0\leq v<N$
- `c` は `FIRST` から始まる `CHAR_NUM` 種類の値のいずれか

##### 計算量

- $O(1)$

#### children

```cpp
ChildRange children(int v) const
```

子を `(文字・要素, 子の頂点番号)` の組としてたどる range を返す。要素の小さい順に列挙する。
各要素の型は `pair<decltype(FIRST), int>`。`for (auto [c, u] : trie.children(v))` と書ける。
配列は作らず、trie を参照する。`begin()`・`end()` は input iterator を返し、組を値として取得する。
`empty()` で空かを調べ、`to_v()` で全要素を配列にコピーできる。
range を保持している間は trie を生存させる。走査中の値の更新と `reserve` は可能。
経路の追加・`clear`・代入・ムーブを行うと、取得済みの range とイテレータは無効になる。

##### 制約

- $0\leq v<N$
- 走査中は経路の追加・`clear`・代入・ムーブを行わない

##### 計算量

- range の取得とイテレータの前進1回は最悪 $O(\sigma)$
- `begin()`・`end()`・`empty()` は $O(1)$
- 全走査と `to_v()` は $O(\sigma)$

#### ensure_path・ensure_node

```cpp
template <class I = ll, class Sequence>
vc<I> ensure_path(const Sequence& s, int v = 0)
template <class I = ll, class C = ll>
vc<I> ensure_path(initializer_list<C> s, int v = 0)

template <class I = ll, class Sequence>
I ensure_node(const Sequence& s, int v = 0)
template <class I = ll, class C = ll>
I ensure_node(initializer_list<C> s, int v = 0)
```

頂点 `v` から始めて `s` を挿入する。既に存在する部分は共有する。
`ensure_path` は最初の `v` を含む長さ $\lvert s\rvert+1$ の頂点列、`ensure_node` は終点だけを返す。
空列では、それぞれ `{v}` と `v` を返す。

##### 制約

- $0\leq v<N$
- 全要素が `FIRST` から始まる `CHAR_NUM` 種類の値のいずれか
- `Sequence` はランダムアクセス可能で、要素数を取得できる文字列・数列。C 文字列も使用可能

##### 計算量

- 償却 $O(\lvert s\rvert\sigma)$

#### to_vector・to_string

```cpp
template <class C = ll>
vc<C> to_vector(int v) const
template <class C = char>
basic_string<C> to_string(int v) const
```

根から頂点 `v` までの文字・整数の列を復元する。`FIRST` を引く前の値を返す。
根では空の数列・文字列を返す。

##### 制約

- $0\leq v<N$
- 各要素を出力の要素型 `C` で表せること
- `to_string` の `C` は文字型

##### 計算量

- 復元する長さを $h$ として $O(h\sigma)$

## 共通の検索・集約 API

[文字列・数列をキーにした共通 API](trie_query.md) を参照。
値の配列は最初の更新時に確保する。構造だけを使う場合は、値の配列や辞書順検索用の索引を確保しない。
