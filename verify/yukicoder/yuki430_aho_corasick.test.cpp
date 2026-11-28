#define PROBLEM "https://yukicoder.me/problems/no/430"

#define SINGLE_TESTCASE
// #define MULTI_TESTCASE
// #define AOJ_TESTCASE

#ifndef LOCAL
#define FAST_IO
// #define FAST_CIO
// #define INTERACTIVE
#endif

#define INF 4'000'000'000'000'000'037LL
#define EPS 1e-11

#include "template/template_all_but_modint.hpp"

#include "string/aho_corasick.hpp"
#include "tree/rooted_tree.hpp"

void init()
{
  oj(mt.seed(random_device()()));
}

void main2()
{
  STR(S);
  LL(M);
  VEC(string, M, T);
  AhoCorasick<26, 'A'> aho(T);
  ll N = aho.trie.num_of_vertices();
  rep(i, N) dump(i, aho.trie.to_string(i));

  vl cnt(N, 0);
  ll v = 0;
  fec(c : S)
  {
    v = aho.next(v, c);
    cnt.at(v)++;
    dump(v);
  }
  dump(cnt | cp::index());

  auto G = aho.failure_tree();
  fec(v : G.bottom_up_vertices())
  {
    if (auto p = G.parent(v))
      cnt.at(*p) += cnt.at(v);
  }

  ll ans = 0;
  fec(t : T)
  {
    ll v = 0;
    fec(c : t) v = *aho.trie.child(v, c);
    dump(t, cnt.at(v));
    ans += cnt.at(v);
  }
  PRINT(ans);
}

void test()
{
  
}

#include "template/template_main.hpp"
Main<init, main2, test> main_dummy;
int main() {}
