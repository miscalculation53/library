このドキュメントには AI による作成・変更が含まれています。

## 概要

[Trie](trie.md) と [SparseTrie](sparse_trie.md) の共通 API。
文字列・数列をキーとして値を保持し、接頭辞、辞書順、順位、最長共通接頭辞に関する問い合わせを扱う。

`Trie<CHAR_NUM, FIRST = 0, M = MonoidAdd<ll>>` と `SparseTrie<C = ll, M = MonoidAdd<ll>>` の `M` は可換モノイド。
`S = M::S` を各キーの値とし、未更新のキーの値は `M::e()` とする。
以下の「和」は `M::op` による集約を表す。

経路を作る `ensure_node`・`ensure_path` と、値を変更する `add`・`set`・`modify` は役割を分ける。
例えば `ensure_node("abc")` は経路だけを作り、`add("abc", 1)` は `"abc"` の登録個数を1増やす。
以前の `insert`・`insert_last` は、それぞれ `ensure_path`・`ensure_node` に変更した。

各頂点は根からその頂点までの列を表す。キーそのものの値と、その部分木にあるキーの値の和を区別して保持する。
空列のキーは根 $0$ に対応する。値を `M::e()` に戻しても経路と頂点番号を保持する。

辞書順では、列の要素を元の整数値で比較し、ある列が別の列の真の接頭辞なら短い方を先に置く。
文字型のコード単位と C 文字列の扱いは [Trie](trie.md) を参照。
この共通 API の検索には登録範囲外の整数も渡せる。値を切り捨てて別のキーとして扱う変換は行わない。

### 登録個数の取り出し方

個数・存在・順位・LCP の問い合わせには、値から個数を取り出す関数 `cnt` を使う。
その返り値は `i128`・`u128` を含む整数型で、次を満たすものとする。

- `cnt(M::e()) == 0`
- `cnt(M::op(a, b)) == cnt(a) + cnt(b)`
- 各キーの個数は非負
- `cnt` の呼び出し中は trie の値や構造を変更しない

省略時は `Identity` を使う。標準の `MonoidAdd<ll>` では、個数そのものを値として保持できる。
個数と重みを両方使う場合は、例えばそれらの組を `S` とし、`cnt` で個数の成分を返す。
和の問い合わせは `cnt` に関係なく各キーの値を集約する。

登録個数の合計を $K$、問い合わせる列の長さを $m$ とすると、`sum_lcp` の結果は $Km$ 以下。
`cnt` の返り値型には、この量と計算途中の値が収まるものを選ぶ。
個数に関する他の集約値は $K$ 以下になる。
加算でまとめる整数成分については、キーごとの値の絶対値上限の総和が、その成分の型に収まれば十分。これは相殺を考慮しない保守的な十分条件である。

### 計算量の前提

頂点数を $N$、入力の長さを $m$、取得するキーの長さを $h$ とする。
比較、モノイド演算、値のコピー、`cnt`・判定関数の呼び出しを $O(1)$ とする。

値の配列は最初の更新時に $O(N)$ 時間・領域で確保する。
構造だけを使う場合は確保しない。
疎版では、辞書順の問い合わせや値の置換に必要な子の索引を、既存の [OrderedMapTree](../ds/bbst/ordered_map.md) で作る。
索引の初回構築は期待 $O(N\log N)$ 時間・$O(N)$ 領域。その後の子の検索・集約は期待対数時間で処理する。
コピーした trie ではこの索引を再構築する。値の配列のコピーは $O(N)$。
以下の各操作の計算量には、これらの初回費用と、新しい経路を作る費用を別途加える。

## 使用例

```cpp
#include "string/trie.hpp"

Trie<26, 'a'> words;
int v = words.ensure_node<int>("ab");
assert(words.get_node("ab") == v);
assert(!words.contains("ab"));

words.add("", 1);
words.add("ab", 2);
words.add("abc", 1);
assert(words.count("ab") == 2);
assert(words.prefix_count("ab") == 3);
assert(words.sum_lcp("abd") == 6);
assert(words.max_lcp("abd") == 2);
assert(words.longest_prefix("abd") == v);
assert(words.to_string(*words.kth_by(0)) == "");
assert(words.to_string(*words.kth_by(2)) == "ab");
assert(words.lt_sum("abc") == 3);
assert(words.to_string(*words.gt_min_by("ab")) == "abc");

auto tree = words.to_rooted_tree();
assert(tree.parent(v) == words.parent(v));
```

## 詳細なドキュメント

#### get_node

```cpp
optional<I> get_node<I = ll>(const Sequence& s, int v = 0) const
```

頂点 `v` から `s` をたどった先の頂点を返す。経路が途中で途切れたら `nullopt`。
空列では値 `v` を返す。値の登録個数が $0$ の頂点も取得できる。

##### 制約

- $0\le v<N$

##### 計算量

- 密版は $O(m)$、疎版は期待 $O(m)$

#### to_rooted_tree

```cpp
RootedTree to_rooted_tree() const
```

頂点番号を保ち、trie の親を使った根 $0$ の [RootedTree](../tree/rooted_tree.md) を返す。
返した木は trie から独立して保持できる。呼び出し後に追加した頂点は、次に取得する木へ反映される。

##### 計算量

- $O(N)$。返り値の使用領域も $O(N)$

#### get・get_at・subtree_sum・prefix_sum・all_sum

```cpp
S get(const Sequence& s) const
S get_at(int v) const
S subtree_sum(int v) const
S prefix_sum(const Sequence& s) const
S all_sum() const
```

`get` はキー `s` そのものの値、`get_at` は頂点 `v` のキーそのものの値を返す。
`subtree_sum` は頂点 `v` の部分木、`prefix_sum` は `s` を接頭辞に持つキー、`all_sum` は全キーの値の和を返す。
経路が存在しないキーの `get`・`prefix_sum` は `M::e()` を返す。

##### 制約

- 頂点を渡す場合は $0\le v<N$

##### 計算量

- 頂点指定と全体の取得は $O(1)$
- キー指定は密版 $O(m)$、疎版は期待 $O(m)$

#### set・add・modify

```cpp
void set(const Sequence& s, const S& x)
void add(const Sequence& s, const S& x)
void modify(const Sequence& s, const F& f)
void set_at(int v, const S& x)
void add_at(int v, const S& x)
void modify_at(int v, const F& f)
```

`set` は値を `x` に置換し、`add` は `M::op(現在値, x)` に置き換える。
`modify` は値への参照を `f` に渡し、`f` の終了後に集約値を更新する。
キー指定では必要な経路も作る。`_at` は既存の頂点を指定する。

`modify` で受け取った参照は、他のキーの更新・経路の追加・`reserve`・ムーブの後も有効。
保存した参照を直接変更した場合は、他の値更新・集約問い合わせの前に、同じキーへの `set`・`modify` または `_at` 版で集約値を更新する。
`clear`・破棄・別オブジェクトの代入は、元の値への参照を無効にする。

##### 制約

- `_at` の頂点は $0\le v<N$
- `modify`・`modify_at` の呼び出し中は、その trie 自体のコピー・`clear`・代入・move 元としての使用を行わない
- コールバックから値を更新する場合は、実行中のすべての `modify`・`modify_at` の対象と異なるキーを更新する
- コールバックは正常に戻ること
- 登録する要素は trie の文字集合・保持する整数型に収まること

##### 計算量

更新する頂点の深さを $h$ とする。

- 密版の `add` は $O(h)$、`set`・`modify` は $O(h\sigma)$
- 疎版の `add` は、子の索引の構築前は期待 $O(h)$、構築後は期待 $O(h\log N)$
- 疎版の `set`・`modify` は期待 $O(h\log N)$

#### contains・count・prefix_count

```cpp
bool contains(const Sequence& s, const F& cnt = Identity()) const
auto count(const Sequence& s, const F& cnt = Identity()) const
auto prefix_count(const Sequence& s, const F& cnt = Identity()) const
```

それぞれ `cnt(get(s)) > 0`、`cnt(get(s))`、`cnt(prefix_sum(s))` を返す。
`count`・`prefix_count` の結果型は、参照や型修飾を除いた `cnt` の返り値型。

##### 計算量

- 密版は $O(m)$、疎版は期待 $O(m)$

#### longest_prefix・max_lcp・sum_lcp

```cpp
optional<I> longest_prefix<I = ll>(const Sequence& s, const F& cnt = Identity()) const
optional<I> max_lcp<I = ll>(const Sequence& s, const F& cnt = Identity()) const
auto sum_lcp(const Sequence& s, const F& cnt = Identity()) const
```

`longest_prefix` は、`s` の接頭辞である登録文字列のうち最長のものの頂点を返す。
該当する登録文字列がなければ `nullopt`。空列が登録されていれば根 $0$ も有効な結果。

`max_lcp` は、登録文字列との最長共通接頭辞の長さの最大値を返す。
登録が空なら `nullopt`。登録があって一致する先頭要素がない場合は値 $0$ を返す。

`sum_lcp` は、各登録文字列との最長共通接頭辞の長さに、そのキーの登録個数を掛けた総和を返す。
結果型は、参照や型修飾を除いた `cnt` の返り値型。登録が空なら値 $0$。

##### 計算量

- 密版は $O(m)$、疎版は期待 $O(m)$

#### 辞書順の集約

```cpp
S lt_sum(const Sequence& s) const
S leq_sum(const Sequence& s) const
S geq_sum(const Sequence& s) const
S gt_sum(const Sequence& s) const
```

辞書順で `s` 未満・以下・以上・より大きいキーの値の和を、それぞれ返す。

##### 計算量

- 密版は $O(m\sigma)$、疎版は期待 $O(m\log N)$

#### 順位・近傍検索

```cpp
optional<I> kth_by<I = ll>(Count k, const F& cnt = Identity()) const
optional<I> min_element_by<I = ll>(const F& cnt = Identity()) const
optional<I> max_element_by<I = ll>(const F& cnt = Identity()) const
optional<I> lt_max_by<I = ll>(const Sequence& s, const F& cnt = Identity()) const
optional<I> leq_max_by<I = ll>(const Sequence& s, const F& cnt = Identity()) const
optional<I> geq_min_by<I = ll>(const Sequence& s, const F& cnt = Identity()) const
optional<I> gt_min_by<I = ll>(const Sequence& s, const F& cnt = Identity()) const
```

結果はいずれも該当するキーの頂点番号。
`kth_by` は各キーを登録個数分並べた辞書順の $0$ 始まりの $k$ 番目を返し、範囲外なら `nullopt`。
`Count` は `i128`・`u128` を含む整数型でよい。
近傍検索は `cnt` が正のキーを対象とし、名前どおりの大小関係で最小・最大のものを返す。
該当するキーがなければ `nullopt`。

##### 計算量

- 順位・最小・最大の取得は、密版 $O(h\sigma)$、疎版は期待 $O(h\log N)$
- 近傍検索は、密版 $O((m+h)\sigma)$、疎版は期待 $O((m+h)\log N)$

#### 辞書順の境界探索

```cpp
optional<I> max_right_ng<I = ll>(const Sequence& lower, const F& f) const
optional<I> min_left_ng<I = ll>(const Sequence& upper, const F& f) const
optional<I> max_right_ok_by<I = ll>(const Sequence& lower, const F& f, const Count& cnt = Identity()) const
optional<I> min_left_ok_by<I = ll>(const Sequence& upper, const F& f, const Count& cnt = Identity()) const
```

`max_right_ng` は `lower` 以上のキーの値を辞書順で累積し、`f` を初めて満たさなくなるキーの頂点を返す。
`min_left_ng` は `upper` 以下のキーを辞書順の逆順で累積して同様に求める。
条件を満たすまま終わった場合は `nullopt`。

`max_right_ok_by` は条件を満たすまま累積できたキーのうち、`cnt` が正の最後のキーの頂点を返す。
`min_left_ok_by` も逆順に同じ処理を行うため、累積できたキーのうち辞書順最小のものを返す。
対象となるキーがなければ `nullopt`。

##### 制約

- `f(M::e()) == true`
- 累積する方向に対し `f` が単調
- `cnt`・`f` の呼び出し中は trie の値や構造を変更しない

##### 計算量

入力境界の長さを $m$、探索で到達するキーの長さを $h$ とする。

- 密版は $O((m+h)\sigma)$、疎版は期待 $O((m+h)\log N)$
