このドキュメントには AI による作成・変更が含まれています。

## 概要

テンプレート（二分探索）

## 使用例

```cpp
#include "template/template_all_but_modint.hpp"

vc<int> a{1, 3, 3, 7};
assert(LB(a, 3) == 1 && UB(a, 3) == 3);
assert(range_cnt(a, 2, 7) == 2);
auto [ok, ng] = binsearch([](ll x) { return x * x <= 30; }, 0, 10);
assert(ok == 5 && ng == 6);
auto index = leq_max(a, 2);
assert(index == 0 && a[index] == 1);
assert(lt_max(a, 1) == -1 && geq_min(a, 8) == a.size());
set<int> values{0, 3};
auto it = geq_min(values, 0);
assert(it && **it == 0);
assert(!gt_min(values, 3));
```

## 詳細なドキュメント

#### LB, UB

```cpp
(1) U=ll LB(V v, T val, Comp comp, Proj proj)
(2) U=ll UB(V v, T val, Comp comp, Proj proj)
```

`ranges::lower_bound` や `ranges::upper_bound` で返るイテレータの `begin` からの距離を整数で返す。

$v$ がソート済みで、後ろの引数がデフォルトの場合、

- (1)：$\mathrm{val} \leq v_i$ となる最小の $i$
  - これは $\mathrm{val}$ 未満の値の個数に一致

- (2)：$\mathrm{val} < v_i$ となる最小の $i$
  - これは $\mathrm{val}$ 以下の値の個数に一致

を返す。

後ろの引数は `std::ranges::lower_bound` に準拠（ただし C++17 以前の場合は `&pair<int, int>::first` などの一部機能は使えない）。

##### 制約

- `V` のイテレータはランダムアクセスイテレータ
  - OK 例：vector など
  - NG 例：set など
- $v$ はソート済みであることを想定（実際はもう少し緩い）

##### 計算量

- $O(\log \lvert v \rvert)$

#### lt, leq, gt, geq

```cpp
(1) lt_max(V v, T val, ...)
(2) leq_max(V v, T val, ...)
(3) gt_min(V v, T val, ...)
(4) geq_min(V v, T val, ...)
(5) U=ll lt_cnt(V v, T val, ...)
(6) U=ll leq_cnt(V v, T val, ...)
(7) U=ll gt_cnt(V v, T val, ...)
(8) U=ll geq_cnt(V v, T val, ...)
(9) U=ll range_cnt(V v, T l, T r, ...)
```

- (1), (2), (3), (4)：次の条件を満たす要素の位置を返す。
  - (1)：$\mathrm{val}$ 未満で最大
  - (2)：$\mathrm{val}$ 以下で最大
  - (3)：$\mathrm{val}$ 超過で最小
  - (4)：$\mathrm{val}$ 以上で最小

  vector などのランダムアクセス列では、整数 `U`（既定は `ll`）で添字を返す。左側の (1), (2) は `-1`、右側の (3), (4) は `v.size()` を番兵とする。`lt_max = LB - 1`、`leq_max = UB - 1`、`gt_min = UB`、`geq_min = LB` が常に成り立つ。

  set などでは `optional<V::const_iterator>` を返す。該当する要素がある場合は `*result` でイテレータ、`**result` で要素を取得し、不在は `nullopt` で表す。

- (5), (6), (7), (8), (9)：次の条件を満たす $v$ の要素の個数を返す。$v$ はソート済みであることを想定。
  - (5)：$\mathrm{val}$ 未満
  - (6)：$\mathrm{val}$ 以下
  - (7)：$\mathrm{val}$ 超過
  - (8)：$\mathrm{val}$ 以上
  - (9)：$l$ 以上 $r$ 未満

##### 制約

- (1), (2), (3), (4)：`V` は次のいずれかを満たす。
  - `V` のイテレータはランダムアクセスイテレータ
  - `V` はメンバ関数に `lower_bound`, `upper_bound` を持つ
- 添字を返す (1), (2) の `U` は `-1` を表せる符号付き整数型
- (5), (6), (7), (8), (9)：`V` のイテレータはランダムアクセスイテレータ
- (1), (2), (3), (4) の前者および (5), (6), (7), (8), (9) では、$v$ がソート済みであることを想定（実際はもう少し緩い）

##### 計算量

- $O(\log \lvert v \rvert)$

#### binsearch

```cpp
(1) T binsearch(F judge, T ok, T ng)
(2) T binsearch_real(F judge, T ok, T ng, int iteration_count)
```

- (1)：整数の二分探索。整数 `T` から `bool` への関数 $\mathrm{judge}$ が $\mathrm{judge}(\mathrm{ok}) = \mathrm{true}, \mathrm{judge}(\mathrm{ng}) = \mathrm{false}$ を満たすとする。このとき $\mathrm{ok}$ と $\mathrm{ng}$ の間にある整数 $\alpha, \beta$ であって $\mathrm{judge}(\alpha) = \mathrm{true}, \mathrm{judge}(\beta) = \mathrm{false}, \lvert \alpha - \beta \rvert = 1$ を満たすものが存在する（特に $\mathrm{judge}$ が単調な場合は唯一である）。そのような $\alpha$ を一つ返す。
- (2)：実数の二分探索。実数 `T` から `bool` への関数 $\mathrm{judge}$ が $\mathrm{judge}(\mathrm{ok}) = \mathrm{true}, \mathrm{judge}(\mathrm{ng}) = \mathrm{false}$ を満たすとする。$1$ 回の反復で、$\mathrm{judge}(\mathrm{ok}) = \mathrm{true}, \mathrm{judge}(\mathrm{ng}) = \mathrm{false}$ を満たしたまま $\lvert \mathrm{ok} - \mathrm{ng} \rvert$ を半分にできる。この反復を $\mathrm{iteration\\_count}$ 回繰り返す。

##### 制約

- $\mathrm{judge}(\mathrm{ok}) = \mathrm{true}$
- $\mathrm{judge}(\mathrm{ng}) = \mathrm{false}$
- (1)：型 `T` は整数
- (1)：$\mathrm{ok}, \mathrm{ng}$ は型 `T` の上限・下限付近ではない
- (2)：型 `T` は実数

##### 計算量

$\mathrm{judge}(x)$ の実行にかかる時間を $T$ として

- (1)：$O(T \log \lvert \mathrm{ok} - \mathrm{ng} \rvert)$
- (2)：$O(T \cdot \mathrm{iteration\\_count})$

#### expsearch

`T expsearch(F judge, T first = 0, bool positive = true)`

整数の指数探索。整数 `T` から `bool` への関数 $\mathrm{judge}$ は単調であり、$\mathrm{judge}$ の返り値が切り替わる境界（$\mathrm{judge}(\alpha) = \mathrm{true}, \mathrm{judge}(\beta) = \mathrm{false}, \lvert \alpha - \beta \rvert = 1$ を満たす唯一の整数組 $\alpha, \beta$）が

- $\mathrm{positive} = \mathrm{true}$ なら、$[\mathrm{first}, \infty)$ の範囲にある
- $\mathrm{positive} = \mathrm{false}$ なら、$(-\infty, \mathrm{first}]$ の範囲にある

とする。このとき、その $\alpha$ を返す。

最悪計算量のオーダーは二分探索と変わらない。二分探索と比べると、

- $\mathrm{ok}, \mathrm{ng}$ を詳細に見積もって指定する必要がない
- 答えが小さい場合に高速

である点が優れている。

ただし、判定関数内でオーバーフローしないように注意する必要はある。

##### 制約

- 型 `T` は整数
- $\mathrm{judge}$ は単調
- $\mathrm{positive} = \mathrm{true}$ なら、答えは $[\mathrm{first}, \infty)$ の範囲にある
- $\mathrm{positive} = \mathrm{false}$ なら、答えは $(-\infty, \mathrm{first}]$ の範囲にある
- 答えは `T` の範囲に収まる

##### 計算量

$\mathrm{judge}(x)$ の実行にかかる時間を $T$ として

- $O(T \log \lvert \mathrm{first} - \alpha \rvert)$

#### 制約を緩めた区間操作

```cpp
range_cnt_relaxed(v, l, r, comp, proj)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../utils/relaxed_range.md) に従い、保持範囲との共通部分を処理する。逆転区間は空として扱う。通常版の区間検査は維持する。

`range_cnt_relaxed(v, l, r, comp, proj)` は比較順で逆転した区間を `0` とする。端点の順序は `comp` で判定し、値の境界には配列の添字範囲を課さない。通常版 `range_cnt` は `!comp(r, l)` を要求する。

##### 計算量

端点の正規化は $O(1)$。正規化後の処理は対応する通常版と同じ。複数区間をまとめて受け取る関数は各区間を正規化する。
