#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/mod_of_linear/floor_sum_polynomial.hpp"
#include "algebra/matmul22.hpp"
#include "math/bigint.hpp"
#include "math/modint/modint.hpp"

using Big = BigInteger<>;

struct StringMonoid
{
  using S = string;
  static S op(const S &a, const S &b) { return a + b; }
  static S e() { return {}; }
};

struct NarrowPowerMonoid
{
  using S = u128;
  static S op(S a, S b) { return a + b; }
  static S e() { return 0; }
  static S pow(const S &x, ull k) { return x * k; }
};

struct Semiring
{
  int value = 0;
  Semiring() {}
  explicit Semiring(int x) : value((x % 6 + 6) % 6) {}
  friend Semiring operator+(Semiring a, Semiring b) { return Semiring(a.value + b.value); }
  friend Semiring operator*(Semiring a, Semiring b) { return Semiring(a.value * b.value); }
  friend bool operator==(Semiring a, Semiring b) { return a.value == b.value; }
  CPP_DUMP_DEFINE_DATA(value);
};

void noncommutative_order()
{
  for (int n = 0; n <= 9; ++n) for (int m = 1; m <= 12; ++m)
    for (int a = 0; a <= 15; ++a) for (int b = 0; b <= 15; ++b)
    {
      string expected;
      int height = 0;
      for (int i = 0; i < n; ++i)
      {
        const int next = (a * i + b) / m;
        expected += string(next - height, 'y') + "ab";
        height = next;
      }
      assert(floor_monoid_product<StringMonoid>(n, m, a, b, "ab", "y") == expected);
    }
}

template <class M>
typename M::S big_power(typename M::S x, Big k)
{
  auto res = M::e();
  while (k > 0)
  {
    if (k % 2 == 1) res = M::op(res, x);
    k /= 2;
    if (k > 0) x = M::op(x, x);
  }
  return res;
}

template <class N, class D, class A, class B>
void wide_product(N n, D m, A a, B b)
{
  using M = GroupMatMul22<static_modint32<6>>;
  const M::S x{1, 1, 0, 1}, y{1, 0, 1, 1};
  auto expected = M::e();
  Big previous = 0;
  for (int i = 0; i < int(n); ++i)
  {
    const Big height = (Big(a) * i + Big(b)) / Big(m);
    expected = M::op(M::op(expected, big_power<M>(y, height - previous)), x);
    previous = height;
  }
  assert(floor_monoid_product<M>(n, m, a, b, x, y) == expected);
  assert(floor_monoid_product<M>(n, m, a, b, x, x) ==
         big_power<M>(x, Big(n) + previous));
}

template <class M>
void same_path(const typename M::S &a, const typename M::S &b)
{
  assert(a.dy == b.dy && a.sum.power_sum == b.sum.power_sum);
}

template <class T, int P, int Q>
void lattice_laws()
{
  using M = MonoidLatticePathPowerSum<T, P, Q>;
  mt19937 rng(978215 + P * 10 + Q);
  auto path = [&]
  {
    auto res = M::e();
    typename M::M::S expected;
    int x = 0, y = 0;
    const int length = rng() % 20;
    for (int i = 0; i < length; ++i)
    {
      const int type = rng() % 3;
      if (type == 0)
      {
        expected = M::M::op(expected, typename M::M::S({T(x), T(y)}));
        ++x;
        res = M::op(res, M::horizontal());
      }
      else
      {
        auto step = M::vertical();
        step.dy = type == 1 ? T(1) : T(-1);
        y += type == 1 ? 1 : -1;
        res = M::op(res, step);
      }
    }
    assert(res.dy == T(y));
    assert(res.sum.power_sum == expected.power_sum);
    return res;
  };
  for (int it = 0; it < 150; ++it)
  {
    const auto a = path(), b = path(), c = path();
    same_path<M>(M::op(M::op(a, b), c), M::op(a, M::op(b, c)));
    same_path<M>(M::op(a, M::e()), a);
    same_path<M>(M::op(M::e(), a), a);
    auto repeated = M::e();
    for (int k = 0; k <= 7; ++k)
    {
      same_path<M>(pow_monoid<M>(a, u128(k)), repeated);
      repeated = M::op(repeated, a);
    }
  }
}

template <int P, int Q>
auto naive_small(int l, int r, int m, int a, int b)
{
  typename MonoidMultivariatePowerSum<i128, P, Q>::S res;
  for (int i = l; i < r; ++i)
  {
    const i128 value = i128(a) * i + b;
    const i128 h = value / m - (value % m < 0);
    i128 ip = 1;
    for (int p = 0; p <= P; ++p)
    {
      i128 hq = 1;
      for (int q = 0; q <= Q; ++q)
      {
        res.at({p, q}) += ip * hq;
        hq *= h;
      }
      ip *= i;
    }
  }
  return res;
}

template <class R, int P, int Q>
void polynomial_small()
{
  mt19937 rng(234287 + P * 10 + Q);
  for (int it = 0; it < 1500; ++it)
  {
    int l = int(rng() % 41) - 20, r = int(rng() % 41) - 20;
    if (l > r) swap(l, r);
    const int m = rng() % 25 + 1, a = int(rng() % 81) - 40, b = int(rng() % 81) - 40;
    const auto actual = floor_sum_polynomial<R, P, Q>(l, r, m, a, b);
    const auto expected = naive_small<P, Q>(l, r, m, a, b);
    repi(k, expected.power_sum.size())
    {
      if constexpr (is_integral_ext<R>)
        assert(actual.power_sum[k] == wrapping_cast<R>(expected.power_sum[k]));
      else
        assert(actual.power_sum[k] == R(expected.power_sum[k]));
    }
    const int n = rng() % 20;
    assert((floor_sum_polynomial<R, P, Q>(n, m, a, b).power_sum ==
            floor_sum_polynomial<R, P, Q>(0, n, m, a, b).power_sum));
    const int mid = l + (r - l) / 2;
    const auto left = floor_sum_polynomial<R, P, Q>(l, mid, m, a, b);
    const auto right = floor_sum_polynomial<R, P, Q>(mid, r, m, a, b);
    repi(k, actual.power_sum.size())
    {
      using C = unsigned_arithmetic_t<R>;
      const C sum = C(left.power_sum[k]) + C(right.power_sum[k]);
      if constexpr (is_integral_ext<R>) assert(actual.power_sum[k] == wrapping_cast<R>(sum));
      else assert(actual.power_sum[k] == sum);
    }
    if constexpr (Q >= 1) assert(actual.at({0, 1}) == floor_sum<R>(l, r, m, a, b));
  }
}

template <class R>
void equal_big(const R &actual, const Big &expected)
{
  if constexpr (is_integral_ext<R>)
  {
    Big mod = 1;
    for (int i = 0; i < int(sizeof(R) * 8); ++i) mod *= 2;
    assert(safemod(Big(actual) - expected, mod) == 0);
  }
  else if constexpr (is_same_v<R, Big>) assert(actual == expected);
  else assert(Big(actual.val()) == safemod(expected, Big(R::mod())));
}

template <class R, int P, int Q, class L, class H, class D, class A, class B>
void polynomial_wide_naive(L l, H r, D m, A a, B b)
{
  const auto actual = floor_sum_polynomial<R, P, Q>(l, r, m, a, b);
  array<Big, (P + 1) * (Q + 1)> expected{};
  for (Big i = Big(l); i < Big(r); i += 1)
  {
    const Big h = divfloor(Big(a) * i + Big(b), Big(m));
    Big ip = 1;
    for (int p = 0; p <= P; ++p)
    {
      Big hq = 1;
      for (int q = 0; q <= Q; ++q)
      {
        expected[p * (Q + 1) + q] += ip * hq;
        hq *= h;
      }
      ip *= i;
    }
  }
  repi(k, expected.size()) equal_big(actual.power_sum[k], expected[k]);
}

vc<Big> integer_power_sums(Big n, int degree)
{
  vc<Big> res(degree + 1);
  res[0] = n;
  Big power = n;
  for (int k = 1; k <= degree; ++k)
  {
    power *= n;
    Big value = power, binom = 1;
    for (int j = 0; j < k; ++j)
    {
      value -= binom * res[j];
      binom = binom * (k + 1 - j) / (j + 1);
    }
    res[k] = value / (k + 1);
  }
  return res;
}

template <class R, class L, class H, class D>
void polynomial_full_range(L l, H r, D m)
{
  const auto actual = floor_sum_polynomial<R, 2, 3>(l, r, m, m, 0);
  const auto left = integer_power_sums(Big(l), 5), right = integer_power_sums(Big(r), 5);
  for (int p = 0; p <= 2; ++p) for (int q = 0; q <= 3; ++q)
    equal_big(actual.at({p, q}), right[p + q] - left[p + q]);
  const auto empty = floor_sum_polynomial<R, 2, 3>(r, r, m, m, 0);
  for (const auto &v : empty.power_sum) equal_big(v, Big(0));
}

template <class R>
void wide_types()
{
  const u128 top = ~u128(0), half = u128(1) << 127;
  const i128 low = numeric_limits<i128>::min();
  polynomial_wide_naive<R, 2, 2>(top - 5, top, half + 13, low + 7, top - 3);
  polynomial_wide_naive<R, 2, 2>(low, low + 5, top - 11, top - 7, low + 3);
  polynomial_wide_naive<R, 2, 2>(-4, 6u, 1ull, top, low);
  polynomial_wide_naive<R, 2, 2>(0, 5u, top, low, top - 1);
  polynomial_wide_naive<R, 2, 2>(-5, -1, u128(1), low, top);
  polynomial_full_range<R>(low, top, top - 3);
  polynomial_full_range<R>(-7, numeric_limits<ull>::max(), 5u);
  polynomial_full_range<R>(top - 19, top, 1);
  using M = MonoidLatticePathPowerSum<R, 0, 1>;
  const auto x = M::op(M::vertical(), M::horizontal());
  const auto repeated = pow_monoid<M>(x, top);
  equal_big(repeated.dy, Big(top));
  equal_big(repeated.sum.at({0, 0}), Big(top));
  equal_big(repeated.sum.at({0, 1}), Big(top) * (Big(top) + 1) / 2);
}

void dump_state()
{
#ifdef LOCAL
  using M = MonoidLatticePathPowerSum<ll, 2, 3>;
  const auto state = M::op(M::vertical(), M::horizontal());
  cp::options::es_style = cp::types::es_style_t::no_es;
  const auto text = cp::export_var(state);
  assert(text.find("dy") != string::npos);
  assert(text.find("sum") != string::npos);
  assert(text.find("power_sum") != string::npos);
  assert(text.find("Unsupported Type") == string::npos);
#endif
}

void semiring_power()
{
  using M = MonoidLatticePathPowerSum<Semiring, 0, 1>;
  const u128 n = ~u128(0);
  const auto path = M::op(M::vertical(), M::horizontal());
  const auto repeated = pow_monoid<M>(path, n);
  assert(repeated.dy == Semiring(int(n % 6)));
  assert(repeated.sum.at({0, 0}) == Semiring(int(n % 6)));
  assert(repeated.sum.at({0, 1}) == Semiring(int(n % 6)) * Semiring(int(((n - 1) / 2 + 1) % 6)));
  assert(floor_monoid_product<NarrowPowerMonoid>(1u, 1, 0, n, u128(0), u128(1)) == n);
}

int main()
{
  noncommutative_order();
  lattice_laws<ll, 2, 3>();
  lattice_laws<static_modint32<6>, 3, 2>();
  lattice_laws<static_modint32<2>, 0, 1>();
  lattice_laws<Semiring, 2, 2>();
  lattice_laws<Semiring, 0, 1>();
  polynomial_small<i128, 3, 3>();
  polynomial_small<ll, 0, 1>();
  polynomial_small<unsigned char, 2, 2>();
  polynomial_small<static_modint32<2>, 2, 2>();
  polynomial_small<static_modint32<6>, 3, 4>();
  polynomial_small<Big, 2, 2>();
  polynomial_small<ll, 0, 0>();
  polynomial_small<ll, 2, 0>();
  const u128 top = ~u128(0), half = u128(1) << 127;
  wide_product(7, 1, top, top);
  wide_product(7u, top - 3, half + 11, top - 9);
  wide_product(0, top, top, top);
  wide_product(2u, u128(1), u128(0), top);
  wide_types<signed char>();
  wide_types<unsigned int>();
  wide_types<ll>();
  wide_types<i128>();
  wide_types<u128>();
  wide_types<static_modint32<2>>();
  wide_types<static_modint32<6>>();
  wide_types<Big>();
  using Dynamic = dynamic_modint32<234287>;
  for (int mod : {1, 2, 6, 15, 998244353})
  {
    Dynamic::set_mod(mod);
    polynomial_wide_naive<Dynamic, 2, 2>(-4, 6u, top - 1, top - 3, numeric_limits<i128>::min());
  }
  dump_state();
  semiring_power();
  cout << "Hello World\n";
}
