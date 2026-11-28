#pragma once

#include "integer_arithmetic.hpp"
#include "mul_add_divmod.hpp"

/**
 * @brief 二つの積の和の商・剰余
 * @docs docs/utils/sum_products_divmod.md
 */

// ab+cd = qm+r, 0<=r<m を満たす (q,r) を返す。m>0。
// I: 入力 a,b,c,d,m と返す商・剰余の符号付き整数型。商が I に収まること。
template <class I>
constexpr pair<I, I> sum_products_divmod(I a, I b, I c, I d, I m)
{
  static_assert(is_integral_ext<I> && is_signed_ext<I>);
  assert(m > 0);
  using U = unsigned_arithmetic_t<I>;
  if (m == 1) return {wrapping_cast<I>(U(a) * U(b) + U(c) * U(d)), 0};
  I x, y, z;
  if (!__builtin_mul_overflow(a, b, &x) && !__builtin_mul_overflow(c, d, &y) &&
      !__builtin_add_overflow(x, y, &z))
  {
    I q = z / m, r = z % m;
    if (r < 0) --q, r += m;
    return {q, r};
  }
  const U modulus = U(m);
  auto product = [&](I a, I b)
  {
    U x = unsigned_abs(a), y = unsigned_abs(b);
    auto qr = mul_add_divmod<U>(x % modulus, y, 0, modulus);
    qr.first += (x / modulus) * y;
    if ((a < 0) != (b < 0))
    {
      qr.first = U(0) - qr.first - U(qr.second != 0);
      if (qr.second != 0) qr.second = modulus - qr.second;
    }
    return qr;
  };
  auto p = product(a, b), q = product(c, d);
  U quotient = p.first + q.first, remainder;
  if (p.second >= modulus - q.second)
    remainder = p.second - (modulus - q.second), ++quotient;
  else remainder = p.second + q.second;
  return {wrapping_cast<I>(quotient), I(remainder)};
}
