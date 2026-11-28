#pragma once

#include "../../algebra/algebra_basic_ops.hpp"
#include "internal_basis_tag.hpp"

/**
 * @brief 体上の線形基底
 * @docs docs/math/linalg/linear_basis.md
 */

template <class F, bool Restore = false, class Tag = int>
class LinearBasis
{
  template <class, bool, class> friend class LinearBasis;
  using TagData = internal::BasisTag<Tag>;
  using StoredTag = typename TagData::Type;
  static constexpr bool tagged = !is_void_v<Tag>;

public:
  using S = typename F::S;
  using TagType = Tag;

private:
  using Coefficient = conditional_t<Restore, vc<S>, monostate>;
  struct Row : TagData
  {
    int pivot;
    vc<S> value;
    Coefficient coefficient;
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
    Row(int pivot, vc<S> value, Coefficient coefficient, StoredTag tag)
        : TagData(std::move(tag)), pivot(pivot), value(std::move(value)), coefficient(std::move(coefficient)) {}
  };
  int dimension_;
  bool use_tags_ = false;
  vc<Row> rows_;
  vvc<S> original_;

  static void subtract(vc<S> &value, const vc<S> &row, const S &factor, int size)
  {
    for (int i = 0; i < size; i++)
      value[i] = F::add(value[i], F::minus(F::mul(factor, row[i])));
  }
  static void scale(vc<S> &value, const S &factor)
  {
    for (auto &x : value) x = F::mul(x, factor);
  }
  vc<S> eliminate(vc<S> value, vc<S> *coefficient, const StoredTag *threshold) const
  {
    assert(int(value.size()) == dimension_);
    for (const auto &row : rows_) if (row.accepts(threshold))
    {
      S factor = value[row.pivot];
      if (factor == F::e0()) continue;
      subtract(value, row.value, factor, dimension_);
      if constexpr (Restore)
      {
        if (coefficient)
          for (int i = 0; i < int(row.coefficient.size()); i++)
            (*coefficient)[i] = F::add((*coefficient)[i], F::mul(factor, row.coefficient[i]));
      }
    }
    return value;
  }

  optional<vc<S>> restore_impl(const vc<S> &value, const StoredTag *threshold) const
  {
    vc<S> coefficient(rank(), F::e0());
    auto residual = eliminate(value, &coefficient, threshold);
    for (const auto &x : residual) if (x != F::e0()) return nullopt;
    return coefficient;
  }

  template <bool UseTags>
  bool insert_impl(const vc<S> &value, StoredTag tag)
  {
    assert(int(value.size()) == dimension_);
    if constexpr (!UseTags) if (rank() == dimension_) return false;
    vc<S> residual = value;
    Coefficient coefficient;
    if constexpr (Restore)
    {
      optional<vc<S>> c;
      if constexpr (UseTags)
      {
        bool may_swap = any_of(rows_.begin(), rows_.end(), [&](const Row &row) { return row.tag < tag; });
        if (!may_swap && rank() == dimension_) return false;
        if (may_swap) c = restore_impl(value, nullptr);
      }
      if (c) coefficient = std::move(*c);
      else coefficient.assign(rank() + 1, F::e0()), coefficient.back() = F::e1();
    }
    int pivot = 0;
    while (pivot < dimension_ && residual[pivot] == F::e0()) pivot++;
    auto at = rows_.begin();
    for (; at != rows_.end() && pivot < dimension_; ++at)
    {
      if (pivot > at->pivot) continue;
      if (pivot < at->pivot) break;
      if constexpr (UseTags) if (at->tag < tag)
      {
        S inverse = F::inv(residual[pivot]);
        scale(residual, inverse);
        if constexpr (Restore) scale(coefficient, inverse);
        swap(residual, at->value);
        swap(tag, at->tag);
        if constexpr (Restore) swap(coefficient, at->coefficient);
      }
      S factor = residual[pivot];
      subtract(residual, at->value, factor, dimension_);
      if constexpr (Restore)
      {
        if (coefficient.size() < at->coefficient.size()) coefficient.resize(at->coefficient.size(), F::e0());
        subtract(coefficient, at->coefficient, factor, at->coefficient.size());
      }
      while (pivot < dimension_ && residual[pivot] == F::e0()) pivot++;
    }
    if (pivot == dimension_) return false;
    S inverse = F::inv(residual[pivot]);
    scale(residual, inverse);
    if constexpr (Restore) scale(coefficient, inverse);
    rows_.emplace(at, pivot, std::move(residual), std::move(coefficient), std::move(tag));
    original_.push_back(value);
    return true;
  }

public:
  explicit LinearBasis(int dimension = 0) : dimension_(dimension) { assert(dimension >= 0); }
  LinearBasis(int dimension, const vvc<S> &vectors) : LinearBasis(dimension)
  {
    for (const auto &value : vectors) insert(value);
  }

  CPP_DUMP_DEFINE_DATA(dimension_, use_tags_, rows_, original_);

  int dimension() const { return dimension_; }
  int rank() const { return int(rows_.size()); }
  const vvc<S> &basis() const { return original_; }
  void clear() { rows_.clear(), original_.clear(), use_tags_ = false; }
  bool insert(const vc<S> &value)
  {
    if constexpr (tagged)
    {
      if constexpr (!is_trivially_default_constructible_v<StoredTag>) return insert(value, StoredTag{});
      else if (use_tags_) return insert_impl<true>(value, StoredTag{});
    }
    return insert_impl<false>(value, StoredTag{});
  }
  vc<S> reduce(const vc<S> &value) const { return eliminate(value, nullptr, nullptr); }
  bool contains(const vc<S> &value) const
  {
    auto residual = reduce(value);
    return all_of(residual.begin(), residual.end(), [](const S &x) { return x == F::e0(); });
  }
  // value を basis() の線形結合で作る係数列を返す。作れなければ nullopt。Restore=true が必要。
  template <bool Enabled = Restore, enable_if_t<Enabled && Restore, int> = 0>
  optional<vc<S>> restore(const vc<S> &value) const { return restore_impl(value, nullptr); }

  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  bool insert(const vc<S> &value, StoredTag tag)
  {
    use_tags_ = true;
    return insert_impl<true>(value, std::move(tag));
  }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  int rank(const StoredTag &threshold) const
  {
    int result = 0;
    for (const auto &row : rows_) if (row.accepts(&threshold)) result++;
    return result;
  }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  vc<S> reduce(const vc<S> &value, const StoredTag &threshold) const { return eliminate(value, nullptr, &threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  bool contains(const vc<S> &value, const StoredTag &threshold) const
  {
    auto residual = reduce(value, threshold);
    return all_of(residual.begin(), residual.end(), [](const S &x) { return x == F::e0(); });
  }
  // tag >= threshold の線形包への所属を判定し、basis() に対する係数を返す。作れなければ nullopt。
  template <bool Enabled = Restore && tagged, enable_if_t<Enabled && Restore && tagged, int> = 0>
  optional<vc<S>> restore(const vc<S> &value, const StoredTag &threshold) const { return restore_impl(value, &threshold); }
  template <bool Enabled = tagged, enable_if_t<Enabled && tagged, int> = 0>
  LinearBasis<F, Restore, void> basis(const StoredTag &threshold) const
  {
    LinearBasis<F, Restore, void> result(dimension_);
    for (const auto &row : rows_) if (row.accepts(&threshold)) result.insert(row.value);
    return result;
  }

  template <bool OtherRestore>
  void merge(const LinearBasis<F, OtherRestore, Tag> &other)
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
  LinearBasis intersection(const LinearBasis<F, OtherRestore, Tag> &other) const
  {
    assert(dimension_ == other.dimension());
    LinearBasis<F, true, void> work(dimension_);
    LinearBasis result(dimension_);
    struct Entry { const vc<S> *value; const StoredTag *tag; bool left; };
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
        vc<S> common(dimension_, F::e0());
        for (int j = 0; j < work.rank(); j++) if (left[j] && (*coefficient)[j] != F::e0())
          for (int i = 0; i < dimension_; i++)
            common[i] = F::add(common[i], F::mul((*coefficient)[j], work.basis()[j][i]));
        if (entry.left) subtract(common, *entry.value, F::e1(), dimension_);
        if constexpr (tagged) result.insert(common, *entry.tag);
        else result.insert(common);
      }
    }
    return result;
  }

  template <bool OtherRestore>
  LinearBasis operator|(const LinearBasis<F, OtherRestore, Tag> &other) const
  {
    auto result = *this;
    result.merge(other);
    return result;
  }
  template <bool OtherRestore>
  LinearBasis operator&(const LinearBasis<F, OtherRestore, Tag> &other) const { return intersection(other); }
};
