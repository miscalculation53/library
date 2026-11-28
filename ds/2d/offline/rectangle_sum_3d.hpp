#pragma once

#include "point_add_rectangle_sum.hpp"

/**
 * @brief $3$ 次元直方体和（オフライン）
 * @docs docs/ds/2d/offline/rectangle_sum_3d.md
 */

template <class M, class I>
struct LowerLeftSum3D
{
  using S = typename M::S;

private:
  using P = tuple<I, I, I, S>;
  using Q = tuple<I, I, I, int>;
  vc<P> ps;
  vc<Q> qs;

public:
  CPP_DUMP_DEFINE_DATA(ps, qs);

  // 点 (x, y, z) に重み w を追加する。M は可換モノイド。
  void point_add(I x, I y, I z, const S &w) { ps.eb(x, y, z, w); }

  // (-∞, rx) × (-∞, ry) × (-∞, rz) の重み和を求めるクエリを追加する。
  void rectangle_sum(I rx, I ry, I rz) { qs.eb(rx, ry, rz, qs.size()); }

  // 登録したすべての点に対し、クエリの登録順に答えを返す。繰り返し呼べる。
  vc<S> run()
  {
    if (ps.empty() || qs.empty()) return vc<S>(qs.size(), M::e());
    sort(ALL(ps), [](const P &a, const P &b) { return get<0>(a) < get<0>(b); });
    sort(ALL(qs), [](const Q &a, const Q &b) { return get<0>(a) < get<0>(b); });
    PointAddLowerLeftSum<M, I> rs;
    int i = 0;
    for (const auto &[rx, ry, rz, qi] : qs)
    {
      while (i < SZ(ps) && get<0>(ps[i]) < rx)
      {
        const auto &[x, y, z, w] = ps[i++];
        rs.point_add(y, z, w);
      }
      rs.rectangle_sum(ry, rz);
    }
    vc<S> tmp = rs.run(), res(qs.size(), M::e());
    repi(j, qs.size()) res[get<3>(qs[j])] = move(tmp[j]);
    return res;
  }

  // 登録した点とクエリをすべて削除する。
  void clear() { ps.clear(), qs.clear(); }
};

template <class G, class I>
struct RectangleSum3D
{
  using S = typename G::S;

private:
  using P = tuple<I, I, I, S>;
  using Q = tuple<I, I, I, I, I, int>;
  vc<P> ps;
  vc<Q> qs;
  int qn = 0;

public:
  CPP_DUMP_DEFINE_DATA(ps, qs, qn);

  // 点 (x, y, z) に重み w を追加する。G は可換群。
  void point_add(I x, I y, I z, const S &w) { ps.eb(x, y, z, w); }

  // [lx, rx) × [ly, ry) × [lz, rz) の重み和を求めるクエリを追加する。
  void rectangle_sum(I lx, I rx, I ly, I ry, I lz, I rz)
  {
    assert(lx <= rx && ly <= ry && lz <= rz);
    int qi = qn++;
    if (lx == rx || ly == ry || lz == rz) return;
    qs.eb(lx, ly, ry, lz, rz, 2 * qi);
    qs.eb(rx, ly, ry, lz, rz, 2 * qi + 1);
  }
  void rectangle_sum_relaxed(I lx, I rx, I ly, I ry, I lz, I rz)
  {
    if (!(lx < rx) || !(ly < ry) || !(lz < rz)) rx = lx, ry = ly, rz = lz;
    rectangle_sum(lx, rx, ly, ry, lz, rz);
  }

  // 登録したすべての点に対し、クエリの登録順に答えを返す。繰り返し呼べる。
  vc<S> run()
  {
    vc<S> res(qn, G::e());
    if (ps.empty() || qs.empty()) return res;
    sort(ALL(ps), [](const P &a, const P &b) { return get<0>(a) < get<0>(b); });
    sort(ALL(qs), [](const Q &a, const Q &b) { return get<0>(a) < get<0>(b); });
    PointAddRectangleSum<G, I> rs;
    int i = 0;
    for (const auto &[rx, ly, ry, lz, rz, qi] : qs)
    {
      while (i < SZ(ps) && get<0>(ps[i]) < rx)
      {
        const auto &[x, y, z, w] = ps[i++];
        rs.point_add(y, z, w);
      }
      rs.rectangle_sum(ly, ry, lz, rz);
    }
    vc<S> tmp = rs.run();
    repi(j, qs.size())
    {
      int qi = get<5>(qs[j]);
      res[qi / 2] = G::op(res[qi / 2], qi & 1 ? tmp[j] : G::inv(tmp[j]));
    }
    return res;
  }

  // 登録した点とクエリをすべて削除する。
  void clear() { ps.clear(), qs.clear(), qn = 0; }
};
