このドキュメントには AI による作成・変更が含まれています。

## 概要

非負整数に対する加算・乗算・累乗を繰り返し行い、現在の値を `mint::mod()` で割った余りを取得する。累乗の指数にも `ExponentModint<mint>` を使える。数学的な値が整数型の値域を超えた後も、以後の演算に必要な情報を保持する。$0^0=1$ とする。

`mint` には `static_modint32`・`static_modint64`・`dynamic_modint32`・`dynamic_modint64`・`dynamic_modint64_odd` を指定できる。値を剰余へ変換してから指数に渡すと元の整数の情報が失われるため、整数から直接構築してすべての演算を `ExponentModint` で行う。

法を $m$ とする。$m_0=m$、$m_{i+1}=\varphi(m_i)$ として $m_L=1$ まで求め、各 $m_i$ に対する剰余と $\min(x,m)$ を保持する。$L=O(\log m)$ である。法に依存する情報は `mint` ごとに共有し、同じ法を続けて使う間は前計算を再利用する。

動的な法を使う場合は構築前に `mint::set_mod(m)` または `ExponentModint<mint>::set_mod(m)` を呼ぶ。法を変更した後は、変更前の `ExponentModint` の値を使用できない。再度同じ法に戻した場合も値を構築し直す。

法を設定する前に構築すると、`set_mod(m)` の呼び出しを促すメッセージ付きの `assert` で停止する。`NDEBUG` 定義時はこの検査が無効になる。

`LOCAL` の `dump` では、法を `mod`、`val()` の値を `remainder` として表示する。`value_range` は $x<m$ なら正確な値、$x\ge m$ なら `">=12"` のように法を下限とする文字列を表示する。`residues` は各法から剰余への対応を、ファイ関数の反復の順序で表示する。

例えば法が $12$ のとき、元の値が $5$ なら `remainder: 5`・`value_range: 5`、元の値が $24$ なら `remainder: 0`・`value_range: ">=12"` となる。メソッド名は `val()` のままとする。

各剰余の積は $m^2$ 未満で、飽和値の積は $m^2$ 以下である。内部では `u128` を使うため、既存の modint と同じく正の符号付き $64$ ビット整数に収まる法を扱える。入力は `i128`・`u128` を含む非負整数に対応する。

## 使用例

```cpp
#include "math/modint/modint_exponent.hpp"

using E = ExponentModint<static_modint32<1000>>;
E a = 2, b = 3;
auto exponent = b.pow(4);             // 81
auto x = a.pow(exponent);             // 2^81
assert(x.val() == 352);
assert((x + 5).val() == 357);
assert(E(0).pow(0).val() == 1);
assert(E(1000).val() == 0);
assert(!E(1000).is_zero());

E huge("000123456789012345678901234567890");
assert(huge.val() == 890);
assert(E(2).pow(huge).val() == 224);

using D = ExponentModint<dynamic_modint64<0>>;
D::set_mod(12);
assert(D(6).pow(D(2).pow(10)).val() == 0);
```

[文字列からの構築](modint.md) により、整数型に収まらない非負整数の十進文字列から構築できる。各文字は `'0'` 以上 `'9'` 以下とし、先頭の `0` も扱える。先頭に一つの `+` を付けることもできる。文字列長を $n$ とすると、法に依存する前計算を除いた計算量は $O(nL)=O(n\log m)$。

## 詳細なドキュメント

### ExponentModint

#### コンストラクタ

```cpp
ExponentModint<mint>()
template <class I> ExponentModint<mint>(I x)
template <class S> explicit ExponentModint<mint>(const S &s)
```

既定構築は整数 $0$、整数からの構築は $x$ を表す。整数からの暗黙の変換に対応する。

`string_view` に暗黙変換できる `s` からも明示的に構築できる。文字列からの暗黙の変換は行わない。

##### 制約

- `I` は `i128`・`u128` を含む整数型。
- $x\ge 0$。
- `s` は空でなく、先頭の `+` を除いて数字を一文字以上含む。
- `s` の先頭の `+` を除く各文字は `'0'` 以上 `'9'` 以下。負号は受け付けず、`-0` も `assert` で拒否する。
- `mint` の法が設定済みで、その modint の利用条件を満たす。

##### 計算量

- 既定構築・整数からの構築は、法に依存する前計算を除いて $O(L)$。
- 文字列からの構築は、文字列長を $n$ として、法に依存する前計算を除いて $O(nL)$。
- 法を初めて使うときの前計算は、$m_0,\ldots,m_{L-1}$ の素因数分解に要する時間の合計と $O(L)$。素因数分解には [素因数分解](../prime/large/factorize.md) を使う。

#### mod・set_mod・precompute

```cpp
static auto mod()
static void set_mod(decltype(mint::mod()) m)
static void precompute()
```

`mod()` は `mint::mod()` を返す。`set_mod(m)` は `mint::set_mod(m)` を呼び、動的な法を使う場合に利用できる。`precompute()` は現在の法に必要な前計算を行う。構築時にも自動的に前計算を行うため、明示的な呼び出しは任意である。

##### 計算量

- `mod()` は $O(1)$。
- `set_mod(m)` は `mint::set_mod(m)` と同じ。
- `precompute()` は前計算済みなら $O(1)$。それ以外はコンストラクタの前計算と同じ。

#### val・is_zero

```cpp
auto val() const
bool is_zero() const
```

`val()` は表す非負整数 $x$ を $m$ で割った余りを返す。戻り値の型は `decltype(mint::mod())`。`is_zero()` は $x=0$ かを返す。$m$ の正の倍数については `val()==0` と `is_zero()==false` が成り立つ。$m=1$ のときも数学的な零を区別する。

##### 計算量

- $O(1)$。

#### 加算・乗算

```cpp
ExponentModint &operator+=(const ExponentModint &rhs)
ExponentModint &operator*=(const ExponentModint &rhs)
friend ExponentModint operator+(ExponentModint lhs, const ExponentModint &rhs)
friend ExponentModint operator*(ExponentModint lhs, const ExponentModint &rhs)
```

表す非負整数に対して加算・乗算を行う。整数との混合演算では暗黙の変換を使う。`x += x`・`x *= x` に対応する。

##### 計算量

- $O(L)$。

#### pow

```cpp
ExponentModint pow(const ExponentModint &rhs) const
```

表す非負整数を $a$、`rhs` が表す非負整数を $b$ として $a^b$ を表す値を返す。$0^0=1$ とする。`pow(整数)` は暗黙の変換を使う。返した値も、その後の指数に利用できる。

##### 計算量

- $O(L\log m)$。

#### 保持する情報と累乗

各層で $b<\varphi(m_i)$ なら $b$ をそのまま指数に使い、$b\ge\varphi(m_i)$ なら

$$
b\bmod\varphi(m_i)+\varphi(m_i)
$$

を指数に使う。この置き換えで $a^b\bmod m_i$ を保てる。$\varphi(m_i)\le m$ なので、大小の判定には $\min(b,m)$ を使える。

結果の大小の情報は $\min(a,m)$ と $\min(b,m)$ から別に求める。$a=0,1$ のときはそのまま計算できる。$a\ge 2$ かつ $b\ge m$ のときは $a^b\ge 2^m\ge m$ であり、指数を $m$ に切り詰めても飽和値は一致する。したがって、上限を $m$ とする飽和積の二分累乗で $\min(a^b,m)$ を求められる。

値一つあたりの領域計算量と、法ごとに共有する前計算の領域計算量はいずれも $O(L)$。

## 参考文献

- tatyam「[指数に乗せられる Modint と Japanese Exponentation](https://trap.jp/post/1444/)」（2021-12-06）。オイラーのファイ関数の反復と小さい値の識別を使う方法の解説。
