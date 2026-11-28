このドキュメントには AI による作成・変更が含まれています。

## 概要

静的列に対するモノイドの区間積クエリを、モノイドが冪等（$\max, \min, \gcd, \mathrm{lcm}, \mathrm{and}, \mathrm{or}$ など）のときに限って、前計算 $O(N\log N)$ 時間・空間、クエリ $O(1)$ 時間で処理する。

### 中身

前計算：各 $i, j \ (0 \leq i + 2^j \lt n)$ に対して $[i, i+2^j)$ の答えを計算しておく（これはダブリング風にできる）。

クエリ：$[l, r)$ の答えは、$l \leq r-2^j \leq l+2^j \leq r$ なる $j$ をとってきて、$[l, l+2^j)$ の答えと $[r-2^j, r)$ の答えの積として計算する（冪等なのでこれでよい）。

## 使用例

```cpp
#include "algebra/algebra_basic_ops.hpp"
#include "ds/static_range/sparse_table.hpp"

SparseTable<MonoidMin<ll>> rmq(vc<ll>{5, 2, 7, 1});
assert(rmq.prod(0, 3) == 2);
assert(rmq.prod(1, 4) == 1);
```

## 詳細なドキュメント

### SparseTable

#### コンストラクタ

```cpp
SparseTable<M>(vc<M::S> v)
```

##### 制約

- `M` は**冪等**なモノイド

##### 計算量

`vec` の長さを $n$ として

- $O(n \log n)$

#### get

```cpp
M::S get(int p)
```

$v_p$ の値を返す。

##### 制約

- $0 \leq p \lt n$

##### 計算量

- $O(1)$

#### prod

```cpp
M::S prod(int l, int r)
```

$v_l \bullet \cdots \bullet v_{r-1}$ の値を返す。

##### 制約

- $0 \leq l \leq r \leq n$

##### 計算量

- $O(1)$
  - モノイド演算は $1$ 回

#### content

```cpp
vc<M::S> content() const
```

構築時の全要素を添字順に並べた配列のコピーを返す。空列では空の配列を返す。

##### 計算量

- $O(n)$

#### 制約を緩めた区間操作

```cpp
prod_relaxed(l, r)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../../utils/relaxed_range.md) に従い、保持範囲との共通部分を処理する。逆転区間は空として扱う。通常版の区間検査は維持する。

##### 計算量

端点の正規化は $O(1)$。正規化後の処理は対応する通常版と同じ。複数区間をまとめて受け取る関数は各区間を正規化する。
