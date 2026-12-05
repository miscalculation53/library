#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "string/aho_corasick.hpp"
#include "string/sparse_aho_corasick.hpp"
#if __cplusplus >= 202002L
#include <span>
#endif

template <class TrieType, class AhoType, class C>
void check_definitions(const vvc<C> &patterns, const vc<C> &alphabet)
{
  TrieType trie;
  vvc<C> labels(1);
  for (const auto &s : patterns)
  {
    auto path = trie.template ensure_path<int>(s);
    assert(path.front() == 0 && path.size() == s.size() + 1);
    vc<C> prefix;
    for (int i = 0; i < int(s.size()); ++i)
    {
      prefix.push_back(s[i]);
      if (path[i + 1] == int(labels.size())) labels.push_back(prefix);
      assert(labels[path[i + 1]] == prefix);
      assert(trie.template child<int>(path[i], s[i]) == path[i + 1]);
    }
    assert(trie.template ensure_node<int>(s) == path.back());
  }
  assert(trie.template num_of_vertices<int>() == int(labels.size()));
  const AhoType from_patterns(patterns), from_copy(trie), from_move(std::move(trie));
  auto verify = [&](const AhoType &aho)
  {
    assert(aho.trie.template num_of_vertices<int>() == int(labels.size()));
    const auto tree = aho.failure_tree();
    assert(tree.size() == int(labels.size()) && tree.root() == 0);
    for (int v = 0; v < int(labels.size()); ++v)
    {
      assert(aho.trie.template to_vector<C>(v) == labels[v]);
      ll expected_path_sum = 0;
      for (int u = 0; u < int(labels.size()); ++u)
      {
        bool suffix = labels[u].size() <= labels[v].size() &&
                      equal(labels[u].rbegin(), labels[u].rend(), labels[v].rbegin());
        auto [l, r] = tree.subtree_interval(u);
        assert((l <= tree.preorder(v) && tree.preorder(v) < r) == suffix);
        if (suffix) expected_path_sum += u + 1;
      }
      ll actual_path_sum = 0;
      for (auto segment : tree.path_query(0, v))
        for (int i = get<0>(segment); i < get<1>(segment); ++i)
          actual_path_sum += tree.preorder_select(i) + 1;
      assert(actual_path_sum == expected_path_sum);
      if (v == 0) assert(!aho.failure(0) && !aho.trie.parent(0));
      else
      {
        auto prefix = labels[v];
        prefix.pop_back();
        auto parent = find(labels.begin(), labels.end(), prefix) - labels.begin();
        assert(aho.trie.parent(v) == parent);
        int failure = 0;
        for (int u = 0; u < int(labels.size()); ++u)
          if (labels[u].size() < labels[v].size() && labels[u].size() > labels[failure].size() &&
              equal(labels[u].rbegin(), labels[u].rend(), labels[v].rbegin())) failure = u;
        assert(aho.template failure<unsigned>(v) == unsigned(failure));
      }
      vc<pair<C, int>> actual_children, expected_children;
      for (auto [c, u] : aho.trie.children(v)) actual_children.emplace_back(C(c), u);
      for (C c : alphabet)
      {
        auto extended = labels[v];
        extended.push_back(c);
        int child = -1, next = 0;
        for (int u = 0; u < int(labels.size()); ++u)
        {
          if (labels[u] == extended) child = u;
          if (labels[u].size() <= extended.size() && labels[u].size() > labels[next].size() &&
              equal(labels[u].rbegin(), labels[u].rend(), extended.rbegin())) next = u;
        }
        if (child == -1) assert(!aho.trie.child(v, c));
        else
        {
          assert(aho.trie.template child<u128>(v, c) == u128(child));
          expected_children.emplace_back(c, child);
        }
        assert(aho.template next<int>(v, c) == next);
      }
      sort(actual_children.begin(), actual_children.end());
      sort(expected_children.begin(), expected_children.end());
      assert(actual_children == expected_children);
      auto children = aho.trie.children(v);
      assert(children.empty() == expected_children.empty());
      assert(distance(children.begin(), children.end()) == ll(expected_children.size()));
    }
  };
  verify(from_patterns);
  verify(from_copy);
  verify(from_move);
  auto copy = from_move;
  auto moved = std::move(copy);
  verify(moved);
}

void check_string_inputs()
{
  Trie<26, 'a'> trie;
  auto path = trie.ensure_path<int>("abc");
  assert(path == vc<int>({0, 1, 2, 3}));
  const string str = "abc";
  const char *pointer = "abc";
  assert(trie.ensure_node(str) == 3);
  assert(trie.ensure_node(string_view(str)) == 3);
  assert(trie.ensure_node(pointer) == 3);
  assert(trie.ensure_node(array<char, 3>{'a', 'b', 'c'}) == 3);
  assert(trie.ensure_node({'a', 'b', 'c'}) == 3);
  assert(trie.ensure_node("") == 0 && trie.ensure_node({}) == 0);
  assert(trie.to_string(3) == "abc");
  assert(trie.to_vector<int>(3) == vc<int>({'a', 'b', 'c'}));
  assert(trie.to_string(0).empty());
  assert(trie.ensure_node("d", 1) == 4 && trie.to_string(4) == "ad");
  auto snapshot = trie;
  int extra = trie.ensure_node("e");
  assert(!snapshot.child(0, 'e') && trie.child(0, 'e') == extra);
  const AhoCorasick<26, 'a'> aho({"abc", "bc", "c", "", "abc"});
  assert(aho.next(aho.next(0, 'a'), 'b') == *aho.trie.child(*aho.trie.child(0, 'a'), 'b'));
  const AhoCorasick<26, 'a'> empty;
  assert(empty.next(0, 'z') == 0 && !empty.failure(0));
  const auto empty_tree = empty.failure_tree();
  assert(empty_tree.size() == 1 && empty_tree.root() == 0 && !empty_tree.parent(0));
  const AhoCorasick<2, 0> lists({{}, {0}, {1, 0}});
  assert(lists.next(0, 1) != 0);

  SparseTrie<char> sparse;
  assert(sparse.ensure_node("abc") == 3);
  assert(sparse.ensure_node(pointer) == 3);
  assert(sparse.ensure_node(string_view(str)) == 3);
  assert(sparse.to_string(3) == str);
  assert(sparse.ensure_node("") == 0 && sparse.ensure_node({}) == 0);
  assert(sparse.to_vector<char>(3) == vc<char>({'a', 'b', 'c'}));
  const SparseAhoCorasick<char> sparse_aho({"abc", "bc", "c", "", "abc"});
  assert(sparse_aho.next(0, 'z') == 0);
  assert(sparse_aho.next(0, u128(1) << 100) == 0);
  const SparseAhoCorasick<char> sparse_empty;
  assert(sparse_empty.next(0, 'a') == 0 && !sparse_empty.failure(0));
  const auto sparse_empty_tree = sparse_empty.failure_tree();
  assert(sparse_empty_tree.size() == 1 && sparse_empty_tree.root() == 0 && !sparse_empty_tree.parent(0));
  const SparseAhoCorasick<> sparse_lists({{}, {0}, {1, 0}});
  assert(sparse_lists.next(0, 1) != 0);

  string bytes;
  for (int c = 0; c < 256; ++c) bytes.push_back(char(c));
  Trie<256, 0> byte_trie;
  SparseTrie<char> sparse_bytes;
  assert(byte_trie.ensure_node(bytes) == 256 && sparse_bytes.ensure_node(bytes) == 256);
  assert(byte_trie.to_string(256) == bytes && sparse_bytes.to_string(256) == bytes);
  assert(sparse_bytes.child(255, 255) == 256);
  assert(!sparse_bytes.child(255, -1));
  assert(sparse_bytes.to_vector<int>(256).back() == 255);
  Trie<256, 0> embedded;
  int zero = embedded.ensure_node("a\0b");
  assert(embedded.to_string(zero) == string("a\0b", 3));
  assert(embedded.ensure_node(array<char, 2>{'a', '\0'}) == *embedded.child(1, 0));
  const SparseAhoCorasick<char> byte_aho(vstr{bytes, string(1, char(255))});
  assert(byte_aho.next(0, 255) == *byte_aho.trie.child(0, char(255)));
  assert(byte_aho.next(0, -1) == 0);

  Trie<5, u'あ'> wide;
  auto w = wide.ensure_node(u"あいう");
  assert(wide.to_string<char16_t>(w) == u"あいう");
  SparseTrie<char32_t> unicode;
  int u = unicode.ensure_node(U"あ😀");
  assert(unicode.to_string<char32_t>(u) == U"あ😀");
  const SparseAhoCorasick<char32_t> unicode_aho({U"あ😀", U"😀"});
  assert(unicode_aho.next(0, U'😀') != 0);
#if __cplusplus >= 202002L
  span<const char> view(str.data(), str.size());
  assert(trie.ensure_node(view) == 3 && sparse.ensure_node(view) == 3);
#endif
}

void check_integer_inputs()
{
  Trie<4, -2> shifted;
  int end = shifted.ensure_node({-2, -1, 0, 1});
  assert(shifted.to_vector<int>(end) == vc<int>({-2, -1, 0, 1}));
  const AhoCorasick<4, -2> shifted_aho(vvc<ll>{{-2, -1}, {0, 1}});
  assert(shifted_aho.next(0, u128(0)) != 0);
  constexpr i128 base = -(i128(1) << 100);
  Trie<3, base> large;
  assert(large.ensure_node(vc<i128>{base, base + 2}) == 2);
  assert(large.to_vector<i128>(2) == vc<i128>({base, base + 2}));
  constexpr u128 unsigned_base = u128(1) << 110;
  Trie<3, unsigned_base> unsigned_large;
  assert(unsigned_large.ensure_node(vc<u128>{unsigned_base, unsigned_base + 1}) == 2);
  assert(unsigned_large.to_vector<u128>(2) == vc<u128>({unsigned_base, unsigned_base + 1}));
  SparseTrie<i128> sparse;
  const vc<i128> signed_values{base, 0, i128(1) << 100};
  int terminal = sparse.ensure_node(signed_values);
  assert(sparse.to_vector(terminal) == signed_values);
  const SparseAhoCorasick<i128> signed_aho(vvc<i128>{signed_values, {0}, {base}});
  assert(signed_aho.next(0, base) != 0);
  const vc<u128> unsigned_values{u128(1) << 100, u128(1) << 120, 0};
  SparseTrie<u128> unsigned_sparse;
  assert(unsigned_sparse.ensure_node(unsigned_values) == 3);
  assert(unsigned_sparse.to_vector(3) == unsigned_values);
  assert(!unsigned_sparse.child(0, -1));
  const SparseAhoCorasick<u128> unsigned_aho(vvc<u128>{unsigned_values, {0}});
  assert(unsigned_aho.next(0, -1) == 0);
  assert(unsigned_aho.next(0, unsigned_values[0]) != 0);
  SparseTrie<signed char> narrow;
  narrow.ensure_node({-1});
  assert(narrow.child(0, -1) && !narrow.child(0, u128(255)));
  const vc<bool> bits{true, false, true};
  Trie<2, 0> binary;
  assert(binary.ensure_node(bits) == 3 && binary.to_vector<bool>(3) == bits);
  SparseTrie<bool> sparse_binary;
  assert(sparse_binary.ensure_node(bits) == 3 && sparse_binary.to_vector(3) == bits);
  const SparseAhoCorasick<bool> bool_aho(vvc<bool>{bits, {false}});
  assert(bool_aho.next(0, true) != 0 && bool_aho.next(0, 2) == 0);
}

void check_compressed_tree()
{
  const int length = 30000;
  SparseTrie<ll> trie;
  trie.reserve(2 * length + 1);
  vc<int> chain(length + 1), leaves(length + 1);
  for (int k = 1; k <= length; ++k)
  {
    chain[k] = trie.ensure_node<int>({-1}, chain[k - 1]);
    leaves[k] = trie.ensure_node<int>({ll(k)}, chain[k]);
  }
  const SparseAhoCorasick<ll> aho(std::move(trie));
  const auto tree = aho.failure_tree();
  assert(tree.size() == 2 * length + 1 && tree.depth(chain[length]) == length);
  for (int k = 1; k <= length; ++k)
  {
    assert(aho.failure(chain[k]) == chain[k - 1]);
    assert(aho.failure(leaves[k]) == 0);
    assert(aho.next(chain[k], k) == leaves[k]);
    assert(aho.next(chain[k - 1], k) == 0);
    assert(aho.next(chain[length], k) == leaves[k]);
  }
}

template <class TrieType>
void check_child_range(TrieType &trie, int v, vc<typename TrieType::ChildIterator::value_type> expected,
                       bool ordered)
{
  using Iterator = typename TrieType::ChildIterator;
  using Value = typename Iterator::value_type;
  static_assert(is_same_v<typename iterator_traits<Iterator>::iterator_category, input_iterator_tag>);
#if __cplusplus >= 202002L
  static_assert(input_iterator<Iterator>);
  static_assert(ranges::input_range<typename TrieType::ChildRange>);
#endif
  const auto &view = trie;
  auto children = view.children(v);
  auto actual = children.to_v();
  if (ordered) assert(actual == expected);
  auto sorted = actual;
  sort(sorted.begin(), sorted.end());
  sort(expected.begin(), expected.end());
  assert(sorted == expected && children.empty() == actual.empty());
  assert(distance(children.begin(), children.end()) == ll(actual.size()));
  vc<Value> copied;
  copy(children.begin(), children.end(), back_inserter(copied));
  assert(copied == actual);
  assert((vc<Value>(children.begin(), children.end()) == actual));
  auto range_copy = children;
  assert(range_copy.to_v() == actual);
  Iterator singular1, singular2;
  assert(singular1 == singular2);
  if (!actual.empty())
  {
    auto it = children.begin(), kept = it;
    auto old = it++;
    assert(*old == actual.front() && *kept == actual.front());
    assert(old->first == actual.front().first && old->second == actual.front().second);
    assert(++kept == it);
    auto temporary = view.children(v).begin();
    assert(*temporary == actual.front());
    trie.reserve(trie.template num_of_vertices<int>() + 100);
    trie.add_at(v, 1);
    assert(*temporary == actual.front() && children.to_v() == actual);
#ifdef LOCAL
    dump(children, old, old.operator->());
#endif
  }
  else assert(children.begin() == children.end());
}

void check_child_iterators()
{
  Trie<1, 'x'> unary;
  check_child_range(unary, 0, {}, true);
  int single = unary.ensure_node<int>("x");
  check_child_range(unary, 0, {{'x', single}}, true);
  check_child_range(unary, single, {}, true);
  Trie<2, -1> binary;
  check_child_range(binary, 0, {}, true);
  int right = binary.ensure_node<int>({0});
  check_child_range(binary, 0, {{0, right}}, true);
  int left = binary.ensure_node<int>({-1});
  check_child_range(binary, 0, {{-1, left}, {0, right}}, true);
  check_child_range(binary, right, {}, true);
  Trie<26, 'a'> dense;
  check_child_range(dense, 0, {}, true);
  auto z = dense.ensure_node<int>("az");
  auto a = dense.ensure_node<int>("aa");
  auto m = dense.ensure_node<int>("am");
  int v = *dense.get_node<int>("a");
  check_child_range(dense, v, {{'a', a}, {'m', m}, {'z', z}}, true);
  check_child_range(dense, z, {}, true);

  constexpr u128 first = u128(1) << 110;
  Trie<4, first> wide;
  int hi = wide.ensure_node<int>({first + 3}), lo = wide.ensure_node<int>({first});
  check_child_range(wide, 0, {{first, lo}, {first + 3, hi}}, true);
  SparseTrie<i128> sparse;
  i128 low = -(i128(1) << 100), high = i128(1) << 110;
  int x = sparse.ensure_node<int>({i128(7), low}), y = sparse.ensure_node<int>({i128(7), high});
  check_child_range(sparse, *sparse.get_node<int>({7}), {{low, x}, {high, y}}, false);
  check_child_range(sparse, x, {}, false);
  SparseTrie<char> bytes;
  int b0 = bytes.ensure_node<int>({0}), b255 = bytes.ensure_node<int>({255});
  check_child_range(bytes, 0, {{char(0), b0}, {char(255), b255}}, false);
}

int main()
{
  check_string_inputs();
  check_integer_inputs();
  check_child_iterators();
  mt19937 rng(20261128);
  for (int trial = 0; trial < 180; ++trial)
  {
    vvc<int> patterns(rng() % 16);
    for (auto &s : patterns)
    {
      s.resize(rng() % 8);
      for (auto &c : s) c = rng() % 3;
    }
    check_definitions<Trie<3, 0>, AhoCorasick<3, 0>>(patterns, vc<int>{0, 1, 2});
    check_definitions<SparseTrie<int>, SparseAhoCorasick<int>>(patterns, vc<int>{-1, 0, 1, 2, 3});
    vvc<i128> wide;
    for (const auto &s : patterns)
    {
      wide.emplace_back();
      for (int c : s) wide.back().push_back((i128(1) << 90) * (c - 1));
    }
    check_definitions<SparseTrie<i128>, SparseAhoCorasick<i128>>(
        wide, vc<i128>{-(i128(1) << 90), 0, i128(1) << 90, i128(1) << 100});
  }
  check_definitions<SparseTrie<ll>, SparseAhoCorasick<ll>>(vvc<ll>{}, vc<ll>{0, 1});
  check_definitions<SparseTrie<ll>, SparseAhoCorasick<ll>>(vvc<ll>{{}, {}, {0}, {0}}, vc<ll>{0, 1});
  check_compressed_tree();
#ifdef LOCAL
  Trie<3, 0> trie;
  trie.ensure_node({0, 1});
  AhoCorasick<3, 0> aho(trie);
  SparseTrie<i128> sparse;
  sparse.ensure_node({i128(1) << 100, i128(-3)});
  SparseAhoCorasick<i128> sparse_aho(sparse);
  dump(trie, aho, sparse, sparse_aho);
#endif
  cout << "Hello World" << endl;
}
