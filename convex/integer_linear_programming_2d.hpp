#pragma once

#include "../geometry/lattice_points.hpp"
#include "../math/extgcd.hpp"

/**
 * @brief 二変数整数線形計画
 * @docs docs/convex/integer_linear_programming_2d.md
 */

// T: 制約 ax + by + c <= 0 の係数 a,b,c の型
// Calc: 目的係数 p,q、交点・判定・整数点の構成に使う中間値の型
// |a|,|b|<=D, |c|<=E, |p|,|q|<=P で、実数実行可能領域で |x|,|y|<=M のとき、
// 2D^2, 2E, 4D(M+P), 4MP が Calc に収まれば十分
// 一般には M=2DE とできる
template <class T = ll, class Calc = larger_int_t<larger_int_t<T>>>
struct IntegerLinearProgramming2D
{
  static_assert(is_integral_ext<T> && is_signed_ext<T>);
  static_assert(is_integral_ext<Calc> && is_signed_ext<Calc>);
  using Point = ::Point<Calc>;
  using Solution = pair<Calc, Point>;

private:
  using Polyhedron = ConvexPolyhedron2D<Calc, Calc>;
  struct Region
  {
    Polyhedron polyhedron;
    bool feasible;
    optional<Point> point = nullopt;
    CPP_DUMP_DEFINE_DATA(polyhedron, feasible, point);
  };
  struct Objective
  {
    Calc p, q, scale;
    bool unbounded, solved = false;
    optional<Solution> primitive_solution = nullopt;
    CPP_DUMP_DEFINE_DATA(p, q, scale, unbounded, solved, primitive_solution);
  };

  vc<array<T, 3>> constraints;
  mutable optional<Region> cached_region;
  mutable optional<Objective> cached_objective;

  Region &region() const
  {
    if (!cached_region)
    {
      vector<HalfPlane2D<Calc>> halfplanes;
      halfplanes.reserve(constraints.size());
      for (auto [a, b, c] : constraints) halfplanes.push_back({Calc(a), Calc(b), Calc(c), -1});
      auto polyhedron = Polyhedron::from_halfplanes(halfplanes);
      bool feasible = has_lattice_point<Calc>(polyhedron);
      cached_region.emplace(Region{std::move(polyhedron), feasible});
    }
    return *cached_region;
  }

  Objective &objective(Calc p, Calc q) const
  {
    if (!cached_objective || cached_objective->p != p || cached_objective->q != q)
    {
      const auto &r = region();
      bool unbounded = false;
      Calc g = p == 0 && q == 0 ? 1 : gcd(p, q);
      if (r.feasible && (p != 0 || q != 0))
      {
        unbounded = r.polyhedron.is_unbounded(Calc(p / g), Calc(q / g));
      }
      cached_objective.emplace(Objective{p, q, g, unbounded});
    }
    return *cached_objective;
  }

  optional<Point> point_on_objective(Calc p, Calc q, Calc value) const
  {
    bool swapped = q != 0 && abs(p) > abs(q);
    if (swapped) swap(p, q);
    Calc x, y, dx = q, dy = -p;
    if (q != 0)
    {
      using U = make_unsigned_ext_t<Calc>;
      Calc m = abs(q);
      auto [g, v, u] = extgcd<Calc>(q, p);
      assert(g == 1);
      x = Calc(mul_add_divmod<U>(U(safemod<Calc>(u, m)), U(safemod<Calc>(value, m)), 0, U(m)).second);
      y = geometry_detail::floor_affine<Calc>(-p, value, x, m);
      if (q < 0) y = -y;
    }
    else x = value / p, y = 0;
    if (swapped) { swap(x, y); swap(dx, dy); }
    optional<Calc> low, high;
    for (auto [a, b, c] : constraints)
    {
      Calc slope = Calc(a) * dx + Calc(b) * dy;
      Calc offset = Calc(a) * x + Calc(b) * y + Calc(c);
      if (slope > 0)
      {
        Calc bound = divfloor<Calc>(-offset, slope);
        if (!high || bound < *high) high = bound;
      }
      else if (slope < 0)
      {
        Calc bound = divceil<Calc>(-offset, slope);
        if (!low || *low < bound) low = bound;
      }
      else if (offset > 0) return nullopt;
    }
    if (low && high && *high < *low) return nullopt;
    Calc t = 0;
    if (low && t < *low) t = *low;
    if (high && *high < t) t = *high;
    return Point{Calc(x + dx * t), Calc(y + dy * t)};
  }

  template <class Value, class Coordinate>
  static optional<pair<Value, ::Point<Coordinate>>> converted(const optional<Solution> &solution, Calc scale)
  {
    if (!solution) return nullopt;
    return pair<Value, ::Point<Coordinate>>{solution->first == 0 ? Value(0) : Value(solution->first) * Value(scale),
        {Coordinate(solution->second.x), Coordinate(solution->second.y)}};
  }

public:
  CPP_DUMP_DEFINE_DATA(constraints, cached_region, cached_objective);

  IntegerLinearProgramming2D() = default;
  IntegerLinearProgramming2D(const IntegerLinearProgramming2D &) = default;
  IntegerLinearProgramming2D &operator=(const IntegerLinearProgramming2D &) = default;
  IntegerLinearProgramming2D(IntegerLinearProgramming2D &&other) noexcept
      : constraints(std::move(other.constraints)), cached_region(std::move(other.cached_region)),
        cached_objective(std::move(other.cached_objective))
  {
    other.cached_region.reset();
    other.cached_objective.reset();
  }
  IntegerLinearProgramming2D &operator=(IntegerLinearProgramming2D &&other) noexcept
  {
    if (this == &other) return *this;
    constraints = std::move(other.constraints);
    cached_region = std::move(other.cached_region);
    cached_objective = std::move(other.cached_objective);
    other.cached_region.reset();
    other.cached_objective.reset();
    return *this;
  }

  // ax + by + c <= 0 を追加する。変数 x,y は整数で、符号の制限はない。
  void add(T a, T b, T c)
  {
    Calc g = gcd(Calc(a), Calc(b));
    if (g != 0)
    {
      a = T(Calc(a) / g), b = T(Calc(b) / g);
      c = T(divceil<Calc>(c, g));
    }
    constraints.push_back({a, b, c});
    cached_region.reset();
    cached_objective.reset();
  }

  // すべての不等式を満たす整数点が存在するか返す。
  bool is_feasible() const { return region().feasible; }

  // すべての不等式を満たす整数点を1つ返す。存在しなければ nullopt。
  // Coordinate: 返す整数点の座標型。返す各座標がこの型に収まること。
  template <class Coordinate = Calc> optional<::Point<Coordinate>> feasible_point() const
  {
    auto &r = region();
    if (!r.feasible) return nullopt;
    if (!r.point) r.point = find_lattice_point<Calc>(r.polyhedron);
    assert(r.point);
    return ::Point<Coordinate>{Coordinate(r.point->x), Coordinate(r.point->y)};
  }

  // px+qy の最小化が下に非有界なら true。整数解が存在しない場合は false。
  bool is_unbounded(Calc p, Calc q) const { return objective(p, q).unbounded; }

  // px+qy の有限な最小値と、それを達成する整数点を返す。
  // 整数解が存在しない場合、または下に非有界の場合は nullopt。
  // Value: 返す目的値の型。Coordinate: 返す整数点の座標型。結果がそれぞれの型に収まること。
  template <class Value = Calc, class Coordinate = Calc>
  optional<pair<Value, ::Point<Coordinate>>> minimize(Calc p, Calc q) const
  {
    auto &o = objective(p, q);
    if (o.solved) return converted<Value, Coordinate>(o.primitive_solution, o.scale);
    const auto &r = region();
    if (!r.feasible || o.unbounded) { o.solved = true; return nullopt; }
    if (p == 0 && q == 0)
      o.primitive_solution = Solution{0, *feasible_point()};
    else
    {
      Calc a = p / o.scale, b = q / o.scale;
      auto real_minimum = r.polyhedron.minimizer(a, b);
      assert(real_minimum);
      Calc high = real_minimum->template ceil_linear<Calc>(a, b), low = high - 1;
      auto feasible = [&](Calc bound)
      {
        auto cut = r.polyhedron;
        cut.cut(a, b, -bound);
        return has_lattice_point<Calc>(cut);
      };
      Calc step = 1;
      while (!feasible(high))
      {
        low = high;
        high += step;
        step *= 2;
      }
      while (high - low > 1)
      {
        Calc middle = low + (high - low) / 2;
        if (feasible(middle)) high = middle;
        else low = middle;
      }
      auto point = point_on_objective(a, b, high);
      assert(point);
      o.primitive_solution = Solution{high, *point};
    }
    o.solved = true;
    return converted<Value, Coordinate>(o.primitive_solution, o.scale);
  }

  // すべての制約と計算済み結果を消去する。
  void clear()
  {
    constraints.clear();
    cached_region.reset();
    cached_objective.reset();
  }
};
