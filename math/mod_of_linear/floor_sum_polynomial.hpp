#pragma once

#include "floor_sum.hpp"

/**
 * @brief 一次式の床関数と添字の混合累乗和
 * @docs docs/math/mod_of_linear/floor_sum_polynomial.md
 */

// R は混合累乗和の係数型。各成分は sum_{l<=i<r} i^p floor((a*i+b)/m)^q。
// m > 0、l <= r。各入力は bool を除く組み込み整数型。
template <class R, int P, int Q, class L, class H, class D, class A, class B>
typename MonoidMultivariatePowerSum<R, P, Q>::S floor_sum_polynomial(L l, H r, D m, A a, B b)
{
  using U = common_type_t<unsigned int, make_unsigned_ext_t<L>, make_unsigned_ext_t<H>,
                          make_unsigned_ext_t<D>, make_unsigned_ext_t<A>, make_unsigned_ext_t<B>>;
  using C = unsigned_arithmetic_t<R>;
  using M = MonoidLatticePathPowerSum<C, P, Q>;
  using AM = ActedMonoidAffineMultivariatePowerSum<C, P, Q>;
  assert(m > 0);
  const bool nl = is_negative(l), nr = is_negative(r);
  const U ul = unsigned_abs(l), ur = unsigned_abs(r), mod = U(m), slope = unsigned_abs(a);
  assert(nl != nr ? nl : (nl ? ul >= ur : ul <= ur));
  const auto na = internal::floor_sum_normalize<C>(a, mod), nb = internal::floor_sum_normalize<C>(b, mod);
  const C qa = na.first, qb = nb.first;
  const U ra = na.second, rb = nb.second;
  auto prefix = [&](U n, bool negative)
  {
    if (n == 0) return typename M::M::S{};
    C offset = qb;
    U rem = rb;
    if (negative)
    {
      const bool carry = rb < ra;
      offset = qb - qa - C(int(carry));
      rem = carry ? mod - (ra - rb) : rb - ra;
    }
    auto y = M::vertical();
    if (is_negative(a) != negative)
    {
      y.dy = C(0) - C(1);
      rem = mod - 1 - rem;
    }
    auto sum = floor_monoid_product<M>(n, mod, slope, rem, M::horizontal(), y).sum;
    typename AM::F f;
    f.c[1] = offset;
    if (negative) f.b[0] = C(0) - C(1), f.c[0] = C(0) - C(1);
    sum = AM::mapping(f, std::move(sum));
    if (negative) for (auto &value : sum.power_sum) value = C(0) - value;
    return sum;
  };
  const auto left = prefix(ul, nl), right = prefix(ur, nr);
  typename MonoidMultivariatePowerSum<R, P, Q>::S res;
  repi(k, M::M::size)
  {
    const C value = right.power_sum[k] - left.power_sum[k];
    if constexpr (is_integral_ext<R>) res.power_sum[k] = wrapping_cast<R>(value);
    else res.power_sum[k] = R(value);
  }
  return res;
}

// R は混合累乗和の係数型。各成分は sum_{0<=i<n} i^p floor((a*i+b)/m)^q。
// n >= 0、m > 0。各入力は bool を除く組み込み整数型。
template <class R, int P, int Q, class N, class D, class A, class B>
typename MonoidMultivariatePowerSum<R, P, Q>::S floor_sum_polynomial(N n, D m, A a, B b)
{
  assert(!is_negative(n));
  return floor_sum_polynomial<R, P, Q>(0, n, m, a, b);
}
