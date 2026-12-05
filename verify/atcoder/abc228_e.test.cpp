#define PROBLEM "https://atcoder.jp/contests/abc228/tasks/abc228_e"

#include "math/modint/modint_exponent.hpp"

int main()
{
  LL(n, k, m);
  using E = ExponentModint<modint998244353>;
  PRINT(E(m).pow(E(k).pow(n)).val());
}
