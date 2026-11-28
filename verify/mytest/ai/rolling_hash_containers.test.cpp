#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "string/rolling_hash.hpp"
#include "ds/hash_set.hpp"

template <class RH, class Concat, class Deque>
void test_hash_keys()
{
  string s = "abcabc";
  const RH rh(s);
  const Concat cat = rh.substr(0, 3) + rh.substr(3);
  const Deque deq(s);
  const auto range = rh.substr();
  const auto view = rh.substr(0, 2) + rh.substr(2, 4) + rh.substr(4);
  const size_t expected = safe_hash{}(rh.hash());
  assert(safe_hash{}(rh) == expected);
  assert(safe_hash{}(cat) == expected);
  assert(safe_hash{}(deq) == expected);
  assert(safe_hash{}(range) == expected);
  assert(safe_hash{}(view) == expected);

  HashSet<Concat> st;
  assert(st.insert(s).second);
  assert(st.contains(rh));
  assert(st.contains(range));
  assert(st.contains(view));
  assert(!st.insert(view).second);
  const auto found = std::as_const(st).find_ptr(view);
  assert(found && found->get().content() == s);
  assert(st.erase(range) && st.empty());
  st.insert("");
  assert(st.contains(rh.substr(0, 0)));
  assert(st.find_ptr("")->get().content().empty());

  HashSet<Deque> deques;
  deques.insert(deq);
  assert(deques.contains(deq));
  unordered_set<RH, safe_hash> hashes;
  hashes.insert(rh);
  assert(hashes.count(rh) == 1);
}

void test_containers()
{
  deque<RollingHash<>> sources;
  HashSet<RollingHashConcat<>> hashed;
  unordered_set<RollingHashConcat<>, safe_hash> unordered;
  set<RollingHashConcat<>, less<>> ordered;
  set<string> expected;
  mt19937 gen(20261124);

  rep(step, 600)
  {
    string s;
    const int n = gen() % 13;
    rep(_, n) s += char('a' + gen() % 3);
    sources.emplace_back(std::move(s));
    const auto &rh = sources.back();
    s = rh.content();
    assert(hashed.contains(rh) == (expected.count(s) != 0));
    assert((ordered.find(rh) != ordered.end()) == (expected.count(s) != 0));
#if __cplusplus >= 202002L
    assert(ordered.contains(rh) == (expected.count(s) != 0));
#endif
    hashed.insert(s);
    unordered.insert(s);
    ordered.insert(s);
    expected.insert(s);

    rep(i, SZ(s) - 1)
    {
      auto candidate = rh.substr(0, i) + rh.substr(i + 1, i + 2) +
                       rh.substr(i, i + 1) + rh.substr(i + 2);
      string actual = s;
      swap(actual[i], actual[i + 1]);
      const bool inserted = expected.insert(actual).second;
      assert(hashed.insert(candidate).second == inserted);
      assert(unordered.insert(candidate).second == inserted);
      assert(ordered.insert(candidate).second == inserted);
      assert(hashed.find_ptr(candidate)->get().content() == actual);
    }
    if (step % 31 == 0)
    {
      hashed.reserve(hashed.size() + 100);
      assert(hashed.erase(rh) == (expected.erase(s) != 0));
      unordered.erase(rh);
      ordered.erase(ordered.find(rh));
    }
    assert(hashed.size() == expected.size());
    assert(unordered.size() == expected.size());
    assert(ordered.size() == expected.size());
  }

  auto it = ordered.begin();
  for (const string &s : expected)
  {
    assert(it != ordered.end() && it->content() == s);
    assert(hashed.contains(s) && unordered.count(s) == 1);
    ++it;
  }
  assert(it == ordered.end());
  HashSet<RollingHashConcat<>> copied = hashed;
  HashSet<RollingHashConcat<>> moved = std::move(copied);
  for (const auto &key : moved)
    assert(expected.count(key.content()) == 1);
  assert(moved.size() == expected.size());
}

void test_owned_keys()
{
  HashSet<RollingHashConcat<>> st;
  {
    string s = "abcdef";
    st.insert(s);
    RollingHashConcat owned = "xyz";
    st.insert(owned.substr(1) + owned.substr(0, 1));
  }
  assert(st.contains("abcdef") && st.contains("yzx"));
  for (const auto &key : st)
    assert(key.content() == "abcdef" || key.content() == "yzx");
}

int main()
{
  test_hash_keys<RollingHash<>, RollingHashConcat<>, RollingHashDeque<>>();
  test_hash_keys<RollingHash2<>, RollingHashConcat2<>, RollingHashDeque2<>>();
  test_containers();
  test_owned_keys();
  PRINT("Hello World");
}
