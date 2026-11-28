#pragma once

#include "convex_polyhedron_2d.hpp"
#include "../math/extgcd.hpp"
#include "../math/mod_of_linear/floor_sum.hpp"
#include "../utils/larger_int.hpp"
#include "../utils/make_unsigned_ext.hpp"

/**
 * @brief 凸多角形の格子点の個数・取得
 * @docs docs/geometry/lattice_points.md
 */

namespace geometry_detail
{
template <class Calc> struct LatticeIntegerLine
{
  Calc a = 0, b = 0, c = 0;
  CPP_DUMP_DEFINE_DATA(a, b, c);
};

template <bool Checked, class Calc>
optional<LatticeIntegerLine<Calc>> lattice_homogeneous_line(const LatticeHomogeneousPoint<Calc> &p,
                                                         const LatticeHomogeneousPoint<Calc> &q)
{
  auto difference = [](Calc a, Calc b, Calc c, Calc d, Calc &value)
  {
    if constexpr (Checked)
    {
      Calc x, y;
      return !__builtin_mul_overflow(a, b, &x) && !__builtin_mul_overflow(c, d, &y) &&
             !__builtin_sub_overflow(x, y, &value);
    }
    else { value = a * b - c * d; return true; }
  };
  Calc a, b, c, x, y;
  if (!difference(p.y, q.w, p.w, q.y, a) || !difference(p.w, q.x, p.x, q.w, b)) return nullopt;
  Calc g = gcd(a, b);
  if (g == 0) return LatticeIntegerLine<Calc>{};
  a /= g; b /= g;
  if constexpr (Checked)
  {
    if (__builtin_mul_overflow(a, p.x, &x) || __builtin_mul_overflow(b, p.y, &y) ||
        __builtin_add_overflow(x, y, &c)) return nullopt;
  }
  else c = a * p.x + b * p.y;
  g = gcd(c, p.w);
  Calc scale = p.w / g;
  if constexpr (Checked)
  {
    if (__builtin_mul_overflow(a, scale, &x) || __builtin_mul_overflow(b, scale, &y)) return nullopt;
  }
  else x = a * scale, y = b * scale;
  return LatticeIntegerLine<Calc>{x, y, Calc(-c / g)};
}

template <class Calc, class T>
LatticeIntegerLine<Calc> lattice_line(const Point<T> &p, const Point<T> &q,
                                    const LatticeHomogeneousPoint<Calc> &hp,
                                    const LatticeHomogeneousPoint<Calc> &hq)
{
  using U = make_unsigned_ext_t<Calc>;
  constexpr int bits = (numeric_limits<Calc>::digits - 3) / 3;
  U maximum = unsigned_abs(hp.x) | unsigned_abs(hp.y) | U(hp.w) |
              unsigned_abs(hq.x) | unsigned_abs(hq.y) | U(hq.w);
  if ((maximum >> bits) == 0) return *lattice_homogeneous_line<false>(hp, hq);
  if (auto line = lattice_homogeneous_line<true>(hp, hq)) return *line;
  using F = Rational<Calc>;
  auto compare = [](const T &a, const T &b)
  {
    if constexpr (is_integral_ext<T>) return compare_fraction(a, 1, b, 1);
    else return compare_fraction(a.num, a.den, b.num, b.den);
  };
  int dx = compare(q.x, p.x), dy = compare(q.y, p.y);
  HalfPlane2D<Calc> row;
  if (dx == 0)
    row = integer_halfplane<Calc>(HalfPlane2D<F>{F(-dy), F(0), F(dy) * F(p.x), -1});
  else if (dy == 0)
    row = integer_halfplane<Calc>(HalfPlane2D<F>{F(0), F(dx), F(-dx) * F(p.y), -1});
  else
  {
    auto h = integer_halfplane<Calc>(left_halfplane<F>(Line<T>{p, q}));
    row = {Calc(-h.a), Calc(-h.b), Calc(-h.c), -1};
  }
  return {row.a, row.b, row.c};
}

template <class Calc>
int lattice_compare_x(const LatticeHomogeneousPoint<Calc> &p, const LatticeHomogeneousPoint<Calc> &q)
{
  if (p.w == q.w) return int(p.x > q.x) - int(p.x < q.x);
  return compare_fraction(p.x, p.w, q.x, q.w);
}

template <class Calc>
int lattice_compare_y(const LatticeHomogeneousPoint<Calc> &p, const LatticeHomogeneousPoint<Calc> &q)
{
  if (p.w == q.w) return int(p.y > q.y) - int(p.y < q.y);
  return compare_fraction(p.y, p.w, q.y, q.w);
}

template <class Calc> struct LatticeFloorStrip
{
  Calc a, b, m, l, r;
  bool lower;
  CPP_DUMP_DEFINE_DATA(a, b, m, l, r, lower);
};

template <class Calc> struct LatticeSlice
{
  Calc l, r;
  LatticeFloorStrip<Calc> lower, upper;
  CPP_DUMP_DEFINE_DATA(l, r, lower, upper);
};

template <class Calc> struct LatticePolygon
{
  vc<LatticeHomogeneousPoint<Calc>> points;
  vc<LatticeFloorStrip<Calc>> strips;
  LatticeIntegerLine<Calc> support;
  optional<pair<Calc, Calc>> progression;
  int dimension = -1, low = 0, high = 0, right_low = 0;
  Calc left = 0, right = 0, last_column = 0;
  optional<Point<Calc>> isolated_integer;
  bool vertical_integral = false;
  Calc vertical_x = 0, vertical_bottom = 0, vertical_top = -1, final_bottom = 0, final_top = -1;
  int boundary_orientation = 0;
  mutable optional<vc<LatticeSlice<Calc>>> cached_slices;
  CPP_DUMP_DEFINE_DATA(points, strips, support, progression, dimension, low, high,
                       right_low, left, right, last_column, isolated_integer, vertical_integral,
                       vertical_x, vertical_bottom, vertical_top, final_bottom, final_top,
                       boundary_orientation, cached_slices);

  template <class T> explicit LatticePolygon(const vc<Point<T>> &input) { initialize(input, {}, -2); }

  template <class T, class C> explicit LatticePolygon(const ConvexPolyhedron2D<T, C> &input)
  {
    assert(input.is_bounded());
    dimension = input.dimension();
    if (dimension < 0) return;
    vc<LatticeIntegerLine<Calc>> edges;
    for (const auto &h : input.polygon_halfplanes())
    {
      auto row = integer_halfplane<Calc>(h);
      edges.push_back({Calc(-row.a), Calc(-row.b), Calc(-row.c)});
    }
    auto vertices = input.vertex_intersections();
    size_t n = vertices.size();
    vc<Calc> ceil_x; ceil_x.reserve(n);
    Calc maximum_floor = 0;
    for (size_t i = 0; i < n; ++i)
    {
      auto p = vertices[i];
      Calc f = p.template floor_x<Calc>(), c = p.template ceil_x<Calc>();
      ceil_x.push_back(c);
      if (i == 0)
      {
        left = c; maximum_floor = f; last_column = c;
        vertical_x = f; vertical_integral = f == c;
        vertical_bottom = p.template ceil_y<Calc>(); vertical_top = p.template floor_y<Calc>();
      }
      else
      {
        left = min(left, c); last_column = max(last_column, c);
        if (dimension == 1)
        {
          vertical_bottom = min(vertical_bottom, p.template ceil_y<Calc>());
          vertical_top = max(vertical_top, p.template floor_y<Calc>());
        }
      }
      if (i == 0 || maximum_floor < f)
      {
        maximum_floor = f;
        final_bottom = p.template ceil_y<Calc>(); final_top = p.template floor_y<Calc>();
      }
      else if (f == maximum_floor && f == c)
      {
        final_bottom = min(final_bottom, p.template ceil_y<Calc>());
        final_top = max(final_top, p.template floor_y<Calc>());
      }
    }
    right = maximum_floor + 1;
    if (left >= right) { dimension = -1; return; }
    if (dimension == 0)
    { isolated_integer = vertices[0].template integer_point<Calc>(); return; }
    support = edges[1];
    if (dimension == 1) { set_progression(); return; }
    boundary_orientation = 1;
    strips.reserve(n);
    for (size_t i = 0; i < n; ++i)
    {
      size_t j = (i + 1) % n;
      auto h = edges[j];
      if (h.b == 0) continue;
      Calc l = ceil_x[h.b > 0 ? i : j], r = ceil_x[h.b > 0 ? j : i];
      if (l < r) strips.push_back({h.a, h.c, Calc(abs(h.b)), l, r, h.b > 0});
    }
  }

  void set_progression()
  {
    if (abs(support.b) == 1) progression = {0, 1};
    else if (support.b != 0)
    {
      auto [g, x, y] = extgcd<Calc>(support.a, support.b);
      if (support.c % g == 0)
      {
        Calc gap = abs(support.b / g);
        using U = make_unsigned_ext_t<Calc>;
        auto qr = mul_add_divmod<U>(U(safemod<Calc>(x, gap)), U(safemod<Calc>(-support.c / g, gap)), 0, U(gap));
        progression = {Calc(qr.second), gap};
      }
    }
  }

  template <class T>
  void initialize(const vc<Point<T>> &input, const vc<LatticeIntegerLine<Calc>> &edges,
                  int known_dimension)
  {
    points.reserve(input.size());
    vc<size_t> indices;
    for (size_t i = 0; i < input.size(); ++i)
    {
      auto q = lattice_point<Calc>(input[i]);
      if (points.empty() || q.x != points.back().x || q.y != points.back().y || q.w != points.back().w)
      {
        if (indices.empty() && i != points.size())
        {
          indices.reserve(input.size());
          for (size_t j = 0; j < points.size(); ++j) indices.push_back(j);
        }
        if (!indices.empty()) indices.push_back(i);
        points.eb(q);
      }
    }
    if (points.size() > 1 && points.front().x == points.back().x &&
        points.front().y == points.back().y && points.front().w == points.back().w)
    {
      points.pop_back();
      if (!indices.empty()) indices.pop_back();
    }
    if (points.empty()) return;
    dimension = 0;
    for (int i = 1; i < int(points.size()); ++i)
    {
      int a = lattice_compare_x(points[i], points[low]);
      if (a < 0 || (a == 0 && lattice_compare_y(points[i], points[low]) < 0)) low = i;
      int b = lattice_compare_x(points[i], points[high]);
      if (b > 0) high = right_low = i;
      else if (b == 0)
      {
        if (lattice_compare_y(points[i], points[high]) > 0) high = i;
        if (lattice_compare_y(points[i], points[right_low]) < 0) right_low = i;
      }
    }
    left = divceil<Calc>(points[low].x, points[low].w);
    right = divfloor<Calc>(points[high].x, points[high].w) + 1;
    last_column = divceil<Calc>(points[high].x, points[high].w);
    if (left >= right) { dimension = -1; return; }
    const auto &bottom = points[low], &top = points[high], &last_bottom = points[right_low];
    if (points.size() == 1)
    {
      if (bottom.x % bottom.w == 0 && bottom.y % bottom.w == 0)
        isolated_integer = Point<Calc>{Calc(bottom.x / bottom.w), Calc(bottom.y / bottom.w)};
      return;
    }
    dimension = 1;
    auto edge_at = [&](size_t i)
    {
      size_t j = (i + 1) % points.size();
      return edges.empty() ? lattice_line<Calc>(input[indices.empty() ? i : indices[i]],
                                               input[indices.empty() ? j : indices[j]], points[i], points[j]) : edges[j];
    };
    support = edge_at(0);
    int orientation = known_dimension == 2 ? 1 : 0;
    if (known_dimension == -2)
    {
      const auto &a = points[0], &b = points[1];
      Calc dx = b.x * a.w - a.x * b.w, dy = b.y * a.w - a.y * b.w;
      for (const auto &p : points)
      {
        Calc px = p.x * a.w - a.x * p.w, py = p.y * a.w - a.y * p.w;
        orientation = cross_sign(dx, dy, px, py);
        if (orientation != 0) break;
      }
    }
    if (orientation == 0)
    {
      if (support.b == 0)
      {
        vertical_integral = bottom.x % bottom.w == 0;
        if (vertical_integral) vertical_x = bottom.x / bottom.w;
        vertical_bottom = divceil<Calc>(bottom.y, bottom.w); vertical_top = divfloor<Calc>(top.y, top.w);
      }
      set_progression();
      return;
    }
    dimension = 2;
    if (last_column < right)
    {
      final_bottom = divceil<Calc>(last_bottom.y, last_bottom.w);
      final_top = divfloor<Calc>(top.y, top.w);
    }
    boundary_orientation = orientation;
    strips.reserve(points.size());
    for (int i = 0; i < int(points.size()); ++i)
    {
      const auto &p = points[i], &q = points[(i + 1) % points.size()];
      auto line = i == 0 ? support : edge_at(i);
      if (line.b == 0) continue;
      const auto &a = line.b > 0 ? p : q;
      const auto &b = line.b > 0 ? q : p;
      Calc l = divceil<Calc>(a.x, a.w), r = divceil<Calc>(b.x, b.w);
      if (l < r) strips.eb(LatticeFloorStrip<Calc>{Calc(orientation * line.a), Calc(orientation * line.c),
                                                  Calc(abs(line.b)), l, r, orientation * line.b > 0});
    }
  }

  template <class R = Calc> R count(Calc l, Calc r) const
  {
    l = max(l, left), r = min(r, right);
    if (dimension < 0 || l >= r) return R(0);
    if (dimension == 0) return R(isolated_integer.has_value());
    if (dimension == 1)
    {
      if (support.b == 0)
        return vertical_integral ? R(max<Calc>(0, vertical_top - vertical_bottom + 1)) : R(0);
      if (!progression) return R(0);
      auto [first, gap] = *progression;
      return R(divfloor<Calc>(r - 1 - first, gap) - divfloor<Calc>(l - 1 - first, gap));
    }
    using Acc = unsigned_arithmetic_t<R>;
    Acc ans = Acc(max<Calc>(0, min(r, last_column) - l));
    for (const auto &s : strips)
    {
      Calc a = max(l, s.l), b = min(r, s.r);
      if (a < b) ans += floor_sum<Acc>(a, b, s.m, s.a, s.b);
    }
    if (l <= last_column && last_column < r)
    {
      ans += Acc(final_top - final_bottom + 1);
    }
    if constexpr (is_integral_ext<R>) return wrapping_cast<R>(ans);
    else return R(ans);
  }

  const vc<LatticeSlice<Calc>> &slices() const
  {
    if (!cached_slices)
    {
      vc<LatticeFloorStrip<Calc>> lower, upper;
      for (const auto &s : strips) (s.lower ? lower : upper).push_back(s);
      auto ordered = [&](auto &v, bool increasing)
      {
        if (!increasing) reverse(v.begin(), v.end());
        if (!v.empty()) rotate(v.begin(), min_element(v.begin(), v.end(),
            [](const auto &a, const auto &b) { return a.l < b.l; }), v.end());
      };
      ordered(lower, boundary_orientation > 0);
      ordered(upper, boundary_orientation < 0);
      vc<LatticeSlice<Calc>> result;
      size_t i = 0, j = 0;
      while (i < lower.size() && j < upper.size())
      {
        Calc l = max(lower[i].l, upper[j].l), r = min(lower[i].r, upper[j].r);
        if (l < r) result.push_back({l, r, lower[i], upper[j]});
        bool a = lower[i].r <= upper[j].r, b = upper[j].r <= lower[i].r;
        if (a) ++i;
        if (b) ++j;
      }
      cached_slices.emplace(std::move(result));
    }
    return *cached_slices;
  }

  optional<Point<Calc>> slice_point(const LatticeSlice<Calc> &s, Calc x) const
  {
    Calc y = -floor_affine(s.lower.a, s.lower.b, x, s.lower.m);
    Calc high = floor_affine(s.upper.a, s.upper.b, x, s.upper.m);
    return y <= high ? optional<Point<Calc>>(Point<Calc>{x, y}) : nullopt;
  }

  Calc thin_count(const LatticeSlice<Calc> &s, Calc l, Calc r) const
  {
    using U = unsigned_arithmetic_t<Calc>;
    U answer = U(r - l) + floor_sum<U>(l, r, s.lower.m, s.lower.a, s.lower.b)
                         + floor_sum<U>(l, r, s.upper.m, s.upper.a, s.upper.b);
    return Calc(answer);
  }

  optional<Point<Calc>> final_column_point() const
  {
    if (last_column >= right) return nullopt;
    return final_bottom <= final_top ? optional<Point<Calc>>(Point<Calc>{last_column, final_bottom}) : nullopt;
  }

  bool has() const
  {
    if (dimension < 0) return false;
    if (dimension < 2) return count(left, right) != 0;
    if (final_column_point()) return true;
    for (const auto &s : slices())
      if (slice_point(s, s.l) || slice_point(s, s.r - 1) || thin_count(s, s.l, s.r) != 0) return true;
    return false;
  }

  optional<Point<Calc>> find() const
  {
    if (dimension < 0) return nullopt;
    if (dimension < 2 && count(left, right) == 0) return nullopt;
    if (dimension == 0) return isolated_integer;
    if (dimension == 1)
    {
      if (support.b == 0) return Point<Calc>{vertical_x, vertical_bottom};
      auto [first, gap] = *progression;
      Calc x = first + divceil<Calc>(left - first, gap) * gap;
      Calc y = support.b > 0 ? -floor_affine(support.a, support.c, x, support.b) :
                               floor_affine(support.a, support.c, x, Calc(-support.b));
      return Point<Calc>{x, y};
    }
    if (auto last = final_column_point()) return last;
    for (const auto &s : slices())
    {
      if (auto first = slice_point(s, s.l)) return first;
      if (auto last = slice_point(s, s.r - 1)) return last;
      if (thin_count(s, s.l, s.r) == 0) continue;
      Calc l = s.l - 1, r = s.r - 1;
      while (r - l > 1)
      {
        Calc m = l + (r - l) / 2;
        if (thin_count(s, s.l, m + 1) != 0) r = m;
        else l = m;
      }
      auto point = slice_point(s, r);
      assert(point);
      return point;
    }
    return nullopt;
  }
};

template <class Calc, class T> optional<Point<Calc>> integer_lattice_vertex(const vc<Point<T>> &p)
{
  if constexpr (is_integral_ext<T>)
    return p.empty() ? nullopt : optional<Point<Calc>>(Point<Calc>{Calc(p[0].x), Calc(p[0].y)});
  else
  {
    static_assert(is_rational_v<T>);
    for (const auto &v : p)
    {
      Calc xn = v.x.num, xd = v.x.den, yn = v.y.num, yd = v.y.den;
      assert(xd > 0 && yd > 0);
      if (xn % xd == 0 && yn % yd == 0)
        return Point<Calc>{Calc(xn / xd), Calc(yn / yd)};
    }
    return nullopt;
  }
}

template <class Calc, class T, class C>
optional<Point<Calc>> integer_lattice_vertex(const ConvexPolyhedron2D<T, C> &p)
{
  for (auto v : p.vertex_intersections())
    if (auto q = v.template integer_point<Calc>()) return q;
  return nullopt;
}
}

// 整数・有理数座標の凸多角形について、境界を含む格子点数を返す。
// 空・一点・線分、両向きの巡回順、辺上の中間点と隣接する同一点に対応する。
// T: 入力頂点の座標の型（整数型または Rational<I>）
// Result: 格子点数の型。整数型・剰余型を指定でき、省略時は Calc と同じ。
// Calc: 同次座標、辺の整数係数などを表す符号付き整数型。省略時は入力から選ぶ。
template <class Result = void, class Calc = void, class T>
geometry_detail::lattice_result_t<T, Result, Calc> count_lattice_points(const vc<Point<T>> &p)
{
  using C = geometry_detail::lattice_calc_t<T, Calc>;
  using R = geometry_detail::lattice_result_t<T, Result, Calc>;
  static_assert(is_integral_ext<C> && is_signed_ext<C>);
  if constexpr (is_integral_ext<T>)
  {
    using Acc = unsigned_arithmetic_t<R>;
    if (p.empty()) return R(0);
    Acc area = 0, boundary = 0, half = 1;
    C signed_area = 0;
    int parity = 0;
    bool interior = false;
    auto append = [&](C value)
    {
      if constexpr (is_integral_ext<R> && is_signed_ext<R>) return;
      else
      {
        half += Acc(value / 2);
        int next = int(value % 2);
        half += Acc(parity & next);
        parity ^= next;
      }
    };
    C origin_x = p[0].x, origin_y = p[0].y, ax = 0, ay = 0;
    int low = 0, high = 0;
    for (int i = 0; i < int(p.size()); ++i)
    {
      const auto &a = p[i], &b = p[(i + 1) % p.size()];
      C bx = C(b.x) - origin_x, by = C(b.y) - origin_y;
      C edge = gcd(bx - ax, by - ay);
      if constexpr (is_same_v<R, C>)
      {
        signed_area += ax * by - ay * bx;
        boundary += Acc(edge);
      }
      else if constexpr (is_integral_ext<R>)
      {
        C cross = abs(C(ax * by - ay * bx));
        interior |= cross != 0;
        if constexpr (is_signed_ext<R>) area += Acc(cross), boundary += Acc(edge);
        else append(cross), append(edge);
      }
      else
      {
        int direction = geometry_detail::cross_sign(ax, ay, bx, by);
        interior |= direction != 0;
        auto product = [](C a, C b) -> pair<R, int>
        {
          C qa = divfloor<C>(a, 2), qb = divfloor<C>(b, 2), ra = a - 2 * qa, rb = b - 2 * qb;
          return {R(qa) * R(b) + R(ra) * R(qb), int(ra) * int(rb)};
        };
        auto p = product(ax, by), q = product(ay, bx);
        int bit = p.second ^ q.second;
        R value = p.first - q.first - R(p.second < q.second);
        if (direction < 0) value = -value - R(bit);
        half += value + R(parity & bit);
        parity ^= bit;
        append(edge);
      }
      ax = bx, ay = by;
      if (a < p[low]) low = i;
      if (p[high] < a) high = i;
    }
    if constexpr (is_same_v<R, C>)
    {
      if (signed_area != 0) return wrapping_cast<R>((unsigned_abs(signed_area) + boundary) / 2 + 1);
    }
    else if (interior)
    {
      if constexpr (is_integral_ext<R> && is_signed_ext<R>) return wrapping_cast<R>((area + boundary) / 2 + 1);
      else return R(half);
    }
    return R(gcd(C(p[high].x) - C(p[low].x), C(p[high].y) - C(p[low].y)) + 1);
  }
  else
  {
    geometry_detail::LatticePolygon<C> polygon(p);
    return polygon.template count<R>(polygon.left, polygon.right);
  }
}

// 凸多角形が境界を含めて格子点を持つか返す。利用条件は count_lattice_points と同じ。
// T: 入力頂点の座標の型（整数型または Rational<I>）
// Calc: 判定に使う格子点数、同次座標、辺の整数係数などの符号付き整数型
// Calc = void の型選択は count_lattice_points と同じ。
template <class Calc = void, class T> bool has_lattice_point(const vc<Point<T>> &p)
{
  using C = geometry_detail::lattice_calc_t<T, Calc>;
  static_assert(is_integral_ext<C> && is_signed_ext<C>);
  if constexpr (is_integral_ext<T>) return !p.empty();
  else return geometry_detail::integer_lattice_vertex<C>(p).has_value() || geometry_detail::LatticePolygon<C>(p).has();
}

// 整数・有理数座標の凸多角形から格子点を1つ返す。なければ nullopt。
// 入力の利用条件は count_lattice_points と同じ。
// T: 入力頂点の座標の型（整数型または Rational<I>）
// Result: 返す整数点の座標型。省略時は Calc と同じ。
// Calc: 格子点数・同次座標などを表す符号付き整数型。省略時は入力から選ぶ。
template <class Result = void, class Calc = void, class T>
optional<Point<geometry_detail::lattice_result_t<T, Result, Calc>>> find_lattice_point(const vc<Point<T>> &p)
{
  using C = geometry_detail::lattice_calc_t<T, Calc>;
  using R = geometry_detail::lattice_result_t<T, Result, Calc>;
  static_assert(is_integral_ext<C> && is_signed_ext<C>);
  auto vertex = geometry_detail::integer_lattice_vertex<C>(p);
  if (!vertex && !p.empty()) vertex = geometry_detail::LatticePolygon<C>(p).find();
  if (!vertex) return nullopt;
  return Point<R>{R(vertex->x), R(vertex->y)};
}

// T, C: 凸多面集合の入力・計算型。Calc: 整数方向などの型。省略時は C の整数係数型。
// Result: 個数の型。整数型・剰余型を指定でき、省略時は larger_int_t<Calc>。
// 非有界で格子点が存在すれば nullopt（無限）、存在しなければ値ありの 0。
template <class Result = void, class Calc = void, class T, class C>
optional<geometry_detail::polyhedron_lattice_count_t<C, Result, Calc>>
count_lattice_points(const ConvexPolyhedron2D<T, C> &p)
{
  using I = geometry_detail::polyhedron_lattice_calc_t<C, Calc>;
  using R = geometry_detail::polyhedron_lattice_count_t<C, Result, Calc>;
  static_assert(is_integral_ext<I> && is_signed_ext<I>);
  if (p.empty()) return R(0);
  if (p.is_bounded())
  {
    geometry_detail::LatticePolygon<I> polygon(p);
    return polygon.template count<R>(polygon.left, polygon.right);
  }
  return p.template has_lattice_point_unbounded<I>() ? nullopt : optional<R>(R(0));
}

// T, C: 凸多面集合の入力・計算型。Calc: 格子点の判定に使う符号付き整数型。
// Calc 省略時は C の整数係数型。
template <class Calc = void, class T, class C>
bool has_lattice_point(const ConvexPolyhedron2D<T, C> &p)
{
  using I = geometry_detail::polyhedron_lattice_calc_t<C, Calc>;
  static_assert(is_integral_ext<I> && is_signed_ext<I>);
  if (p.empty()) return false;
  if (p.is_bounded()) return geometry_detail::integer_lattice_vertex<I>(p).has_value() ||
                              geometry_detail::LatticePolygon<I>(p).has();
  return p.template has_lattice_point_unbounded<I>();
}

// T, C: 凸多面集合の入力・計算型。Calc: 復元の計算型。省略時は C の整数係数型。
// Result: 返す整数座標の型。省略時は Calc と同じ。存在しなければ nullopt。
template <class Result = void, class Calc = void, class T, class C>
optional<Point<geometry_detail::polyhedron_lattice_result_t<C, Result, Calc>>>
find_lattice_point(const ConvexPolyhedron2D<T, C> &p)
{
  using I = geometry_detail::polyhedron_lattice_calc_t<C, Calc>;
  using R = geometry_detail::polyhedron_lattice_result_t<C, Result, Calc>;
  static_assert(is_integral_ext<I> && is_signed_ext<I>);
  if (p.empty()) return nullopt;
  if (p.is_bounded())
  {
    auto point = geometry_detail::integer_lattice_vertex<I>(p);
    if (!point) point = geometry_detail::LatticePolygon<I>(p).find();
    if (!point) return nullopt;
    return Point<R>{R(point->x), R(point->y)};
  }
  auto projection = geometry_detail::unbounded_lattice_projection<I>(p.halfplanes(), p.recession_directions().front());
  if (!projection) return nullopt;
  auto [r, n, low, high] = *projection;
  I m = 0;
  if (low && m < *low) m = *low;
  if (high && *high < m) m = *high;
  auto [g, x, y] = extgcd<I>(n.x, n.y);
  assert(g == 1);
  if (n.y != 0)
  {
    x = safemod<I>(x * m, abs(n.y));
    y = (m - n.x * x) / n.y;
  }
  else x = m / n.x, y = 0;
  I shift = 0;
  for (const auto &row : p.halfplanes())
  {
    auto [a, b, c, id] = geometry_detail::integer_halfplane<I>(row);
    I slope = a * r.x + b * r.y, offset = a * x + b * y + c;
    if (slope < 0) shift = max(shift, divceil<I>(offset, -slope));
    else assert(slope == 0 && offset <= 0);
  }
  return Point<R>{R(x + shift * r.x), R(y + shift * r.y)};
}
