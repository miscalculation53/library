このドキュメントには AI による作成・変更が含まれています。

## 概要

主に素因数分解を扱うための構造体。

といいつつ素数に関する util 全般を含む。

素因数分解形は `PrimePower<P>` を列挙する範囲として受け取る。
`FactorizationRange<F>` は、`const F` が `PrimePower<P>` を値または参照で返す forward range であることを表す。
イテレータのコピーは独立に進められ、同じ範囲を複数回走査できる。
`vector`、`array`、`span`、エラトステネスの篩の `FactorRange`、`StoredFactorization` を同じ関数へ渡せる。
数学的な素因数分解では各素因数を一度ずつ持ち、指数は正とし、$1$ は空の範囲で表す。
この文書のテンプレート表記は C++20 の concept を使う。C++17 でも同じ関数を利用できる。
C++17 では値を返す反復子を入力イテレータとして公開し、独立に複数回走査できる性質を本ライブラリの trait で判定する。
C++20 では `iterator_concept` によって `std::ranges::forward_range` を満たす。

## 使用例

```cpp
PrimePower<ll> pp(3, 2);
assert(pp.pe == 9);
pp.mul_p();
assert(pp.e == 3 && pp.pe == 27);
auto [e, pe, rest] = ord_pow_div(72, 3);
assert(e == 2 && pe == 9 && rest == 8);

const vc<PrimePower<int>> fac{{2, 2, 4}, {3, 1, 3}};
assert(divisors_sorted(fac) == vc<ll>({1, 2, 3, 4, 6, 12}));
ll sum = 0;
for (ll d : divisors_unsorted(fac)) sum += d;
assert(sum == 28);

StoredFactorization<ll> stored{{3, 1, 3}, {2, 2, 4}};
assert(divisors_sorted(stored) == divisors_sorted(fac));
auto product = factorized_mul(stored, fac);
assert(product[0] == PrimePower<ll>(2, 4, 16));
```

## 詳細なドキュメント

#### メンバ変数

- `P p`：素数
- `int e`：指数
- `P pe`：素べきの値（$p^e$）

#### コンストラクタ

```cpp
(1) PrimePower<P>()
(2) PrimePower<P>(P p, int e = 1)
(3) PrimePower<P>(P p, int e, P pe)
```

- (1) `p`, `e`, `pe` を $-1$ で初期化する。
- (2) `p`, `e` を設定し、`pe` は自動で計算する。
- (3) `p`, `e`, `pe` を設定する。

##### 制約

- `P` は `i128`・`u128` を含む整数型
- $p$ は素数
- $e \geq 0$
- (3) において、`pe` は $p^e$ に等しい

##### 計算量

- (2) のみ $O(\log e)$、他は $O(1)$

#### mul_p

```cpp
void mul_p()
```

素べきに $p$ を掛ける。$p^e$ が `P` に収まらないときは、$\bmod \ 2^{32}$ や $\bmod \ 2^{64}$ で等しい値にする。

#### div_p

```cpp
void div_p()
```

素べきを $p$ で割る。

##### 制約

- $e > 0$（すなわち $p^e \geq p$）

#### ord_pow_div

```cpp
tuple<int, ll, ll> ord_pow_div(ll n, ll m)
```

$n$ が $m$ で割り切れる回数 $e$ について $(e, m^e, n/m^e)$ を返す。

##### 計算量

- $O(\log e)$
  - $e = O(\log_m n)$

#### factors

整数の素因数分解形を受け取り、その相異なる素因数を返す。

```cpp
template <FactorizationRange F>
auto factors(const F &fac)
```

##### 計算量

- $O(\lvert \mathrm{fac} \rvert)$

返り値は `PrimePower<P>` の `P` から cv 修飾を除いた型を要素とする `vector`。
従来の `vector` に対する明示型指定と初期化リストの呼出しも使える。

#### divisors_sorted

整数の素因数分解形を受け取り、そのすべての約数を小さい順に格納した vector を返す。

```cpp
template <FactorizationRange F>
vc<ll> divisors_sorted(const F &fac)
```

##### 制約

- `fac` は素因数分解形として正しい
- `fac` が表す整数は `ll` に収まる

##### 計算量

- $O(\sigma_0(n)\log\sigma_0(n))$。$\sigma_0(n)$ は約数の個数。

#### divisors_unsorted

整数の素因数分解形を受け取り、そのすべての約数を任意順で格納した vector を返す。
約数の順序を使わない集計などに利用する。

```cpp
template <FactorizationRange F>
vc<ll> divisors_unsorted(const F &fac)
```

`divisors_sorted` と `divisors_unsorted` は、どちらも返り値に $O(\sigma_0(n))$ の空間を使う。
過去の呼出しで列挙した約数は保持しない。

##### 制約

- `fac` は素因数分解形として正しい
- `fac` が表す整数は `ll` に収まる

##### 計算量

- $O(\sigma_0(n))$

#### factorized_mul

整数の素因数分解形（`p` についてソート済み）を複数受け取り、その積の素因数分解形（`p` についてソート済み）を返す。`pe` がオーバーフローする場合は $\bmod \ 2^{32}$ や $\bmod \ 2^{64}$ で等しい値を返す。

```cpp
template <FactorizationRange F1, FactorizationRange F2>
auto factorized_mul(const F1 &fac1, const F2 &fac2)
```

返り値は結果を所有する `vector<PrimePower<P>>`。
`P` は入力の素数の型の `common_type_t` とし、異なる整数型の範囲も組み合わせられる。
同じ範囲を両方の引数に渡せる。入力の変更や破棄後も返り値は使える。

##### 制約

- `fac1`, `fac2` は `p` についてソート済み

##### 計算量

- $O(\lvert \mathrm{fac1} \rvert + \lvert \mathrm{fac2} \rvert)$

### StoredFactorization

```cpp
template <class P = ll, size_t Capacity = 15>
class StoredFactorization;
```

素因数分解形を固定容量の領域に所有する範囲。動的確保を使わず、素因数の昇順に列挙する。
既定の容量 $15$ は $64$ ビット正整数の素因数分解に十分。
小さい方から $16$ 個の素数の積は $32589158477190044730 > 2^{64}$ となる。
より多くの素因数を持つ形式的な積を保持する場合は `Capacity` を指定する。

#### コンストラクタ

```cpp
(1) StoredFactorization();
(2) StoredFactorization(initializer_list<PrimePower<P>> values);
(3) template <FactorizationRange F> explicit StoredFactorization(const F &fac);
```

- (1) は空の素因数分解形を作る。
- (2), (3) は素べきを掛け合わせ、同じ素因数をまとめる。指数 $0$ の要素は取り除く。
- コピーは独立した結果を作る。異なるオブジェクトへのムーブ後の元の範囲は空になる。
- `P` は整数型で、格納する素因数の種類数は `Capacity` 以下とする。素因数と素べきの値は `P` に収める。

##### 計算量

- (1)：$O(1)$
- (2), (3)：入力の要素数を $k$ として $O(k\ \mathrm{Capacity})$
- コピー・ムーブ：格納された素因数の種類数を $k$ として $O(k)$

#### add

```cpp
void add(const PrimePower<P> &pp);
```

素べき `pp` を掛ける。同じ素因数を持つ要素は一つにまとめる。
`pp.p` は素数、`pp.e` は非負、追加後の素因数の種類数は `Capacity` 以下とする。

##### 計算量

- 格納された素因数の種類数を $k$ として $O(k)$

#### size / empty / operator[] / begin / end

```cpp
size_t size() const;
bool empty() const;
PrimePower<P> operator[](size_t i) const;
Iterator begin() const;
Iterator end() const;
```

`[]` とイテレータは `PrimePower<P>` を値で返す。
読み取り用イテレータは範囲オブジェクトが生存し、変更・ムーブされていない間に使える。
`vector<PrimePower<P>>` が必要な場合は、反復子の組から作るか、同じ型の `vector` へ代入して配列化できる。

##### 計算量

- 各操作は $O(1)$
- 範囲全体の列挙・配列化は $O(k)$

### FactorizationView

```cpp
template <class P>
class FactorizationView;
```

連続して格納された `PrimePower<P>` の列を参照する読み取り用の範囲。
データを所有せず、参照先のデータが生存している間に使う。
既定の範囲は空。`FactorizationView(data, size)` でポインタと長さから作る。
`begin()`・`end()` は `const PrimePower<P>*`、`data()` は先頭ポインタを返す。
`size()`・`empty()`・`[]` も持ち、各操作と範囲のコピーは $O(1)$。

## 参考

- [C++17 draft: Forward iterators](https://timsong-cpp.github.io/cppwp/n4659/forward.iterators)
