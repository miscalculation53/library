#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/geometric_power_sum.hpp"
#include "math/modint/modint.hpp"

constexpr auto constexpr_sum = geometric_power_sum<2>(4, 2LL);
static_assert(constexpr_sum[0] == 15 && constexpr_sum[1] == 34 && constexpr_sum[2] == 90);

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

template <class T>
vc<T> naive(int n, T r, int d)
{
  vc<T> res(d + 1);
  T weight(1);
  for (int i = 0; i < n; ++i)
  {
    T power(1);
    for (int k = 0; k <= d; ++k)
    {
      res[k] = res[k] + weight * power;
      if (k < d) power = power * T(i);
    }
    if (i + 1 < n) weight = weight * r;
  }
  return res;
}

template <class T, int D>
void small()
{
  mt19937 rng(287400 + D);
  for (int it = 0; it < 250; ++it)
  {
    const int n = rng() % 18, ratio = int(rng() % 7) - 3;
    const T r(ratio);
    const auto expected = naive(n, r, D);
    const auto fixed = geometric_power_sum<D>(n, r);
    const auto dynamic = geometric_power_sum(n, r, D);
    assert(vc<T>(fixed.begin(), fixed.end()) == expected);
    assert(dynamic == expected);
    array<T, D + 1> c;
    for (auto &x : c) x = T(int(rng() % 7) - 3);
    T sum{};
    for (int i = 0; i < n; ++i)
    {
      T value{};
      for (int k = D; k >= 0; --k) value = value * T(i) + c[k];
      T weight(1);
      for (int j = 0; j < i; ++j) weight = weight * r;
      sum = sum + value * weight;
    }
    assert(polynomial_geometric_sum(n, r, c) == sum);
    assert(polynomial_geometric_sum(n, r, vc<T>(c.begin(), c.end())) == sum);
  }
  assert(polynomial_geometric_sum(0, T(2), array<T, 0>{}) == T{});
  assert(polynomial_geometric_sum(100, T(2), vc<T>{}) == T{});
}

template <class M>
void laws(int d)
{
  using T = typename M::A::value_type;
  auto same = [](const auto &a, const auto &b)
  {
    assert(a.length == b.length && a.power == b.power && a.sum == b.sum);
  };
  mt19937 rng(937400 + d);
  for (int it = 0; it < 100; ++it)
  {
    const auto a = pow_monoid<M>(M::single(T(rng() % 6), d), rng() % 7 + 1);
    const auto b = pow_monoid<M>(M::single(T(rng() % 6), d), rng() % 7 + 1);
    const auto c = pow_monoid<M>(M::single(T(rng() % 6), d), rng() % 7 + 1);
    same(M::op(M::e(), a), a);
    same(M::op(a, M::e()), a);
    same(M::op(M::op(a, b), c), M::op(a, M::op(b, c)));
    auto repeated = M::e();
    for (int k = 0; k < 6; ++k)
    {
      same(pow_monoid<M>(a, k), repeated);
      repeated = M::op(repeated, a);
    }
  }
}

template <class I>
void wide(I n)
{
  using T = modint998244353;
  const T x(n), triangle = x * (x - 1) / 2;
  const array<T, 4> expected{x, triangle, x * (x - 1) * (2 * x - 1) / 6, triangle * triangle};
  assert(geometric_power_sum<3>(n, T(1)) == expected);
  assert(geometric_power_sum(n, T(1), 3) == vc<T>(expected.begin(), expected.end()));
  assert((geometric_power_sum<3>(n, T(0)) == array<T, 4>{T(n != 0), 0, 0, 0}));

  using C = static_modint32<6>;
  const auto period = naive(6, C(5), 8), tail = naive(int(n % 6), C(5), 8);
  const auto got = geometric_power_sum(n, C(5), 8);
  for (int k = 0; k <= 8; ++k) assert(got[k] == period[k] * C(n / 6) + tail[k]);
}

int main()
{
  small<ll, 0>();
  small<ll, 4>();
  small<i128, 8>();
  small<modint998244353, 8>();
  small<static_modint32<2>, 8>();
  small<static_modint32<6>, 8>();
  small<Semiring, 5>();
  laws<MonoidGeometricPowerSum<static_modint32<6>, 5>>(5);
  laws<MonoidGeometricPowerSum<static_modint32<6>>>(5);
  wide((i128(1) << 90) + 1437);
  wide((u128(1) << 125) + 941);
  wide(0);
  wide(1u);
  using D = dynamic_modint32<287400>;
  for (int mod : {1, 2, 6, 998244353, 15})
  {
    D::set_mod(mod);
    small<D, 7>();
  }
  const auto exact = geometric_power_sum<2>(100, i128(1));
  assert((exact == array<i128, 3>{100, 4950, 328350}));
  cout << "Hello World" << endl;
}
