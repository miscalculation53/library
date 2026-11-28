#define PROBLEM "https://judge.yosupo.jp/problem/aho_corasick"

#include "string/sparse_aho_corasick.hpp"

int main()
{
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  cin >> n;
  vstr patterns(n);
  for (auto &s : patterns) cin >> s;
  SparseAhoCorasick<char> aho(patterns);
  cout << aho.trie.num_of_vertices() << '\n';
  for (int v = 1; v < aho.trie.num_of_vertices(); ++v)
    cout << *aho.trie.parent(v) << ' ' << *aho.failure(v) << '\n';
  for (int i = 0; i < n; ++i)
  {
    int v = 0;
    for (char c : patterns[i]) v = *aho.trie.child(v, c);
    if (i) cout << ' ';
    cout << v;
  }
  cout << '\n';
}
