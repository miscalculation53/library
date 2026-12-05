#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/modint/modint_exponent.hpp"

using Expression = tuple<int, int, int, ull>;

struct CycleOracle
{
  vc<Expression> nodes;
  map<pair<int, int>, int> caps, residues;

  int cap(int index, int limit)
  {
    const auto key = make_pair(index, limit);
    if (auto it = caps.find(key); it != caps.end()) return it->second;
    const auto [kind, left, right, literal] = nodes[index];
    int answer;
    if (kind == 0) answer = int(min<ull>(literal, limit));
    else
    {
      const int a = cap(left, limit), b = cap(right, limit);
      if (kind == 1) answer = min(limit, a + b);
      else if (kind == 2) answer = min<ll>(limit, ll(a) * b);
      else
      {
        answer = 1;
        for (int i = 0; i < b; ++i)
        {
          answer = min<ll>(limit, ll(answer) * a);
          if (answer == 0 || answer == limit) break;
        }
      }
    }
    return caps[key] = answer;
  }

  int mod(int index, int modulus)
  {
    if (modulus == 1) return 0;
    const auto key = make_pair(index, modulus);
    if (auto it = residues.find(key); it != residues.end()) return it->second;
    const auto [kind, left, right, literal] = nodes[index];
    int answer;
    if (kind == 0) answer = literal % modulus;
    else if (kind == 1) answer = (mod(left, modulus) + mod(right, modulus)) % modulus;
    else if (kind == 2) answer = ll(mod(left, modulus)) * mod(right, modulus) % modulus;
    else
    {
      const int base = mod(left, modulus);
      vc<int> first(modulus, -1), values;
      int value = 1 % modulus;
      while (first[value] == -1)
      {
        first[value] = int(values.size());
        values.push_back(value);
        value = value * base % modulus;
      }
      const int prefix = first[value], period = int(values.size()) - prefix;
      const int small = cap(right, max(1, prefix));
      const int exponent = small < prefix ? small :
          prefix + (mod(right, period) - prefix % period + period) % period;
      answer = values[exponent];
    }
    return residues[key] = answer;
  }

  CPP_DUMP_DEFINE_DATA(nodes, caps, residues);
};

template <class Mint>
void check(const vc<Expression> &nodes, int modulus)
{
  using E = ExponentModint<Mint>;
  E::set_mod(modulus);
  CycleOracle oracle{nodes, {}, {}};
  vc<E> actual;
  actual.reserve(nodes.size());
  for (int i = 0; i < int(nodes.size()); ++i)
  {
    const auto [kind, left, right, literal] = nodes[i];
    if (kind == 0) actual.emplace_back(literal);
    else if (kind == 1) actual.push_back(actual[left] + actual[right]);
    else if (kind == 2) actual.push_back(actual[left] * actual[right]);
    else actual.push_back(actual[left].pow(actual[right]));
    if (actual.back().val() != oracle.mod(i, modulus) ||
        actual.back().is_zero() != (oracle.cap(i, 1) == 0))
    {
      dump(modulus, i, nodes, actual, oracle);
      assert(false);
    }
  }
}

int main()
{
  mt19937_64 rng(20261201);
  for (int trial = 0; trial < 18; ++trial)
  {
    vc<Expression> nodes;
    for (ull x : {0ULL, 1ULL, 2ULL, 3ULL, 4ULL, 6ULL, 8ULL, 12ULL, 60ULL})
      nodes.emplace_back(0, 0, 0, x);
    nodes.emplace_back(0, 0, 0, (1ULL << 60) + 39);
    int tower = 2;
    for (int height = 0; height < 24; ++height)
    {
      nodes.emplace_back(3, 2, tower, 0);
      tower = int(nodes.size()) - 1;
      nodes.emplace_back(3, 0, tower, 0);
      nodes.emplace_back(3, 0, int(nodes.size()) - 1, 0);
    }
    for (int i = 0; i < 120; ++i)
    {
      const int kind = rng() % 4;
      const int left = rng() % nodes.size(), right = rng() % nodes.size();
      nodes.emplace_back(kind, left, right, rng());
    }
    for (int modulus = 1; modulus <= 72; ++modulus)
      check<dynamic_modint32<112302>>(nodes, modulus);
    if (trial < 3)
      for (int modulus = 1; modulus <= 36; ++modulus)
        check<dynamic_modint64<112302>>(nodes, modulus);
  }
  PRINT("Hello World");
}
