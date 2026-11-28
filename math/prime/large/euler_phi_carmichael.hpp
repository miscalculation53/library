#pragma once

#include "template/template_all_but_modint.hpp"
#include "math/modint/modint.hpp"
#include "math/prime/prime_power.hpp"
#include "math/prime/large/primality_test.hpp"
#include "math/prime/large/factorize.hpp"

/**
 * @brief オイラーのファイ関数・カーマイケル関数
 * @docs docs/math/prime/large/euler_phi_carmichael.md
 */

template <class F, enable_if_t<FactorizationRange<F>, int> = 0>
ll euler_phi(const F &fac)
{
  ll res = 1;
  internal::for_each_prime_power(fac, [&](const auto &pp)
  {
    res *= pp.pe / pp.p * (pp.p - 1);
  });
  return res;
}

template <class F, enable_if_t<FactorizationRange<F>, int> = 0>
ll carmichael(const F &fac)
{
  ll res = 1;
  internal::for_each_prime_power(fac, [&](const auto &pp)
  {
    ll tmp = pp.pe / pp.p * (pp.p - 1);
    if (pp.p == 2 && pp.e >= 3)
      tmp /= 2;
    res = lcm(res, tmp);
  });
  return res;
}

template <class P>
ll euler_phi(const vc<PrimePower<P>> &fac) { return euler_phi<vc<PrimePower<P>>>(fac); }

template <class P>
ll carmichael(const vc<PrimePower<P>> &fac) { return carmichael<vc<PrimePower<P>>>(fac); }
