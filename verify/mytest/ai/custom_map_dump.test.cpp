#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/modint/modint.hpp"
#include "math/modint/to_rational.hpp"
#include "ds/default_map.hpp"
#include "ds/flat_map.hpp"
#include "ds/bbst/lazy_ordered_map.hpp"
#include "algebra/acted_monoid/add_min.hpp"

#ifdef LOCAL
struct CustomDumpMap
{
  vector<pair<int, int>> entries;
  auto begin() const { return entries.begin(); }
  auto end() const { return entries.end(); }
  size_t size() const { return entries.size(); }
  bool empty() const { return entries.empty(); }
};

namespace library_dump_detail
{
  template <>
  struct MapTraits<CustomDumpMap> : DirectMap<CustomDumpMap> {};
}
namespace cpp_dump::_detail
{
  template <>
  inline constexpr bool is_container<CustomDumpMap> = false;
  template <>
  inline constexpr bool is_iterable_like<CustomDumpMap> = true;
}

template <class Custom, class Standard>
void check_map(const Custom &value, const Standard &expected)
{
  for (auto style : {cp::types::cont_indent_style_t::minimal,
                     cp::types::cont_indent_style_t::when_nested,
                     cp::types::cont_indent_style_t::when_non_tuples_nested,
                     cp::types::cont_indent_style_t::always})
    for (size_t width : {20, 160})
      for (size_t depth : {0, 1, 2, 4})
      {
        cp::options::cont_indent_style = style;
        cp::options::max_line_width = width;
        cp::options::max_depth = depth;
        assert(cp::export_var(value) == cp::export_var(expected));
        assert(cp::export_var(tie(value)) == cp::export_var(tie(expected)));
        const map<int, const Custom &> nested{{7, value}};
        const map<int, const Standard &> reference{{7, expected}};
        if (cp::export_var(nested) != cp::export_var(reference))
        {
          cerr << cp::_detail::get_typename<Custom>() << ' ' << int(style) << ' ' << width << ' ' << depth
               << "\nactual: " << cp::export_var(nested) << "\nexpected: " << cp::export_var(reference) << endl;
          assert(false);
        }
        for (const auto &command : {cp::front(0), cp::front(1), cp::back(1),
                                   cp::both_ends(1), cp::middle(1), cp::index(),
                                   cp::map_k(cp::bin(4)), cp::map_v(cp::hex(2)),
                                   cp::map_kv(cp::hex(2), cp::front(1) | cp::index())})
          assert(cp::export_var(value | command) == cp::export_var(expected | command));
      }
  cp::options::max_depth = 10;
  cp::options::cont_indent_style = cp::types::cont_indent_style_t::minimal;
  cp::options::max_line_width = 1000;
}

template <class Custom>
void check_in_iteration_order(const Custom &value)
{
  const auto entries = value.content();
  using Value = typename decay_t<decltype(*entries.begin())>::second_type;
  map<int, int> order;
  for (const auto &[key, val] : entries) order.emplace(key, order.size());
  function<bool(int, int)> compare = [&](int a, int b) { return order.at(a) < order.at(b); };
  map<int, Value, decltype(compare)> expected(compare);
  for (const auto &[key, val] : entries) expected.emplace(key, val);
  check_map(value, expected);
}

int factory_calls = 0;
int make_default() { ++factory_calls; return -1; }

struct CopyCounted
{
  inline static int copies = 0;
  int value = 0;
  CopyCounted() = default;
  CopyCounted(const CopyCounted &other) : value(other.value) { ++copies; }
  CopyCounted &operator=(const CopyCounted &other) { value = other.value; ++copies; return *this; }
  CopyCounted(CopyCounted &&) = default;
  CopyCounted &operator=(CopyCounted &&) = default;
  friend ostream &operator<<(ostream &os, const CopyCounted &x) { return os << x.value; }
};

void test_maps()
{
  cp::options::es_style = cp::types::es_style_t::no_es;
  check_map(CustomDumpMap{{{17, 29}}}, map<int, int>{{17, 29}});
  HashMap<int, int> hash;
  FlatMap<int, int> flat(vc<int>{1, 3, 5});
  DefaultMap<int, int, make_default> ordered;
  DefaultUnorderedMap<int, int, make_default> unordered;
  DefaultHashMap<int, int, make_default> default_hash;
  OrderedMapTree<int, MonoidAdd<int>> tree;
  LazyOrderedMapTree<int, ActedMonoidAddMin<int>> lazy;
  check_in_iteration_order(hash);
  check_in_iteration_order(FlatMap<int, int>{});
  check_in_iteration_order(ordered);
  check_in_iteration_order(unordered);
  check_in_iteration_order(default_hash);
  check_in_iteration_order(tree);
  check_in_iteration_order(lazy);
  for (int key : {5, 1, 3})
  {
    hash[key] = flat[key] = ordered[key] = unordered[key] = default_hash[key] = key * 11;
    tree.insert(key, key * 11);
    lazy.insert(key, key * 11);
  }
  const int calls = factory_calls;
  check_in_iteration_order(hash);
  check_in_iteration_order(flat);
  check_in_iteration_order(ordered);
  check_in_iteration_order(unordered);
  check_in_iteration_order(default_hash);
  check_in_iteration_order(tree);
  lazy.apply_by_order(0, 3, 7);
  check_in_iteration_order(lazy);
  assert(lazy.get(1) == 18 && lazy.get(3) == 40 && lazy.get(5) == 62);
  assert(factory_calls == calls);
  assert(ordered.size() == 3 && unordered.size() == 3 && default_hash.size() == 3);

  HashMap<int, vector<int>> vectors;
  vectors[3] = {17, 29};
  check_in_iteration_order(vectors);
  HashMap<pair<int, int>, int> pair_keys;
  pair_keys[{1, 3}] = 17;
  check_map(pair_keys, map<pair<int, int>, int>{{{1, 3}, 17}});
  HashMap<u128, u128> wide;
  wide[u128(1) << 100] = u128(1) << 110;
  check_map(wide, map<u128, u128>{{u128(1) << 100, u128(1) << 110}});
  HashMap<int, HashMap<int, int>> nested;
  nested[7][3] = 19;
  check_map(nested, map<int, map<int, int>>{{7, {{3, 19}}}});
  const vector<HashMap<int, int>> array{nested.at(7)};
  const vector<map<int, int>> reference{{{3, 19}}};
  for (auto style : {cp::types::cont_indent_style_t::when_nested,
                     cp::types::cont_indent_style_t::when_non_tuples_nested})
  {
    cp::options::cont_indent_style = style;
    assert(cp::export_var(array) == cp::export_var(reference));
  }
  cp::options::cont_indent_style = cp::types::cont_indent_style_t::minimal;

  HashMap<int, CopyCounted> counted;
  counted[17].value = 29;
  CopyCounted::copies = 0;
  assert(cp::export_var(counted) == "{ 17: 29 }");
  assert(CopyCounted::copies == 0);
  HashMap<int, unique_ptr<int>> move_only;
  move_only[17] = make_unique<int>(29);
  map<int, unique_ptr<int>> pointers;
  pointers[17] = make_unique<int>(29);
  check_map(move_only, pointers);

  cp::options::es_style = cp::types::es_style_t::original;
  check_in_iteration_order(hash);
  check_in_iteration_order(flat);
  check_in_iteration_order(ordered);
  check_in_iteration_order(unordered);
  check_in_iteration_order(default_hash);
  check_in_iteration_order(tree);
  check_in_iteration_order(lazy);
  assert(cp::export_var(counted).find("\x1b[36m17\x1b[0m") != string::npos);
  cp::options::es_style = cp::types::es_style_t::no_es;

  cp::options::print_expr = false;
  cp::options::log_label_func = nullptr;
  ostringstream output;
  auto *previous = clog.rdbuf(output.rdbuf());
  dump(counted);
  clog.rdbuf(previous);
  assert(output.str() == "{ 17: 29 }\n");
}

#if __cplusplus >= 202302L
template <class Custom, class Standard>
void check_rat_map(const Custom &value, const Standard &expected)
{
  assert(cp::export_var(value | cp::rat()) == cp::export_var(expected | cp::rat()));
  for (const auto &command : {cp::front(1), cp::index(), cp::map_k(cp::hex(2)),
                             cp::map_v(cp::front(1)), cp::back(1)})
  {
    const string text = cp::export_var(expected | cp::rat() | command);
    assert(cp::export_var(value | cp::rat() | command) == text);
    assert(cp::export_var(value | command | cp::rat()) == text);
  }
}

void test_rat_maps()
{
  using mint = modint998244353;
  const mint half = mint(1) / mint(2);
  HashMap<int, mint> hash;
  FlatMap<int, mint> flat(vc<int>{3});
  DefaultMap<int, mint, 0> ordered;
  DefaultUnorderedMap<int, mint, 0> unordered;
  DefaultHashMap<int, mint, 0> default_hash;
  OrderedMapTree<int, MonoidAdd<mint>> tree;
  hash[3] = flat[3] = ordered[3] = unordered[3] = default_hash[3] = half;
  tree.insert(3, half);
  const map<int, mint> expected{{3, half}};
  for (auto style : {cp::types::es_style_t::no_es, cp::types::es_style_t::original})
  {
    cp::options::es_style = style;
    check_rat_map(hash, expected);
    check_rat_map(flat, expected);
    check_rat_map(ordered, expected);
    check_rat_map(unordered, expected);
    check_rat_map(default_hash, expected);
    check_rat_map(tree, expected);
    HashMap<int, HashMap<int, mint>> nested;
    nested[7][3] = half;
    check_rat_map(nested, map<int, map<int, mint>>{{7, expected}});
    HashMap<mint, mint> both;
    both[half] = -half;
    check_rat_map(both, (map<mint, mint, modint_less<mint>>{{half, -half}}));
  }
  cp::options::es_style = cp::types::es_style_t::no_es;
  auto owned = HashMap<int, mint>(hash) | cp::rat();
  assert(cp::export_var(owned) == "{ 3: 1/2 }");
}
#endif
#endif

int main()
{
#ifdef LOCAL
  test_maps();
#if __cplusplus >= 202302L
  test_rat_maps();
#endif
#endif
  cout << "Hello World" << endl;
}
