このドキュメントには AI による作成・変更が含まれています。

## 概要

大きい文字集合の文字列・数列に対する Aho–Corasick 法。
[SparseTrie](sparse_trie.md) に failure link と永続化した遷移表を追加する。
文字種数を事前に指定せず、文字・整数を元の値のまま渡せる。

`SparseAhoCorasick<C = ll>` の `C` は文字・数列の要素を保持する整数型。文字列には `char`、整数列には `ll`・`i128`・`u128` などを使う。
文字列・数列の集合と、既存の `SparseTrie<C>` の両方から構築できる。
文字型のコード単位や C 文字列の扱いは [Trie](trie.md) と同じ。

頂点数を $N$、登録された異なる要素の個数を $\sigma$ とする。
各頂点の遷移表は failure link の行き先の版を共有し、実在する子に対応する箇所だけを上書きする。
根からの遷移は全状態で共有する長さ $\sigma$ の配列に保存する。永続化した表で未設定の要素は、その共通配列の遷移先を使う。
座標圧縮には [CoordinateCompression](../ds/coordinate_compression.md)、版の共有と一点取得・一点更新には [PersistentSegmentTree](../ds/segtree/persistent_segtree.md) を使う。
遷移表の使用領域は $O(N\log\sigma)$。

`next` は任意の状態から最悪 $O(\log\sigma)$。連続走査に限った償却評価に依存しない。
小さい文字集合で最悪 $O(1)$ の遷移が必要な場合は [AhoCorasick](aho_corasick.md) を使う。
パターンの終点や付加情報は利用者側で管理する。

## 使用例

```cpp
#include "string/sparse_aho_corasick.hpp"

SparseAhoCorasick<char> words(vstr{"abc", "bc"});
int v = 0;
for (char c : string("abc")) v = words.next<int>(v, c);
assert(words.trie.to_string(v) == "abc");
assert(words.trie.to_string(*words.failure(v)) == "bc");
assert(words.next(v, 'z') == 0);

auto tree = words.failure_tree();
assert(tree.parent(v) == words.failure<int>(v));

SparseTrie<i128> trie;
int terminal = trie.ensure_node<int>({i128(1) << 90, i128(-7)});
SparseAhoCorasick<i128> numbers(std::move(trie));
assert(numbers.trie.to_vector(terminal) == vc<i128>({i128(1) << 90, -7}));
```

## 詳細なドキュメント

### SparseAhoCorasick

#### コンストラクタ

```cpp
template <class C = ll>
SparseAhoCorasick()
template <class Collection>
SparseAhoCorasick(const Collection& strs)
template <class Sequence = vc<C>>
SparseAhoCorasick(initializer_list<Sequence> strs)
explicit SparseAhoCorasick(SparseTrie<C> source)
```

引数なしでは根だけのオートマトンを作る。
集合を渡した場合は、入力順に trie へ挿入して構築する。
`SparseAhoCorasick<char> ac({"abc", "bc"});` や `SparseAhoCorasick<ll> ac({{10, -3}, {-3}});` と書ける。

既存の trie を渡す場合は、その頂点番号を引き継ぐ。左辺値ではコピーし、`std::move` で渡すと所有権を引き継ぐ。
圧縮された形で trie が入力される場合も、各親から1要素ずつ `ensure_node` で追加した trie を渡せる。

##### 制約

- `C` は整数型
- 各要素を `C` で表せること

##### 計算量

文字列・数列の長さの総和を $M$ とする。

- 集合からの構築は期待 $O(M+N\log\sigma)$
- 既存の trie からの構築処理は $O(N\log\sigma)$。左辺値で渡す場合は trie のコピー費用を加える
- 引数なしは $O(1)$

#### trie

```cpp
SparseTrie<C> trie
```

パターンを登録した trie。子・親・頂点数の取得や列の復元に使える。
構築後は読み取りに使い、頂点・辺の追加や代入は行わない。

#### failure

```cpp
optional<I> failure<I = ll>(int v) const
```

頂点 `v` が表す列の真の接尾辞のうち、trie に存在する最長のものを表す頂点を返す。
根では `nullopt`、根へ向かう failure link では値 $0$ を返す。

##### 制約

- $0\leq v<N$

##### 計算量

- $O(1)$

#### failure_tree

```cpp
RootedTree failure_tree() const
```

failure link の行き先を親とする [RootedTree](../tree/rooted_tree.md) を返す。
根は $0$ で、頂点番号は AC・trie と共通。根以外の頂点 `v` の親は `failure(v)` と一致する。
返した木は AC から独立して保持できる。呼び出すたびに木を構築し、返り値の使用領域は $O(N)$。

##### 計算量

- $O(N)$

#### next

```cpp
template <class I = ll, class D>
I next(int v, D c) const
```

頂点 `v` が表す列に値 `c` を追加したとき、trie に存在する最長の接尾辞を表す頂点を返す。
未登録の要素や `C` で表せない整数を渡した場合は根 $0$ を返す。

##### 制約

- $0\leq v<N$
- `D` は整数型

##### 計算量

- 最悪 $O(\log\sigma)$

## 参考文献

- [2023 ICPC 南京 J — Suffix Structure](https://codeforces.com/gym/104821/problem/J) と [公式解説の40枚目](https://codeforces.com/gym/104821/attachments/download/23217/nanjing_2023_editorial.pdf#page=40)：大きい文字集合の AC を永続セグ木で管理する出題例。
