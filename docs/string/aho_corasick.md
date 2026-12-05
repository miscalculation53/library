このドキュメントには AI による作成・変更が含まれています。

## 概要

trie に failure link を追加する。根以外の頂点 $s$ の failure link は、trie に存在する $s$ の真の接尾辞のうち最長のものを表す頂点へ向かう（頂点と文字列を同一視する）。加えて、$\mathrm{nxt}[s][c]$ という配列も持つ。これは $s$ から始めて、$c$ 番目の子がない間は failure link をたどり、$c$ 番目の子がある頂点が見つかったらその子を返すものである。

Wikipedia の図が参考になりそう https://ja.wikipedia.org/wiki/%E3%82%A8%E3%82%A4%E3%83%9B%E2%80%93%E3%82%B3%E3%83%A9%E3%82%B7%E3%83%83%E3%82%AF%E6%B3%95

このライブラリの仕様について：`AhoCorasick<CHAR_NUM, FIRST>` は `FIRST` から始まる `CHAR_NUM` 種類の値を扱う。
文字列の集合・数列の集合・既存の `Trie<CHAR_NUM, FIRST>` から構築できる。
大きい文字集合には [SparseAhoCorasick](sparse_aho_corasick.md) を使う。

#### 求め方

文字列の長さ順（BFS 順）に求める。$\mathrm{fail}[s + c]$ を求めたいときは、$\mathrm{fail}[s], \mathrm{fail}[\mathrm{fail}[s]], \mathrm{fail}[\mathrm{fail}[\mathrm{fail}[s]]], \dots$ のうち $c$ 番目の子が存在する最初のものを $t$ として、$\mathrm{fail}[s + c] = t + c$ となる。$t$ を探すのに while ループを用いても実は間に合っているようなのだが、より計算量解析が自明なのは $\mathrm{nxt}$ も同時に計算する方法である。$s + c$ が存在するときは $\mathrm{nxt}[s][c] = s + c, \mathrm{fail}[s + c] = \mathrm{nxt}[\mathrm{fail}[s]][c]$ であり、存在しないときは $\mathrm{nxt}[s][c] = \mathrm{nxt}[\mathrm{fail}[s]][c]$ となる（ただし根は適当に場合分けする）。

#### 使い方

次の事実が重要：
- パターン $T_1, \dots, T_Q$ から trie と failure link を構築しておいたとする
- パターン $T_j$ に対応するノードを $u_j$ とする
- $S$ に従って $\mathrm{nxt}$ でノードを辿る過程で到達するノードを $v_i$ とする
- $u_j$ が $v_i$ の祖先であるとき、$T_j$ の出現回数に $1$ 寄与する

たとえば次の問題が解ける：

> https://atcoder.jp/contests/abc362/tasks/abc362_g
>
> 文字列 $S$ および $T_1, \dots, T_Q$ が与えられる。各 $T_i$ が $S$ の中に連続部分文字列として現れる回数を求めよ。

ノードに訪れるたびに根からのパスに加算することになる

オフラインなので、「ノードを訪れた回数を記録 → ボトムアップな木 DP」で OK

> https://atcoder.jp/contests/abc268/tasks/abc268_h
>
> 文字列 $S$ および $T_1, \dots, T_Q$ が与えられる。$S$ の $1$ 文字を選んで `*` に書き換える操作を行って、どの $T_i$ も $S$ の中に現れないようにしたい。操作回数の最小値を求めよ。

「$T_i$ が $S$ に現れないために訪れてはいけないノード」をトップダウンな木 DP で前計算できる（各パターンについて部分木に加算）

この問題では、訪れてはいけないノードに訪れたタイミングで `*` に書き換え、根に戻る

## 使用例

```cpp
#include "string/aho_corasick.hpp"

AhoCorasick<26, 'a'> ac(vstr{"ab", "b"});
int v = ac.next<int>(ac.next<int>(0, 'a'), 'b');
assert(ac.trie.to_string(v) == "ab");
assert(ac.trie.to_string(*ac.failure(v)) == "b");

auto tree = ac.failure_tree();
assert(tree.parent(v) == ac.failure<int>(v));

Trie<3, 0> trie;
int terminal = trie.ensure_node<int>({2, 0, 1});
AhoCorasick<3, 0> numbers(std::move(trie));
assert(numbers.trie.to_vector<int>(terminal) == vc<int>({2, 0, 1}));
```

## 詳細なドキュメント

### AhoCorasick

#### コンストラクタ

```cpp
template <int CHAR_NUM, auto FIRST>
AhoCorasick()
template <class Collection>
AhoCorasick(const Collection& strs)
template <class Sequence = vc<ll>>
AhoCorasick(initializer_list<Sequence> strs)
explicit AhoCorasick(Trie<CHAR_NUM, FIRST> source)
```

引数なしでは根だけのオートマトンを作る。
文字列・数列の集合を渡した場合は、入力順に trie へ挿入して構築する。
初期化リストでは `AhoCorasick<26, 'a'> ac({"ab", "b"});` や `AhoCorasick<3, 0> ac({{0, 1}, {1}});` と書ける。

既存の trie を渡す場合は、その頂点番号を引き継ぐ。左辺値では trie をコピーし、`std::move` で渡すと所有権を引き継ぐ。

##### 制約

- `CHAR_NUM`・`FIRST`・各要素は [Trie](trie.md) の制約を満たすこと

##### 計算量

文字列・数列の長さの総和を $M$、頂点数を $N$ とする。

- 集合からの構築は $O(M+N\sigma)$
- 既存の trie からの構築は $O(N\sigma)$
- 引数なしは $O(\sigma)$

#### trie

```cpp
Trie<CHAR_NUM, FIRST> trie
```

パターンを登録した trie。子・親・頂点数の取得や列の復元に使える。
構築後は読み取りに使い、頂点・辺の追加や代入は行わない。

#### failure

```cpp
optional<I> failure<I = ll>(int v) const
```

頂点 `v` の表す列の真の接尾辞のうち、trie に存在する最長のものを表す頂点を返す。
根では `nullopt`、根へ向かう failure link では値 $0$ を返す。

なお、`RootedTree` と組み合わせて

```cpp
#include "tree/rooted_tree.hpp"

int n = aho.trie.num_of_vertices();
RootedTree tree(n, GEN_VEC(n, i, aho.failure(i).value_or(-1)));
```
のようにすると failure link のみからなる木が作れる。failure link は子から親への辺として描かれることが多いが、`RootedTree` の辺は親から子への辺として管理されることに注意。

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
template <class I = ll, class C>
I next(int v, C c) const
```

頂点 `v` が表す列に値 `c` を追加したとき、trie に存在する最長の接尾辞を表す頂点を返す。
空列だけが該当する場合は根 $0$ を返す。`c` は元の文字・整数のまま渡す。

##### 制約

- $0\leq v<N$
- `c` は `FIRST` から始まる `CHAR_NUM` 種類の値のいずれか

##### 計算量

- 最悪 $O(1)$

## 参考文献

- [Wikipedia: エイホ–コラシック法](https://ja.wikipedia.org/wiki/%E3%82%A8%E3%82%A4%E3%83%9B%E2%80%93%E3%82%B3%E3%83%A9%E3%82%B7%E3%83%83%E3%82%AF%E6%B3%95)：failure link と遷移の説明。
