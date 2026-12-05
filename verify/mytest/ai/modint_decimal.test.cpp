#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=ITP1_1_A"

#include "math/modint/template_modint.hpp"
#include "math/modint/modint_fast.hpp"
#include "math/modint/modint_exponent.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <csignal>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

using boost::multiprecision::cpp_int;

cpp_int exact_decimal(string_view s)
{
  const bool negative = s.front() == '-';
  if (s.front() == '+' || negative) s.remove_prefix(1);
  const size_t first = s.find_first_not_of('0');
  const cpp_int value = first == string_view::npos ? cpp_int(0) : cpp_int(string(s.substr(first)));
  return negative ? -value : value;
}

cpp_int exact_integer(u128 x)
{
  cpp_int res = ull(x >> 64);
  res <<= 64;
  res += ull(x);
  return res;
}

template <class X>
void check(const X &actual, const cpp_int &value)
{
  cpp_int expected = value % X::mod();
  if (expected < 0) expected += X::mod();
  assert(actual.val() == expected.template convert_to<decltype(X::mod())>());
  if constexpr (!is_modint_v<X>) assert(actual.is_zero() == (value == 0));
}

template <class X>
void test_existing_construction()
{
  static_assert(is_constructible_v<X, const char *>);
  static_assert(is_constructible_v<X, string>);
  static_assert(is_constructible_v<X, string_view>);
  static_assert(!is_convertible_v<const char *, X>);
  static_assert(!is_convertible_v<string, X>);
  static_assert(!is_convertible_v<string_view, X>);
  static_assert(!is_constructible_v<X, decltype(nullptr)>);
  static_assert(is_convertible_v<int, X>);
  static_assert(is_convertible_v<i128, X>);
  static_assert(is_convertible_v<u128, X>);
  static_assert(is_copy_constructible_v<X> && is_copy_assignable_v<X>);
  static_assert(is_move_constructible_v<X> && is_move_assignable_v<X>);
  X a{}, b(0), c({}), d({0}), e({1}), f = {}, g = {1};
  check(a, 0);
  check(b, 0);
  check(c, 0);
  check(d, 0);
  check(e, 1);
  check(f, 0);
  check(g, 1);
  const array<X, 3> zeros{};
  for (const X &zero : zeros) check(zero, 0);
  const u128 unsigned_wide = (u128(1) << 120) + 12345;
  const i128 signed_wide = (i128(1) << 111) + 67890;
  X u = unsigned_wide, v = signed_wide;
  check(u, exact_integer(unsigned_wide));
  check(v, exact_integer(signed_wide));
  const X text("00012345678901234567890");
  const cpp_int expected("12345678901234567890");
  X copy(text), moved(move(copy));
  check(text, expected);
  check(moved, expected);
  copy = moved;
  check(copy, expected);
  moved = move(copy);
  check(moved, expected);
  X self("12");
  self += self;
  check(self, 24);
  self *= self;
  check(self, 576);
  const X &ref = self;
  check(ref + ref, 1152);
  check(ref * ref, 331776);
}

vc<string> decimal_samples()
{
  vc<string> samples{"0", "000", "1", "000001", "7", "00123456789012345678901234567890",
                      string(300, '0'), string(2000, '9')};
  string repeated;
  for (int i = 0; i < 200; i++) repeated += "1234567890";
  samples.push_back(string(80, '0') + repeated);
  mt19937_64 rng(20261201);
  for (int trial = 0; trial < 40; trial++)
  {
    string s(1 + rng() % 80, '0');
    for (char &c : s) c += rng() % 10;
    samples.push_back(move(s));
  }
  return samples;
}

template <class X>
void test_positive_text(const vc<string> &samples)
{
  test_existing_construction<X>();
  check(X("000123"), 123);
  check(X(string("+000123")), 123);
  check(X(string_view("+000123")), 123);
  const char digits[] = {'1', '2', '3', '4'};
  check(X(string_view(digits, sizeof(digits))), 1234);
  const string surrounding = "x+0000012345y";
  check(X(string_view(surrounding).substr(1, surrounding.size() - 2)), 12345);
  for (const string &s : samples)
  {
    const cpp_int expected = exact_decimal(s);
    const X x(s), plus("+" + s);
    check(x, expected);
    check(plus, expected);
    check(x + 11, expected + 11);
    check(x * 13, expected * 13);
    check(x.pow(2), expected * expected);
    if constexpr (!is_modint_v<X>)
    {
      check(X(0).pow(x), expected == 0 ? 1 : 0);
      check(X(1).pow(x), 1);
      const X power = X(7).pow(x);
      const cpp_int reference = boost::multiprecision::powm(cpp_int(7), expected, cpp_int(X::mod()));
      assert(power.val() == (reference % X::mod()).template convert_to<decltype(X::mod())>());
      assert(!power.is_zero());
    }
  }
}

template <class mint>
void test_signed_text(const vc<string> &samples)
{
  test_positive_text<mint>(samples);
  check(mint("-0"), 0);
  check(mint("-000"), 0);
  const char surrounded[] = {'x', '-', '0', '0', '1', '2', '3', 'y'};
  check(mint(string_view(surrounded + 1, 6)), -123);
  const i128 signed_wide = -((i128(1) << 115) + 987654321);
  check(mint(signed_wide), -exact_integer(u128(-signed_wide)));
  for (const string &s : samples)
  {
    const cpp_int expected = -exact_decimal(s);
    const mint value("-" + s);
    check(value, expected);
    check(value + 7, expected + 7);
    check(value * 9, expected * 9);
    check(value.pow(3), expected * expected * expected);
  }
}

template <class F>
void expect_assert(F action, string_view message)
{
#ifndef NDEBUG
  int descriptors[2];
  assert(pipe(descriptors) == 0);
  const pid_t pid = fork();
  assert(pid >= 0);
  if (pid == 0)
  {
    close(descriptors[0]);
    assert(dup2(descriptors[1], STDERR_FILENO) >= 0);
    close(descriptors[1]);
    const rlimit limit{0, 0};
    setrlimit(RLIMIT_CORE, &limit);
    std::signal(SIGABRT, [](int) { _exit(128 + SIGABRT); });
    action();
    _exit(0);
  }
  close(descriptors[1]);
  string diagnostic;
  char buffer[1024];
  ssize_t size;
  while ((size = read(descriptors[0], buffer, sizeof(buffer))) > 0)
    diagnostic.append(buffer, size);
  close(descriptors[0]);
  int status;
  assert(waitpid(pid, &status, 0) == pid);
  assert(WIFEXITED(status) && WEXITSTATUS(status) == 128 + SIGABRT);
  assert(diagnostic.find(message) != string::npos);
#else
  (void)action;
  (void)message;
#endif
}

void test_invalid_inputs()
{
  using M = static_modint32<12>;
  using E = ExponentModint<M>;
  for (const string &s : vc<string>{"", "+", "-"})
  {
    expect_assert([&] { (void)M(string_view(s)); }, "requires at least one digit");
    expect_assert([&] { (void)E(string_view(s)); }, "requires at least one digit");
  }
  for (const string &s : vc<string>{"+-1", "--1", "++1", "1+", "1-", " 1", "1 ",
                                    "1a", "0x10", "1.0", string("12\0" "3", 4)})
  {
    expect_assert([&] { (void)M(string_view(s)); }, "invalid decimal digit");
    expect_assert([&] { (void)E(string_view(s)); }, "modint:");
  }
  for (const string &s : vc<string>{"-0", "-000", "-1", "-12345678901234567890"})
    expect_assert([&] { (void)E(s); }, "negative decimal input is not allowed");
  expect_assert([] { (void)E(-1); }, "x >= 0");
}

template <class mint>
void test_unset_modulus()
{
  expect_assert([] { (void)mint("123"); }, "call mint::set_mod(m) before use");
  expect_assert([] { (void)ExponentModint<mint>("123"); }, "call mint::set_mod(m) before use");
}

int main()
{
  const auto samples = decimal_samples();
  test_signed_text<static_modint32<1>>(samples);
  test_signed_text<static_modint32<12>>(samples);
  test_signed_text<modint998244353>(samples);
  test_signed_text<static_modint64<1000000000000000000LL>>(samples);
  test_signed_text<modint61>(samples);
  test_signed_text<fast_modint<257>>(samples);
  test_positive_text<ExponentModint<static_modint32<1>>>(samples);
  test_positive_text<ExponentModint<static_modint32<12>>>(samples);
  test_positive_text<ExponentModint<modint61>>(samples);
  test_positive_text<ExponentModint<fast_modint<257>>>(samples);
  using M32 = dynamic_modint32<71010>;
  for (int m : {1, 12, 998244353})
  {
    M32::set_mod(m);
    test_signed_text<M32>(samples);
    test_positive_text<ExponentModint<M32>>(samples);
  }
  using M64 = dynamic_modint64<71010>;
  for (ll m : {1LL, 12LL, (1LL << 32) - 1, 1LL << 32, (1LL << 32) + 1,
               1000000000000000000LL, (1LL << 61) - 1})
  {
    M64::set_mod(m);
    test_signed_text<M64>(samples);
    test_positive_text<ExponentModint<M64>>(samples);
  }
  using MOdd = dynamic_modint64_odd<71010>;
  for (ll m : {1LL, 9LL, (1LL << 61) - 1})
  {
    MOdd::set_mod(m);
    test_signed_text<MOdd>(samples);
    test_positive_text<ExponentModint<MOdd>>(samples);
  }
  test_invalid_inputs();
  test_unset_modulus<dynamic_modint32<71011>>();
  test_unset_modulus<dynamic_modint64<71011>>();
  test_unset_modulus<dynamic_modint64_odd<71011>>();
#ifdef LOCAL
  using E = ExponentModint<static_modint32<12>>;
  cp::options::es_style = cp::types::es_style_t::no_es;
  const string zero = cp::export_var(E("000"));
  const string multiple = cp::export_var(E("+00012"));
  assert(zero.find("mod") != string::npos);
  assert(zero.find("remainder") != string::npos);
  assert(zero.find("value_range") != string::npos);
  assert(zero.find("residues") != string::npos);
  assert(zero != multiple);
  dump(E("000"), E("+00012"), E("123456789012345678901234567890"));
#endif
  PRINT("Hello World");
}
