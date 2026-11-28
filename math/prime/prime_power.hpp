#pragma once

#include "template/template_all_but_modint.hpp"
#include "utils/larger_int.hpp"
#include "utils/is_integral_ext.hpp"

/**
 * @brief 素べき構造体
 * @docs docs/math/prime/prime_power.md
 */

template <class P>
struct PrimePower
{
  P p;
  int e;
  P pe;
  CPP_DUMP_DEFINE_DATA(p, e, pe);

  PrimePower() : p(-1), e(-1), pe(-1) {}
  PrimePower(P p, int e = 1)
    : p(p), e(e), pe(ipow<conditional_t<(sizeof(P) < sizeof(ll)), ll, remove_cv_t<P>>>(p, e)) {}
  PrimePower(P p, int e, P pe) : p(p), e(e), pe(pe) {}
  template <class P2>
  PrimePower(const PrimePower<P2> &pp) : p(pp.p), e(pp.e), pe(pp.pe) {}

  template <class P2>
  bool operator==(const PrimePower<P2> &rhs) const
  { return p == rhs.p && e == rhs.e && pe == rhs.pe; }
  template <class P2>
  bool operator!=(const PrimePower<P2> &rhs) const { return !(*this == rhs); }

  void mul_p()
  {
    using U = larger_int_t<P>;
    e++, pe = U(pe) * U(p);
  }
  void div_p() { e--, pe /= p; }
};

namespace internal
{
  struct factorization_multipass_iterator_tag : input_iterator_tag {};

  template <class T>
  struct prime_power_type : false_type {};
  template <class P>
  struct prime_power_type<PrimePower<P>> : true_type { using type = P; };

#if __cplusplus >= 202002L
  template <class F>
  auto factorization_begin(const F &fac) -> decltype(ranges::begin(fac)) { return ranges::begin(fac); }
  template <class F>
  auto factorization_end(const F &fac) -> decltype(ranges::end(fac)) { return ranges::end(fac); }
#else
  using std::begin;
  using std::end;
  template <class F>
  auto factorization_begin(const F &fac) -> decltype(begin(fac)) { return begin(fac); }
  template <class F>
  auto factorization_end(const F &fac) -> decltype(end(fac)) { return end(fac); }
#endif

  template <class F, class = void>
  struct factorization_range_type : false_type {};
  template <class F>
  struct factorization_range_type<F, void_t<
    decltype(factorization_begin(declval<const F &>())),
    decltype(factorization_end(declval<const F &>())),
    decltype(*factorization_begin(declval<const F &>())),
    typename iterator_traits<decltype(factorization_begin(declval<const F &>()))>::iterator_category,
    typename iterator_traits<decltype(factorization_begin(declval<const F &>()))>::value_type>>
    : bool_constant<(is_base_of_v<forward_iterator_tag,
        typename iterator_traits<decltype(factorization_begin(declval<const F &>()))>::iterator_category>
        || is_base_of_v<factorization_multipass_iterator_tag,
          typename iterator_traits<decltype(factorization_begin(declval<const F &>()))>::iterator_category>)
        && prime_power_type<typename iterator_traits<decltype(factorization_begin(declval<const F &>()))>::value_type>::value
        && is_same_v<remove_cv_t<remove_reference_t<decltype(*factorization_begin(declval<const F &>()))>>,
          typename iterator_traits<decltype(factorization_begin(declval<const F &>()))>::value_type>> {};
}

#if __cplusplus >= 202002L
template <class F>
concept FactorizationRange = ranges::forward_range<const F>
  && internal::prime_power_type<ranges::range_value_t<const F>>::value
  && is_same_v<remove_cv_t<remove_reference_t<ranges::range_reference_t<const F>>>, ranges::range_value_t<const F>>;
#else
template <class F>
inline constexpr bool FactorizationRange = internal::factorization_range_type<F>::value;
#endif

namespace internal
{
  template <class F, enable_if_t<FactorizationRange<F>, int> = 0>
  using factorization_prime_t = typename prime_power_type<
    typename iterator_traits<decltype(factorization_begin(declval<const F &>()))>::value_type>::type;

  template <class F, class = void>
  struct has_factorization_size : false_type {};
  template <class F>
  struct has_factorization_size<F, void_t<decltype(std::size(declval<const F &>()))>> : true_type {};

  template <class F, enable_if_t<FactorizationRange<F>, int> = 0>
  size_t factorization_size(const F &fac)
  {
    if constexpr (has_factorization_size<F>::value) return std::size(fac);
    else
    {
      size_t count = 0;
      auto it = factorization_begin(fac);
      const auto last = factorization_end(fac);
      for (; it != last; ++it) ++count;
      return count;
    }
  }

  template <class F, class Function, enable_if_t<FactorizationRange<F>, int> = 0>
  [[gnu::always_inline]] inline void for_each_prime_power(const F &fac, Function &&function)
  {
    auto it = factorization_begin(fac);
    const auto last = factorization_end(fac);
    for (; it != last; ++it) function(*it);
  }

  template <class P, class F, enable_if_t<FactorizationRange<F>, int> = 0>
  vc<PrimePower<P>> factorization_vector(const F &fac)
  {
    vc<PrimePower<P>> result;
    result.reserve(factorization_size(fac));
    for_each_prime_power(fac, [&](const auto &pp) { result.emplace_back(pp); });
    return result;
  }
}

template <class P>
class FactorizationView
#if __cplusplus >= 202002L
  : public ranges::view_interface<FactorizationView<P>>
#endif
{
  const PrimePower<P> *data_ = nullptr;
  size_t size_ = 0;

public:
  FactorizationView() = default;
  FactorizationView(const PrimePower<P> *data, size_t size) : data_(data), size_(size) {}
  const PrimePower<P> *data() const { return data_; }
  size_t size() const { return size_; }
  bool empty() const { return size_ == 0; }
  const PrimePower<P> &operator[](size_t i) const { assert(i < size_); return data_[i]; }
  const PrimePower<P> *begin() const { return data_; }
  const PrimePower<P> *end() const { return size_ ? data_ + size_ : data_; }
};

#if __cplusplus >= 202002L
template <class P>
inline constexpr bool ranges::enable_borrowed_range<FactorizationView<P>> = true;
#endif

template <class P = ll, size_t Capacity = 15>
class StoredFactorization
{
  static_assert(is_integral_ext<remove_cv_t<P>>);
  array<remove_cv_t<P>, Capacity> primes_, powers_;
  array<int, Capacity> exponents_;
  size_t count_;

  void copy_from(const StoredFactorization &other)
  {
    count_ = other.count_;
    copy_n(other.primes_.begin(), count_, primes_.begin());
    copy_n(other.powers_.begin(), count_, powers_.begin());
    copy_n(other.exponents_.begin(), count_, exponents_.begin());
  }

public:
  using value_type = PrimePower<P>;

  class Iterator
  {
    friend class StoredFactorization;
    const StoredFactorization *owner_ = nullptr;
    size_t index_ = 0;
    Iterator(const StoredFactorization *owner, size_t index) : owner_(owner), index_(index) {}

  public:
    using iterator_category = internal::factorization_multipass_iterator_tag;
    using iterator_concept = forward_iterator_tag;
    using value_type = PrimePower<P>;
    using difference_type = ptrdiff_t;
    using pointer = void;
    using reference = value_type;
    Iterator() = default;
    value_type operator*() const { return (*owner_)[index_]; }
    Iterator &operator++() { ++index_; return *this; }
    Iterator operator++(int) { auto old = *this; ++*this; return old; }
    bool operator==(const Iterator &other) const { return owner_ == other.owner_ && index_ == other.index_; }
    bool operator!=(const Iterator &other) const { return !(*this == other); }
    local(auto content() const
    {
      optional<value_type> value;
      if (owner_ && index_ < owner_->count_) value.emplace(**this);
      return pair{index_, value};
    })
  };

  StoredFactorization() : count_(0) {}
  StoredFactorization(initializer_list<value_type> values) : StoredFactorization()
  { for (const auto &pp : values) add(pp); }
  template <class F, enable_if_t<FactorizationRange<F>, int> = 0>
  explicit StoredFactorization(const F &fac) : StoredFactorization()
  { internal::for_each_prime_power(fac, [&](const auto &pp) { add(pp); }); }
  StoredFactorization(const StoredFactorization &other) { copy_from(other); }
  StoredFactorization(StoredFactorization &&other) noexcept
  { copy_from(other); other.count_ = 0; }
  StoredFactorization &operator=(const StoredFactorization &other)
  { if (this != &other) copy_from(other); return *this; }
  StoredFactorization &operator=(StoredFactorization &&other) noexcept
  { if (this != &other) { copy_from(other); other.count_ = 0; } return *this; }

  // 素べきを掛ける。同じ素因数はまとめ、異なる素因数の個数は Capacity 以下とする。
  void add(const value_type &pp)
  {
    assert(pp.p >= 2 && pp.e >= 0);
    if (pp.e == 0) return;
    size_t i = 0;
    while (i < count_ && primes_[i] < pp.p) ++i;
    if (i < count_ && primes_[i] == pp.p)
    {
      using U = conditional_t<is_unsigned_ext<remove_cv_t<P>>, u128, i128>;
      exponents_[i] += pp.e;
      powers_[i] = U(powers_[i]) * U(pp.pe);
      return;
    }
    assert(count_ < Capacity);
    for (size_t j = count_; j > i; --j)
    {
      primes_[j] = primes_[j - 1];
      powers_[j] = powers_[j - 1];
      exponents_[j] = exponents_[j - 1];
    }
    primes_[i] = pp.p;
    powers_[i] = pp.pe;
    exponents_[i] = pp.e;
    ++count_;
  }

  size_t size() const { return count_; }
  bool empty() const { return count_ == 0; }
  value_type operator[](size_t i) const
  { assert(i < count_); return {primes_[i], exponents_[i], powers_[i]}; }
  Iterator begin() const { return Iterator(this, 0); }
  Iterator end() const { return Iterator(this, count_); }
  operator vc<value_type>() const { return internal::factorization_vector<P>(*this); }
};

// n が m で割り切れる回数 e について、(e, m^e, n/m^e)
tuple<int, ll, ll> ord_pow_div(ll n, ll m)
{
  assert(m >= 2);
  if (m == 2)
  {
    int e = countr_zero(n);
    return {e, 1LL << e, n >> e};
  }
  if (n % m != 0)
    return {0, 1, n};
  n /= m;
  if (n % m != 0)
    return {1, m, n};
  n /= m;
  ll m2 = m * m;
  auto [f, m2f, nn] = ord_pow_div(n, m2);
  int e = 2 + 2 * f;
  ll me = m2f * m2;
  if (nn % m == 0)
    e++, me *= m, nn /= m;
  return {e, me, nn};
}

// 相異なる素因数
template <class F, enable_if_t<FactorizationRange<F>, int> = 0>
auto factors(const F &fac)
{
  using P = remove_cv_t<internal::factorization_prime_t<F>>;
  vc<P> res(internal::factorization_size(fac));
  size_t i = 0;
  internal::for_each_prime_power(fac, [&](const auto &pp) { res[i++] = pp.p; });
  return res;
}

template <class P>
vc<remove_cv_t<P>> factors(const vc<PrimePower<P>> &fac) { return factors<vc<PrimePower<P>>>(fac); }

// 引数 fac は素因数分解形
template <class F, enable_if_t<FactorizationRange<F>, int> = 0>
vc<ll> divisors_unsorted(const F &fac)
{
  size_t count = 1;
  internal::for_each_prime_power(fac, [&](const auto &pp) { count *= pp.e + 1; });
  vc<ll> res(count);
  res[0] = 1;
  size_t size = 1;
  internal::for_each_prime_power(fac, [&](const auto &pp)
  {
    const size_t next = size * (pp.e + 1);
    for (size_t i = size; i < next; i++) res[i] = res[i - size] * pp.p;
    size = next;
  });
  return res;
}

template <class P>
vc<ll> divisors_unsorted(const vc<PrimePower<P>> &fac)
{ return divisors_unsorted<vc<PrimePower<P>>>(fac); }

// 引数 fac は素因数分解形
template <class F, enable_if_t<FactorizationRange<F>, int> = 0>
vc<ll> divisors_sorted(const F &fac)
{
  auto res = divisors_unsorted(fac);
  sort(ALL(res));
  return res;
}

template <class P>
vc<ll> divisors_sorted(const vc<PrimePower<P>> &fac)
{ return divisors_sorted<vc<PrimePower<P>>>(fac); }

template <class F1, class F2, enable_if_t<FactorizationRange<F1> && FactorizationRange<F2>, int> = 0>
auto factorized_mul(const F1 &fac1, const F2 &fac2)
{
  using P = common_type_t<internal::factorization_prime_t<F1>, internal::factorization_prime_t<F2>>;
  vc<PrimePower<P>> fac;
  fac.reserve(internal::factorization_size(fac1) + internal::factorization_size(fac2));
  auto i = internal::factorization_begin(fac1);
  auto j = internal::factorization_begin(fac2);
  const auto end1 = internal::factorization_end(fac1);
  const auto end2 = internal::factorization_end(fac2);
  while (i != end1 && j != end2)
  {
    const auto &a = *i;
    const auto &b = *j;
    if (P(a.p) < P(b.p))
      fac.emplace_back(a), ++i;
    else if (P(a.p) > P(b.p))
      fac.emplace_back(b), ++j;
    else
    {
      if constexpr (is_integral_ext<P>)
      {
        using U = conditional_t<is_unsigned_ext<P>, u128, i128>;
        fac.emplace_back(P(a.p), a.e + b.e, U(a.pe) * U(b.pe));
      }
      else
      {
        using U = larger_int_t<P>;
        fac.emplace_back(P(a.p), a.e + b.e, U(a.pe) * U(b.pe));
      }
      i++, j++;
    }
  }
  while (i != end1) fac.emplace_back(*i++);
  while (j != end2) fac.emplace_back(*j++);
  return fac;
}

template <class P>
auto factorized_mul(const vc<PrimePower<P>> &fac1, const vc<PrimePower<P>> &fac2)
{ return factorized_mul<vc<PrimePower<P>>, vc<PrimePower<P>>>(fac1, fac2); }
