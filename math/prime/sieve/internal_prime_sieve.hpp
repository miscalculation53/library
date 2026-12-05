#pragma once

#include "template/template_all_but_modint.hpp"

struct Eratosthenes;

namespace internal
{
  template <class P>
  class sieve_prime_range
  {
    friend struct ::Eratosthenes;
    const vc<uint32_t> *primes_;
    size_t count_;
    sieve_prime_range(const vc<uint32_t> &primes, ll limit) : primes_(&primes)
    {
      const auto last = primes.begin() + clamp<ll>(limit, 0, primes.size());
      count_ = upper_bound(primes.begin(), last, limit) - primes.begin();
    }

  public:
    class Iterator
    {
      friend class sieve_prime_range;
      const vc<uint32_t> *primes_ = nullptr;
      size_t index_ = 0;
      Iterator(const vc<uint32_t> *primes, size_t index) : primes_(primes), index_(index) {}

    public:
      using iterator_category = input_iterator_tag;
      using value_type = P;
      using difference_type = ptrdiff_t;
      using pointer = void;
      using reference = P;
      Iterator() = default;
      P operator*() const { return P((*primes_)[index_]); }
      Iterator &operator++() { ++index_; return *this; }
      Iterator operator++(int) { auto old = *this; ++*this; return old; }
      bool operator==(const Iterator &other) const { return primes_ == other.primes_ && index_ == other.index_; }
      bool operator!=(const Iterator &other) const { return !(*this == other); }
      CPP_DUMP_DEFINE_DATA(index_);
    };

    template <class I = ll>
    I size() const { return I(count_); }
    bool empty() const { return count_ == 0; }
    P operator[](size_t i) const { assert(i < count_); return P((*primes_)[i]); }
    Iterator begin() const { return Iterator(primes_, 0); }
    Iterator end() const { return Iterator(primes_, count_); }
    CPP_DUMP_DEFINE_DATA(count_);
  };

  // 上限 limit 以下の奇素数を昇順に返す。篩の基底素数の準備に使う。
  inline vc<int> odd_sieving_primes(int limit)
  {
    vc<unsigned char> composite((limit + 1) / 2);
    vc<int> result;
    for (int p = 3; p <= limit; p += 2)
      if (!composite[p / 2])
      {
        result.push_back(p);
        if (p <= limit / p)
          for (int j = p * p / 2; j < int(composite.size()); j += p) composite[j] = 1;
      }
    return result;
  }
}
