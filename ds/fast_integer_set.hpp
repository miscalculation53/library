#pragma once

#include "../utils/relaxed_range.hpp"

#include "../template/template_all_but_modint.hpp"

/**
 * @brief 64 分木による整数集合
 * @docs docs/ds/fast_integer_set.md
 */

struct FastIntegerSet
{
private:
  int n = 0, num = 0;
  vvc<ull> seg;
  vvc<ull> excluded_seg;

  ull fast_set_mask(int word) const
  {
    return word == (n >> 6) ? (1ULL << (n & 63)) - 1 : ~0ULL;
  }

  bool fast_set_full(ull bits, int word) const
  {
    return bits == ~0ULL || (word == (n >> 6) && bits == (1ULL << (n & 63)) - 1);
  }

  void reset_excluded()
  {
    if (excluded_seg.empty()) return;
    int children = seg[0].size();
    for (auto &level : excluded_seg)
    {
      fill(ALL(level), ~0ULL);
      if (children & 63) level.back() = (1ULL << (children & 63)) - 1;
      children = level.size();
    }
  }

  void build_excluded()
  {
    if (excluded_seg.empty()) return;
    for (auto &level : excluded_seg) fill(ALL(level), 0);
    repi(word, seg[0].size())
      if (!fast_set_full(seg[0][word], word))
        excluded_seg[0][word >> 6] |= 1ULL << (word & 63);
    repi(h, 1, excluded_seg.size()) repi(i, excluded_seg[h - 1].size())
      if (excluded_seg[h - 1][i]) excluded_seg[h][i >> 6] |= 1ULL << (i & 63);
  }

  [[gnu::always_inline]] static inline void fast_set_insert(vvc<ull> &levels, int x, int first = 0)
  {
    for (size_t h = first; h < levels.size(); ++h)
    {
      ull &word = levels[h][x >> 6], old = word;
      word |= 1ULL << (x & 63);
      if (old) break;
      x >>= 6;
    }
  }

  [[gnu::always_inline]] static inline void fast_set_erase(vvc<ull> &levels, int x, int first = 0)
  {
    for (size_t h = first; h < levels.size(); ++h)
    {
      ull &word = levels[h][x >> 6];
      word &= ~(1ULL << (x & 63));
      if (word) break;
      x >>= 6;
    }
  }

  template <bool included>
  [[gnu::always_inline]] inline ull fast_set_bits(int level, int word) const
  {
    if constexpr (included) return seg[level][word];
    else
    {
      if (level) return excluded_seg[level - 1][word];
      return ~seg[0][word] & fast_set_mask(word);
    }
  }

public:
  FastIntegerSet() = default;
  explicit FastIntegerSet(int n) : n(n)
  {
    assert(n >= 0);
    for (int m = n; m > 0;)
    {
      m = m / 64 + (m % 64 != 0);
      seg.eb(m, 0);
      if (m == 1) break;
    }
    repi(h, 1, seg.size()) excluded_seg.eb(seg[h].size(), 0);
    reset_excluded();
  }
  template <class F>
  FastIntegerSet(int n, const F &f) : FastIntegerSet(n)
  {
    repi(i, n) if (f(i))
    {
      seg[0][i >> 6] |= 1ULL << (i & 63);
      num++;
    }
    repi(h, 1, seg.size()) repi(i, seg[h - 1].size())
      if (seg[h - 1][i]) seg[h][i >> 6] |= 1ULL << (i & 63);
    build_excluded();
  }

  FastIntegerSet(const FastIntegerSet &) = default;
  FastIntegerSet &operator=(const FastIntegerSet &) = default;
  FastIntegerSet(FastIntegerSet &&other) noexcept { swap(other); }
  FastIntegerSet &operator=(FastIntegerSet &&other) noexcept
  {
    if (this != &other)
    {
      FastIntegerSet tmp;
      tmp.swap(other);
      swap(tmp);
    }
    return *this;
  }

  int universe_size() const { return n; }
  int size() const { return num; }
  bool empty() const { return num == 0; }

  bool contains(int x) const
  {
    assert(0 <= x && x < n);
    return (seg[0][x >> 6] >> (x & 63)) & 1;
  }
  bool operator[](int x) const { return contains(x); }

  bool insert(int x)
  {
    assert(0 <= x && x < n);
    const int word_id = x >> 6;
    ull &word = seg[0][word_id];
    const ull bit = 1ULL << (x & 63), old = word;
    if (old & bit) return false;
    word |= bit;
    num++;
    if (old == 0) fast_set_insert(seg, word_id, 1);
    if (fast_set_full(word, word_id)) fast_set_erase(excluded_seg, word_id);
    return true;
  }

  bool erase(int x)
  {
    assert(0 <= x && x < n);
    const int word_id = x >> 6;
    ull &word = seg[0][word_id];
    const ull bit = 1ULL << (x & 63), old = word;
    if (!(old & bit)) return false;
    word &= ~bit;
    num--;
    if (word == 0) fast_set_erase(seg, word_id, 1);
    if (fast_set_full(old, word_id)) fast_set_insert(excluded_seg, word_id);
    return true;
  }

private:
  template <bool forward>
  static int fast_set_edge(ull bits)
  {
    if constexpr (forward) return __builtin_ctzll(bits);
    else return 63 - __builtin_clzll(bits);
  }

  template <bool forward, bool included>
  int fast_set_word(int level, int node, int bound) const
  {
    const ull children = fast_set_bits<included>(level, node);
    const int digit = (bound >> (6 * (level - 1))) & 63;
    const ull pivot = ull(1) << digit;
    if (children & pivot)
    {
      const int child = (node << 6) + digit;
      if (level == 1) return child;
      const int found = fast_set_word<forward, included>(level - 1, child, bound);
      if (found >= 0) return found;
    }

    ull candidates;
    if constexpr (forward) candidates = children & ~(pivot | (pivot - 1));
    else candidates = children & (pivot - 1);
    if (candidates == 0) return -1;

    int child = (node << 6) + fast_set_edge<forward>(candidates);
    for (--level; level >= 1; --level)
      child = (child << 6) + fast_set_edge<forward>(fast_set_bits<included>(level, child));
    return child;
  }

  template <bool forward>
  static ull fast_set_window(ull bits, int offset)
  {
    const ull pivot = ull(1) << offset;
    if constexpr (forward) return bits & ~(pivot - 1);
    else return bits & (pivot | (pivot - 1));
  }

  template <bool forward, bool included>
  [[gnu::noinline]] int fast_set_far(int next_summary) const
  {
    const int missing = forward ? n : -1;
    if (next_summary < 0 || next_summary >= int(seg[1].size())) return missing;
    const auto key_at_edge = [&](int word)
    {
      return (word << 6) + fast_set_edge<forward>(fast_set_bits<included>(0, word));
    };
    const ull adjacent = fast_set_bits<included>(1, next_summary);
    if (adjacent)
      return key_at_edge((next_summary << 6) + fast_set_edge<forward>(adjacent));
    const int parent = next_summary >> 6;
    const ull candidates = fast_set_window<forward>(fast_set_bits<included>(2, parent), next_summary & 63);
    if (candidates)
    {
      const int selected = (parent << 6) + fast_set_edge<forward>(candidates);
      const int word = (selected << 6) + fast_set_edge<forward>(fast_set_bits<included>(1, selected));
      return key_at_edge(word);
    }
    if (seg.size() == 3) return missing;
    const int remaining = forward ? ((parent + 1) << 12) : (parent << 12) - 1;
    if (remaining < 0 || remaining >= int(seg[0].size())) return missing;
    const int found = fast_set_word<forward, included>(int(seg.size()) - 1, 0, remaining);
    return found < 0 ? missing : key_at_edge(found);
  }

  template <bool forward, bool included = true>
  [[gnu::always_inline]] inline int fast_set_neighbor(int x) const
  {
    const int missing = forward ? n : -1;
    if constexpr (included)
    {
      if (num == 0) return missing;
    }
    else
    {
      if (num == n) return missing;
    }
    if constexpr (forward)
    {
      if (x >= n) return n;
      if (x < 0) x = 0;
    }
    else
    {
      if (x < 0) return -1;
      if (x >= n) x = n - 1;
    }

    const int word = x >> 6;
    const ull pivot = ull(1) << (x & 63);
    const ull bits = fast_set_bits<included>(0, word);
    ull candidates;
    if constexpr (forward) candidates = bits & ~(pivot - 1);
    else candidates = bits & (pivot | (pivot - 1));
    if (candidates) return (word << 6) + fast_set_edge<forward>(candidates);

    const int bound = word + (forward ? 1 : -1);
    if (bound < 0 || bound >= int(seg[0].size())) return missing;
    const int summary = bound >> 6;
    const ull nearby = fast_set_window<forward>(fast_set_bits<included>(1, summary), bound & 63);
    if (nearby)
    {
      const int selected = (summary << 6) + fast_set_edge<forward>(nearby);
      return (selected << 6) + fast_set_edge<forward>(fast_set_bits<included>(0, selected));
    }
    if (seg.size() == 2) return missing;
    return fast_set_far<forward, included>(summary + (forward ? 1 : -1));
  }

public:
  // included=false では未登録キーを検索する。左番兵は -1、右番兵は n。
  [[gnu::always_inline]] inline int geq_min(int x, bool included = true) const
  { return included ? fast_set_neighbor<true>(x) : fast_set_neighbor<true, false>(x); }
  int gt_min(int x, bool included = true) const
  { return x >= n - 1 ? n : geq_min(x + 1, included); }
  [[gnu::always_inline]] inline int leq_max(int x, bool included = true) const
  { return included ? fast_set_neighbor<false>(x) : fast_set_neighbor<false, false>(x); }
  int lt_max(int x, bool included = true) const
  { return x <= 0 ? -1 : leq_max(x - 1, included); }
  int min_element(bool included = true) const { return geq_min(0, included); }
  int max_element(bool included = true) const { return leq_max(n - 1, included); }

  template <class F>
  void enumerate(int l, int r, const F &f, bool included = true) const
  {
    assert(0 <= l && l <= r && r <= n);
    for (int x = geq_min(l, included); x < r; x = gt_min(x, included)) f(x);
  }
  template <class L, class R, class F>
  void enumerate_relaxed(L l, R r, const F &f, bool included = true) const
  {
    auto [a, b] = relaxed_range(l, r, n);
    enumerate(a, b, f, included);
  }

  void clear()
  {
    if (empty()) return;
    for (auto &level : seg) fill(ALL(level), 0);
    reset_excluded();
    num = 0;
  }

  vc<int> content(bool included = true) const
  {
    vc<int> res;
    res.reserve(included ? num : n - num);
    enumerate(0, n, [&](int x) { res.eb(x); }, included);
    return res;
  }

  class Range;
  class const_iterator
  {
    friend struct FastIntegerSet;
    friend class Range;
    const FastIntegerSet *st = nullptr;
    int key = 0, limit = 0;
    bool included = true;
    const_iterator(const FastIntegerSet *st, int key, int limit, bool included)
        : st(st), key(key), limit(limit), included(included) {}

  public:
    using iterator_category = input_iterator_tag;
    using value_type = int;
    using difference_type = ptrdiff_t;
    using reference = int;
    using pointer = const int *;
    const_iterator() = default;
    int operator*() const { return key; }
    const int *operator->() const { return &key; }
    const_iterator &operator++() { key = min(st->gt_min(key, included), limit); return *this; }
    const_iterator operator++(int) { auto old = *this; ++*this; return old; }
    bool operator==(const const_iterator &other) const
    { return st == other.st && key == other.key && limit == other.limit && included == other.included; }
    bool operator!=(const const_iterator &other) const { return !(*this == other); }
  };
  using iterator = const_iterator;
  iterator begin() const { return iterator(this, geq_min(0), n, true); }
  iterator end() const { return iterator(this, n, n, true); }
  const_iterator cbegin() const { return begin(); }
  const_iterator cend() const { return end(); }

  class Range
  {
    friend struct FastIntegerSet;
    const FastIntegerSet *st;
    int l, r;
    bool included;
    Range(const FastIntegerSet *st, int l, int r, bool included)
        : st(st), l(l), r(r), included(included) {}

  public:
    const_iterator begin() const { return const_iterator(st, min(st->geq_min(l, included), r), r, included); }
    const_iterator end() const { return const_iterator(st, r, r, included); }
  };

  Range range(int l, int r, bool included = true) const
  {
    assert(0 <= l && l <= r && r <= n);
    return Range(this, l, r, included);
  }
  template <class L, class R>
  Range range_relaxed(L l, R r, bool included = true) const
  {
    auto [a, b] = relaxed_range(l, r, n);
    return range(a, b, included);
  }

  void swap(FastIntegerSet &other) noexcept
  {
    std::swap(n, other.n), std::swap(num, other.num);
    seg.swap(other.seg);
    excluded_seg.swap(other.excluded_seg);
  }
  friend void swap(FastIntegerSet &a, FastIntegerSet &b) noexcept { a.swap(b); }
};
