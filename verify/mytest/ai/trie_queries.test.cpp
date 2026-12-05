#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "string/trie.hpp"
#include "string/sparse_trie.hpp"
#include "string/aho_corasick.hpp"
#include "string/sparse_aho_corasick.hpp"

struct TrieTestValue
{
  i128 count;
  ll weight;
  TrieTestValue() = delete;
  TrieTestValue(i128 count, ll weight) : count(count), weight(weight) {}
  bool operator==(const TrieTestValue &other) const { return count == other.count && weight == other.weight; }
  CPP_DUMP_DEFINE_DATA(count, weight);
};

struct TrieTestMonoid
{
  using S = TrieTestValue;
  static S op(const S &a, const S &b) { return {a.count + b.count, a.weight + b.weight}; }
  static S e() { return {0, 0}; }
};

bool prefix(const vc<int> &s, const vc<int> &p)
{
  return p.size() <= s.size() && equal(p.begin(), p.end(), s.begin());
}

int lcp(const vc<int> &s, const vc<int> &t)
{
  int n = 0;
  while (n < int(min(s.size(), t.size())) && s[n] == t[n]) ++n;
  return n;
}

template <class TrieType>
void random_dictionary(int seed)
{
  TrieType trie;
  map<vc<int>, TrieTestValue> dictionary;
  mt19937 rng(seed);
  auto cnt = [](const TrieTestValue &v) { return v.count; };
  auto word = [&](bool outside = false)
  {
    vc<int> s(rng() % 7);
    for (int &c : s) c = outside ? int(rng() % 5) - 1 : int(rng() % 3);
    return s;
  };
  auto value = [&](const vc<int> &s)
  {
    auto it = dictionary.find(s);
    return it == dictionary.end() ? TrieTestMonoid::e() : it->second;
  };
  auto as_word = [&](auto v) -> optional<vc<int>>
  {
    if (!v) return nullopt;
    return trie.template to_vector<int>(int(*v));
  };
  for (int trial = 0; trial < 1400; ++trial)
  {
    vc<int> s = word();
    auto old = value(s);
    TrieTestValue x(rng() % 4, int(rng() % 101) - 50);
    int operation = rng() % 6;
    if (operation == 0)
    {
      int before = trie.template num_of_vertices<int>();
      auto path = trie.template ensure_path<int>(s);
      assert(path.size() == s.size() + 1 && path.front() == 0);
      assert(trie.template get_node<int>(s) == path.back());
      assert(trie.template num_of_vertices<int>() >= before);
    }
    else if (operation == 1)
    {
      trie.add(s, x);
      dictionary.insert_or_assign(s, TrieTestMonoid::op(old, x));
    }
    else if (operation == 2)
    {
      trie.set(s, x);
      dictionary.insert_or_assign(s, x);
    }
    else if (operation == 3)
    {
      trie.modify(s, [&](TrieTestValue &v) { v = x; });
      dictionary.insert_or_assign(s, x);
    }
    else if (operation == 4)
    {
      int v = trie.template ensure_node<int>(s);
      trie.set_at(v, x);
      dictionary.insert_or_assign(s, x);
      assert(trie.get_at(v) == x);
    }
    else
    {
      int v = trie.template ensure_node<int>(s);
      trie.modify_at(v, [&](TrieTestValue &a) { a = x; });
      dictionary.insert_or_assign(s, x);
    }

    for (int query = 0; query < 2; ++query)
    {
      vc<int> q = query ? word(true) : s;
      TrieTestValue all = TrieTestMonoid::e(), pre = all, lt = all, leq = all, gt = all, geq = all;
      optional<vc<int>> longest, minimum, maximum, lt_max, leq_max, gt_min, geq_min;
      optional<int> max_lcp;
      i128 sum_lcp = 0;
      vc<vc<int>> ranked;
      for (const auto &[key, v] : dictionary)
      {
        all = TrieTestMonoid::op(all, v);
        if (prefix(key, q)) pre = TrieTestMonoid::op(pre, v);
        if (key < q) lt = TrieTestMonoid::op(lt, v);
        if (key <= q) leq = TrieTestMonoid::op(leq, v);
        if (key > q) gt = TrieTestMonoid::op(gt, v);
        if (key >= q) geq = TrieTestMonoid::op(geq, v);
        if (v.count == 0) continue;
        if (!minimum) minimum = key;
        maximum = key;
        if (key < q) lt_max = key;
        if (key <= q) leq_max = key;
        if (!gt_min && key > q) gt_min = key;
        if (!geq_min && key >= q) geq_min = key;
        if (prefix(q, key) && (!longest || longest->size() < key.size())) longest = key;
        max_lcp = max(max_lcp.value_or(0), lcp(key, q));
        sum_lcp += v.count * lcp(key, q);
        for (int i = 0; i < v.count; ++i) ranked.push_back(key);
      }
      assert(trie.get(q) == value(q));
      assert(trie.all_sum() == all && trie.prefix_sum(q) == pre);
      assert(trie.lt_sum(q) == lt && trie.leq_sum(q) == leq && trie.gt_sum(q) == gt && trie.geq_sum(q) == geq);
      assert(trie.count(q, cnt) == value(q).count && trie.contains(q, cnt) == (value(q).count > 0));
      assert(trie.prefix_count(q, cnt) == pre.count);
      assert(as_word(trie.template longest_prefix<int>(q, cnt)) == longest);
      assert(trie.template max_lcp<int>(q, cnt) == max_lcp && trie.sum_lcp(q, cnt) == sum_lcp);
      assert(as_word(trie.min_element_by(cnt)) == minimum && as_word(trie.max_element_by(cnt)) == maximum);
      assert(as_word(trie.lt_max_by(q, cnt)) == lt_max && as_word(trie.leq_max_by(q, cnt)) == leq_max);
      assert(as_word(trie.gt_min_by(q, cnt)) == gt_min && as_word(trie.geq_min_by(q, cnt)) == geq_min);
      i128 k = i128(rng() % (ranked.size() + 4)) - 2;
      optional<vc<int>> expected_kth;
      if (0 <= k && k < int(ranked.size())) expected_kth = ranked[int(k)];
      assert(as_word(trie.template kth_by<u128>(k, cnt)) == expected_kth);

      i128 limit = rng() % 11;
      auto predicate = [&](const TrieTestValue &v) { return v.count <= limit; };
      optional<vc<int>> right_ng, right_ok, left_ng, left_ok;
      i128 accumulated = 0;
      for (const auto &[key, v] : dictionary)
      {
        if (key < q) continue;
        if (accumulated + v.count > limit) { right_ng = key; break; }
        accumulated += v.count;
        if (v.count > 0) right_ok = key;
      }
      accumulated = 0;
      for (auto it = dictionary.rbegin(); it != dictionary.rend(); ++it)
      {
        const auto &[key, v] = *it;
        if (key > q) continue;
        if (accumulated + v.count > limit) { left_ng = key; break; }
        accumulated += v.count;
        if (v.count > 0) left_ok = key;
      }
      assert(as_word(trie.max_right_ng(q, predicate)) == right_ng);
      assert(as_word(trie.min_left_ng(q, predicate)) == left_ng);
      assert(as_word(trie.max_right_ok_by(q, predicate, cnt)) == right_ok);
      assert(as_word(trie.min_left_ok_by(q, predicate, cnt)) == left_ok);
    }
    if (trial % 200 == 0)
    {
      auto copy = trie;
      auto moved = std::move(copy);
      assert(moved.all_sum() == trie.all_sum());
      moved.set(s, {7, 19});
      assert(trie.get(s) == value(s));
      TrieType assigned;
      assigned = trie;
      assert(assigned.lt_sum(s) == trie.lt_sum(s));
      assigned = std::move(moved);
      assert(assigned.get(s) == TrieTestValue(7, 19));
    }
  }
  auto tree = trie.to_rooted_tree();
  assert(tree.size() == trie.num_of_vertices() && tree.root() == 0);
  for (int v = 0; v < tree.size(); ++v) assert(tree.parent(v) == trie.parent(v));
  for (int i = 0; i < 200; ++i)
  {
    int u = rng() % tree.size(), v = rng() % tree.size();
    auto a = trie.template to_vector<int>(u), b = trie.template to_vector<int>(v);
    auto [l, r] = tree.subtree_interval(u);
    assert((l <= tree.preorder(v) && tree.preorder(v) < r) == prefix(b, a));
    assert(tree.depth(tree.lca(u, v)) == lcp(a, b));
  }
  trie.clear();
  assert(trie.num_of_vertices() == 1 && trie.all_sum() == TrieTestMonoid::e());
  assert(!trie.max_lcp(vc<int>{}, cnt) && !trie.longest_prefix(vc<int>{}, cnt));
}

template <class TrieType>
void stable_values()
{
  TrieType trie;
  ll *saved = nullptr;
  trie.modify({0}, [&](ll &value)
  {
    saved = &value;
    value = 7;
    trie.add({1}, 2);
    trie.ensure_node(vc<int>(5000, 2));
  });
  assert(*saved == 7 && trie.all_sum() == 9);
  trie.reserve(30000);
  assert(*saved == 7);
  *saved = 11;
  trie.modify({0}, [](ll &) {});
  assert(trie.all_sum() == 13 && trie.count({0}) == 11);
  auto moved = std::move(trie);
  assert(*saved == 11 && moved.all_sum() == 13);
  moved.add({0}, *saved);
  assert(moved.count({0}) == 22 && moved.all_sum() == 24);
}

void special_cases()
{
  Trie<26, 'a'> words;
  assert(words.get_node("") == 0 && !words.contains("") && !words.max_lcp(""));
  words.add("", 2);
  words.add("ab", 3);
  words.add("abc", 1);
  assert(words.count("ab") == 3 && words.prefix_count("ab") == 4);
  assert(words.max_lcp("z") == 0 && words.longest_prefix("z") == 0);
  assert(words.to_string(*words.kth_by(2)) == "ab");
  assert(words.to_string(*words.geq_min_by("ab")) == "ab");
  assert(!words.get_node("Z") && words.lt_sum("Z") == 2 && words.geq_sum("Z") == 4);
  assert(words.gt_sum("abcZ") == 0 && words.leq_sum("abcZ") == 6);
  words.set("ab", 0);
  assert(words.get_node("ab") && !words.contains("ab") && words.prefix_count("ab") == 1);

  Trie<3, -2> shifted;
  shifted.add({-2, 0}, 1);
  shifted.add({-1}, 2);
  assert(shifted.lt_sum({-1}) == 1 && shifted.geq_sum({0}) == 0);
  assert(shifted.lt_sum(vc<u128>{u128(1) << 110}) == 3);
  assert(shifted.geq_sum(vc<i128>{-(i128(1) << 110)}) == 3);
  constexpr ll low = -(1LL << 62);
  Trie<2, low> mixed_sign;
  mixed_sign.add({low}, 1);
  assert(!mixed_sign.get_node(vc<ull>{3ULL << 62}));
  assert(mixed_sign.lt_sum(vc<ull>{3ULL << 62}) == 1);
  assert(mixed_sign.count({low}) == 1);
  constexpr u128 offset = u128(1) << 110;
  Trie<3, offset> wide;
  wide.add({offset, offset + 2}, 5);
  assert(wide.count({offset, offset + 2}) == 5);
  assert(wide.lt_sum(vc<i128>{-1}) == 0 && wide.gt_sum({offset}) == 5);
  SparseTrie<bool> bits;
  bits.add({true, false}, 2);
  bits.add({false}, 1);
  assert(bits.prefix_count({true}) == 2 && bits.to_vector(*bits.kth_by(0)) == vc<bool>{false});
  Trie<5, u'あ'> utf16;
  utf16.add(u"あいう", 2);
  assert(utf16.count(u"あいう") == 2 && utf16.max_lcp(u"あい") == 2);
  SparseTrie<char32_t> utf32;
  utf32.add(U"あ😀", 3);
  utf32.add(U"😀", 1);
  assert(utf32.to_string<char32_t>(*utf32.kth_by(3)) == U"😀");

  SparseTrie<char> bytes;
  bytes.add(string(1, char(255)), 3);
  bytes.add(string(1, char(0)), 2);
  assert(bytes.to_vector<int>(*bytes.kth_by(2)) == vc<int>{255});
  assert(bytes.lt_sum(vc<int>{-1}) == 0 && bytes.geq_sum(vc<int>{256}) == 0);
  assert(bytes.lt_sum(vc<int>{256}) == 5 && !bytes.contains(vc<int>{-1}));

  SparseTrie<i128, MonoidAdd<u128>> large;
  i128 a = -(i128(1) << 100), b = i128(1) << 110;
  u128 n = u128(1) << 100;
  large.add({a}, n);
  large.add({b, b}, n);
  assert(large.count({a}) == n && large.sum_lcp({b, b}) == 2 * n);
  assert(large.to_vector(*large.kth_by(n)) == vc<i128>({b, b}));
  assert(!large.kth_by(u128(1) << 120));
  assert(large.lt_sum(vc<u128>{u128(1) << 127}) == 2 * n);

  SparseTrie<int, MonoidMin<ll>> minimum;
  minimum.set({0, 1}, 9);
  minimum.set({0, 2}, -3);
  minimum.set({1}, 5);
  assert(minimum.prefix_sum({0}) == -3);
  minimum.set({0, 2}, 17);
  assert(minimum.prefix_sum({0}) == 9 && minimum.all_sum() == 5);
  auto p = minimum.max_right_ng({}, [](ll x) { return x >= 6; });
  assert(p && minimum.to_vector<int>(*p) == vc<int>{1});

  SparseTrie<ll> deep;
  vc<int> key(80000, 7);
  deep.add(key, 2);
  assert(deep.max_lcp(key) == key.size() && deep.sum_lcp(key) == 2 * ll(key.size()));
  assert(deep.kth_by(1) == deep.get_node(key));
  auto tree = deep.to_rooted_tree();
  assert(tree.depth(*deep.get_node(key)) == ll(key.size()));
  assert(deep.max_right_ng({}, [](ll x) { return x < 2; }) == deep.get_node(key));
  assert(deep.min_left_ng(key, [](ll x) { return x < 2; }) == deep.get_node(key));
  assert(!deep.max_right_ng(key, [](ll x) { return x <= 2; }));

#ifdef LOCAL
  dump(words, bytes, large, minimum);
#endif
}

int main()
{
  random_dictionary<Trie<3, 0, TrieTestMonoid>>(20261128);
  random_dictionary<SparseTrie<int, TrieTestMonoid>>(20261129);
  stable_values<Trie<3, 0>>();
  stable_values<SparseTrie<int>>();
  special_cases();
  cout << "Hello World\n";
}
