#define PROBLEM "https://atcoder.jp/contests/arc139/tasks/arc139_b"

#include "convex/integer_linear_programming_2d.hpp"

int main()
{
  int tests;
  cin >> tests;
  while (tests--)
  {
    ll N, A, B, X, Y, Z;
    cin >> N >> A >> B >> X >> Y >> Z;
    IntegerLinearProgramming2D<int> ip;
    ip.add(-1, 0, 0);
    ip.add(0, -1, 0);
    ip.add(A, B, -N);
    auto answer = ip.minimize<ll, ll>(Y - A * X, Z - B * X);
    assert(answer);
    PRINT(N * X + answer->first);
  }
}
