#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/modint/modint_exponent.hpp"

#ifdef LOCAL
string plain_text(const string &text)
{
  string result;
  for (size_t i = 0; i < text.size(); i++)
  {
    if (text[i] == '\x1b' && i + 1 < text.size() && text[i + 1] == '[')
    {
      while (i < text.size() && text[i] != 'm') i++;
    }
    else if (!isspace(static_cast<unsigned char>(text[i]))) result += text[i];
  }
  return result;
}

template <class E, class ValueRange>
string expected_dump(const E &value, const ValueRange &range,
                     const map<ull, ull, greater<ull>> &residues)
{
  return cp::_detail::get_typename<E>() + "{ mod= " + to_string(E::mod()) +
      ", remainder= " + to_string(value.val()) + ", value_range= " + cp::export_var(range) +
      ", residues= " + cp::export_var(residues) + " }";
}

template <class E, class ValueRange>
string check_dump(const E &value, const ValueRange &range,
                  const map<ull, ull, greater<ull>> &residues)
{
  cp::options::es_style = cp::types::es_style_t::no_es;
  cp::options::cont_indent_style = cp::types::cont_indent_style_t::minimal;
  cp::options::max_line_width = 10000;
  cp::options::max_depth = 10;
  const string expected = expected_dump(value, range, residues);
  assert(cp::export_var(value) == expected);
  const auto remainder = value.val();
  const bool is_zero = value.is_zero();
  const auto used_as_exponent = E(7).pow(value).val();
  const auto powered = value.pow(7).val();
  for (auto colors : {cp::types::es_style_t::no_es, cp::types::es_style_t::original})
    for (auto style : {cp::types::cont_indent_style_t::minimal,
                       cp::types::cont_indent_style_t::when_nested,
                       cp::types::cont_indent_style_t::when_non_tuples_nested,
                       cp::types::cont_indent_style_t::always})
      for (size_t width : {20, 160, 1000})
      {
        cp::options::es_style = colors;
        cp::options::cont_indent_style = style;
        cp::options::max_line_width = width;
        const string rendered = cp::export_var(value);
        assert(plain_text(rendered) == plain_text(expected));
        if (colors == cp::types::es_style_t::original)
          assert(rendered.find('\x1b') != string::npos);
        else assert(rendered.find('\x1b') == string::npos);
        assert(value.val() == remainder && value.is_zero() == is_zero);
      }
  assert(E(7).pow(value).val() == used_as_exponent);
  assert(value.pow(7).val() == powered);
  return expected;
}

void test_mod12()
{
  using E = ExponentModint<static_modint32<12>>;
  const vc<E> values{0, 5, 12, 24};
  const string zero = check_dump(values[0], 0ULL, {{12, 0}, {4, 0}, {2, 0}, {1, 0}});
  const string five = check_dump(values[1], 5ULL, {{12, 5}, {4, 1}, {2, 1}, {1, 0}});
  const string twelve = check_dump(values[2], string(">=12"), {{12, 0}, {4, 0}, {2, 0}, {1, 0}});
  const string twenty_four = check_dump(values[3], string(">=12"), {{12, 0}, {4, 0}, {2, 0}, {1, 0}});
  const string expected = "[ " + zero + ", " + five + ", " + twelve + ", " + twenty_four + " ]";
  for (auto colors : {cp::types::es_style_t::no_es, cp::types::es_style_t::original})
    for (size_t width : {40, 160, 10000})
    {
      cp::options::es_style = colors;
      cp::options::cont_indent_style = cp::types::cont_indent_style_t::when_nested;
      cp::options::max_line_width = width;
      assert(plain_text(cp::export_var(values)) == plain_text(expected));
      for (int i = 0; i < 4; i++)
      {
        assert(values[i].val() == (i == 1 ? 5 : 0));
        assert(values[i].is_zero() == (i == 0));
      }
    }
  cp::options::es_style = cp::types::es_style_t::no_es;
  cp::options::max_line_width = 140;
  dump(values);
}

void test_mod1()
{
  using E = ExponentModint<static_modint32<1>>;
  check_dump(E(0), 0ULL, {{1, 0}});
  check_dump(E(1), string(">=1"), {{1, 0}});
  check_dump(E(24), string(">=1"), {{1, 0}});
}

void test_mod64()
{
  using E = ExponentModint<static_modint64<(1LL << 40)>>;
  map<ull, ull, greater<ull>> residues;
  for (ull m = 1ULL << 40; m; m >>= 1) residues.emplace(m, 5 % m);
  check_dump(E(5), 5ULL, residues);
  check_dump(E((1ULL << 40) + 5), string(">=1099511627776"), residues);
}

void test_dynamic()
{
  using E = ExponentModint<dynamic_modint64<71030>>;
  E::set_mod(12);
  check_dump(E(5), 5ULL, {{12, 5}, {4, 1}, {2, 1}, {1, 0}});
  E::set_mod(18);
  check_dump(E(24), string(">=18"), {{18, 6}, {6, 0}, {2, 0}, {1, 0}});
}
#endif

int main()
{
#ifdef LOCAL
  test_mod12();
  test_mod1();
  test_mod64();
  test_dynamic();
#endif
  PRINT("Hello World");
}
