#define PROBLEM "https://yukicoder.me/problems/no/2101"

#define SINGLE_TESTCASE
#ifndef LOCAL
#define FAST_IO
#endif

#include "template/template_all_but_modint.hpp"
#include "ds/2d/offline/rectangle_sum.hpp"

void init() {}

void main2()
{
  LL(N);
  VEC(pll, N, AT);
  RectangleSum<GroupAddSub<pll>, ll> rs;
  rep(i, N)
  {
    auto [a, t] = AT[i];
    rs.point_add(i, a + t, {a + t, 1});
    rs.point_add(i, t, {-t, -1});
  }
  LL(Q);
  VEC(tlll, Q, DLR);
  fec([d, l, r] : DLR) rs.rectangle_sum(l - 1, r, d + 2, 3'000'000'000LL);
  auto res = rs.run();
  rep(q, Q) PRINT(res[q].first - (get<0>(DLR[q]) + 1) * res[q].second);
}

void test() {}

#include "template/template_main.hpp"
Main<init, main2, test> main_dummy;
int main() {}
