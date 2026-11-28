#pragma once

#include "../utils/relaxed_range.hpp"
#include "../utils/integer_arithmetic.hpp"

#include "../template/template_all_but_modint.hpp"

/**
 * @brief 長さを実行時に決める bitset
 * @docs docs/ds/dynamic_bitset.md
 */

struct DynamicBitset
{
  using Word = ull;
  static constexpr int word_bits = numeric_limits<Word>::digits;

private:
  int n;
  vc<Word> dat;

  static int word_size(int n) { return (n + word_bits - 1) / word_bits; }
  static Word low_mask(int k)
  {
    return k == word_bits ? ~Word(0) : (Word(1) << k) - 1;
  }
  Word last_mask() const
  {
    return n % word_bits == 0 ? ~Word(0) : low_mask(n % word_bits);
  }
  void trim()
  {
    if (!dat.empty())
      dat.back() &= last_mask();
  }

  Word get_word(int i) const
  {
    int w = i / word_bits, b = i % word_bits;
    Word x = dat[w] >> b;
    if (b && w + 1 < SZ(dat))
      x |= dat[w + 1] << (word_bits - b);
    return x;
  }

  template <int op, class F>
  DynamicBitset &apply_slice(int l, int r, const DynamicBitset &b, int bl, const F &f)
  {
    assert(0 <= l && l <= r && r <= n);
    assert(0 <= bl && bl <= b.n);
    r = l + min(r - l, b.n - bl);
    if (l == r)
      return *this;

    if constexpr (op == 2)
    {
      if (this == &b && bl == 0 && l > 0)
      {
        int dw = l / word_bits, db = l % word_bits;
        int lw = l / word_bits, rw = (r - 1) / word_bits;
        repi(w, rw, lw - 1, -1)
        {
          Word x = dat[w - dw] << db;
          if (db && w > dw)
            x |= dat[w - dw - 1] >> (word_bits - db);
          int lo = max(l, w * word_bits), hi = min(r, (w + 1) * word_bits);
          Word mask = low_mask(hi - lo) << (lo % word_bits);
          Word added = x & ~dat[w] & mask;
          dat[w] |= x & mask;
          if constexpr (!is_same_v<F, nullptr_t>)
          {
            while (added)
            {
              f(w * word_bits + __builtin_ctzll(added));
              added &= added - 1;
            }
          }
        }
        return *this;
      }
    }

    auto apply_word = [&](int w)
    {
      int lo = max(l, w * word_bits), hi = min(r, (w + 1) * word_bits);
      int len = hi - lo, shift = lo % word_bits;
      Word mask = low_mask(len) << shift;
      Word x = (b.get_word(bl + lo - l) & low_mask(len)) << shift;
      Word old = dat[w], y;
      if constexpr (op == 0)
        y = x;
      else if constexpr (op == 1)
        y = old & x;
      else if constexpr (op == 2)
        y = old | x;
      else
        y = old ^ x;
      dat[w] = (old & ~mask) | (y & mask);
      if constexpr (!is_same_v<F, nullptr_t>)
      {
        Word added = dat[w] & ~old & mask;
        while (added)
        {
          f(w * word_bits + __builtin_ctzll(added));
          added &= added - 1;
        }
      }
    };

    int lw = l / word_bits, rw = (r - 1) / word_bits;
    if constexpr (op == 2 && is_same_v<F, nullptr_t>)
    {
      if (this != &b && lw < rw)
      {
        apply_word(lw);
        apply_word(rw);
        int si = bl + (lw + 1) * word_bits - l;
        int sw = si / word_bits, sb = si % word_bits;
        if (sb == 0)
          repi(w, lw + 1, rw) dat[w] |= b.dat[sw++];
        else
          repi(w, lw + 1, rw)
          {
            dat[w] |= (b.dat[sw] >> sb) | (b.dat[sw + 1] << (word_bits - sb));
            sw++;
          }
        return *this;
      }
    }
    if (this == &b && bl < l && l < bl + r - l)
      repi(w, rw, lw - 1, -1) apply_word(w);
    else
      repi(w, lw, rw + 1) apply_word(w);
    return *this;
  }
  template <int op, class L, class R, class G>
  DynamicBitset &apply_slice_relaxed(L l, R r, const DynamicBitset &source, int bl, const G &f)
  {
    assert(0 <= bl && bl <= source.n);
    auto [a, b] = relaxed_range(l, r, n);
    if (a == b) return *this;
    u128 skip = 0;
    if constexpr (is_signed_ext<L>)
      if (l < 0) skip = u128(unsigned_abs(l));
    if (skip >= u128(source.n - bl)) return *this;
    return apply_slice<op>(a, b, source, bl + int(skip), f);
  }

public:
  template <class Storage> class OnesRange;

  class OnesIterator
  {
    template <class Storage> friend class OnesRange;
    const vc<Word> *words = nullptr;
    int index = 0;
    Word pending = 0;

    void skip_empty()
    {
      while (index < SZ(*words))
      {
        pending = (*words)[index];
        if (pending) return;
        ++index;
      }
    }
    OnesIterator(const vc<Word> *words, int index) : words(words), index(index)
    {
      skip_empty();
    }

  public:
    using iterator_category = input_iterator_tag;
    using value_type = int;
    using difference_type = ptrdiff_t;
    using reference = int;
    using pointer = void;

    OnesIterator() = default;
    int operator*() const
    {
      assert(pending != 0);
      return index * word_bits + __builtin_ctzll(pending);
    }
    OnesIterator &operator++()
    {
      assert(pending != 0);
      pending &= pending - 1;
      if (pending == 0)
      {
        ++index;
        skip_empty();
      }
      return *this;
    }
    OnesIterator operator++(int) { auto old = *this; ++*this; return old; }
    bool operator==(const OnesIterator &other) const
    {
      return words == other.words && index == other.index && pending == other.pending;
    }
    bool operator!=(const OnesIterator &other) const { return !(*this == other); }
  };

  template <class Storage>
  class OnesRange
  {
    friend struct DynamicBitset;
    Storage storage;
    explicit OnesRange(Storage storage) : storage(std::move(storage)) {}
    const vc<Word> &words() const
    {
      if constexpr (is_pointer_v<Storage>) return *storage;
      else return storage;
    }

  public:
    using iterator = OnesIterator;
    using const_iterator = OnesIterator;
    iterator begin() const { return iterator(&words(), 0); }
    iterator end() const { return iterator(&words(), SZ(words())); }
    const_iterator cbegin() const { return begin(); }
    const_iterator cend() const { return end(); }
  };

  struct Reference
  {
    DynamicBitset *bs;
    int pos;

    operator bool() const { return bs->test(pos); }
    Reference &operator=(bool value)
    {
      bs->set(pos, value);
      return *this;
    }
    Reference &operator=(const Reference &ref) { return *this = bool(ref); }
    Reference &flip()
    {
      bs->flip(pos);
      return *this;
    }
  };

  DynamicBitset() : n(0) {}
  // 長さ n、全ビット value で初期化する。
  DynamicBitset(int n, bool value = false) : n(n), dat(n < 0 ? 0 : word_size(n), value ? ~Word(0) : 0)
  {
    assert(n >= 0);
    trim();
  }
  // s の右端を 0 bit 目として初期化する。
  explicit DynamicBitset(const string &s, char zero = '0', char one = '1') : n(0)
  {
    assign(s, zero, one);
  }

  // ビット数を返す。
  int size() const { return n; }
  // 64 bit ワード数と、下位から i 番目のワード。
  int word_count() const { return dat.size(); }
  Word word(int i) const { assert(0 <= i && i < word_count()); return dat[i]; }
  DynamicBitset &set_word(int i, Word value)
  {
    assert(0 <= i && i < word_count());
    dat[i] = value;
    if (i + 1 == word_count()) trim();
    return *this;
  }
  // 長さが 0 か返す。
  bool empty() const { return n == 0; }
  // 再確保せずに保持できるビット数を返す。
  int capacity() const { return int(dat.capacity()) * word_bits; }

  // 再確保せずに保持できる長さを n 以上にする。
  void reserve(int n)
  {
    assert(n >= 0);
    dat.reserve(word_size(n));
  }

  // 長さを n に変更し、新しく増えたビットを value にする。
  void resize(int n, bool value = false)
  {
    assert(n >= 0);
    int old = this->n;
    dat.resize(word_size(n));
    this->n = n;
    if (value && old < n)
      set_range(old, n);
    trim();
  }

  // s の右端を 0 bit 目として代入する。
  DynamicBitset &assign(const string &s, char zero = '0', char one = '1')
  {
    assert(zero != one);
    n = int(s.size());
    dat.assign(word_size(n), 0);
    repi(i, n)
    {
      char c = s[n - 1 - i];
      assert(c == zero || c == one);
      if (c == one)
        dat[i / word_bits] |= Word(1) << (i % word_bits);
    }
    return *this;
  }

  // i 番目のビットを返す。
  bool test(int i) const
  {
    assert(0 <= i && i < n);
    return dat[i / word_bits] >> (i % word_bits) & 1;
  }
  bool operator[](int i) const { return test(i); }
  Reference operator[](int i)
  {
    assert(0 <= i && i < n);
    return {this, i};
  }

  // i 番目のビットを value にする。
  DynamicBitset &set(int i, bool value = true)
  {
    assert(0 <= i && i < n);
    Word mask = Word(1) << (i % word_bits);
    if (value)
      dat[i / word_bits] |= mask;
    else
      dat[i / word_bits] &= ~mask;
    return *this;
  }
  // i 番目のビットを 0 にする。
  DynamicBitset &reset(int i) { return set(i, false); }
  // i 番目のビットを反転する。
  DynamicBitset &flip(int i)
  {
    assert(0 <= i && i < n);
    dat[i / word_bits] ^= Word(1) << (i % word_bits);
    return *this;
  }
  // 全ビットを 1 にする。
  DynamicBitset &set()
  {
    fill(ALL(dat), ~Word(0));
    trim();
    return *this;
  }
  // 全ビットを 0 にする。
  DynamicBitset &reset()
  {
    fill(ALL(dat), 0);
    return *this;
  }
  // 全ビットを反転する。
  DynamicBitset &flip()
  {
    fem(x : dat) x = ~x;
    trim();
    return *this;
  }

  // [l, r) のビットを value にする。
  DynamicBitset &set_range(int l, int r, bool value = true)
  {
    assert(0 <= l && l <= r && r <= n);
    if (!value)
      return reset_range(l, r);
    if (l == r)
      return *this;
    int lw = l / word_bits, rw = (r - 1) / word_bits;
    if (lw == rw)
      dat[lw] |= low_mask((r - 1) % word_bits + 1) & ~low_mask(l % word_bits);
    else
    {
      dat[lw] |= ~low_mask(l % word_bits);
      fill(dat.begin() + lw + 1, dat.begin() + rw, ~Word(0));
      dat[rw] |= low_mask((r - 1) % word_bits + 1);
    }
    trim();
    return *this;
  }
  template <class L, class R>
  DynamicBitset &set_range_relaxed(L l, R r, bool value = true)
  {
    auto [a, b] = relaxed_range(l, r, n);
    if (a < b) set_range(a, b, value);
    return *this;
  }

  // [l, r) のビットを 0 にする。
  DynamicBitset &reset_range(int l, int r)
  {
    assert(0 <= l && l <= r && r <= n);
    if (l == r)
      return *this;
    int lw = l / word_bits, rw = (r - 1) / word_bits;
    if (lw == rw)
      dat[lw] &= ~(low_mask((r - 1) % word_bits + 1) & ~low_mask(l % word_bits));
    else
    {
      dat[lw] &= low_mask(l % word_bits);
      fill(dat.begin() + lw + 1, dat.begin() + rw, 0);
      dat[rw] &= ~low_mask((r - 1) % word_bits + 1);
    }
    return *this;
  }
  template <class L, class R>
  DynamicBitset &reset_range_relaxed(L l, R r)
  {
    auto [a, b] = relaxed_range(l, r, n);
    if (a < b) reset_range(a, b);
    return *this;
  }

  // [l, r) のビットを反転する。
  DynamicBitset &flip_range(int l, int r)
  {
    assert(0 <= l && l <= r && r <= n);
    if (l == r)
      return *this;
    int lw = l / word_bits, rw = (r - 1) / word_bits;
    if (lw == rw)
      dat[lw] ^= low_mask((r - 1) % word_bits + 1) & ~low_mask(l % word_bits);
    else
    {
      dat[lw] ^= ~low_mask(l % word_bits);
      repi(w, lw + 1, rw) dat[w] = ~dat[w];
      dat[rw] ^= low_mask((r - 1) % word_bits + 1);
    }
    trim();
    return *this;
  }
  template <class L, class R>
  DynamicBitset &flip_range_relaxed(L l, R r)
  {
    auto [a, b] = relaxed_range(l, r, n);
    if (a < b) flip_range(a, b);
    return *this;
  }

  // 1 の個数を返す。
  int count() const
  {
    int res = 0;
    fec(x : dat) res += __builtin_popcountll(x);
    return res;
  }

  // [l, r) にある 1 の個数を返す。
  int count(int l, int r) const
  {
    assert(0 <= l && l <= r && r <= n);
    if (l == r)
      return 0;
    int lw = l / word_bits, rw = (r - 1) / word_bits;
    if (lw == rw)
      return __builtin_popcountll(dat[lw] & low_mask((r - 1) % word_bits + 1) & ~low_mask(l % word_bits));
    int res = __builtin_popcountll(dat[lw] & ~low_mask(l % word_bits));
    repi(w, lw + 1, rw) res += __builtin_popcountll(dat[w]);
    return res + __builtin_popcountll(dat[rw] & low_mask((r - 1) % word_bits + 1));
  }
  template <class L, class R>
  int count_relaxed(L l, R r) const
  {
    auto [a, b] = relaxed_range(l, r, n);
    return count(a, b);
  }

  // 1 が存在するか返す。
  bool any() const
  {
    fec(x : dat) if (x) return true;
    return false;
  }
  // [l, r) に 1 が存在するか返す。
  bool any(int l, int r) const { return count(l, r) != 0; }
  template <class L, class R>
  bool any_relaxed(L l, R r) const
  {
    return count_relaxed(l, r) != 0;
  }

  // 1 が存在しないか返す。
  bool none() const { return !any(); }
  // [l, r) に 1 が存在しないか返す。
  bool none(int l, int r) const { return !any(l, r); }
  template <class L, class R>
  bool none_relaxed(L l, R r) const
  {
    return !any_relaxed(l, r);
  }

  // 全ビットが 1 か返す。
  bool all() const { return count() == n; }
  // [l, r) の全ビットが 1 か返す。
  bool all(int l, int r) const { return count(l, r) == r - l; }
  template <class L, class R>
  bool all_relaxed(L l, R r) const
  {
    auto [a, b] = relaxed_range(l, r, n);
    return count(a, b) == b - a;
  }

  // 最初の value の位置を返す。右番兵は n。
  int find_first(bool value = true) const { return find_next(-1, value); }
  // i より右にある最初の value の位置を返す。右番兵は n。
  int find_next(int i, bool value = true) const
  {
    assert(-1 <= i && i < n);
    i++;
    if (i == n)
      return n;
    int w = i / word_bits, b = i % word_bits;
    Word x = (value ? dat[w] : ~dat[w]) & (~Word(0) << b);
    while (true)
    {
      if (x)
      {
        int res = w * word_bits + __builtin_ctzll(x);
        return min(res, n);
      }
      if (++w == SZ(dat))
        return n;
      x = value ? dat[w] : ~dat[w];
    }
  }
  // 最後の value の位置を返す。左番兵は -1。
  int find_last(bool value = true) const { return find_prev(n, value); }
  // i より左にある最初の value の位置を返す。左番兵は -1。
  int find_prev(int i, bool value = true) const
  {
    assert(0 <= i && i <= n);
    if (i == 0)
      return -1;
    i--;
    int w = i / word_bits, b = i % word_bits;
    Word x = (value ? dat[w] : ~dat[w]) & low_mask(b + 1);
    while (true)
    {
      if (x)
        return w * word_bits + 63 - __builtin_clzll(x);
      if (w-- == 0)
        return -1;
      x = value ? dat[w] : ~dat[w];
    }
  }

  // 1 の位置を昇順に列挙する。一時オブジェクトではワード列を範囲へ移す。
  auto ones() const & { return OnesRange<const vc<Word> *>(&dat); }
  auto ones() &&
  {
    auto result = OnesRange<vc<Word>>(std::move(dat));
    n = 0;
    dat.clear();
    return result;
  }
  auto ones() const && { return OnesRange<vc<Word>>(dat); }

  DynamicBitset &operator&=(const DynamicBitset &b)
  {
    assert(n == b.n);
    repi(i, SZ(dat)) dat[i] &= b.dat[i];
    return *this;
  }
  DynamicBitset &operator|=(const DynamicBitset &b)
  {
    assert(n == b.n);
    repi(i, SZ(dat)) dat[i] |= b.dat[i];
    return *this;
  }
  DynamicBitset &operator^=(const DynamicBitset &b)
  {
    assert(n == b.n);
    repi(i, SZ(dat)) dat[i] ^= b.dat[i];
    return *this;
  }
  friend DynamicBitset operator&(DynamicBitset a, const DynamicBitset &b) { return a &= b; }
  friend DynamicBitset operator|(DynamicBitset a, const DynamicBitset &b) { return a |= b; }
  friend DynamicBitset operator^(DynamicBitset a, const DynamicBitset &b) { return a ^= b; }
  DynamicBitset operator~() const { return DynamicBitset(*this).flip(); }

  DynamicBitset &operator<<=(int k)
  {
    assert(k >= 0);
    if (k >= n)
      return reset();
    if (k == 0)
      return *this;
    int dw = k / word_bits, db = k % word_bits;
    repi(i, SZ(dat) - 1, dw - 1, -1)
    {
      Word x = dat[i - dw] << db;
      if (db && i > dw)
        x |= dat[i - dw - 1] >> (word_bits - db);
      dat[i] = x;
    }
    fill(dat.begin(), dat.begin() + dw, 0);
    trim();
    return *this;
  }

  DynamicBitset &operator>>=(int k)
  {
    assert(k >= 0);
    if (k >= n)
      return reset();
    if (k == 0)
      return *this;
    int dw = k / word_bits, db = k % word_bits, m = SZ(dat);
    repi(i, m - dw)
    {
      Word x = dat[i + dw] >> db;
      if (db && i + dw + 1 < m)
        x |= dat[i + dw + 1] << (word_bits - db);
      dat[i] = x;
    }
    fill(dat.end() - dw, dat.end(), 0);
    trim();
    return *this;
  }
  DynamicBitset operator<<(int k) const { return DynamicBitset(*this) <<= k; }
  DynamicBitset operator>>(int k) const { return DynamicBitset(*this) >>= k; }

  // 第 i ビットを (i+k) mod n へ移す
  DynamicBitset rotated_left(int k) const
  {
    if (n == 0)
      return {};
    k %= n;
    if (k < 0) k += n;
    if (k == 0)
      return *this;
    DynamicBitset res(n);
    int p = n - k;
    repi(i, SZ(dat))
    {
      Word x = get_word(p);
      const int tail = n - p;
      if (tail < word_bits)
        x |= dat[0] << tail;
      res.dat[i] = x;
      p += word_bits;
      if (p >= n) p -= n;
    }
    res.trim();
    return res;
  }
  // 第 i ビットを (i-k) mod n へ移す
  DynamicBitset rotated_right(int k) const
  {
    return rotated_left(n == 0 ? 0 : -(k % n));
  }
  // 第 i ビットを (i+k) mod n へ移す
  DynamicBitset &rotate_left(int k)
  {
    if (n != 0 && k % n != 0)
      *this = rotated_left(k);
    return *this;
  }
  // 第 i ビットを (i-k) mod n へ移す
  DynamicBitset &rotate_right(int k)
  {
    return rotate_left(n == 0 ? 0 : -(k % n));
  }

  DynamicBitset &assign_slice(int l, int r, const DynamicBitset &b, int bl)
  {
    return apply_slice<0>(l, r, b, bl, nullptr);
  }
  template <class L, class R>
  DynamicBitset &assign_slice_relaxed(L l, R r, const DynamicBitset &b, int bl)
  {
    return apply_slice_relaxed<0>(l, r, b, bl, nullptr);
  }

  DynamicBitset &and_slice(int l, int r, const DynamicBitset &b, int bl)
  {
    return apply_slice<1>(l, r, b, bl, nullptr);
  }
  template <class L, class R>
  DynamicBitset &and_slice_relaxed(L l, R r, const DynamicBitset &b, int bl)
  {
    return apply_slice_relaxed<1>(l, r, b, bl, nullptr);
  }

  DynamicBitset &or_slice(int l, int r, const DynamicBitset &b, int bl)
  {
    return apply_slice<2>(l, r, b, bl, nullptr);
  }
  template <class L, class R>
  DynamicBitset &or_slice_relaxed(L l, R r, const DynamicBitset &b, int bl)
  {
    return apply_slice_relaxed<2>(l, r, b, bl, nullptr);
  }

  template <class F>
  DynamicBitset &or_slice(int l, int r, const DynamicBitset &b, int bl, const F &f)
  {
    return apply_slice<2>(l, r, b, bl, f);
  }
  template <class L, class R, class F>
  DynamicBitset &or_slice_relaxed(L l, R r, const DynamicBitset &b, int bl, const F &f)
  {
    return apply_slice_relaxed<2>(l, r, b, bl, f);
  }

  [[gnu::always_inline]] DynamicBitset &xor_slice(int l, int r, const DynamicBitset &b, int bl)
  {
    if (l == bl && l % word_bits == 0 && r == n && n == b.n)
    {
      assert(0 <= l && l <= r);
      repi(w, l / word_bits, SZ(dat)) dat[w] ^= b.dat[w];
      return *this;
    }
    return apply_slice<3>(l, r, b, bl, nullptr);
  }
  template <class L, class R>
  DynamicBitset &xor_slice_relaxed(L l, R r, const DynamicBitset &b, int bl)
  {
    return apply_slice_relaxed<3>(l, r, b, bl, nullptr);
  }

  // 末尾に value を追加する。
  void push_back(bool value)
  {
    int i = n;
    resize(n + 1);
    if (value)
      set(i);
  }
  // 末尾のビットを削除する。
  void pop_back()
  {
    assert(n > 0);
    resize(n - 1);
  }

  // 上位ビットから並べた文字列を返す。
  string to_string(char zero = '0', char one = '1') const
  {
    assert(zero != one);
    string res(n, zero);
    repi(i, n) if (test(i)) res[n - 1 - i] = one;
    return res;
  }

  // 添字順のビット列を返す。
  vc<bool> content() const
  {
    vc<bool> res(n);
    repi(i, n) res[i] = test(i);
    return res;
  }

  friend bool operator==(const DynamicBitset &a, const DynamicBitset &b)
  {
    return a.n == b.n && a.dat == b.dat;
  }
  friend bool operator!=(const DynamicBitset &a, const DynamicBitset &b) { return !(a == b); }
  friend bool operator<(const DynamicBitset &a, const DynamicBitset &b)
  {
    assert(a.n == b.n);
    repi(i, SZ(a.dat) - 1, -1, -1)
      if (a.dat[i] != b.dat[i])
        return a.dat[i] < b.dat[i];
    return false;
  }
  friend bool operator>(const DynamicBitset &a, const DynamicBitset &b) { return b < a; }
  friend bool operator<=(const DynamicBitset &a, const DynamicBitset &b) { return !(b < a); }
  friend bool operator>=(const DynamicBitset &a, const DynamicBitset &b) { return !(a < b); }
};

#if defined LOCAL or not defined FAST_IO
istream &operator>>(istream &is, DynamicBitset &a)
{
  string s;
  is >> s;
  if (is)
    a.assign(s);
  return is;
}
ostream &operator<<(ostream &os, const DynamicBitset &a)
{
  return os << a.to_string();
}
#else
void rd1(DynamicBitset &a)
{
  string s;
  fastio::rd1(s);
  a.assign(s);
}
void wt1(const DynamicBitset &a)
{
  fastio::wt1(a.to_string());
}
#endif
