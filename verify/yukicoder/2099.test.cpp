#define PROBLEM "https://yukicoder.me/problems/no/2099"

#include "convex/integer_linear_programming_2d.hpp"

int main()
{
  ll t, a, c, b, d;
  cin >> t >> a >> c >> b >> d;
  IntegerLinearProgramming2D<> lp;
  lp.add(-1, 0, 0);
  lp.add(0, -1, 0);
  lp.add(c, -d, -t);
  auto answer = lp.minimize(a - c, b + d);
  assert(answer);
  PRINT(t + answer->first);
}
