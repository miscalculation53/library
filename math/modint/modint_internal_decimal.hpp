#pragma once

#include <cassert>
#include <string_view>
#include <type_traits>

namespace internal
{
  template <class S>
  inline constexpr bool is_modint_decimal_input =
    std::is_convertible_v<const S &, std::string_view> &&
    !std::is_same_v<std::decay_t<S>, decltype(nullptr)>;

  template <class F>
  bool parse_modint_decimal(std::string_view s, [[maybe_unused]] bool allow_negative, F &&read_digit)
  {
    assert(!s.empty() && "modint: decimal input requires at least one digit");
    const bool negative = s.front() == '-';
    if (s.front() == '+' || negative) s.remove_prefix(1);
    assert(!s.empty() && "modint: decimal input requires at least one digit");
    assert((allow_negative || !negative) && "modint: negative decimal input is not allowed");
    for (char c : s)
    {
      assert('0' <= c && c <= '9' && "modint: invalid decimal digit");
      read_digit(c - '0');
    }
    return negative;
  }
}
