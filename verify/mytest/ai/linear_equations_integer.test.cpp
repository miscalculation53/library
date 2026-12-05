#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/linear_equations_integer.hpp"

// Test focus: no/unique/infinite integer solution spaces and widened intermediate arithmetic.
bool is_multiple(pair<ll, ll> v, pair<ll, ll> d)
{
  if (d.first != 0)
    return v.first % d.first == 0 &&
           v.second == v.first / d.first * d.second;
  return d.second != 0 && v.first == 0 && v.second % d.second == 0;
}

constexpr bool constexpr_equation()
{
  const auto line = linear_equations_integer(6, 9, 12);
  const auto all = linear_equations_integer(0, 0, 0);
  return line && line->dim == 1 && line->sol.first == -4 && line->sol.second == 4 &&
         line->basis[0].first == 3 && line->basis[0].second == -2 &&
         all && all->dim == 2 && !linear_equations_integer(6, 9, 1) &&
         !linear_equations_integer(0, 0, 1);
}
#if __cplusplus >= 202002L
static_assert(constexpr_equation());
#endif

void single_equation()
{
  for (ll a = -5; a <= 5; ++a)
    for (ll b = -5; b <= 5; ++b)
      for (ll c = -5; c <= 5; ++c)
      {
        const auto res = linear_equations_integer(a, b, c);
        const ll g = gcd(a, b);
        const bool exists = g == 0 ? c == 0 : c % g == 0;
        assert(bool(res) == exists);
        if (!res) continue;
        assert(res->dim == (g == 0 ? 2 : 1));
        const auto [x, y] = res->sol;
        assert(a * x + b * y == c);
        for (int i = 0; i < res->dim; ++i)
          assert(a * res->basis[i].first + b * res->basis[i].second == 0);
        if (g != 0)
        {
          assert((res->basis[0] == pair<ll, ll>{b / g, -a / g}));
          assert(gcd(res->basis[0].first, res->basis[0].second) == 1);
        }
        for (ll u = -12; u <= 12; ++u)
          for (ll v = -12; v <= 12; ++v)
          {
            const bool represented = res->dim == 2 ||
                is_multiple({u - x, v - y}, res->basis[0]);
            assert(represented == (a * u + b * v == c));
          }
        const auto two = linear_equations_integer(a, b, c, 0, 0, 0);
        assert(two && res->dim == two->dim && res->sol == two->sol && res->basis == two->basis);
      }

  const i128 a = (i128(1) << 85) + 1;
  const auto wide = linear_equations_integer<i128, i128>(u128(a), a - 1, 1u);
  assert(wide && wide->dim == 1);
  assert(a * wide->sol.first + (a - 1) * wide->sol.second == 1);
  assert(wide->basis[0].first == a - 1 && wide->basis[0].second == -a);
  const auto mixed = linear_equations_integer<int>(6u, -9LL, i128(12));
  assert(mixed && 6 * mixed->sol.first - 9 * mixed->sol.second == 12);
  const auto zero = linear_equations_integer(0, 0, 0);
  assert((zero->basis == array<pair<ll, ll>, 2>{{{1, 0}, {0, 1}}}));
}

int main()
{
  assert(constexpr_equation());
  single_equation();
  for (ll a = -2; a <= 2; a++)
    for (ll b = -2; b <= 2; b++)
      for (ll c = -2; c <= 2; c++)
        for (ll d = -2; d <= 2; d++)
          for (ll e = -2; e <= 2; e++)
            for (ll f = -2; f <= 2; f++)
            {
              auto res = linear_equations_integer(a, b, c, d, e, f);
              vc<pair<ll, ll>> brute;
              for (ll x = -8; x <= 8; x++)
                for (ll y = -8; y <= 8; y++)
                  if (a * x + b * y == c && d * x + e * y == f)
                    brute.eb(x, y);

              if (brute.empty())
              {
                assert(!res);
                continue;
              }
              assert(res);
              const ll det = a * e - b * d;
              const int expected_dim = (a == 0 && b == 0 && d == 0 && e == 0)
                                         ? 2 : (det == 0 ? 1 : 0);
              assert(res->dim == expected_dim);
              auto [x0, y0] = res->sol;
              assert(a * x0 + b * y0 == c && d * x0 + e * y0 == f);
              for (int i = 0; i < res->dim; i++)
              {
                auto [x, y] = res->basis[i];
                assert(a * x + b * y == 0 && d * x + e * y == 0);
              }
              for (auto [x, y] : brute)
              {
                pair<ll, ll> dif{x - x0, y - y0};
                if (res->dim == 0)
                  assert((dif == pair<ll, ll>{0, 0}));
                else if (res->dim == 1)
                  assert(is_multiple(dif, res->basis[0]));
              }
            }

  auto origin = linear_equations_integer(1, 0, 0, 0, 1, 0);
  assert((origin && origin->dim == 0 && origin->sol == pair<ll, ll>{0, 0}));

  auto no_integer = linear_equations_integer(2, 4, 1, 4, 8, 2);
  assert(!no_integer);

  auto all = linear_equations_integer(0, 0, 0, 0, 0, 0);
  assert(all->dim == 2);
  assert((all->basis == array<pair<ll, ll>, 2>{{{1, 0}, {0, 1}}}));

  auto large = linear_equations_integer<int>(
      50'000, 49'999, 500'030'000,
      49'999, 49'998, 500'020'000);
  assert((large->dim == 0 && large->sol == pair<int, int>{40'000, -30'000}));

  const ll n = 4'000'000'000LL;
  auto large_ll = linear_equations_integer(
      n, n - 1, n + 1,
      n - 1, n - 2, n);
  assert((large_ll->dim == 0 && large_ll->sol == pair<ll, ll>{2, -1}));

  PRINT("Hello World");
}
