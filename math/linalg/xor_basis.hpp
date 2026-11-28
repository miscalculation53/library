#pragma once

#include "../../ds/dynamic_bitset.hpp"
#include "../../utils/is_integral_ext.hpp"
#include "../../utils/make_unsigned_ext.hpp"
#include "internal_basis_tag.hpp"

/**
 * @brief XOR 基底
 * @docs docs/math/linalg/xor_basis.md
 */

namespace internal
{
template <class V, class = void>
struct XorBasisVector;

template <class V>
struct XorBasisVector<V, enable_if_t<is_integral_ext<V> && is_unsigned_ext<V> && !is_same_v<V, bool>>>
{
  static constexpr int default_dimension = numeric_limits<V>::digits;
  static_assert(default_dimension <= 128);
  using Coefficient = V;
  static bool valid(const V &value, int dimension)
  {
    return 0 <= dimension && dimension <= default_dimension &&
           (dimension == default_dimension || (value >> dimension) == V(0));
  }
  static V zero(int) { return V(0); }
  static bool empty(const V &value) { return value == V(0); }
  static bool test(const V &value, int i) { return (value >> i) & V(1); }
  static int top(const V &value)
  {
    if (value == V(0)) return -1;
    if constexpr (default_dimension <= 64) return 63 - __builtin_clzll(ull(value));
    else
    {
      ull high = ull(value >> 64);
      return high ? 127 - __builtin_clzll(high) : 63 - __builtin_clzll(ull(value));
    }
  }
  static int top_xor(const V &a, const V &b) { return top(a ^ b); }
  static Coefficient coefficient_zero(int) { return V(0); }
  static Coefficient coefficient_unit(int i) { return V(1) << i; }
  static void coefficient_add(Coefficient &a, const Coefficient &b) { a ^= b; }
  static bool coefficient_test(const Coefficient &a, int i) { return test(a, i); }
};

template <>
struct XorBasisVector<DynamicBitset>
{
  static constexpr int default_dimension = 0;
  using Coefficient = DynamicBitset;
  static bool valid(const DynamicBitset &value, int dimension) { return value.size() == dimension; }
  static DynamicBitset zero(int dimension) { return DynamicBitset(dimension); }
  static bool empty(const DynamicBitset &value) { return value.none(); }
  static bool test(const DynamicBitset &value, int i) { return value.test(i); }
  static int top(const DynamicBitset &value) { return value.find_last(); }
  static int top_xor(const DynamicBitset &a, const DynamicBitset &b)
  {
    for (int i = a.word_count() - 1; i >= 0; i--)
    {
      ull word = a.word(i) ^ b.word(i);
      if (word) return i * 64 + 63 - __builtin_clzll(word);
    }
    return -1;
  }
  static Coefficient coefficient_zero(int rank) { return Coefficient(rank); }
  static Coefficient coefficient_unit(int i)
  {
    Coefficient value(i + 1);
    value.set(i);
    return value;
  }
  static void coefficient_add(Coefficient &a, const Coefficient &b)
  {
    if (a.size() < b.size()) a.resize(b.size());
    a.xor_slice(0, b.size(), b, 0);
  }
  static bool coefficient_test(const Coefficient &a, int i) { return a.test(i); }
};
} // namespace internal

template <class V = ull, bool Restore = false, class Tag = int>
class XorBasis
{
  template <class, bool, class> friend class XorBasis;
  using Traits = internal::XorBasisVector<V>;
  using TagData = internal::BasisTag<Tag>;
  using StoredTag = typename TagData::Type;
  static constexpr bool tagged = !is_void_v<Tag>;

public:
  using Value = V;
  using Coefficient = typename Traits::Coefficient;
  using TagType = Tag;

private:
  using StoredCoefficient = conditional_t<Restore, Coefficient, monostate>;
  struct Row : TagData
  {
    int pivot;
    V value;
    StoredCoefficient coefficient;
#ifdef LOCAL
    auto dump_data() const
    {
      auto fields = make_tuple(_p_LIBRARY_CPP_DUMP_MEMBER(pivot), _p_LIBRARY_CPP_DUMP_MEMBER(value));
      if constexpr (tagged && Restore)
        return tuple_cat(fields, make_tuple(_p_LIBRARY_CPP_DUMP_MEMBER(this->tag), _p_LIBRARY_CPP_DUMP_MEMBER(coefficient)));
      else if constexpr (tagged)
        return tuple_cat(fields, make_tuple(_p_LIBRARY_CPP_DUMP_MEMBER(this->tag)));
      else if constexpr (Restore)
        return tuple_cat(fields, make_tuple(_p_LIBRARY_CPP_DUMP_MEMBER(coefficient)));
      else return fields;
    }
#endif
    Row(int pivot, V value, StoredCoefficient coefficient, StoredTag tag)
        : TagData(std::move(tag)), pivot(pivot), value(std::move(value)), coefficient(std::move(coefficient)) {}
  };
  int dimension_;
  bool use_tags_ = false;
  vc<Row> rows_;
  vc<V> original_;

  int rank_impl(const StoredTag *threshold) const
  {
    if (!threshold) return rank();
    int result = 0;
    for (const auto &row : rows_) if (row.accepts(threshold)) result++;
    return result;
  }

  V reduce_impl(V value, const StoredTag *threshold, Coefficient *coefficient = nullptr) const
  {
    assert(Traits::valid(value, dimension_));
    for (const auto &row : rows_) if (row.accepts(threshold) && Traits::test(value, row.pivot))
    {
      value ^= row.value;
      if constexpr (Restore) if (coefficient) Traits::coefficient_add(*coefficient, row.coefficient);
    }
    return value;
  }

  optional<Coefficient> restore_impl(V value, const StoredTag *threshold) const
  {
    Coefficient coefficient = Traits::coefficient_zero(rank());
    if (!Traits::empty(reduce_impl(std::move(value), threshold, &coefficient))) return nullopt;
    return coefficient;
  }

  template <bool UseTags>
  bool insert_impl(const V &value, StoredTag tag)
  {
    assert(Traits::valid(value, dimension_));
    if constexpr (!UseTags) if (rank() == dimension_) return false;
    V residual = value;
    StoredCoefficient coefficient;
    if constexpr (Restore)
    {
      optional<Coefficient> c;
      if constexpr (UseTags)
      {
        bool may_swap = any_of(rows_.begin(), rows_.end(), [&](const Row &row) { return row.tag < tag; });
        if (!may_swap && rank() == dimension_) return false;
        if (may_swap) c = restore_impl(value, nullptr);
      }
      coefficient = c ? std::move(*c) : Traits::coefficient_unit(rank());
    }
    int pivot = Traits::top(residual);
    auto it = rows_.begin();
    for (; it != rows_.end() && pivot != -1; ++it)
    {
      if (pivot < it->pivot) continue;
      if (pivot > it->pivot) break;
      if constexpr (UseTags) if (it->tag < tag)
      {
        swap(residual, it->value);
        swap(tag, it->tag);
        if constexpr (Restore) swap(coefficient, it->coefficient);
      }
      residual ^= it->value;
      if constexpr (Restore) Traits::coefficient_add(coefficient, it->coefficient);
      pivot = Traits::top(residual);
    }
    if (pivot == -1) return false;
    rows_.emplace(it, pivot, std::move(residual), std::move(coefficient), std::move(tag));
    original_.push_back(value);
    return true;
  }

  template <bool Maximum>
  V extreme_impl(V value, const StoredTag *threshold, int start = 0) const
  {
    assert(Traits::valid(value, dimension_));
    for (int i = start; i < rank(); i++)
      if (rows_[i].accepts(threshold) && Traits::test(value, rows_[i].pivot) != Maximum) value ^= rows_[i].value;
    return value;
  }

  template <class Index>
  static void add_power(Index &value, int exponent)
  {
    static_assert(is_integral_ext<Index> && is_unsigned_ext<Index> && !is_same_v<Index, bool>);
    static_assert(numeric_limits<Index>::digits <= 128);
    assert(exponent < numeric_limits<Index>::digits);
    Index power = Index(1) << exponent;
    assert(value <= numeric_limits<Index>::max() - power);
    value += power;
  }

  template <class Index>
  optional<V> kth_impl(Index k, V value, const StoredTag *threshold) const
  {
    static_assert(is_integral_ext<Index> && !is_same_v<Index, bool>);
    using U = make_unsigned_ext_t<Index>;
    constexpr int width = numeric_limits<U>::digits;
    static_assert(width <= 128);
    assert(Traits::valid(value, dimension_));
    if constexpr (is_signed_ext<Index>) if (k < 0) return nullopt;
    U index = U(k);
    int remaining = rank_impl(threshold);
    if (remaining < width && (index >> remaining) != U(0)) return nullopt;
    for (const auto &row : rows_) if (row.accepts(threshold))
    {
      int bit = --remaining;
      bool desired = bit < width && ((index >> bit) & U(1));
      if (Traits::test(value, row.pivot) != desired) value ^= row.value;
    }
    return value;
  }

  template <class Index, bool Greater, bool Equal>
  Index count_impl(const V &key, V value, const StoredTag *threshold) const
  {
    assert(Traits::valid(key, dimension_) && Traits::valid(value, dimension_));
    Index count = 0;
    int remaining = rank_impl(threshold);
    for (const auto &row : rows_) if (row.accepts(threshold))
    {
      if (Traits::top_xor(value, key) > row.pivot)
      {
        if (Greater ? key < value : value < key) add_power(count, remaining);
        return count;
      }
      --remaining;
      bool bit = Traits::test(key, row.pivot);
      if (bit != Greater) add_power(count, remaining);
      if (Traits::test(value, row.pivot) != bit) value ^= row.value;
    }
    if constexpr (Equal)
    {
      if (Greater ? !(value < key) : !(key < value)) add_power(count, 0);
    }
    else if (Greater ? key < value : value < key) add_power(count, 0);
    return count;
  }

  template <bool Greater>
  optional<V> neighbor_impl(const V &key, V value, bool strict, const StoredTag *threshold) const
  {
    assert(Traits::valid(key, dimension_) && Traits::valid(value, dimension_));
    optional<V> backup;
    int resume = 0;
    bool blocked = false;
    for (int i = 0; i < rank(); i++)
    {
      const auto &row = rows_[i];
      if (!row.accepts(threshold)) continue;
      if (Traits::top_xor(value, key) > row.pivot)
      {
        if (Greater ? key < value : value < key) return extreme_impl<!Greater>(std::move(value), threshold, i);
        blocked = true;
        break;
      }
      bool bit = Traits::test(key, row.pivot);
      if (Traits::test(value, row.pivot) != Greater) value ^= row.value;
      if (bit != Greater)
      {
        backup = value;
        resume = i + 1;
        value ^= row.value;
      }
    }
    if (!blocked && (strict ? (Greater ? key < value : value < key)
                            : (Greater ? !(value < key) : !(key < value)))) return value;
    if (!backup) return nullopt;
    return extreme_impl<!Greater>(std::move(*backup), threshold, resume);
  }

public:
  explicit XorBasis(int dimension = Traits::default_dimension) : dimension_(dimension)
  {
    assert(dimension >= 0);
    assert(Traits::valid(Traits::zero(dimension), dimension));
  }
  XorBasis(int dimension, const vc<V> &vectors) : XorBasis(dimension)
  {
    for (const auto &value : vectors) insert(value);
  }
  explicit XorBasis(const vc<V> &vectors)
      : XorBasis([&] {
          if constexpr (is_same_v<V, DynamicBitset>) return vectors.empty() ? 0 : vectors[0].size();
          else return Traits::default_dimension;
        }(), vectors) {}

  CPP_DUMP_DEFINE_DATA(dimension_, use_tags_, rows_, original_);

  int dimension() const { return dimension_; }
  int rank() const { return int(rows_.size()); }
  const vc<V> &basis() const { return original_; }
  void clear() { rows_.clear(), original_.clear(), use_tags_ = false; }
  bool insert(const V &value)
  {
    if constexpr (tagged)
    {
      if constexpr (!is_trivially_default_constructible_v<StoredTag>) return insert(value, StoredTag{});
      else if (use_tags_) return insert_impl<true>(value, StoredTag{});
    }
    return insert_impl<false>(value, StoredTag{});
  }
  V reduce(V value) const { return reduce_impl(std::move(value), nullptr); }
  bool contains(const V &value) const { return Traits::empty(reduce(value)); }

  // value を basis() の XOR で作る係数のビット列を返す。作れなければ nullopt。Restore=true が必要。
  template <bool Enabled = Restore, enable_if_t<Enabled && Restore, int> = 0>
  optional<Coefficient> restore(V value) const { return restore_impl(std::move(value), nullptr); }

  V min_element(V affine) const { return reduce(std::move(affine)); }
  V min_element() const { return Traits::zero(dimension_); }
  V max_element(V affine) const { return extreme_impl<true>(std::move(affine), nullptr); }
  V max_element() const { return max_element(Traits::zero(dimension_)); }

  template <class Index = ull>
  Index span_size() const
  {
    static_assert(is_integral_ext<Index> && is_unsigned_ext<Index> && !is_same_v<Index, bool>);
    static_assert(numeric_limits<Index>::digits <= 128);
    assert(rank() < numeric_limits<Index>::digits);
    return Index(1) << rank();
  }

  template <class Index = ull>
  optional<V> kth(Index k, V affine) const { return kth_impl(k, std::move(affine), nullptr); }
  template <class Index = ull>
  optional<V> kth(Index k) const { return kth(k, Traits::zero(dimension_)); }
  template <class Index = ull>
  Index lt_cnt(const V &key, V affine) const { return count_impl<Index, false, false>(key, std::move(affine), nullptr); }
  template <class Index = ull>
  Index lt_cnt(const V &key) const { return lt_cnt<Index>(key, Traits::zero(dimension_)); }
  template <class Index = ull>
  Index leq_cnt(const V &key, V affine) const { return count_impl<Index, false, true>(key, std::move(affine), nullptr); }
  template <class Index = ull>
  Index leq_cnt(const V &key) const { return leq_cnt<Index>(key, Traits::zero(dimension_)); }
  template <class Index = ull>
  Index geq_cnt(const V &key, V affine) const { return count_impl<Index, true, true>(key, std::move(affine), nullptr); }
  template <class Index = ull>
  Index geq_cnt(const V &key) const { return geq_cnt<Index>(key, Traits::zero(dimension_)); }
  template <class Index = ull>
  Index gt_cnt(const V &key, V affine) const { return count_impl<Index, true, false>(key, std::move(affine), nullptr); }
  template <class Index = ull>
  Index gt_cnt(const V &key) const { return gt_cnt<Index>(key, Traits::zero(dimension_)); }
  // affine と線形包の XOR で得られる集合のうち、key 以下の最大値を返す。なければ nullopt。
  optional<V> leq_max(const V &key, V affine) const { return neighbor_impl<false>(key, std::move(affine), false, nullptr); }
  optional<V> leq_max(const V &key) const { return leq_max(key, Traits::zero(dimension_)); }
  // affine と線形包の XOR で得られる集合のうち、key 未満の最大値を返す。なければ nullopt。
  optional<V> lt_max(const V &key, V affine) const { return neighbor_impl<false>(key, std::move(affine), true, nullptr); }
  optional<V> lt_max(const V &key) const { return lt_max(key, Traits::zero(dimension_)); }
  // affine と線形包の XOR で得られる集合のうち、key 以上の最小値を返す。なければ nullopt。
  optional<V> geq_min(const V &key, V affine) const { return neighbor_impl<true>(key, std::move(affine), false, nullptr); }
  optional<V> geq_min(const V &key) const { return geq_min(key, Traits::zero(dimension_)); }
  // affine と線形包の XOR で得られる集合のうち、key 超過の最小値を返す。なければ nullopt。
  optional<V> gt_min(const V &key, V affine) const { return neighbor_impl<true>(key, std::move(affine), true, nullptr); }
  optional<V> gt_min(const V &key) const { return gt_min(key, Traits::zero(dimension_)); }

  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  bool insert(const V &value, StoredTag tag)
  {
    use_tags_ = true;
    return insert_impl<true>(value, std::move(tag));
  }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  int rank(const StoredTag &threshold) const { return rank_impl(&threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  V reduce(V value, const StoredTag &threshold) const { return reduce_impl(std::move(value), &threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  bool contains(const V &value, const StoredTag &threshold) const { return Traits::empty(reduce(value, threshold)); }
  // tag >= threshold の線形包への所属を判定し、basis() に対する係数を返す。作れなければ nullopt。
  template <bool Enabled = Restore && tagged, enable_if_t<Enabled && Restore && tagged, int> = 0>
  optional<Coefficient> restore(V value, const StoredTag &threshold) const { return restore_impl(std::move(value), &threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  V min_element(V value, const StoredTag &threshold) const { return reduce(std::move(value), threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  V max_element(V value, const StoredTag &threshold) const { return extreme_impl<true>(std::move(value), &threshold); }
  template <class Index = ull, bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  Index span_size(const StoredTag &threshold) const
  {
    static_assert(is_integral_ext<Index> && is_unsigned_ext<Index> && !is_same_v<Index, bool>);
    static_assert(numeric_limits<Index>::digits <= 128);
    int r = rank(threshold);
    assert(r < numeric_limits<Index>::digits);
    return Index(1) << r;
  }
  template <class Index = ull, bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  optional<V> kth(Index k, V affine, const StoredTag &threshold) const { return kth_impl(k, std::move(affine), &threshold); }
  template <class Index = ull, bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  Index lt_cnt(const V &key, V affine, const StoredTag &threshold) const { return count_impl<Index, false, false>(key, std::move(affine), &threshold); }
  template <class Index = ull, bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  Index leq_cnt(const V &key, V affine, const StoredTag &threshold) const { return count_impl<Index, false, true>(key, std::move(affine), &threshold); }
  template <class Index = ull, bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  Index geq_cnt(const V &key, V affine, const StoredTag &threshold) const { return count_impl<Index, true, true>(key, std::move(affine), &threshold); }
  template <class Index = ull, bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  Index gt_cnt(const V &key, V affine, const StoredTag &threshold) const { return count_impl<Index, true, false>(key, std::move(affine), &threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  optional<V> leq_max(const V &key, V affine, const StoredTag &threshold) const { return neighbor_impl<false>(key, std::move(affine), false, &threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  optional<V> lt_max(const V &key, V affine, const StoredTag &threshold) const { return neighbor_impl<false>(key, std::move(affine), true, &threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  optional<V> geq_min(const V &key, V affine, const StoredTag &threshold) const { return neighbor_impl<true>(key, std::move(affine), false, &threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  optional<V> gt_min(const V &key, V affine, const StoredTag &threshold) const { return neighbor_impl<true>(key, std::move(affine), true, &threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  XorBasis<V, Restore, void> basis(const StoredTag &threshold) const
  {
    XorBasis<V, Restore, void> result(dimension_);
    for (const auto &row : rows_) if (row.accepts(&threshold)) result.insert(row.value);
    return result;
  }

  template <bool OtherRestore>
  void merge(const XorBasis<V, OtherRestore, Tag> &other)
  {
    assert(dimension_ == other.dimension());
    if constexpr (Restore == OtherRestore) if (this == &other) return;
    if constexpr (tagged)
      for (const auto &row : other.rows_)
      {
        if constexpr (is_default_constructible_v<StoredTag>)
        {
          if (other.use_tags_) insert(row.value, row.tag);
          else insert(row.value);
        }
        else insert(row.value, row.tag);
      }
    else for (const auto &value : other.basis()) insert(value);
  }

  template <bool OtherRestore>
  XorBasis intersection(const XorBasis<V, OtherRestore, Tag> &other) const
  {
    assert(dimension_ == other.dimension());
    XorBasis<V, true, void> work(dimension_);
    XorBasis result(dimension_);
    struct Entry { const V *value; const StoredTag *tag; bool left; };
    vc<Entry> entries;
    auto append = [&](const auto &basis, bool left)
    {
      if constexpr (tagged)
        for (const auto &row : basis.rows_) entries.push_back({&row.value, &row.tag, left});
      else for (const auto &value : basis.basis()) entries.push_back({&value, nullptr, left});
    };
    append(*this, true), append(other, false);
    if constexpr (tagged)
      stable_sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) { return *b.tag < *a.tag; });
    vc<bool> left;
    bool seen[2]{};
    for (const auto &entry : entries)
    {
      auto coefficient = seen[!entry.left] ? work.restore(*entry.value) : nullopt;
      seen[entry.left] = true;
      if (!coefficient) work.insert(*entry.value), left.push_back(entry.left);
      else
      {
        V common = entry.left ? *entry.value : Traits::zero(dimension_);
        for (int i = 0; i < work.rank(); i++)
          if (left[i] && Traits::coefficient_test(*coefficient, i)) common ^= work.basis()[i];
        if constexpr (tagged) result.insert(common, *entry.tag);
        else result.insert(common);
      }
    }
    return result;
  }

  template <bool OtherRestore>
  XorBasis operator|(const XorBasis<V, OtherRestore, Tag> &other) const
  {
    auto result = *this;
    result.merge(other);
    return result;
  }
  template <bool OtherRestore>
  XorBasis operator&(const XorBasis<V, OtherRestore, Tag> &other) const { return intersection(other); }
};
