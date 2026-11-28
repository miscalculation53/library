#pragma once

#include "convex_polyhedron_2d.hpp"

/**
 * @brief 凸領域を保持して半平面で繰り返し切断
 * @docs docs/geometry/convex_cut.md
 */

// T: 切断直線の端点・初期多角形の座標の型
// Calc: 半平面の係数と法線の行列式を表す型。
// 入力する整数座標の最大絶対値を H>=1 とすると、構築・切断・分類には 8H^2 が収まれば十分。
// 有理数と一次式の値域条件は ConvexPolyhedron2D を参照。
template <class T = ld, class Calc = geometry_detail::convex_calculation_t<T>>
class ConvexCut
{
public:
  using Polyhedron = ConvexPolyhedron2D<T, Calc>;
  using value_type = typename Polyhedron::value_type;
  using P = typename Polyhedron::P;

private:
  Polyhedron region;

public:
  // 全平面から切断を始める。
  ConvexCut() = default;

  // 与えた凸多角形から切断を始める。空・一点・線分に対応する。
  explicit ConvexCut(const vector<Point<T>> &p, ld eps = EPS) : region(p, eps) {}
  explicit ConvexCut(const Polyhedron &p) : region(p) {}

  // 向き付き直線の左側を残す。直線上を含み、非有界な結果も保持する。
  void cut(const Line<T> &line, ld eps = EPS) { region.cut(left_halfplane<Calc>(line), eps); }
  void cut(const Point<T> &a, const Point<T> &b, ld eps = EPS) { cut(Line<T>(a, b), eps); }

  // 現在の凸多面集合を返す。参照は cut・代入・破棄まで有効。
  const Polyhedron &polyhedron() const { return region; }
  bool empty() const { return region.empty(); }
  bool is_bounded() const { return region.is_bounded(); }
  size_t size() const { return region.finite_vertex_count(); }

  // 有界なら現在の多角形を返す。非有界なら nullopt、空集合は値ありの空配列。
  // Coordinate: 返す座標型。各分子・分母が収まること。
  template <class Coordinate = value_type> optional<Polygon<Coordinate>> polygon() const
  { return region.template polygon<Coordinate>(); }

  // 有界な結果の頂点列を、始点が (y,x) 最小になるように返す。
  // Coordinate: 返す座標型。各分子・分母が収まること。
  template <class Coordinate = value_type> vector<Point<Coordinate>> nw_poly() const
  {
    auto p = region.template polygon<Coordinate>();
    assert(p); reorder_polygon(*p);
    return std::move(*p);
  }

  // 表示用に、有界性・有限頂点・後退方向・半平面を返す。
  auto content() const
  {
    vector<typename Polyhedron::IntersectionPoint> points;
    points.reserve(region.finite_vertex_count());
    for (auto p : region.vertex_intersections()) points.push_back(std::move(p));
    return tuple{region.is_bounded(), std::move(points), region.recession_directions(), region.halfplanes()};
  }
};
