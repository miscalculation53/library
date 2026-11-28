#pragma once

#include "../../../template/template_all_but_modint.hpp"

#include "point_add_rectangle_sum.hpp"

/**
 * @brief 矩形加算・点取得（オフライン）
 * @docs docs/ds/2d/offline/rectangle_add_point_get.md
 */

// G: 可換群
// I: 座標の型
template <class G, class I>
struct RectangleAddPointGet
{
  using S = typename G::S;

private:
  PointAddLowerLeftSum<G, I> rs;

public:
  CPP_DUMP_DEFINE_DATA(rs);

  // [lx, rx) × [ly, ry) に重み w の長方形を追加
  void rectangle_add(I lx, I rx, I ly, I ry, const S &w)
  {
    assert(lx <= rx && ly <= ry);
    S iw = G::inv(w);
    rs.point_add(lx, ly, w), rs.point_add(rx, ry, w);
    rs.point_add(lx, ry, iw), rs.point_add(rx, ly, iw);
  }
  void rectangle_add_relaxed(I lx, I rx, I ly, I ry, const S &w)
  {
    if (lx < rx && ly < ry) rectangle_add(lx, rx, ly, ry, w);
  }

  // (x, y) を含む長方形の重み和を答えるクエリを追加
  void point_get(I x, I y) { rs.rectangle_sum(x + 1, y + 1); }
  // すべてのクエリにまとめて答える
  vc<S> run() { return rs.run(); }
};
