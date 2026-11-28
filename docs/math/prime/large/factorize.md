このドキュメントには AI による作成・変更が含まれています。

## 概要

素因数分解

## 使用例

```cpp
auto fac = factorize(12);
assert(fac.size() == 2);
assert(fac[0].p == 2 && fac[0].e == 2 && fac[1].p == 3);
```

## 詳細なドキュメント

#### factorize

与えられた整数をポラード・ロー法で素因数分解し、素因数の小さい順に素べきを列挙する `StoredFactorization<ll>` を返す。
結果は返り値が所有し、繰り返しの走査には保存済みの素べきを使う。
因数列の保持には動的確保を使わない。

```cpp
StoredFactorization<ll> factorize(ll n)
```

ポラード・ロー法についての参考リンク：https://qiita.com/Kiri8128/items/eca965fe86ea5f4cbb98

##### 制約

- $n \geq 1$

##### 計算量

- $O(n^{1/4})$ と考えられている

返り値の `begin()`・`end()`・`size()`・`empty()`・`[]` は $O(1)$。
素因数の種類数を $k$ として、全体の列挙・コピー・ムーブ・`vector` への配列化は $O(k)$。

-----

prime_power にある `divisors_sorted`・`divisors_unsorted` と組み合わせると「$n \leq 10^{18}$ が与えられるので約数を列挙する」とかもできる
