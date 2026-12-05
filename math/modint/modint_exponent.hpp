#pragma once

#include "modint.hpp"
#include "../../algebra/monoid_power.hpp"
#include "../prime/large/euler_phi_carmichael.hpp"

#ifdef LOCAL
template <class mint>
class ExponentModint;

namespace cpp_dump::_detail
{
  template <class mint>
  string export_object_generic(
      const ExponentModint<mint> &, const string &, size_t, size_t,
      bool, const export_command &);
}
#endif

/**
 * @brief 加算・乗算・累乗を行える非負整数の剰余
 * @docs docs/math/modint/modint_exponent.md
 */

template <class mint>
class ExponentModint
{
  using mod_type = decltype(mint::mod());

  vc<ull> residue;
  ull capped;

#ifdef LOCAL
  template <class M>
  friend string cpp_dump::_detail::export_object_generic(
      const ExponentModint<M> &, const string &, size_t, size_t,
      bool, const cpp_dump::_detail::export_command &);
#endif

  template <class U>
  static ull multiply_mod(ull a, ull b, ull m) { return U(a) * b % m; }

  template <class U>
  struct ProductMod
  {
    using S = pair<ull, ull>;
    static S e() { return {1, 0}; }
    static S op(const S &a, const S &b)
    {
      if (a.second == 0) return b;
      if (b.second == 0) return a;
      return {multiply_mod<U>(a.first, b.first, a.second), a.second};
    }
  };

  struct ProductCap
  {
    using S = pair<ull, ull>;
    static S e() { return {1, 0}; }
    static S op(const S &a, const S &b)
    {
      if (a.second == 0) return b;
      if (b.second == 0) return a;
      return {min(u128(a.first) * b.first, u128(a.second)), a.second};
    }
  };

  static const vc<ull> &modulus_chain()
  {
    static vc<ull> chain;
    const mod_type m = mint::mod();
    if (chain.empty() || chain[0] != ull(m))
    {
      vc<ull> next{ull(m)};
      while (next.back() > 1)
        next.push_back(euler_phi(factorize(next.back())));
      if constexpr (is_dynamic_modint_v<mint>) mint::set_mod(m);
      chain = move(next);
    }
    return chain;
  }

public:
  // 法が動的な mint では、構築前に mint::set_mod(m) で法を設定する。
  ExponentModint() : residue(modulus_chain().size(), 0), capped(0) {}

  // 非負整数 x を表す。i128・u128 を含む整数型を受け取る。
  template <class I, enable_if_t<is_integral_ext<I>, int> = 0>
  ExponentModint(I x)
  {
    if constexpr (is_signed_ext<I>) assert(x >= 0);
    const auto &chain = modulus_chain();
    const u128 value = x;
    capped = min(value, u128(chain[0]));
    residue.resize(chain.size());
    for (int i = 0; i < int(chain.size()); i++)
      residue[i] = value % chain[i];
  }

  // 先頭の + を許す、空でない非負整数の十進文字列から構築する。
  template <class S, enable_if_t<internal::is_modint_decimal_input<S>, int> = 0>
  explicit ExponentModint(const S &s) : ExponentModint()
  {
    const ExponentModint ten = 10;
    internal::parse_modint_decimal(string_view(s), false, [&](int digit)
    {
      *this *= ten;
      *this += digit;
    });
  }

  static mod_type mod() { return mint::mod(); }

  template <class M = mint>
  static auto set_mod(mod_type m) -> decltype(M::set_mod(m)) { return M::set_mod(m); }

  // 現在の法に必要な前計算を行う。同じ法では計算済みの情報を再利用する。
  static void precompute() { (void)modulus_chain(); }

  // 表す非負整数を mod() で割った余りを返す。
  mod_type val() const { return residue[0]; }

  // 表す非負整数が 0 かを返す。
  bool is_zero() const { return capped == 0; }

  ExponentModint &operator+=(const ExponentModint &rhs)
  {
    const auto &chain = modulus_chain();
    capped = min(capped + rhs.capped, chain[0]);
    for (int i = 0; i < int(chain.size()); i++)
    {
      residue[i] += rhs.residue[i];
      if (residue[i] >= chain[i]) residue[i] -= chain[i];
    }
    return *this;
  }

  ExponentModint &operator*=(const ExponentModint &rhs)
  {
    const auto &chain = modulus_chain();
    capped = min(u128(capped) * rhs.capped, u128(chain[0]));
    for (int i = 0; i < int(chain.size()); i++)
      residue[i] = chain[i] <= UINT_MAX
        ? multiply_mod<ull>(residue[i], rhs.residue[i], chain[i])
        : multiply_mod<u128>(residue[i], rhs.residue[i], chain[i]);
    return *this;
  }

  friend ExponentModint operator+(ExponentModint lhs, const ExponentModint &rhs)
  {
    lhs += rhs;
    return lhs;
  }

  friend ExponentModint operator*(ExponentModint lhs, const ExponentModint &rhs)
  {
    lhs *= rhs;
    return lhs;
  }

  // 表す非負整数を指数とする累乗を返す。0^0 は 1 とする。
  ExponentModint pow(const ExponentModint &rhs) const
  {
    const auto &chain = modulus_chain();
    ExponentModint res;
    res.capped = pow_monoid<ProductCap>({capped, chain[0]}, rhs.capped).first;
    for (int i = 0; i + 1 < int(chain.size()); i++)
    {
      const ull exponent = rhs.residue[i + 1] + (rhs.capped >= chain[i + 1] ? chain[i + 1] : 0);
      res.residue[i] = chain[i] <= UINT_MAX
        ? pow_monoid<ProductMod<ull>>({residue[i], chain[i]}, exponent).first
        : pow_monoid<ProductMod<u128>>({residue[i], chain[i]}, exponent).first;
    }
    return res;
  }
};

#ifdef LOCAL
namespace cpp_dump::_detail
{
  template <class mint>
  string export_object_generic(
      const ExponentModint<mint> &value, const string &indent, size_t last_line_length,
      size_t current_depth, bool fail_on_newline, const export_command &command)
  {
    const auto &chain = ExponentModint<mint>::modulus_chain();
    map<ull, ull, greater<ull>> residues;
    for (int i = 0; i < int(chain.size()); i++)
      residues.emplace(chain[i], value.residue[i]);
    string class_name = es::class_name(get_typename<ExponentModint<mint>>());
    _p_CPP_DUMP_DEFINE_EXPORT_OBJECT_COMMON1;
    append_output("mod", value.mod());
    append_output("remainder", value.val());
    if (value.capped < chain[0]) append_output("value_range", value.capped);
    else append_output("value_range", ">=" + to_string(chain[0]));
    append_output("residues", residues);
    _p_CPP_DUMP_DEFINE_EXPORT_OBJECT_COMMON2;
  }
}
#endif
