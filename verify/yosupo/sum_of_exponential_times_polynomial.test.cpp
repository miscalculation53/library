#define PROBLEM "https://judge.yosupo.jp/problem/sum_of_exponential_times_polynomial"

#include "math/fps/geometric_power_sum.hpp"
#include "math/prime/sieve/enumerate_multiplicative.hpp"

int main()
{
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  modint998244353 r;
  int d;
  ull n;
  cin >> r >> d >> n;
  if (n == 0 || r == 0)
  {
    cout << (n != 0 && d == 0 ? 1 : 0) << '\n';
    return 0;
  }
  auto values = enumerate_completely_multiplicative<RingAddSubMul<modint998244353>>(d, pow_primepower(d));
  values[0] = d == 0 ? 1 : 0;
  cout << polynomial_geometric_sum_from_values_fps(n, r, std::move(values)) << '\n';
}
