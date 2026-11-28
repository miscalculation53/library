#pragma once

#include "../template/template_all_but_modint.hpp"
#include "../utils/integer_arithmetic.hpp"

namespace internal_trie
{
template <class C>
constexpr bool is_character = is_same_v<C, char> || is_same_v<C, wchar_t> ||
                              is_same_v<C, char16_t> || is_same_v<C, char32_t>
#ifdef __cpp_char8_t
                              || is_same_v<C, char8_t>
#endif
    ;

template <class C>
constexpr auto symbol_value(C c)
{
  static_assert(is_integral_ext<C>);
  if constexpr (is_character<C>) return make_unsigned_ext_t<C>(c);
  else return c;
}

template <class A, class B>
constexpr bool less(A a, B b)
{
  if constexpr (is_signed_ext<A>)
    if (a < 0)
    {
      if constexpr (is_signed_ext<B>) return b >= 0 || i128(a) < i128(b);
      else return true;
    }
  if constexpr (is_signed_ext<B>)
    if (b < 0) return false;
  return u128(a) < u128(b);
}

template <class To, class From>
constexpr optional<To> convert(From from)
{
  static_assert(is_integral_ext<To>);
  const auto value = symbol_value(from);
  using V = decltype(symbol_value(To{}));
  if (less(value, numeric_limits<V>::lowest()) || less(numeric_limits<V>::max(), value)) return nullopt;
  if constexpr (is_character<To>) return wrapping_cast<To>(value);
  else return To(value);
}

template <class Sequence>
decltype(auto) sequence(const Sequence &s)
{
  if constexpr (is_array_v<Sequence> && is_character<remove_cv_t<remove_extent_t<Sequence>>>)
  {
    using C = remove_cv_t<remove_extent_t<Sequence>>;
    constexpr size_t n = extent_v<Sequence>;
    return basic_string_view<C>(s, n - (n != 0 && s[n - 1] == C{}));
  }
  else if constexpr (is_pointer_v<Sequence> && is_character<remove_cv_t<remove_pointer_t<Sequence>>>)
  {
    using C = remove_cv_t<remove_pointer_t<Sequence>>;
    return basic_string_view<C>(s);
  }
  else return (s);
}

template <class Trie, class C>
class ChildRange
{
  const Trie *trie;
  int parent, first;

public:
  class Iterator
  {
    const Trie *trie = nullptr;
    int parent = -1, pos = -1;
    friend class ChildRange;
    Iterator(const Trie *trie, int parent, int pos) : trie(trie), parent(parent), pos(pos) {}

  public:
    using iterator_category = input_iterator_tag;
    using value_type = pair<C, int>;
    using difference_type = ptrdiff_t;
    using reference = value_type;
    struct ArrowProxy
    {
      value_type value;
      const value_type *operator->() const { return &value; }
      CPP_DUMP_DEFINE_DATA(value);
    };
    using pointer = ArrowProxy;
    CPP_DUMP_DEFINE_DATA(trie, parent, pos);

    Iterator() = default;
    value_type operator*() const
    {
      assert(trie && pos != -1);
      return trie->child_entry(parent, pos);
    }
    pointer operator->() const { return {**this}; }
    Iterator &operator++()
    {
      assert(trie && pos != -1);
      pos = trie->next_child_position(parent, pos);
      return *this;
    }
    Iterator operator++(int)
    {
      auto previous = *this;
      ++*this;
      return previous;
    }
    bool operator==(const Iterator &other) const
    { return trie == other.trie && parent == other.parent && pos == other.pos; }
    bool operator!=(const Iterator &other) const { return !(*this == other); }
  };

  ChildRange(const Trie *trie, int parent)
      : trie(trie), parent(parent), first(trie->first_child_position(parent)) {}
  Iterator begin() const { return {trie, parent, first}; }
  Iterator end() const { return {trie, parent, -1}; }
  bool empty() const { return first == -1; }
  vc<pair<C, int>> to_v() const { return {begin(), end()}; }
};

struct Operations
{
  template <class Trie, class Sequence, class Emit>
  static int insert(Trie &trie, const Sequence &input, int v, const Emit &emit)
  {
    assert(0 <= v && v < trie.template num_of_vertices<int>());
    auto &&s = sequence(input);
    auto it = begin(s);
    auto last = end(s);
    emit(v);
    for (; it != last; ++it)
    {
      int next = trie.child_id(v, *it);
      if (next == -1) break;
      v = next;
      emit(v);
    }
    if (it != last)
    {
      trie.reserve_append(int(last - it));
      for (; it != last; ++it)
      {
        v = trie.append_child(v, *it);
        emit(v);
      }
    }
    return v;
  }

  template <class Sequence, class Trie>
  static Sequence restore(const Trie &trie, int v)
  {
    assert(0 <= v && v < trie.template num_of_vertices<int>());
    Sequence result;
    while (v != 0)
    {
      auto c = convert<typename Sequence::value_type>(trie.incoming(v));
      assert(c);
      result.push_back(*c);
      v = trie.parent_id(v);
    }
    reverse(begin(result), end(result));
    return result;
  }
};
}
