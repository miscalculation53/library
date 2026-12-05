#pragma once

#include "perm_cycle.hpp"
#include "../ds/group_index.hpp"
#include "../math/inv_mod.hpp"

/**
 * @brief 置換の冪根
 * @docs docs/algo/perm_root.md
 */

// q^k == p を満たす置換 q を 1 つ返す。存在しなければ nullopt。
// p は 0, ..., n-1 の置換、k は正整数とする。
template <class I = int, class K = ll>
optional<vc<I>> perm_kth_root(const vc<I> &p, K k)
{
  static_assert(is_integral_ext<I> && is_integral_ext<K>);
  assert(k >= 1);
  const int n = p.size();
  const PermCycle cy(p);
  vc<int> lengths(cy.cycles.size());
  repi(i, lengths.size()) lengths[i] = cy.cycles[i].size();
  const GroupIndexRaw<int, int> groups(lengths);
  vc<I> q(n);
  for (auto [len, ids] : groups)
  {
    const int count = ids.size();
    int group = 1;
    K remaining = k;
    while (true)
    {
      const int d = gcd(int(remaining % len), len);
      if (d == 1) break;
      if (group > count / d) return nullopt;
      group *= d;
      remaining /= d;
    }
    if (count % group != 0) return nullopt;
    const int step = *inv_mod<int>(int(remaining % len), len);
    for (int start = 0; start < count; start += group)
    {
      for (int j = 0; j + 1 < group; ++j)
      {
        const auto &from = cy.cycles[ids[start + j]];
        const auto &to = cy.cycles[ids[start + j + 1]];
        repi(i, len) q[from[i]] = to[i];
      }
      const auto &from = cy.cycles[ids[start + group - 1]];
      const auto &to = cy.cycles[ids[start]];
      repi(i, len) q[from[i]] = to[(i + step) % len];
    }
  }
  return q;
}

// q^2 == p を満たす置換 q を 1 つ返す。存在しなければ nullopt。
template <class I = int>
optional<vc<I>> perm_sqrt(const vc<I> &p)
{
  return perm_kth_root(p, 2);
}
