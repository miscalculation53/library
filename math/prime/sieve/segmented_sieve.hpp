#pragma once

#include "template/template_all_but_modint.hpp"
#include "math/prime/sieve/eratosthenes.hpp"

/**
 * @brief 区間篩
 * @docs docs/math/prime/sieve/segmented_sieve.md
 */

namespace internal
{
  inline Eratosthenes::PrimeRange<> segmented_base_primes(ll r)
  { return Eratosthenes::primes(iroot(r, 2)); }
}

// l <= x <= r, p | x, p != x を満たす素数 p と整数 x の組を列挙する。
struct segmented_sieve
{
private:
  ll l_, r_;

  struct State
  {
    ll l, r, x = 0;
    vc<ll> rem;
    Eratosthenes::PrimeRange<> primes;
    size_t prime_index = 0, rem_index = 0;

    State(ll l, ll r) : l(l), r(r), rem(r - l + 1), primes(internal::segmented_base_primes(r))
    {
      for (size_t i = 0; i < rem.size(); ++i) rem[i] = l + ll(i);
    }

    pair<ll, ll> next()
    {
      while (prime_index < primes.size<size_t>())
      {
        const ll p = primes[prime_index];
        if (x == 0)
        {
          const ll q = max(2LL, divceil(l, p));
          if (q > r / p)
          {
            ++prime_index;
            continue;
          }
          x = q * p;
        }
        const ll current = x;
        ll &rest = rem[current - l];
        while (rest % p == 0) rest /= p;
        if (r - current >= p)
          x += p;
        else
          x = 0, ++prime_index;
        return {p, current};
      }
      while (rem_index < rem.size())
      {
        const size_t i = rem_index++;
        const ll current = l + ll(i);
        if (rem[i] > 1 && rem[i] != current)
          return {rem[i], current};
      }
      return {0, 0};
    }
  };

public:
  class Iterator
  {
    friend struct segmented_sieve;
    shared_ptr<State> state_;
    pair<ll, ll> value_{};
    Iterator(ll l, ll r) : state_(make_shared<State>(l, r)) { ++*this; }

  public:
    using iterator_category = input_iterator_tag;
    using value_type = pair<ll, ll>;
    using difference_type = ptrdiff_t;
    using pointer = void;
    using reference = value_type;

    Iterator() = default;
    value_type operator*() const { return value_; }
    Iterator &operator++()
    {
      value_ = state_->next();
      if (value_.first == 0) state_.reset();
      return *this;
    }
    Iterator operator++(int) { auto old = *this; ++*this; return old; }
    bool operator==(const Iterator &other) const
    {
      if (!state_ || !other.state_) return !state_ && !other.state_;
      return state_->l == other.state_->l && state_->r == other.state_->r && value_ == other.value_;
    }
    bool operator!=(const Iterator &other) const { return !(*this == other); }
  };

  segmented_sieve(ll l, ll r) : l_(l), r_(r) { assert(1 <= l && l <= r); }
  Iterator begin() const { return Iterator(l_, r_); }
  Iterator end() const { return Iterator(); }
};

class SegmentedFactorization
{
  friend SegmentedFactorization segmented_factorize(ll l, ll r);
  vc<int> offsets_;
  vc<PrimePower<ll>> values_;

  SegmentedFactorization(int rows, vc<int> owners, vc<PrimePower<ll>> values)
    : offsets_(rows + 1), values_(std::move(values))
  {
    for (int owner : owners) ++offsets_[owner + 1];
    partial_sum(offsets_.begin(), offsets_.end(), offsets_.begin());
    {
      auto next = offsets_;
      for (int &owner : owners) owner = next[owner]++;
    }
    for (int i = 0; i < int(owners.size()); ++i)
      while (owners[i] != i)
      {
        const int j = owners[i];
        swap(values_[i], values_[j]);
        swap(owners[i], owners[j]);
      }
  }

public:
  using value_type = FactorizationView<ll>;

  class Iterator
  {
    friend class SegmentedFactorization;
    const SegmentedFactorization *owner_ = nullptr;
    size_t index_ = 0;
    Iterator(const SegmentedFactorization *owner, size_t index) : owner_(owner), index_(index) {}

  public:
    using iterator_category = internal::factorization_multipass_iterator_tag;
    using iterator_concept = forward_iterator_tag;
    using value_type = FactorizationView<ll>;
    using difference_type = ptrdiff_t;
    using pointer = void;
    using reference = value_type;
    Iterator() = default;
    value_type operator*() const { return (*owner_)[index_]; }
    Iterator &operator++() { ++index_; return *this; }
    Iterator operator++(int) { auto old = *this; ++*this; return old; }
    bool operator==(const Iterator &other) const { return owner_ == other.owner_ && index_ == other.index_; }
    bool operator!=(const Iterator &other) const { return !(*this == other); }
    CPP_DUMP_DEFINE_DATA(owner_, index_);
  };

  SegmentedFactorization() = default;
  SegmentedFactorization(const SegmentedFactorization &) = default;
  SegmentedFactorization &operator=(const SegmentedFactorization &) = default;
  SegmentedFactorization(SegmentedFactorization &&other) noexcept
    : offsets_(std::move(other.offsets_)), values_(std::move(other.values_))
  { other.offsets_.clear(); other.values_.clear(); }
  SegmentedFactorization &operator=(SegmentedFactorization &&other) noexcept
  {
    if (this != &other)
    {
      offsets_ = std::move(other.offsets_);
      values_ = std::move(other.values_);
      other.offsets_.clear();
      other.values_.clear();
    }
    return *this;
  }
  size_t size() const { return offsets_.empty() ? 0 : offsets_.size() - 1; }
  bool empty() const { return size() == 0; }
  value_type operator[](size_t i) const
  {
    assert(i < size());
    const auto first = offsets_[i] ? values_.data() + offsets_[i] : values_.data();
    return {first, size_t(offsets_[i + 1] - offsets_[i])};
  }
  Iterator begin() const { return Iterator(this, 0); }
  Iterator end() const { return Iterator(this, size()); }
  operator vvc<PrimePower<ll>>() const
  {
    vvc<PrimePower<ll>> result;
    result.reserve(size());
    for (const auto row : *this) result.emplace_back(row.begin(), row.end());
    return result;
  }
};

// res[x - l] に x の素因数分解を、素因数の昇順で格納する。
inline SegmentedFactorization segmented_factorize(ll l, ll r)
{
  const auto range = segmented_sieve(l, r);
  const int n = r - l + 1;
  const auto primes = internal::segmented_base_primes(r);
  size_t capacity = n;
  if (size_t(n) >= primes.size<size_t>())
    for (ll p : primes)
      capacity += r / p - (l - 1) / p - (l <= p && p <= r);
  vc<unsigned char> seen(n);
  vc<int> owners;
  vc<PrimePower<ll>> values;
  owners.reserve(capacity);
  values.reserve(capacity);
  for (auto [p, x] : range)
  {
    auto [e, pe, rest] = ord_pow_div(x, p);
    owners.push_back(x - l);
    values.emplace_back(p, e, pe);
    seen[x - l] = 1;
  }
  for (int i = 0; i < n; ++i)
  {
    const ll x = l + ll(i);
    if (x >= 2 && !seen[i])
    {
      owners.push_back(i);
      values.emplace_back(x, 1, x);
    }
  }
  return SegmentedFactorization(n, std::move(owners), std::move(values));
}
