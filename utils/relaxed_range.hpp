#pragma once

#include "is_integral_ext.hpp"
#include "make_unsigned_ext.hpp"

/**
 * @brief 保持範囲との共通部分への区間の正規化
 * @docs docs/utils/relaxed_range.md
 */

namespace internal_relaxed_range
{
template <class I, class N>
constexpr N endpoint(I x, N n)
{
  static_assert(is_integral_ext<I> && is_integral_ext<N>);
  if constexpr (is_signed_ext<I>)
    if (x < 0) return N(0);
  using U = common_type_t<make_unsigned_ext_t<conditional_t<is_same_v<I, bool>, unsigned char, I>>,
                         make_unsigned_ext_t<N>>;
  return U(x) < U(n) ? N(x) : n;
}
}

// [l, r) と [0, n) の共通部分を返す。逆転区間は空として扱う。n は非負。
template <class L, class R, class N>
constexpr pair<N, N> relaxed_range(L l, R r, N n)
{
  static_assert(!is_same_v<N, bool>);
  assert(n >= 0);
  N a = internal_relaxed_range::endpoint(l, n);
  N b = internal_relaxed_range::endpoint(r, n);
  return {a, a < b ? b : a};
}
