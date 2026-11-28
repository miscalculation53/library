#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "template/template_all_but_modint.hpp"
#include "algebra/algebra_basic_ops.hpp"
#include "algebra/bit.hpp"
#include "math/modint/modint.hpp"
#include "ds/2d/offline/rectangle_sum_3d.hpp"

template <class G, class I>
void test_rectangles(const vc<I> &coords, const vc<typename G::S> &weights)
{
  using S = typename G::S;
  mt19937_64 rng(2101003);
  repi(round, 30)
  {
    RectangleSum3D<G, I> rs;
    vc<tuple<I, I, I, S>> points;
    vc<array<I, 6>> queries;
    auto coord = [&] { return coords[rng() % coords.size()]; };
    repi(phase, 3)
    {
      repi(j, 30)
      {
        if (rng() % 2)
        {
          I x = coord(), y = coord(), z = coord();
          const S &w = weights[rng() % weights.size()];
          points.eb(x, y, z, w);
          rs.point_add(x, y, z, w);
        }
        else
        {
          array<I, 6> a;
          repi(k, 6) a[k] = coord();
          repi(k, 3) if (a[2 * k + 1] < a[2 * k]) swap(a[2 * k], a[2 * k + 1]);
          queries.eb(a);
          rs.rectangle_sum(a[0], a[1], a[2], a[3], a[4], a[5]);
        }
      }
      vc<S> expected;
      for (const auto &q : queries)
      {
        S sum = G::e();
        for (const auto &[x, y, z, w] : points)
          if (q[0] <= x && x < q[1] && q[2] <= y && y < q[3] && q[4] <= z && z < q[5])
            sum = G::op(sum, w);
        expected.eb(sum);
      }
      assert(rs.run() == expected);
      assert(rs.run() == expected);
      auto copy = rs;
      auto moved = move(copy);
      assert(moved.run() == expected);
    }
    rs.clear();
    assert(rs.run().empty());
    rs.rectangle_sum(coords.front(), coords.back(), coords.front(), coords.back(), coords.front(), coords.back());
    assert(rs.run() == vc<S>{G::e()});
    dump(rs);
  }
}

template <class M, class I>
void test_prefixes(const vc<I> &coords, const vc<typename M::S> &weights)
{
  using S = typename M::S;
  mt19937_64 rng(2101004);
  repi(round, 30)
  {
    LowerLeftSum3D<M, I> rs;
    vc<tuple<I, I, I, S>> points;
    vc<array<I, 3>> queries;
    auto coord = [&] { return coords[rng() % coords.size()]; };
    repi(phase, 3)
    {
      repi(j, 30)
      {
        if (rng() % 2)
        {
          I x = coord(), y = coord(), z = coord();
          const S &w = weights[rng() % weights.size()];
          points.eb(x, y, z, w);
          rs.point_add(x, y, z, w);
        }
        else
        {
          array<I, 3> a{coord(), coord(), coord()};
          queries.eb(a);
          rs.rectangle_sum(a[0], a[1], a[2]);
        }
      }
      vc<S> expected;
      for (const auto &q : queries)
      {
        S sum = M::e();
        for (const auto &[x, y, z, w] : points)
          if (x < q[0] && y < q[1] && z < q[2]) sum = M::op(sum, w);
        expected.eb(sum);
      }
      assert(rs.run() == expected);
      assert(rs.run() == expected);
      auto copy = rs;
      auto moved = move(copy);
      assert(moved.run() == expected);
    }
    rs.clear();
    assert(rs.run().empty());
    rs.rectangle_sum(coords.back(), coords.back(), coords.back());
    assert(rs.run() == vc<S>{M::e()});
    dump(rs);
  }
}

struct Weight
{
  ll value;
  Weight() = delete;
  explicit Weight(ll value) : value(value) {}
  bool operator==(const Weight &rhs) const { return value == rhs.value; }
  CPP_DUMP_DEFINE_DATA(value);
};

struct WeightGroup
{
  using S = Weight;
  static S op(const S &a, const S &b) { return S(a.value + b.value); }
  static S e() { return S(0); }
  static S inv(const S &a) { return S(-a.value); }
};

void test_boundaries()
{
  RectangleSum3D<GroupAddSub<pll>, int> rs;
  assert(rs.run().empty());
  rs.point_add(0, 0, 0, {2, 1});
  rs.point_add(0, 0, 0, {3, 1});
  rs.point_add(1, 0, 0, {7, 1});
  rs.rectangle_sum(0, 1, 0, 1, 0, 1);
  rs.rectangle_sum(-1, 0, -1, 1, -1, 1);
  rs.rectangle_sum(-1, 1, 0, 0, -1, 1);
  rs.rectangle_sum(-1, 1, -1, 1, 0, 0);
  rs.rectangle_sum(-1, 1, -1, 1, -1, 0);
  rs.rectangle_sum(-1, 2, -1, 1, -1, 1);
  assert(rs.run() == (vc<pll>{{5, 2}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {12, 3}}));

  LowerLeftSum3D<MonoidAdd<ll>, int> prefix;
  prefix.point_add(0, 0, 0, 5);
  prefix.rectangle_sum(0, 1, 1);
  prefix.rectangle_sum(1, 0, 1);
  prefix.rectangle_sum(1, 1, 0);
  prefix.rectangle_sum(1, 1, 1);
  assert(prefix.run() == (vc<ll>{0, 0, 0, 5}));

  RectangleSum3D<GroupAddSub<ll>, int> empty;
  empty.rectangle_sum(0, 0, 0, 0, 0, 0);
  empty.rectangle_sum(0, 1, 0, 1, 0, 1);
  assert(empty.run() == (vc<ll>{0, 0}));
  empty.point_add(0, 0, 0, 7);
  assert(empty.run() == (vc<ll>{0, 7}));
  empty.clear();
  empty.point_add(0, 0, 0, 3);
  empty.rectangle_sum(0, 1, 0, 1, 0, 1);
  assert(empty.run() == (vc<ll>{3}));

  const double inf = numeric_limits<double>::infinity();
  RectangleSum3D<GroupAddSub<ll>, double> real;
  real.point_add(-0.5, 1.5, 2.5, 9);
  real.rectangle_sum(-inf, inf, 1.5, 2.0, 2.5, 3.0);
  assert(real.run() == vc<ll>{9});
}

int main()
{
  test_boundaries();
  const vc<ll> weights{-7, -2, 0, 3, 9};
  test_rectangles<GroupAddSub<ll>, int>({-3, -2, -1, 0, 1, 2, 3}, weights);
  test_rectangles<GroupAddSub<ll>, ll>({-1'000'000'000'000LL, 0, 1, 1'000'000'000'000LL}, weights);
  const i128 huge = i128(1) << 100;
  test_rectangles<GroupAddSub<i128>, i128>({-huge, -1, 0, 1, huge}, {-huge, -3, 0, 4, huge});
  test_rectangles<GroupAddSub<ll>, u128>({0, 1, u128(huge), u128(huge) + 1}, weights);
  test_rectangles<GroupXor<unsigned>, int>({-2, -1, 0, 1, 2}, {0, 1, 2, 15, 91});
  test_rectangles<GroupMulDiv<modint998244353>, int>({-2, -1, 0, 1, 2}, {1, 2, 3, 5, 7});
  test_rectangles<WeightGroup, int>({-2, -1, 0, 1, 2}, {Weight(-3), Weight(0), Weight(5)});
  test_prefixes<MonoidAdd<ll>, int>({-3, -2, -1, 0, 1, 2, 3}, weights);
  test_prefixes<MonoidMin<ll>, i128>({-huge, -1, 0, 1, huge}, weights);
  test_prefixes<MonoidMax<ll>, u128>({0, 1, u128(huge), u128(huge) + 1}, weights);
  test_prefixes<WeightGroup, int>({-2, -1, 0, 1, 2}, {Weight(-3), Weight(0), Weight(5)});
  cout << "Hello World" << endl;
}
