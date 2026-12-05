#pragma once

#include "../../algebra/lattice_path_power_sum.hpp"
#include "../../utils/integer_arithmetic.hpp"
#include "floor_monoid_product.hpp"

/**
 * @brief floor sum・一次式の剰余の個数
 * @docs docs/math/mod_of_linear/floor_sum.md
 */

namespace internal
{
// 0 <= a,b < m
template <class C, class U>
C floor_sum_unsigned(U n, U m, U a, U b)
{
  if (n == 0 || a == 0) return C(0);
  C ans = 0;
  bool negative = false;
  floor_path_reduce(n - 1, m, a, b, [&](auto count, auto q, auto, auto, auto quotient, auto gap)
  {
    const C term = C(q) * C(count + 1 - gap) - C(quotient) * lattice_path_triangle<C>(q);
    if (negative) ans -= term;
    else ans += term;
    negative = !negative;
  });
  return ans;
}

template <class C, class U, class I>
pair<C, U> floor_sum_normalize(I x, U mod)
{
  const U value = unsigned_abs(x), rem = value % mod;
  const C q = C(value / mod);
  if (is_negative(x))
    return {C(0) - q - C(int(rem != 0)), rem == 0 ? U(0) : mod - rem};
  return {q, rem};
}
}

// sum_{i=l}^{r-1} floor((a*i+b)/m)
template <class R, class L, class H, class M, class A, class B>
R floor_sum(L l, H r, M m, A a, B b)
{
  using U = common_type_t<unsigned int, make_unsigned_ext_t<L>, make_unsigned_ext_t<H>,
                          make_unsigned_ext_t<M>, make_unsigned_ext_t<A>, make_unsigned_ext_t<B>>;
  using C = unsigned_arithmetic_t<R>;
  assert(m > 0);
  const bool nl = is_negative(l), nr = is_negative(r);
  const U ul = unsigned_abs(l), ur = unsigned_abs(r);
  assert(nl != nr ? nl : (nl ? ul >= ur : ul <= ur));
  const U mod = U(m);

  const auto na = internal::floor_sum_normalize<C>(a, mod), nb = internal::floor_sum_normalize<C>(b, mod);
  const C qa = na.first, qb = nb.first;
  const U ra = na.second, rb = nb.second;
  auto prefix = [&](U n, bool negative) -> C
  {
    if (n == 0) return C(0);
    C q = qb;
    U rem = rb;
    if (negative)
    {
      q = qa - qb + C(int(ra > rb));
      rem = ra > rb ? ra - rb - 1 : mod - 1 - (rb - ra);
    }
    return qa * internal::lattice_path_triangle<C>(n) + q * C(n)
         + internal::floor_sum_unsigned<C>(n, mod, ra, rem);
  };
  const C ans = prefix(ur, nr) - prefix(ul, nl);
  if constexpr (is_integral_ext<R>) return wrapping_cast<R>(ans);
  else return R(ans);
}

template <class R, class N, class M, class A, class B>
R floor_sum(N n, M m, A a, B b)
{
  assert(!is_negative(n));
  return floor_sum<R>(0, n, m, a, b);
}

// (a*i+b) mod m (0 <= i < n) のうち [l,r) に入る項数
inline ll count_mod_of_linear(ll n, ll m, ll a, ll b, ll l, ll r)
{
  assert(n >= 0 && m >= 1);
  assert(0 <= l && l <= r && r <= m);
  if (l == r) return 0;
  a %= m;
  b %= m;
  if (a < 0) a += m;
  if (b < 0) b += m;
  return floor_sum<ull>(n, m, a, ull(b) + m - l)
       - floor_sum<ull>(n, m, a, ull(b) + m - r);
}
