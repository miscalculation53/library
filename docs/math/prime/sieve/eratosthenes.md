このドキュメントには AI による作成・変更が含まれています。

## 概要

最小素因数を持つようにした篩。

static で実装しているので、

```cpp
Eratosthenes::factorize(n)
```

といった感じで使う。

エラトステネスの篩で素数判定と昇順の素数列挙を行う。$2,3,5$ を個別に扱い、$30$ と互いに素な $8$ 個の剰余類を $1$ バイトに格納する。判定表の上限を $N$ とすると、表の要素は $\lfloor N/30\rfloor+1$ バイトを占める。構築時は $\sqrt N$ 以下の素数を使い、一定の大きさのブロックごとに倍数を消す。

`is_prime` と `reserve` だけを使う場合は判定表を保持する。`primes` で列挙した範囲には素数列も保持し、素数一つに 4 バイトを使う。

`lpf`・`lpf_table`・`factorize`・`Omega` で最小素因数（LPF）が必要になったとき、その表を初めて作る。素数判定・素数列・LPF の上限は個別に伸びる。例えば `primes(100000000)` の後に初めて `factorize(1001)` を呼ぶと、LPF 表の上限は 1001 になる。逆に、LPF 表を $N$ まで作るために使うのは $\lfloor\sqrt N\rfloor$ 以下の基底素数である。

偶数は末尾のゼロビット数から $2$ の指数を求める。奇数の合成数は最小素因数とその素べき $(p,e,p^e)$ を共有し、表には三つ組の番号だけを格納する。上限 $N$ に対して奇数表は $2\lfloor(N+1)/2\rfloor$ バイトで、これに辞書と素数列の領域が加わる。$p$ は $\sqrt N$ 以下の奇素数であり、各 $p$ の辞書には $p^e\le N$ の指数を順に用意する。32 ビット符号付き整数の最大値までで対象は 9,897 組なので、番号は 16 ビットに収まる。

LPF 表は奇数をブロックに分けて作る。各ブロックでは基底素数 $p$ を降順に処理し、まず $p^2$ 以降の $p$ の奇数倍、次に $p^2,p^3,\ldots$ の奇数倍に対応する番号を上書きする。奇合成数 $x$ に最後に書くのはその最小素因数であり、その素数の中では $x$ を割り切る最大の素数冪の番号が残る。

## 使用例

```cpp
Eratosthenes::reserve(1000000);
assert(Eratosthenes::is_prime(999983));
const auto ps = Eratosthenes::primes<int>(30);
assert(ps.size() == 10 && ps[9] == 29);
for (int p : ps) { /* p = 2, 3, 5, ..., 29 */ }
```

```cpp
for (auto p : Eratosthenes::primes(20)) {  // p は ll
  PRINT(p);  // 2, 3, 5, 7, 11, 13, 17, 19
}

const auto ps = Eratosthenes::primes(10);
assert(ps.size() == 4);
assert(ps[2] == 5);
int count = ps.size<int>();

for (auto p : Eratosthenes::primes<int>(20)) {
  // p は int
}

Eratosthenes::reserve(1000);
// 共有テーブルが拡張されても、ps は引き続き 2, 3, 5, 7 を列挙する。
vc<ll> values(ps.begin(), ps.end());  // 配列としてコピーしたい場合
```

## 詳細なドキュメント

#### reserve / is_prime

```cpp
static void reserve(ll limit);
static bool is_prime(ll x);
```

`reserve(limit)` は少なくとも `limit` まで素数判定できるようにする。LPF 表が覆う範囲では、その表から判定できる（最小素因数が自身に一致するかどうか）。`is_prime(x)` は $x$ が素数かを返し、必要に応じて判定表を自動で拡張する。$x<2$ なら `false` を返す。

要求した上限を $n$ とする。判定表を伸ばすときは、テーブルを（少なくとも）$n$ のところまで計算する（実際には、$\max(n, 現在のサイズの\ 2\ 倍)$ まで計算される）。
倍増した値が $2^{32}-1$ を超える場合は、その最大値を上限とする。

この関数は呼ばなくても自動でテーブルを計算してくれる。しかし、事前に呼んでおくことで定数倍高速化が期待できる。

##### 制約

- 正の上限・引数は $2^{32}-1$ 以下。

##### 計算量

- 上限 $N$ の判定表を用意する時間は $O(N\log\log N)$。基底素数とその倍数の位置を保持する作業領域は $O(\sqrt N)$。
- 構築済みの範囲での `is_prime`・`reserve` は $O(1)$。拡張時は上限を少なくとも倍増させ、表現できる最大値で打ち切る。

#### primes

```cpp
template <class P = ll>
static PrimeRange<P> primes(ll limit);
```

`limit` 以下の素数を昇順に列挙する読み取り専用の範囲を返す。$P$ は列挙する素数を表せる型とする。範囲のコピー、素数表の拡張、範囲自体の破棄の後も、取得済みのイテレータを使える。`limit < 2` の範囲は空。

列挙する値と `[]` の返り値は `P` 型で、デフォルトは `ll`。
内部の素数テーブルは型によらず共有し、値を取り出すときに `P` に変換する。

返り値には `begin()`, `end()`, `size()`, `empty()`, `[]` が用意されている。

```cpp
template <class I = ll>
I size() const;
```

`size()` の返り値はデフォルトで `ll`。`size<int>()` のように指定することもできる。
素数の型 `P` と個数の型 `I` は独立に指定する。

##### 計算量

- 上限 $N$ まで初めて判定表と素数列を用意する合計は $O(N\log\log N)$。判定表または LPF 表が構築済みなら、その表に対応する素数列の作成は $O(N)$。
- 素数列も構築済みなら、範囲の取得は保持している素数の個数を $k$ として $O(\log k)$。添字アクセス、個数取得、イテレータの各操作は $O(1)$。

#### lpf_limit

```cpp
static int lpf_limit();
```

現在、最小素因数表が計算されている最大値を返す。初期値は 0。取得は $O(1)$。

`lpf_table(limit)` が最小素因数 $p$ と、$p$ で割り切れる回数 $e$ について $(p, e, p^e)$ を参照できるテーブルを返す（コンテスト中に使うときは、これにアクセスするのではなく `lpf()` 関数を用いた方が安全）。`lpf(x)` は自動で表を拡張し、$x=1$ も扱う。

#### lpf

```cpp
template <class P = int>
static optional<PrimePower<P>> lpf(int n);
```

$n$ の最小素因数 $p$ と $n$ が $p$ で割り切れる回数 $e$ について $(p, e, p^e)$ を返す。
$n = 1$ では `nullopt` を返す。

##### 制約

- $n \geq 1$

##### 計算量

$T$ 回呼んだとき、

- 最大の引数を $N$ として $O(T+N\log\log N)$。表の構築後は 1 回 $O(1)$。

#### lpf_table

```cpp
static LpfTable lpf_table(int limit);
PrimePower<int> LpfTable::operator[](int x) const;
```

最小素因数を上限まで用意した読み取り専用の表を返す。`const auto table = Eratosthenes::lpf_table(limit);` として一度取得すれば、$2\le x\le\mathrm{limit}$ の `table[x]` で $(p,e,p^e)$ を値として取り出せる。最小素因数表をさらに拡張した後も、同じ表を引き続き使える。表オブジェクトが保持するのは上限だけである。

##### 計算量

- LPF 表を上限 $N$ まで新たに構築する時間は $O(N\log\log N)$。拡張時は LPF 表自身の上限を少なくとも倍増させ、`int` の最大値で打ち切る。構築済みなら表の取得・添字アクセスはいずれも $O(1)$。

#### Omega

```cpp
static int Omega(int n);
```

重複を含めた素因数の個数 $\Omega(n)$ を返す。

##### 制約

- $n \geq 1$

##### 計算量

$T$ 回呼んだとき、

- 最大の引数を $N$ として、LPF 表の構築を含めて $O(T+N\log\log N)$。LPF 表が準備済みなら $O(T+N)$。

#### factorize

```cpp
template <class P = int>
static FactorRange<P> factorize(int n);
```

$n$ の素因数分解を素因数の昇順に列挙する範囲を返す。
範囲は元の整数だけを保持し、因数列の動的確保を使わない。
`begin()` ごとに独立した走査を開始できる。

```cpp
const auto fac = Eratosthenes::factorize(12);
for (auto pp : fac) PRINT(pp.p, pp.e, pp.pe);
auto ds = divisors_unsorted(fac);
vc<PrimePower<int>> copied = fac;
```

値の型は `PrimePower<P>`。`begin()`・`end()`・`empty()` を持ち、$n=1$ の範囲は空。
範囲オブジェクトの破棄後も取得済みのイテレータを使える。
篩の共有テーブルを拡張しても、範囲とイテレータは引き続き使える。

##### 制約

- $n \geq 1$
- `P` は、列挙する素因数と素べきを表現できる整数型

##### 計算量

$T$ 個の値 $n_1, \dots, n_T$ の範囲を作るとき、

- $N=\max_i n_i$ として $O(T+N\log\log N)$。LPF 表が準備済みなら $O(T)$。

- `begin()`・`end()`・`empty()`・イテレータの操作：$O(1)$
- $n$ の範囲を最後まで列挙・配列化：$O(\omega(n))$。$\omega(n)$ は異なる素因数の個数。
