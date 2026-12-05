#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "algo/perm_root.hpp"

template <class I, class K>
vc<I> power(vc<I> p, K k)
{
  vc<I> q(p.size());
  iota(ALL(q), I(0));
  while (k != 0)
  {
    if (k & 1)
    {
      vc<I> next(q.size());
      repi(i, q.size()) next[i] = p[q[i]];
      q = std::move(next);
    }
    vc<I> next(p.size());
    repi(i, p.size()) next[i] = p[p[i]];
    p = std::move(next);
    k >>= 1;
  }
  return q;
}

template <class I, class K>
void check(const vc<I> &p, K k, bool exists)
{
  const vc<I> saved = p;
  const auto q = perm_kth_root(p, k);
  assert(p == saved);
  assert(bool(q) == exists);
  if (q)
  {
    assert(is_permutation(*q));
    assert(power(*q, k) == p);
  }
}

vc<int> from_lengths(const vc<int> &lengths)
{
  vc<int> p;
  for (int len : lengths)
  {
    const int begin = p.size();
    for (int i = 0; i < len; ++i) p.push_back(begin + (i + 1) % len);
  }
  return p;
}

int main()
{
  for (int n = 0; n <= 7; ++n)
  {
    vc<vc<int>> permutations;
    auto p = permid<int>(n);
    do { permutations.push_back(p); } while (next_permutation(ALL(p)));
    for (int k : {1, 2, 3, 4, 5, 6, 8, 12, 30, 60, 420})
    {
      set<vc<int>> image;
      for (const auto &q : permutations) image.insert(power(q, k));
      for (const auto &q : permutations)
      {
        check(q, k, image.count(q));
        if (k == 2)
        {
          const auto root = perm_sqrt(q);
          assert(bool(root) == bool(image.count(q)));
          if (root) assert(power(*root, 2) == q);
        }
      }
    }
  }

  assert(perm_sqrt({})->empty());
  assert(!perm_sqrt({1, 0}));
  assert(perm_sqrt({1, 0, 3, 2}));
  check(from_lengths({2, 2, 2, 2}), 4, true);
  check(from_lengths({2, 2}), 4, false);
  check(from_lengths({3, 3, 3}), 6, true);
  check(from_lengths({6, 6, 6, 6, 6, 6}), 6, true);
  check(from_lengths(vc<int>(12, 6)), 12, true);
  check(from_lengths(vc<int>(6, 6)), 12, false);
  check(from_lengths(vc<int>(64, 2)), 64, true);
  check(from_lengths(vc<int>(63, 2)), 64, false);

  const u128 big = u128(1) << 100;
  check(from_lengths({2, 2, 2, 2}), big, false);
  check(from_lengths({3, 5, 7, 9}), big, true);
  check(from_lengths({2, 2, 2, 2}), (big + 3) * 4, true);
  check(from_lengths({2, 3, 5}), big + 2, false);
  check(vc<i128>{1, 2, 0}, i128(5), true);
  check(vc<u128>{1, 2, 0}, big, true);
  check(vc<unsigned>{1, 0, 3, 2}, 2u, true);
  check(vc<short>{1, 2, 0}, static_cast<unsigned char>(5), true);
  static_assert(is_same_v<decltype(perm_kth_root(vc<u128>{}, big)), optional<vc<u128>>>);

  mt19937_64 rng(20261129);
  for (int rep = 0; rep < 500; ++rep)
  {
    auto q = permid<int>(rng() % 300);
    shuffle(ALL(q), rng);
    const u128 k = (u128(rng()) << 64) | rng() | 1;
    check(power(q, k), k, true);
    const auto p = power(q, 2);
    assert(perm_sqrt(p));
  }

  PRINT("Hello World");
}
