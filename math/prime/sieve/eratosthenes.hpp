#pragma once

#include "math/prime/sieve/internal_prime_sieve.hpp"
#include "math/prime/prime_power.hpp"

/**
 * @brief エラトステネスの篩
 * @docs docs/math/prime/sieve/eratosthenes.md
 */

struct Eratosthenes
{
private:
  using Byte = unsigned char;
  inline static constexpr array<int, 8> residues_{1, 7, 11, 13, 17, 19, 23, 29};
  inline static constexpr auto masks_ = [] {
    array<Byte, 30> masks{};
    for (int i = 0; i < 8; ++i) masks[residues_[i]] = Byte(1u << i);
    return masks;
  }();
  inline static constexpr auto prefixes_ = [] {
    auto masks = masks_;
    for (int i = 1; i < 30; ++i) masks[i] |= masks[i - 1];
    return masks;
  }();

  inline static ll flag_limit_ = 0, listed_ = 0;
  inline static vc<Byte> flags_;
  inline static vc<uint32_t> primes_;
  inline static int lpf_limit_ = 0;
  inline static vc<uint16_t> odd_ids_;
  inline static vc<PrimePower<int>> powers_;

  struct Strikes
  {
    int p;
    array<int, 8> next;
    array<Byte, 8> keep;
    CPP_DUMP_DEFINE_DATA(p, next, keep);
  };

  static void append_flag_primes(ll limit)
  {
    const int first = int(listed_ / 30), last = int(limit / 30);
    size_t capacity = primes_.size() + 3;
    int group = first;
    for (; group + 7 <= last; group += 8)
    {
      uint64_t word;
      memcpy(&word, flags_.data() + group, sizeof(word));
      capacity += popcount(word);
    }
    for (; group <= last; ++group) capacity += popcount(uint(flags_[group]));
    primes_.reserve(capacity);
    for (int p : {2, 3, 5})
      if (listed_ < p && p <= limit) primes_.push_back(p);
    for (group = first; group <= last; ++group)
    {
      uint bits = flags_[group];
      if (group == first) bits &= ~uint(prefixes_[listed_ % 30]);
      if (group == last) bits &= prefixes_[limit % 30];
      for (; bits; bits &= bits - 1)
        primes_.push_back(uint32_t(group) * 30 + residues_[countr_zero(bits)]);
    }
  }

  static void append_lpf_primes(int limit)
  {
    const size_t first = (size_t(max(2LL, listed_)) + 1) / 2;
    const size_t stop = (size_t(limit) + 1) / 2;
    const bool add_two = listed_ < 2 && limit >= 2;
    const auto added = count(odd_ids_.begin() + first, odd_ids_.begin() + stop, uint16_t(0));
    primes_.reserve(primes_.size() + added + add_two);
    if (add_two) primes_.push_back(2);
    for (size_t i = first; i < stop; ++i)
      if (!odd_ids_[i]) primes_.push_back(uint32_t(2 * i + 1));
  }

  static void extend_flags(ll limit)
  {
    assert(limit <= numeric_limits<uint32_t>::max());
    limit = max(limit, min<ll>(2 * flag_limit_, numeric_limits<uint32_t>::max()));
    const int groups = int(limit / 30 + 1);
    vc<Strikes> strikes;
    for (int p : internal::odd_sieving_primes(int(iroot(limit, 2))))
    {
      if (p <= 5) continue;
      Strikes s{p, {}, {}};
      for (int i = 0; i < 8; ++i)
      {
        const ll multiple = ll(p) * (p + (residues_[i] + 30 - p % 30) % 30);
        s.next[i] = int(multiple / 30);
        s.keep[i] = Byte(~masks_[multiple % 30]);
      }
      strikes.push_back(s);
    }
    flags_.assign(groups, Byte(255));
    flags_[0] &= Byte(254);
    flags_.back() &= prefixes_[limit % 30];
    const int block = max(1 << 15, int(strikes.size()));
    for (int first = 0; first < groups; first += block)
    {
      const int stop = min(groups, first + block);
      for (auto &s : strikes)
      {
        if (ll(s.p) * s.p >= 30LL * stop) break;
        for (int i = 0; i < 8; ++i)
        {
          int j = s.next[i];
          const Byte keep = s.keep[i];
          for (; j < stop; j += s.p) flags_[j] &= keep;
          s.next[i] = j;
        }
      }
    }
    flag_limit_ = limit;
  }

  static void extend_lpf(int requested)
  {
    const int limit = int(min<ll>(INT_MAX, max<ll>(requested, 2LL * lpf_limit_)));
    const auto base = primes<int>(iroot(limit, 2));
    struct Strike
    {
      uint32_t next, stride;
      uint16_t id;
      CPP_DUMP_DEFINE_DATA(next, stride, id);
    };
    vc<Strike> strikes;
    vc<PrimePower<int>> powers(1);
    for (size_t i = base.size<size_t>(); i > 1; --i)
    {
      const int p = base[i - 1];
      ll pe = p;
      for (int e = 1; pe <= limit; ++e, pe *= p)
      {
        const auto first = uint32_t(e == 1 ? ll(p) * p : pe);
        strikes.push_back({first / 2, uint32_t(pe), uint16_t(powers.size())});
        powers.emplace_back(p, e, int(pe));
      }
    }
    const uint32_t count = (uint32_t(limit) + 1) / 2;
    odd_ids_.assign(count, 0);
    const uint32_t block = max<uint32_t>(1 << 14, strikes.size());
    for (uint32_t first = 0; first < count; first += block)
    {
      const uint32_t stop = min(count, first + block);
      for (auto &s : strikes)
      {
        uint32_t j = s.next;
        for (; j < stop; j += s.stride) odd_ids_[j] = s.id;
        s.next = j;
      }
    }
    powers_.swap(powers);
    lpf_limit_ = limit;
  }

  static void ensure_lpf(int limit)
  {
    if (limit > lpf_limit_) extend_lpf(limit);
  }

  static PrimePower<int> decode_lpf(int x)
  {
    assert(2 <= x && x <= lpf_limit_);
    if (!(x & 1))
    {
      const int e = int(countr_zero(uint(x)));
      return {2, e, 1 << e};
    }
    const auto id = odd_ids_[x / 2];
    return id ? powers_[id] : PrimePower<int>(x, 1, x);
  }

public:
  template <class P = ll>
  using PrimeRange = internal::sieve_prime_range<P>;

  // limit 以下を素数判定に使えるようにする。limit は uint32_t の上限以下。
  static void reserve(ll limit)
  {
    if (limit > flag_limit_ && limit > lpf_limit_) extend_flags(limit);
  }

  // x が素数かを返す。正の x は uint32_t の上限以下。
  static bool is_prime(ll x)
  {
    if (x <= 5) return x == 2 || x == 3 || x == 5;
    if (x > flag_limit_)
    {
      if (x <= lpf_limit_) return (x & 1) & (odd_ids_[size_t(x - 1) / 2] == 0);
      if (!masks_[x % 30]) return false;
      extend_flags(x);
    }
    return (flags_[x / 30] & masks_[x % 30]) != 0;
  }

  // limit 以下の素数を昇順に列挙する。各素数を P で表せること。
  template <class P = ll>
  static PrimeRange<P> primes(ll limit)
  {
    if (limit > listed_)
    {
      reserve(limit);
      const ll available = max<ll>(flag_limit_, lpf_limit_);
      const ll stop = min(available, max(limit, 2 * listed_));
      if (stop <= flag_limit_) append_flag_primes(stop);
      else append_lpf_primes(int(stop));
      listed_ = stop;
    }
    return PrimeRange<P>(primes_, limit);
  }

  // 最小素因数表を用意した上限を返す。
  static int lpf_limit() { return lpf_limit_; }

  class LpfTable
  {
    friend struct Eratosthenes;
    int limit_;
    explicit LpfTable(int limit) : limit_(limit) {}

  public:
    // 2 <= x <= 取得時の上限。最小素因数と指数と素べきを返す。
    PrimePower<int> operator[](int x) const
    {
      assert(2 <= x && x <= limit_);
      return decode_lpf(x);
    }
    CPP_DUMP_DEFINE_DATA(limit_);
  };

  // limit まで用意した読み取り専用の最小素因数表を返す。
  static LpfTable lpf_table(int limit)
  {
    ensure_lpf(limit);
    return LpfTable(limit);
  }

  template <class P = int>
  class FactorRange
#if __cplusplus >= 202002L
    : public ranges::view_interface<FactorRange<P>>
#endif
  {
    friend struct Eratosthenes;
    int value_ = 1;
    explicit FactorRange(int value) : value_(value) {}

  public:
    class Iterator
    {
      friend class FactorRange;
      uint32_t remaining_ = 1;
      PrimePower<int> part_;
      explicit Iterator(int remaining) : remaining_(remaining)
      { if (remaining > 1) part_ = decode_lpf(remaining); }

    public:
      using iterator_category = internal::factorization_multipass_iterator_tag;
      using iterator_concept = forward_iterator_tag;
      using value_type = PrimePower<P>;
      using difference_type = ptrdiff_t;
      using pointer = void;
      using reference = value_type;
      Iterator() = default;
      CPP_DUMP_DEFINE_DATA(remaining_, part_);
      value_type operator*() const { return PrimePower<P>(part_); }
      Iterator &operator++()
      {
        if (remaining_ == uint32_t(part_.pe)) remaining_ = 1;
        else if (part_.p == 2) remaining_ >>= part_.e;
        else remaining_ /= uint32_t(part_.pe);
        if (remaining_ > 1) part_ = decode_lpf(int(remaining_));
        return *this;
      }
      Iterator operator++(int) { auto old = *this; ++*this; return old; }
      bool operator==(const Iterator &other) const { return remaining_ == other.remaining_; }
      bool operator!=(const Iterator &other) const { return !(*this == other); }
    };

    FactorRange() = default;
    bool empty() const { return value_ == 1; }
    Iterator begin() const { return Iterator(value_); }
    Iterator end() const { return Iterator(1); }
    operator vc<PrimePower<P>>() const { return internal::factorization_vector<P>(*this); }
  };

  template <class P = int>
  static optional<PrimePower<P>> lpf(int n)
  {
    assert(n >= 1);
    if (n == 1) return nullopt;
    ensure_lpf(n);
    return PrimePower<P>(decode_lpf(n));
  }

  // 重複を含めた素因数の個数 Ω(n)
  static int Omega(int n)
  {
    assert(1 <= n);
    static vc<unsigned char> table{0, 0};
    if (size_t(n) >= table.size())
    {
      ensure_lpf(n);
      const size_t first = table.size();
      table.resize(size_t(n) + 1);
      for (size_t i = first; i < table.size(); ++i)
      {
        if (!(i & 1)) table[i] = table[i / 2] + 1;
        else if (auto id = odd_ids_[i / 2]) table[i] = table[i / powers_[id].p] + 1;
        else table[i] = 1;
      }
    }
    return table[n];
  }

  // 計算量: O(n の素因数の種類数) = O(log n / loglog n)
  // 上記は全体の列挙時間。篩の拡張を除く範囲の生成は O(1)。
  template <class P = int>
  static FactorRange<P> factorize(int n)
  {
    assert(n >= 1);
    ensure_lpf(n);
    return FactorRange<P>(n);
  }
};
#if __cplusplus >= 202002L
template <class P>
inline constexpr bool ranges::enable_borrowed_range<Eratosthenes::FactorRange<P>> = true;
#endif
