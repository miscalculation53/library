#pragma once

#include "internal_convex_polygon.hpp"
#include "line_intersection_point.hpp"
#include <ranges>

/**
 * @brief 平面内の凸多面集合
 * @docs docs/geometry/convex_polyhedron_2d.md
 */

// T: 入力する半平面の係数・点列の座標の型。
// Calc: 保存する境界係数、法線の行列式、所属判定に使う値の型。
// 半平面の整数法線の絶対値上限を D>=1、定数項の上限を E>=1 とする。
// 構築・切断・分類には max(2D^2,E) が収まれば十分。
// 座標・目的値の出力には、取得関数で指定する型に結果が収まること。
template <class T = ld, class Calc = geometry_detail::convex_calculation_t<T>>
class ConvexPolyhedron2D
{
  static_assert(!is_integral_ext<geometry_detail::integer_coefficient_t<Calc>> ||
                is_signed_ext<geometry_detail::integer_coefficient_t<Calc>>);
public:
  using coefficient_type = Calc;
  using value_type = conditional_t<is_integral_ext<Calc>, Rational<Calc>, Calc>;
  using P = Point<value_type>;
  using Direction = Point<Calc>;
  using HalfPlane = HalfPlane2D<Calc>;
  using IntersectionPoint = LineIntersectionPoint2D<Calc, Calc>;
  using Solution = pair<value_type, P>;

private:
  template <class I> using SmallInteger = conditional_t<(sizeof(I) > sizeof(ll)), ll,
      conditional_t<(sizeof(I) > sizeof(int)), int, I>>;
  struct Scalar
  {
    Calc constant = 0, linear = 0;
    CPP_DUMP_DEFINE_DATA(constant, linear);
  };
  template <class C> struct BoundaryData
  {
    C a = 0, b = 0, c = 0;
    int id = -1;
    signed char linear = 0;
    bool auxiliary = false, small = false;
    BoundaryData() = default;
    BoundaryData(C a, C b, C c, signed char linear, int id, bool auxiliary)
        : a(a), b(b), c(c), id(id), linear(linear), auxiliary(auxiliary)
    {
      if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
      {
        using I = geometry_detail::integer_coefficient_t<Calc>;
        using U = make_unsigned_ext_t<I>;
        constexpr int bits = (numeric_limits<I>::digits - 3) / 3;
        U maximum = U(unsigned_abs(integer(a))) | U(unsigned_abs(integer(b))) | U(unsigned_abs(integer(c)));
        small = (maximum >> bits) == 0;
      }
    }
    CPP_DUMP_DEFINE_DATA(a, b, c, linear, id, auxiliary, small);
  };
  using Boundary = BoundaryData<Calc>;
  template <class C> struct IntersectionData
  {
    BoundaryData<C> first, second;
    CPP_DUMP_DEFINE_DATA(first, second);
  };
  struct Intersection
  {
    int first, second;
    CPP_DUMP_DEFINE_DATA(first, second);
  };
  struct Vertex
  {
    Intersection point;
    int incoming;
    bool cached = false, fast = false, finite = false;
    Calc x = 0, y = 0, w = 1;
    CPP_DUMP_DEFINE_DATA(point, incoming, cached, fast, finite, x, y, w);
  };
  struct Cache
  {
    int dimension;
    bool bounded;
    vector<int> finite;
    vector<Direction> directions;
    optional<vector<HalfPlane>> boundaries = nullopt;
    optional<vector<P>> coordinates = nullopt;
    CPP_DUMP_DEFINE_DATA(dimension, bounded, finite, directions, boundaries, coordinates);
  };
  struct ObjectiveForm
  {
    Calc a, b;
    value_type scale;
    CPP_DUMP_DEFINE_DATA(a, b, scale);
  };

  vector<HalfPlane> hs;
  vector<Boundary> lines;
  vector<Vertex> vertices;
  ld epsilon;
  mutable optional<Cache> cache;

  ConvexPolyhedron2D(in_place_t, ld eps) : epsilon(eps) {}

  int sign(const Calc &x) const { return geometry_detail::sign(x, epsilon); }
  int sign(const Scalar &x) const
  { int s = sign(x.linear); return s != 0 ? s : sign(x.constant); }

  template <class C> static auto integer(const C &x)
  {
    if constexpr (is_rational_v<C>) { assert(x.den == 1); return x.num; }
    else return x;
  }
  static Boundary boundary(const HalfPlane &h)
  {
    if constexpr (is_rational_v<Calc>)
    {
      using I = typename Calc::value_type;
      auto row = geometry_detail::integer_halfplane<I>(h);
      return {Calc(row.a), Calc(row.b), Calc(row.c), 0, h.id, false};
    }
    else return {h.a, h.b, h.c, 0, h.id, false};
  }
  static HalfPlane halfplane(const Boundary &h) { return {h.a, h.b, h.c, h.id}; }
  template <class C> static Boundary widened(const BoundaryData<C> &h)
  {
    Boundary r;
    r.a = Calc(h.a); r.b = Calc(h.b); r.c = Calc(h.c);
    r.id = h.id; r.linear = h.linear; r.auxiliary = h.auxiliary; r.small = h.small;
    return r;
  }
  static Boundary reversed(Boundary h)
  { h.a = -h.a; h.b = -h.b; h.c = -h.c; h.linear = -h.linear; return h; }

  template <class C> static Calc det(const BoundaryData<C> &p, const BoundaryData<C> &q)
  {
    if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
    {
      using I = geometry_detail::integer_coefficient_t<Calc>;
      if constexpr (is_integral_ext<C> && sizeof(C) < sizeof(I))
        return Calc(I(p.a) * I(q.b) - I(p.b) * I(q.a));
      if (p.small && q.small)
      {
        using S = SmallInteger<I>;
        return Calc(I(S(integer(p.a))) * S(integer(q.b)) - I(S(integer(p.b))) * S(integer(q.a)));
      }
      return Calc(geometry_detail::cross_value(I(integer(p.a)), I(integer(p.b)), I(integer(q.a)), I(integer(q.b))));
    }
    else return Calc(p.a) * Calc(q.b) - Calc(p.b) * Calc(q.a);
  }
  template <class C> bool parallel(const BoundaryData<C> &p, const BoundaryData<C> &q) const
  { return sign(det(p, q)) == 0; }
  template <class C> bool same_direction(const BoundaryData<C> &p, const BoundaryData<C> &q) const
  {
    if (!parallel(p, q)) return false;
    if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
      return q.a != 0 ? (p.a > 0) == (q.a > 0) : (p.b > 0) == (q.b > 0);
    else return sign(Calc(Calc(p.a) * Calc(q.a) + Calc(p.b) * Calc(q.b))) > 0;
  }
  template <class C> static int half(const BoundaryData<C> &h)
  { return h.a > 0 || (h.a == 0 && h.b <= 0) ? 0 : 1; }
  template <class C> static bool angle_less(const BoundaryData<C> &p, const BoundaryData<C> &q)
  {
    int a = half(p), b = half(q);
    return a != b ? a < b : det(p, q) > 0;
  }
  template <class C> bool stricter(const BoundaryData<C> &p, const BoundaryData<C> &q) const
  {
    if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
    {
      auto a = integer(q.a != 0 ? p.a : p.b), b = integer(q.a != 0 ? q.a : q.b);
      int s = compare_fraction(p.linear, a, q.linear, b);
      if (s == 0) s = compare_fraction(integer(p.c), a, integer(q.c), b);
      return b > 0 ? s > 0 : s < 0;
    }
    Scalar z;
    Calc divisor;
    if (q.a != 0)
    {
      z.constant = Calc(p.c) * Calc(q.a) - Calc(p.a) * Calc(q.c);
      if (p.auxiliary || q.auxiliary)
        z.linear = Calc(p.linear) * Calc(q.a) - Calc(p.a) * Calc(q.linear);
      divisor = q.a;
    }
    else
    {
      z.constant = Calc(p.c) * Calc(q.b) - Calc(p.b) * Calc(q.c);
      if (p.auxiliary || q.auxiliary)
        z.linear = Calc(p.linear) * Calc(q.b) - Calc(p.b) * Calc(q.linear);
      divisor = q.b;
    }
    int s = sign(z);
    return divisor < 0 ? s < 0 : s > 0;
  }

  template <class C> static bool identical(const BoundaryData<C> &p, const BoundaryData<C> &q)
  { return p.a == q.a && p.b == q.b && p.c == q.c && p.linear == q.linear; }

  template <class C>
  int side_sign(const BoundaryData<C> &h, const BoundaryData<C> &p,
                const BoundaryData<C> &q) const
  {
    if (identical(h, p) || identical(h, q)) return 0;
    if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
      if (h.small && p.small && q.small)
      {
        using I = geometry_detail::integer_coefficient_t<Calc>;
        using S = SmallInteger<I>;
        S a = integer(p.a), b = integer(p.b), c = integer(p.c);
        S d = integer(q.a), e = integer(q.b), f = integer(q.c);
        S ha = integer(h.a), hb = integer(h.b), hc = integer(h.c);
        I w = I(a) * e - I(b) * d;
        I x = I(b) * f - I(c) * e, y = I(c) * d - I(a) * f;
        I value = I(ha) * x + I(hb) * y + I(hc) * w;
        if (p.linear != 0 || q.linear != 0 || h.linear != 0)
        {
          I dx = I(b) * q.linear - I(e) * p.linear, dy = I(p.linear) * d - I(q.linear) * a;
          I leading = I(ha) * dx + I(hb) * dy + I(h.linear) * w;
          if (leading != 0) return (w > 0 ? 1 : -1) * (leading > 0 ? 1 : -1);
        }
        return (w > 0 ? 1 : -1) * (int(value > 0) - int(value < 0));
      }
    if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
    {
      using I = geometry_detail::integer_coefficient_t<Calc>;
      HalfPlane2D<I> a{I(integer(p.a)), I(integer(p.b)), I(p.linear), -1};
      HalfPlane2D<I> b{I(integer(q.a)), I(integer(q.b)), I(q.linear), -1};
      HalfPlane2D<I> c{I(integer(h.a)), I(integer(h.b)), I(h.linear), -1};
      I w = geometry_detail::cross_value(a.a, a.b, b.a, b.b);
      int leading = 0;
      if (p.linear != 0 || q.linear != 0 || h.linear != 0)
        leading = geometry_detail::determinant3_sign(a, b, c);
      if (leading != 0) return (w > 0 ? 1 : -1) * leading;
      a.c = integer(p.c), b.c = integer(q.c), c.c = integer(h.c);
      return (w > 0 ? 1 : -1) * geometry_detail::determinant3_sign(a, b, c);
    }
    else
    {
      Calc w = det(p, q);
      Calc x = Calc(p.b) * Calc(q.c) - Calc(q.b) * Calc(p.c);
      Calc y = Calc(p.c) * Calc(q.a) - Calc(q.c) * Calc(p.a);
      Scalar value{Calc(Calc(h.a) * x + Calc(h.b) * y + Calc(h.c) * w), 0};
      if (p.linear != 0 || q.linear != 0 || h.linear != 0)
      {
        Calc dx = Calc(p.b) * Calc(q.linear) - Calc(q.b) * Calc(p.linear);
        Calc dy = Calc(p.linear) * Calc(q.a) - Calc(q.linear) * Calc(p.a);
        value.linear = Calc(h.a) * dx + Calc(h.b) * dy + Calc(h.linear) * w;
      }
      return (w > 0 ? 1 : -1) * sign(value);
    }
  }
  template <class C> int side_sign(const BoundaryData<C> &h, const IntersectionData<C> &p) const
  { return side_sign(h, p.first, p.second); }
  int side_sign(const Boundary &h, const Vertex &v) const
  {
    if (!v.cached || !v.finite || h.linear != 0)
      return side_sign(h, lines[v.point.first], lines[v.point.second]);
    if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
    {
      using I = geometry_detail::integer_coefficient_t<Calc>;
      if (v.fast && h.small)
      {
        using S = SmallInteger<I>;
        I value = I(S(integer(h.a))) * integer(v.x) + I(S(integer(h.b))) * integer(v.y) + I(S(integer(h.c))) * integer(v.w);
        return int(value > 0) - int(value < 0);
      }
      return geometry_detail::linear_sign(HalfPlane2D<I>{integer(h.a), integer(h.b), integer(h.c), -1},
          geometry_detail::LatticeHomogeneousPoint<I>{integer(v.x), integer(v.y), integer(v.w)});
    }
    else return sign(Calc(h.a * v.x + h.b * v.y + h.c * v.w));
  }
  int side_sign(int h, const Vertex &v) const
  { return h == v.point.first || h == v.point.second ? 0 : side_sign(lines[h], v); }

  Vertex make_vertex(Intersection p, int incoming) const
  {
    Vertex v{p, incoming};
    const auto &a = lines[p.first], &b = lines[p.second];
    v.finite = a.linear == 0 && b.linear == 0;
    if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
    {
      using I = geometry_detail::integer_coefficient_t<Calc>;
      I x, y, w = integer(det(a, b));
      v.fast = a.small && b.small;
      auto difference = [&](I a, I b, I c, I d, I &out)
      {
        if (v.fast)
        {
          using S = SmallInteger<I>;
          out = I(S(a)) * S(b) - I(S(c)) * S(d);
          return true;
        }
        I p, q;
        return !__builtin_mul_overflow(a, b, &p) && !__builtin_mul_overflow(c, d, &q) &&
               !__builtin_sub_overflow(p, q, &out);
      };
      if (!difference(integer(a.b), integer(b.c), integer(b.b), integer(a.c), x) ||
          !difference(integer(a.c), integer(b.a), integer(b.c), integer(a.a), y)) return v;
      if (w < 0)
      {
        I nx, ny;
        if (__builtin_sub_overflow(I(0), x, &nx) || __builtin_sub_overflow(I(0), y, &ny)) return v;
        x = nx; y = ny; w = -w;
      }
      using U = make_unsigned_ext_t<I>;
      I g = w == 1 ? 1 : I(gcd(U(w), unsigned_abs(x)));
      if (g > 1) g = I(gcd(U(g), unsigned_abs(y)));
      if (g > 1) x /= g, y /= g, w /= g;
      v.x = Calc(x); v.y = Calc(y); v.w = Calc(w);
    }
    else
    {
      v.x = a.b * b.c - b.b * a.c; v.y = a.c * b.a - b.c * a.a; v.w = det(a, b);
      if (v.w < 0) v.x = -v.x, v.y = -v.y, v.w = -v.w;
    }
    v.cached = true;
    return v;
  }

  __attribute__((noinline)) bool same_point_from_lines(const Vertex &p, const Vertex &q) const
  {
    if (p.point.first == q.point.first || p.point.first == q.point.second) return side_sign(p.point.second, q) == 0;
    if (p.point.second == q.point.first || p.point.second == q.point.second) return side_sign(p.point.first, q) == 0;
    return side_sign(p.point.first, q) == 0 && side_sign(p.point.second, q) == 0;
  }

  bool same_point(const Vertex &p, const Vertex &q) const
  {
    if (p.cached && q.cached && p.finite && q.finite)
    {
      if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
        return p.x == q.x && p.y == q.y && p.w == q.w;
      else
        return sign(Calc(p.x * q.w - q.x * p.w)) == 0 && sign(Calc(p.y * q.w - q.y * p.w)) == 0;
    }
    return same_point_from_lines(p, q);
  }

  template <class C> bool same_point(const IntersectionData<C> &p, const IntersectionData<C> &q) const
  { return side_sign(p.first, q) == 0 && side_sign(p.second, q) == 0; }

  template <class U> Vertex initial_vertex(Intersection p, int incoming, const Point<U> &q) const
  {
    if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>) return make_vertex(p, incoming);
    else
    {
      Vertex v{p, incoming};
      v.cached = v.finite = true;
      v.x = geometry_detail::cast<Calc>(q.x); v.y = geometry_detail::cast<Calc>(q.y);
      return v;
    }
  }

  IntersectionPoint point(Intersection p) const
  { return {halfplane(lines[p.first]), halfplane(lines[p.second])}; }
  template <class R> Point<R> explicit_point(const Vertex &v) const
  {
    if (v.cached && v.finite)
    {
      auto converted = [&](const Calc &x) -> R
      {
        if constexpr ((is_integral_ext<Calc> || is_rational_v<Calc>) && is_rational_v<R>)
        {
          using I = geometry_detail::integer_coefficient_t<Calc>;
          using Out = typename R::value_type;
          I a = integer(x), b = integer(v.w);
          if (b == 1) return R(Out(a));
          I g = I(gcd(unsigned_abs(a), make_unsigned_ext_t<I>(b)));
          return R(Out(a / g), Out(b / g));
        }
        else if constexpr ((is_integral_ext<Calc> || is_rational_v<Calc>) && is_integral_ext<R>)
        {
          auto a = integer(x), b = integer(v.w);
          assert(a % b == 0);
          return R(a / b);
        }
        else if constexpr (!is_integral_ext<R> && !is_rational_v<R>)
        {
          using Work = common_type_t<R, geometry_detail::integer_coefficient_t<Calc>, long double>;
          return R(geometry_detail::cast<Work>(x) / geometry_detail::cast<Work>(v.w));
        }
        else
        {
          static_assert(is_integral_ext<Calc> || is_rational_v<Calc>);
          return R{};
        }
      };
      return {converted(v.x), converted(v.y)};
    }
    return point(v.point).template point<R>();
  }
  Direction leading(Intersection p) const
  {
    const auto &a = lines[p.first], &b = lines[p.second];
    Calc x = Calc(a.b * Calc(b.linear) - b.b * Calc(a.linear));
    Calc y = Calc(Calc(a.linear) * b.a - Calc(b.linear) * a.a);
    if (sign(det(a, b)) < 0) x = -x, y = -y;
    return {x, y};
  }
  static ObjectiveForm objective_form(Calc p, Calc q)
  {
    if constexpr (is_integral_ext<Calc>)
    {
      Calc g = gcd(p, q);
      return g == 0 ? ObjectiveForm{0, 0, value_type(1)} :
                      ObjectiveForm{Calc(p / g), Calc(q / g), value_type(g)};
    }
    else if constexpr (is_rational_v<Calc>)
    {
      using I = typename Calc::value_type;
      I d = p.den / gcd(p.den, q.den) * q.den;
      I a = p.num * (d / p.den), b = q.num * (d / q.den), g = gcd(a, b);
      if (g == 0) return {0, 0, value_type(1)};
      I scale = gcd(g, d);
      return {Calc(a / g), Calc(b / g), value_type(g / scale, d / scale)};
    }
    else return {p, q, value_type(1)};
  }
  template <class R> static R rescale(const R &value, const R &scale)
  {
    if constexpr (is_rational_v<R>)
    {
      using I = typename R::value_type;
      auto a = gcd(value.num, scale.den), b = gcd(scale.num, value.den);
      return {I(value.num / a * (scale.num / b)), I(value.den / b * (scale.den / a))};
    }
    else return value * scale;
  }
  int objective_direction(const Boundary &h, Calc p, Calc q) const
  {
    if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
      return geometry_detail::cross_sign(integer(h.a), integer(h.b), integer(p), integer(q));
    else return sign(Calc(h.a * q - h.b * p));
  }
  bool unbounded_objective(Calc p, Calc q) const
  {
    for (const auto &d : recession_directions())
    {
      if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
      {
        using I = geometry_detail::integer_coefficient_t<Calc>;
        if (geometry_detail::linear_sign(HalfPlane2D<I>{integer(p), integer(q), 0, -1},
            geometry_detail::LatticeHomogeneousPoint<I>{integer(d.x), integer(d.y), 1}) < 0) return true;
      }
      else if (sign(Calc(p * d.x + q * d.y)) < 0) return true;
    }
    return false;
  }
  IntersectionPoint feasible_intersection() const
  {
    const auto &c = computed();
    if (!c.finite.empty()) return point(vertices[c.finite.front()].point);
    for (const auto &v : vertices) if (!lines[v.incoming].auxiliary) return point(v.point);
    return {HalfPlane{1, 0, 0, -1}, HalfPlane{0, 1, 0, -1}};
  }
  optional<IntersectionPoint> minimizing_intersection(Calc p, Calc q) const
  {
    if (empty() || unbounded_objective(p, q)) return nullopt;
    if ((p == 0 && q == 0) || vertices.size() == 1) return feasible_intersection();
    optional<IntersectionPoint> answer;
    int incoming = objective_direction(lines[vertices.back().incoming], p, q);
    for (size_t i = 0; i < vertices.size(); ++i)
    {
      int outgoing = objective_direction(lines[vertices[i].incoming], p, q);
      size_t previous = (i + vertices.size() - 1) % vertices.size();
      if (incoming <= 0 && outgoing >= 0)
      {
        if (vertices[previous].finite) return point(vertices[previous].point);
        if (!answer) answer = point(vertices[previous].point);
      }
      incoming = outgoing;
    }
    assert(answer);
    return answer;
  }

  void append(vector<Vertex> &out, const Vertex &v) const
  { if (out.empty() || !same_point(out.back(), v)) out.push_back(v); }
  void append(vector<Vertex> &out, Intersection p, int h) const
  { append(out, make_vertex(p, h)); }
  void close(vector<Vertex> &out) const
  {
    if (out.size() > 1 && same_point(out.front(), out.back()))
    { out.front().incoming = out.back().incoming; out.pop_back(); }
  }
  template <class C> Intersection saved(const IntersectionData<C> &p)
  {
    int i = int(lines.size());
    lines.push_back(widened(p.first)); lines.push_back(widened(p.second));
    return {i, i + 1};
  }
  template <class C>
  void on_line(const vector<BoundaryData<C>> &ordered, const BoundaryData<C> &support,
               IntersectionData<C> p, IntersectionData<C> q, bool segment)
  {
    for (const auto &h : ordered)
    {
      int a = side_sign(h, p), b = segment ? side_sign(h, q) : a;
      if (a > 0 && b > 0) { vertices.clear(); return; }
      if (a > 0)
      {
        if (b == 0) p = q, segment = false;
        else p = {support, h};
      }
      else if (b > 0)
      {
        if (a == 0) q = p, segment = false;
        else q = {support, h};
      }
    }
    vertices.clear(); lines.clear();
    lines.push_back(reversed(widened(support)));
    lines.push_back(widened(support));
    vertices.push_back(make_vertex(saved(p), 0));
    if (segment && !same_point(p, q)) vertices.push_back(make_vertex(saved(q), 1));
  }

  template <class C> void build()
  {
    using B = BoundaryData<C>;
    vector<B> input;
    input.reserve(hs.size() + 4);
    for (const auto &h : hs)
    {
      if (h.a == 0 && h.b == 0)
      { if (sign(h.c) > 0) { vertices.clear(); return; } else continue; }
      if constexpr (is_same_v<C, Calc>) input.push_back(boundary(h));
      else input.push_back({C(h.a), C(h.b), C(h.c), 0, h.id, false});
    }
    input.push_back({1, 0, 0, -1, -1, true});
    input.push_back({-1, 0, 0, -1, -1, true});
    input.push_back({0, 1, 0, -1, -1, true});
    input.push_back({0, -1, 0, -1, -1, true});
    sort(input.begin(), input.end(), angle_less<C>);
    vector<B> ordered;
    ordered.reserve(input.size());
    for (const auto &h : input)
    {
      if (!ordered.empty() && same_direction(ordered.back(), h))
      { if (stricter(h, ordered.back())) ordered.back() = h; }
      else ordered.push_back(h);
    }
    if (ordered.size() > 1 && same_direction(ordered.front(), ordered.back()))
    {
      if (stricter(ordered.back(), ordered.front())) ordered.front() = ordered.back();
      ordered.pop_back();
    }
    deque<B> queue;
    for (const auto &h : ordered)
    {
      while (queue.size() >= 2)
      {
        const auto &a = queue[queue.size() - 2], &b = queue.back();
        if (parallel(a, b)) { vertices.clear(); return; }
        if (side_sign(h, a, b) <= 0) break;
        queue.pop_back();
      }
      while (queue.size() >= 2)
      {
        if (parallel(queue[0], queue[1])) { vertices.clear(); return; }
        if (side_sign(h, queue[0], queue[1]) <= 0) break;
        queue.pop_front();
      }
      if (!queue.empty() && parallel(queue.back(), h)) { vertices.clear(); return; }
      queue.push_back(h);
    }
    while (queue.size() >= 3)
    {
      const auto &a = queue[queue.size() - 2], &b = queue.back();
      if (parallel(a, b)) { vertices.clear(); return; }
      if (side_sign(queue.front(), a, b) <= 0) break;
      queue.pop_back();
    }
    while (queue.size() >= 3)
    {
      if (parallel(queue[0], queue[1])) { vertices.clear(); return; }
      if (side_sign(queue.back(), queue[0], queue[1]) <= 0) break;
      queue.pop_front();
    }
    if (queue.size() < 3 || parallel(queue.front(), queue.back())) { vertices.clear(); return; }
    optional<size_t> edge;
    bool interior = false;
    for (size_t i = 0; i < queue.size(); ++i)
    {
      if (parallel(queue[i], queue[(i + 1) % queue.size()])) { vertices.clear(); return; }
      int s = side_sign(queue[(i + queue.size() - 1) % queue.size()], queue[i], queue[(i + 1) % queue.size()]);
      if (s > 0) { vertices.clear(); return; }
      if (s == 0) continue;
      if (edge && !parallel(queue[*edge], queue[i])) interior = true;
      if (!edge) edge = i;
    }
    if (!interior)
    {
      size_t i = edge.value_or(0), n = queue.size();
      on_line(ordered, queue[i], IntersectionData<C>{queue[(i + n - 1) % n], queue[i]},
              IntersectionData<C>{queue[i], queue[(i + 1) % n]}, edge.has_value());
      return;
    }
    lines.clear(); vertices.clear();
    lines.reserve(queue.size()); vertices.reserve(queue.size());
    for (const auto &h : queue) lines.push_back(widened(h));
    for (int i = 0; i < int(lines.size()); ++i)
      append(vertices, {i, (i + 1) % int(lines.size())}, i);
    close(vertices);
  }

  Cache &computed() const
  {
    if (!cache)
    {
      Cache result{vertices.empty() ? -1 : int(vertices.size() == 1 ? 0 : 1), true, {}, {}};
      if (vertices.size() >= 3)
        for (const auto &v : vertices)
          if (side_sign(vertices.front().incoming, v) != 0) { result.dimension = 2; break; }
      for (int i = 0; i < int(vertices.size()); ++i)
      {
        const auto &v = vertices[i];
        if (v.finite)
        {
          if (result.finite.empty()) result.finite.reserve(vertices.size());
          result.finite.push_back(i);
        }
        else
        {
          result.bounded = false;
          Direction d = leading(v.point);
          if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
          {
            auto g = gcd(integer(d.x), integer(d.y));
            d.x = Calc(integer(d.x) / g); d.y = Calc(integer(d.y) / g);
          }
          bool duplicate = false;
          for (const auto &e : result.directions)
          {
            if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
              duplicate |= geometry_detail::cross_sign(integer(d.x), integer(d.y), integer(e.x), integer(e.y)) == 0 &&
                           (e.x != 0 ? (d.x > 0) == (e.x > 0) : (d.y > 0) == (e.y > 0));
            else
              duplicate |= sign(Calc(d.x * e.y - d.y * e.x)) == 0 && sign(Calc(d.x * e.x + d.y * e.y)) > 0;
          }
          if (!duplicate) result.directions.push_back(d);
        }
      }
      cache.emplace(std::move(result));
    }
    return *cache;
  }

public:
  CPP_DUMP_DEFINE_DATA(hs, lines, vertices, epsilon, cache);

  // 全平面を作る。整数・有理数では eps によらず厳密に判定する。
  explicit ConvexPolyhedron2D(ld eps = EPS) : epsilon(eps) { clear(); }

  // 凸多角形の頂点列から作る。空・一点・線分、両向き、辺上の中間点に対応する。
  template <class U> explicit ConvexPolyhedron2D(const vector<Point<U>> &p, ld eps = EPS) : epsilon(eps)
  {
    auto q = geometry_detail::normalize_convex_polygon<U, Calc>(p, eps);
    if (q.empty()) { hs.push_back({0, 0, 1, -1}); return; }
    if (q.size() == 1)
    {
      Calc x(q[0].x), y(q[0].y);
      hs = {{1, 0, Calc(-x), -1}, {-1, 0, x, -1}, {0, 1, Calc(-y), -1}, {0, -1, y, -1}};
      for (const auto &h : hs) lines.push_back(boundary(h));
      vertices.push_back(initial_vertex({0, 2}, 0, q[0]));
      return;
    }
    for (size_t i = 0; i < q.size(); ++i)
    {
      auto h = left_halfplane<Calc>(Line<U>{q[(i + q.size() - 1) % q.size()], q[i]});
      hs.push_back(h); lines.push_back(boundary(h));
    }
    if (q.size() == 2)
    {
      Calc dx = Calc(q[1].x) - Calc(q[0].x), dy = Calc(q[1].y) - Calc(q[0].y);
      Calc low = dx * Calc(q[0].x) + dy * Calc(q[0].y), high = dx * Calc(q[1].x) + dy * Calc(q[1].y);
      hs.push_back({Calc(-dx), Calc(-dy), low, -1}); hs.push_back({dx, dy, Calc(-high), -1});
      lines.push_back(boundary(hs[2])); lines.push_back(boundary(hs[3]));
      vertices.push_back(initial_vertex({0, 2}, 0, q[0])); vertices.push_back(initial_vertex({1, 3}, 1, q[1]));
    }
    else
      for (int i = 0; i < int(q.size()); ++i) vertices.push_back(initial_vertex({i, (i + 1) % int(q.size())}, i, q[i]));
  }

  // 有限個の ax+by+c<=0 の共通部分を作る。実数演算では O(N log N)。
  template <class U>
  static ConvexPolyhedron2D from_halfplanes(const vector<HalfPlane2D<U>> &input, ld eps = EPS)
  {
    ConvexPolyhedron2D result(in_place, eps);
    result.hs.reserve(input.size());
    for (const auto &h : input) result.hs.push_back({Calc(h.a), Calc(h.b), Calc(h.c), h.id});
    using C = conditional_t<is_integral_ext<U> && is_signed_ext<U> && is_integral_ext<Calc> &&
                            (sizeof(U) < sizeof(Calc)), remove_cv_t<U>, Calc>;
    result.template build<C>();
    return result;
  }
  ConvexPolyhedron2D(const ConvexPolyhedron2D &) = default;
  ConvexPolyhedron2D &operator=(const ConvexPolyhedron2D &) = default;
  ConvexPolyhedron2D(ConvexPolyhedron2D &&other) noexcept
      : hs(std::move(other.hs)), lines(std::move(other.lines)), vertices(std::move(other.vertices)),
        epsilon(other.epsilon), cache(std::move(other.cache))
  { other.hs.clear(); other.lines.clear(); other.vertices.clear(); other.cache.reset(); }
  ConvexPolyhedron2D &operator=(ConvexPolyhedron2D &&other) noexcept
  {
    if (this == &other) return *this;
    hs = std::move(other.hs); lines = std::move(other.lines); vertices = std::move(other.vertices);
    epsilon = other.epsilon; cache = std::move(other.cache);
    other.hs.clear(); other.lines.clear(); other.vertices.clear(); other.cache.reset();
    return *this;
  }

  // 半平面との共通部分へ更新する。境界を含む。計算量と値域の条件はドキュメントを参照。
  void cut(const HalfPlane &h, ld eps)
  {
    HalfPlane constraint = h;
    epsilon = eps; hs.push_back(constraint); cache.reset();
    if (vertices.empty()) return;
    if (constraint.a == 0 && constraint.b == 0) { if (sign(constraint.c) > 0) vertices.clear(); return; }
    Boundary row = boundary(constraint);
    int line = int(lines.size()); lines.push_back(row);
    vector<Vertex> next; next.reserve(vertices.size() + 1);
    int a = side_sign(row, vertices.back());
    for (const auto &v : vertices)
    {
      int b = side_sign(row, v);
      if (a * b < 0) append(next, {v.incoming, line}, a > 0 ? line : v.incoming);
      if (b <= 0)
      {
        auto kept = v;
        if (a > 0 && b == 0) kept.incoming = line;
        append(next, kept);
      }
      a = b;
    }
    close(next); vertices.swap(next);
  }
  void cut(const HalfPlane &h) { cut(h, epsilon); }
  template <class U> void cut(const HalfPlane2D<U> &h)
  { cut(HalfPlane{Calc(h.a), Calc(h.b), Calc(h.c), h.id}); }
  template <class A, class B, class C> void cut(const A &a, const B &b, const C &c, int id = -1)
  { cut(HalfPlane{Calc(a), Calc(b), Calc(c), id}); }
  template <class U> void cut(const Line<U> &line) { cut(left_halfplane<Calc>(line)); }

  // 空集合か、有界か、アフィン次元（空集合は -1）を返す。
  bool empty() const { return vertices.empty(); }
  bool is_bounded() const { return computed().bounded; }
  int dimension() const { return computed().dimension; }
  size_t finite_vertex_count() const { return computed().finite.size(); }

  // 有限頂点を、それぞれを決める2直線の交点として巡回順に返す view。更新まで有効。
  auto vertex_intersections() const
  {
    return std::views::iota(size_t(0), computed().finite.size()) |
           std::views::transform([this](size_t i) { return point(vertices[computed().finite[i]].point); });
  }

  // Result: 返す座標型。各分子・分母が収まること。整数型なら全頂点が整数点であること。
  // 有界なら反時計回りの頂点列を返す。空集合は値ありの空配列、非有界なら nullopt。
  template <class Result = value_type> optional<Polygon<Result>> polygon() const
  {
    if (!is_bounded()) return nullopt;
    if constexpr (is_same_v<Result, value_type>) return finite_vertices();
    else
    {
      Polygon<Result> result; result.reserve(finite_vertex_count());
      for (int i : computed().finite) result.push_back(explicit_point<Result>(vertices[i]));
      return result;
    }
  }

  // 有限頂点を座標として返す。各座標の分子・分母が value_type に収まること。
  const vector<P> &finite_vertices() const
  {
    auto &c = computed();
    if (!c.coordinates)
    {
      vector<P> result; result.reserve(c.finite.size());
      for (int i : c.finite) result.push_back(explicit_point<value_type>(vertices[i]));
      c.coordinates.emplace(std::move(result));
    }
    return *c.coordinates;
  }
  const vector<Direction> &recession_directions() const { return computed().directions; }
  const vector<HalfPlane> &halfplanes() const { return hs; }

  // 有界領域の頂点 i へ入る辺の半平面を同じ添字で返す。空・一点・線分にも対応する。
  vector<HalfPlane> polygon_halfplanes() const
  {
    assert(is_bounded());
    vector<HalfPlane> result; result.reserve(vertices.size());
    for (const auto &v : vertices) result.push_back(halfplane(lines[v.incoming]));
    return result;
  }

  // 境界に残る元の半平面を偏角順に返す。点・線分等では端点で接する制約も含める。
  const vector<HalfPlane> &boundary_halfplanes() const
  {
    auto &c = computed();
    if (!c.boundaries)
    {
      vector<Boundary> active;
      if (c.dimension == 2)
      {
        for (const auto &v : vertices) if (!lines[v.incoming].auxiliary) active.push_back(lines[v.incoming]);
      }
      else if (!empty())
        for (const auto &h : hs)
        {
          if (h.a == 0 && h.b == 0) continue;
          auto line = boundary(h); bool on = false;
          for (const auto &v : vertices) on |= side_sign(line, v) == 0;
          if (on) active.push_back(line);
        }
      if (c.dimension == 2 && !active.empty())
        rotate(active.begin(), min_element(active.begin(), active.end(), angle_less<Calc>), active.end());
      else sort(active.begin(), active.end(), angle_less<Calc>);
      vector<Boundary> unique;
      for (const auto &h : active)
      {
        if (!unique.empty() && same_direction(unique.back(), h))
        { if (stricter(h, unique.back())) unique.back() = h; }
        else unique.push_back(h);
      }
      vector<HalfPlane> result; result.reserve(unique.size());
      for (const auto &h : unique) result.push_back(halfplane(h));
      c.boundaries.emplace(std::move(result));
    }
    return *c.boundaries;
  }

  // 領域に属するかを判定する。点・線分・直線上は Boundary、全平面の各点は Inside。
  template <class U> Location contains(const Point<U> &q) const
  {
    if (empty()) return Location::Outside;
    bool on = false;
    for (const auto &row : hs)
    {
      int s;
      if constexpr (is_integral_ext<Calc> || is_rational_v<Calc>)
      {
        using I = geometry_detail::integer_coefficient_t<Calc>;
        auto p = geometry_detail::lattice_point<I>(q);
        auto h = geometry_detail::integer_halfplane<I>(row);
        s = geometry_detail::linear_sign(h, p);
      }
      else s = sign(Calc(row.a * geometry_detail::cast<Calc>(q.x) + row.b * geometry_detail::cast<Calc>(q.y) + row.c));
      if (s > 0) return Location::Outside;
      if ((row.a != 0 || row.b != 0) && s == 0) on = true;
    }
    return on || dimension() < 2 ? Location::Boundary : Location::Inside;
  }

  // Result: 返す実数点の座標型。分数の分子・分母が収まること。空集合なら nullopt。
  template <class Result = value_type> optional<Point<Result>> feasible_point() const
  { return empty() ? nullopt : optional<Point<Result>>(feasible_intersection().template point<Result>()); }

  // px+qy を下げ続けられるなら true。空集合では false。
  template <class A, class B> bool is_unbounded(const A &p, const B &q) const
  {
    if (empty()) return false;
    auto form = objective_form(Calc(p), Calc(q));
    return unbounded_objective(form.a, form.b);
  }

  // 実数上の px+qy を最小化する点を、2直線の交点として返す。空・下に非有界なら nullopt。
  template <class A, class B> optional<IntersectionPoint> minimizer(const A &p, const B &q) const
  {
    auto form = objective_form(Calc(p), Calc(q));
    return minimizing_intersection(form.a, form.b);
  }

  // Value: 返す最小値の型。Coordinate: 返す最適点の座標型。分数の分子・分母が収まること。
  // 原始整数目的係数の絶対値和を P とし、2DEP が保存型と Value を含む作業型に収まれば十分。
  // 実数上の px+qy の有限な最小値と最適点を返す。空・下に非有界なら nullopt。
  template <class Value = value_type, class Coordinate = value_type, class A, class B>
  optional<pair<Value, Point<Coordinate>>> minimize(const A &p, const B &q) const
  {
    auto form = objective_form(Calc(p), Calc(q));
    auto z = minimizing_intersection(form.a, form.b);
    if (!z) return nullopt;
    Value value;
    using Out = geometry_detail::integer_coefficient_t<Value>;
    using Integer = geometry_detail::integer_coefficient_t<Calc>;
    if constexpr (is_integral_ext<Out> && is_integral_ext<Integer>)
    {
      using Work = Rational<geometry_detail::geometry_result_calc_t<Out, Integer>>;
      Work primitive = z->template linear<Work>(form.a, form.b);
      Work result = rescale<Work>(primitive, Work(form.scale));
      if constexpr (is_rational_v<Value>) value = Value(result);
      else { assert(result.num % result.den == 0); value = Value(result.num / result.den); }
    }
    else
    {
      using Work = common_type_t<Value, Integer, long double>;
      value = Value(rescale<Work>(z->template linear<Work>(form.a, form.b), geometry_detail::cast<Work>(form.scale)));
    }
    return pair<Value, Point<Coordinate>>{value, z->template point<Coordinate>()};
  }

  // 非空・非有界な有理係数領域の格子点の有無を返す。I は整数方向・射影区間の計算型。
  // 床関数の総和を使わず、入力半平面数に比例する時間。
  template <class I = geometry_detail::integer_coefficient_t<Calc>> bool has_lattice_point_unbounded() const
  {
    static_assert(is_integral_ext<I> && is_signed_ext<I>);
    assert(!empty() && !is_bounded());
    return geometry_detail::unbounded_lattice_projection<I>(hs, recession_directions().front()).has_value();
  }

  // 全平面へ戻す。
  void clear()
  {
    hs.clear(); lines.clear(); vertices.clear(); cache.reset();
    lines.reserve(4); vertices.reserve(4);
    lines.push_back({-1, 0, 0, -1, -1, true}); lines.push_back({0, -1, 0, -1, -1, true});
    lines.push_back({1, 0, 0, -1, -1, true}); lines.push_back({0, 1, 0, -1, -1, true});
    for (int i = 0; i < 4; ++i) vertices.push_back(make_vertex({i, (i + 1) % 4}, i));
  }
};

template <class T> ConvexPolyhedron2D(const vector<Point<T>> &, ld = EPS) -> ConvexPolyhedron2D<T>;
