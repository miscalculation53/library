このドキュメントには AI による作成・変更が含まれています。

## 概要

`MajorityVote<T, L = ll>` は候補の個数 `cnt` を整数型 `L` で保持する。各区間の個数を保持できる型を選ぶ。`S(T cand = T{}, L cnt = 1)` で候補と個数を指定できる。

もとは、配列内の要素のうち、過半数を占める要素を見つけるためのアルゴリズム。アイデアとしては、相異なる $2$ 要素をペアにすることを繰り返し、残った要素のみが過半数の可能性があるというものである（この要素は必ず過半数とは限らないことに注意）。

本ライブラリでは、各区間で相異なる要素をペアにして消した後の候補と個数を管理し、セグメント木などに載せられる形にしている。

厳密にはモノイドではないものの、求めた候補が実際に過半数を占めるかを別途（点取得・）区間頻度クエリで確認する使い方では正しく動作する。

## 使用例

```cpp
#include "algebra/majority_vote.hpp"

using M = MajorityVote<int>;
vc<int> a{2, 1, 2, 2, 3};
auto candidate = M::e();
for (int x : a) candidate = M::op(candidate, M::S(x));
assert(candidate.cand == 2);
bool has_majority = count(a.begin(), a.end(), candidate.cand) > int(a.size()) / 2;
assert(has_majority);
```

## 詳細なドキュメント

### MajorityVote<T, L = ll>

#### S

```cpp
S(T cand = T{}, L cnt = 1)
```

候補 `cand` と、異なる値を相殺した後の個数 `cnt` を保持する。

##### 制約

- `L` は集約する個数を表現できる整数型
- `T` はデフォルト構築と等値比較が可能

##### 計算量

- $O(1)$（要素の構築・比較を $O(1)$ とする）

#### op・e

```cpp
static S op(const S& a, const S& b)
static S e()
```

`op` は候補が同じなら個数を加算し、異なるなら個数を相殺する。`e()` は個数 $0$ の状態を返す。得られた候補の頻度を元の区間で確認して過半数を判定する。

##### 計算量

- $O(1)$（要素のコピー・比較を $O(1)$ とする）

#### pow

```cpp
template <class I>
static constexpr S pow(const S& x, I k);
```

候補 `cand` を保ち、個数 `cnt` を `k` 倍する。個数は非負とし、`cnt = 0` は単位元にそろえる。指数 $k$ は非負整数とし、`k = 0` なら `e()` を返す。型と整数倍の条件は [pow の共通仕様](monoid_power.md) を参照。

##### 計算量

- $O(1)$。整数倍を使う場合は、その演算を $O(1)$ とする。
