#pragma once

#include "acted_monoid/add_multivariate_power_sum.hpp"
#include "../utils/integer_arithmetic.hpp"

/**
 * @brief 格子経路の水平辺の始点における混合累乗和
 * @docs docs/algebra/lattice_path_power_sum.md
 */

namespace internal
{
template <class T, class I>
constexpr T lattice_path_triangle(I n)
{
  if (n == 0) return T(0);
  return n % 2 == 0 ? T(n / 2) * T(n - 1) : T(n) * T((n - 1) / 2);
}
}

template <class T, int P, int Q>
struct MonoidLatticePathPowerSum
{
  using M = MonoidMultivariatePowerSum<T, P, Q>;
  using AM = ActedMonoidAddMultivariatePowerSum<T, P, Q>;
  struct S
  {
    T dy{};
    typename M::S sum;
    CPP_DUMP_DEFINE_DATA(dy, sum);
  };
  static S op(const S &a, const S &b)
  {
    using C = unsigned_arithmetic_t<T>;
    S res;
    res.dy = T(C(a.dy) + C(b.dy));
    if constexpr (P == 0 && Q == 1)
    {
      res.sum.at({0, 0}) = T(C(a.sum.at({0, 0})) + C(b.sum.at({0, 0})));
      res.sum.at({0, 1}) = T(C(a.sum.at({0, 1})) + C(b.sum.at({0, 1}))
                           + C(a.dy) * C(b.sum.at({0, 0})));
    }
    else
      res.sum = M::op(a.sum, AM::mapping({a.sum.at({0, 0}), a.dy}, b.sum));
    return res;
  }
  static S e() { return {}; }
  static S horizontal()
  {
    S res;
    res.sum = typename M::S({T(0), T(0)});
    return res;
  }
  static S vertical()
  {
    S res;
    res.dy = T(1);
    return res;
  }
  template <class I>
  static S pow(const S &x, I k)
  {
    internal_monoid_power::check_exponent(k);
    if constexpr (P == 0 && Q == 1)
    {
      using C = unsigned_arithmetic_t<T>;
      S res;
      res.dy = T(internal_monoid_power::scale(C(x.dy), k));
      res.sum.at({0, 0}) = T(internal_monoid_power::scale(C(x.sum.at({0, 0})), k));
      C triangle{};
      if (k != 0)
      {
        const auto first = k % 2 == 0 ? k / 2 : k;
        const auto second = k % 2 == 0 ? k - 1 : (k - 1) / 2;
        triangle = internal_monoid_power::scale(internal_monoid_power::scale(C(1), first), second);
      }
      res.sum.at({0, 1}) = T(internal_monoid_power::scale(C(x.sum.at({0, 1})), k)
                           + C(x.sum.at({0, 0})) * C(x.dy) * triangle);
      return res;
    }
    else
      return internal_monoid_power::binary<MonoidLatticePathPowerSum>(x, k);
  }
};
