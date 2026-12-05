#pragma once

#include "../template/template_all_but_modint.hpp"
#include "../utils/integer_arithmetic.hpp"
#include "../utils/larger_int.hpp"

/**
 * @brief 整数比の大小比較
 * @docs docs/math/compare_fraction.md
 */

// a/b と c/d を比較し、-1,0,1 を返す。分母は非零、符号は任意。
// 各分子・分母の絶対値が共通の符号なし整数型に収まればよく、交差積の値域は要求しない。
template <class A, class B, class C, class D>
constexpr int compare_fraction(A a, B b, C c, D d)
{
  static_assert(is_integral_ext<A> && is_integral_ext<B> && is_integral_ext<C> && is_integral_ext<D>);
  using U = common_type_t<unsigned int, make_unsigned_ext_t<A>, make_unsigned_ext_t<B>,
                          make_unsigned_ext_t<C>, make_unsigned_ext_t<D>>;
  assert(b != 0 && d != 0);
  bool negative1 = a != 0 && (is_negative(a) != is_negative(b));
  bool negative2 = c != 0 && (is_negative(c) != is_negative(d));
  if (negative1 != negative2) return negative1 ? -1 : 1;
  U x = unsigned_abs(a), y = unsigned_abs(b), z = unsigned_abs(c), w = unsigned_abs(d);
  int direction = negative1 ? -1 : 1;
  if (y == w) return direction * (int(x > z) - int(x < z));
  if constexpr (sizeof(U) > sizeof(ull))
  {
    if (((x | y | z | w) >> numeric_limits<ull>::digits) == 0)
    {
      U left = U(ull(x)) * ull(w), right = U(ull(z)) * ull(y);
      return direction * (int(left > right) - int(left < right));
    }
  }
  if constexpr (sizeof(U) < sizeof(u128))
  {
    using W = larger_int_t<U>;
    W left = W(x) * W(w), right = W(z) * W(y);
    return direction * (int(left > right) - int(left < right));
  }
  else
  {
    U left = 0, right = 0;
    bool overflow1 = __builtin_mul_overflow(x, w, &left);
    bool overflow2 = __builtin_mul_overflow(z, y, &right);
    if (overflow1 != overflow2) return direction * (overflow1 ? 1 : -1);
    if (!overflow1) return direction * (int(left > right) - int(left < right));
  }
  while (true)
  {
    U q1 = x / y, q2 = z / w;
    if (q1 != q2) return direction * (q1 < q2 ? -1 : 1);
    U r1 = x % y, r2 = z % w;
    if (r1 == 0 || r2 == 0) return direction * (int(r1 != 0) - int(r2 != 0));
    x = y; y = r1; z = w; w = r2;
    direction = -direction;
  }
}
