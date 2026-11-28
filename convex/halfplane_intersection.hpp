#pragma once

#include "../geometry/convex_polyhedron_2d.hpp"

/**
 * @brief Half-Plane Intersection
 * @docs docs/convex/halfplane_intersection.md
 */

// T: ax+by+c<=0 の入力係数 a,b,c の型
// Calc: 境界係数と法線の行列式を表す型
// |a|,|b|<=D, |c|<=E のとき、2D^2, E, 2DE が Calc に収まれば十分
template <class T = ll, class Calc = larger_int_t<T>>
struct HalfPlaneIntersection
{
  static_assert(is_integral_ext<T> && is_signed_ext<T>);
  static_assert(is_integral_ext<Calc> && is_signed_ext<Calc>);
  using Polyhedron = ConvexPolyhedron2D<T, Calc>;
  using HalfPlane = HalfPlane2D<T>;
  using Fraction = typename Polyhedron::value_type;
  using Point = typename Polyhedron::P;
  enum class Status { Empty, Unbounded, Bounded };

  local(friend ostream &operator<<(ostream &os, Status status)
  {
    switch (status)
    {
      case Status::Empty: return os << "Empty";
      case Status::Unbounded: return os << "Unbounded";
      case Status::Bounded: return os << "Bounded";
    }
    return os << int(status);
  })

  struct Result
  {
    Status status;
    vc<HalfPlane> boundaries;
    vc<Point> vertices;
    CPP_DUMP_DEFINE_DATA(status, boundaries, vertices);
  };

private:
  vc<HalfPlane> hps;
  int add_cnt = 0;
  mutable optional<Polyhedron> cached_region;
  mutable optional<vc<int>> cached_ids;

  void invalidate()
  { cached_region.reset(); cached_ids.reset(); }

public:
  CPP_DUMP_DEFINE_DATA(hps, cached_region, cached_ids);

  // 全平面から始める。
  HalfPlaneIntersection() = default;

  HalfPlaneIntersection(const HalfPlaneIntersection &) = default;
  HalfPlaneIntersection &operator=(const HalfPlaneIntersection &) = default;
  HalfPlaneIntersection(HalfPlaneIntersection &&other) noexcept
      : hps(std::move(other.hps)), add_cnt(other.add_cnt),
        cached_region(std::move(other.cached_region)), cached_ids(std::move(other.cached_ids))
  { other.invalidate(); }
  HalfPlaneIntersection &operator=(HalfPlaneIntersection &&other) noexcept
  {
    if (this == &other) return *this;
    hps = std::move(other.hps); add_cnt = other.add_cnt;
    cached_region = std::move(other.cached_region); cached_ids = std::move(other.cached_ids);
    other.invalidate();
    return *this;
  }

  // ax+by+c<=0 を追加する。id 省略時は clear 以降の追加順。
  void add(T a, T b, T c) { add(a, b, c, add_cnt); }
  void add(T a, T b, T c, int id)
  { hps.push_back({a, b, c, id}); ++add_cnt; invalidate(); }

  // 共通部分を表す凸多面集合を返す。参照は add・clear・代入・ムーブまで有効。
  const Polyhedron &polyhedron() const
  {
    if (!cached_region) cached_region.emplace(Polyhedron::from_halfplanes(hps));
    return *cached_region;
  }

  // 有界な領域の頂点列を返す。空集合は空配列、一点・線分は1点・両端の2点。
  const vc<Point> &polygon() const
  {
    const auto &r = polyhedron();
    assert(r.is_bounded());
    return r.finite_vertices();
  }

  // Coordinate: 返す座標型。各分子・分母が収まること。有界な頂点列をコピーして返す。
  template <class Coordinate> Polygon<Coordinate> polygon() const
  {
    auto p = polyhedron().template polygon<Coordinate>();
    assert(p);
    return std::move(*p);
  }

  bool empty() const { return polyhedron().empty(); }
  bool is_bounded() const { return polyhedron().is_bounded(); }

  // 共通部分の境界半平面の id を偏角順に返す。
  const vc<int> &boundary_ids() const
  {
    if (!cached_ids)
    {
      vc<int> ids;
      for (const auto &h : polyhedron().boundary_halfplanes()) ids.push_back(h.id);
      cached_ids.emplace(std::move(ids));
    }
    return *cached_ids;
  }

  // 状態・境界半平面・有限頂点を返す。
  Result intersection() const
  {
    const auto &r = polyhedron();
    Result result{r.empty() ? Status::Empty : r.is_bounded() ? Status::Bounded : Status::Unbounded, {}, r.finite_vertices()};
    for (const auto &h : r.boundary_halfplanes()) result.boundaries.push_back({T(h.a), T(h.b), T(h.c), h.id});
    return result;
  }

  // 半平面をすべて消去し、自動採番を0へ戻す。
  void clear() { hps.clear(); add_cnt = 0; invalidate(); }
};
