#pragma once

#include "template_types.hpp"

#ifdef LOCAL
namespace cpp_dump::_detail
{
  struct export_command;
#if LIBRARY_HAS_FLOAT128
  inline string export_var(const f128 &, const string &, size_t,
                           size_t, bool, const export_command &);
#endif
  inline string export_var(const u128 &, const string &, size_t,
                           size_t, bool, const export_command &);
}
#endif

#ifdef LOCAL
#include <template/template_dump_map_impl.hpp>
#endif

/**
 * @brief テンプレート（dump）
 * @docs docs/template/template_dump.md
 */

#ifdef LOCAL
namespace cpp_dump::_detail
{
#if LIBRARY_HAS_FLOAT128
  inline string export_var(
      const f128 &x, const string &, size_t,
      size_t, bool, const export_command &
  ) {
    return es::signed_number(template_float128_detail::format(
        x, chars_format::general, numeric_limits<f128>::max_digits10));
  }
#endif

  inline string export_var(
      const i128 &x, const string &, size_t,
      size_t, bool, const export_command &
  ) {
    return es::signed_number(i128tos(x));
  }

  inline string export_var(
      const u128 &x, const string &, size_t,
      size_t, bool, const export_command &
  ) {
    return es::signed_number(u128tos(x));
  }

  template <class T, class = void>
  inline constexpr bool has_dump_data = false;
  template <class T>
  inline constexpr bool has_dump_data<T, void_t<decltype(declval<const T &>().dump_data())>> = true;

  template <class T>
  inline auto export_object_generic(
      const T &value, const string &indent, size_t last_line_length,
      size_t current_depth, bool fail_on_newline, const export_command &command
  ) -> decltype(value.dump_data(), string())
  {
    string class_name = es::class_name(get_typename<T>());
    _p_CPP_DUMP_DEFINE_EXPORT_OBJECT_COMMON1;
    apply(
        [&](const auto &...member)
        { (append_output(member.first, member.second.get()), ...); },
        value.dump_data()
    );
    _p_CPP_DUMP_DEFINE_EXPORT_OBJECT_COMMON2;
  }

  template <class T>
  inline auto export_object_generic(
      const T &value, const string &indent, size_t last_line_length,
      size_t current_depth, bool fail_on_newline, const export_command &command
  ) -> enable_if_t<!has_dump_data<T> && library_dump_detail::is_map<T>, string>
  {
    return export_map_content(value, indent, last_line_length, current_depth,
                              fail_on_newline, command,
                              [](const auto &x) -> const auto & { return x; });
  }

  template <class T>
  inline auto export_object_generic(
      const T &value, const string &indent, size_t last_line_length,
      size_t current_depth, bool fail_on_newline, const export_command &command
  ) -> enable_if_t<!has_dump_data<T> && !library_dump_detail::is_map<T>, decltype(value.content(), string())>
  {
    string class_name = es::class_name(get_typename<T>());
    _p_CPP_DUMP_DEFINE_EXPORT_OBJECT_COMMON1;
    append_output("content()", value.content());
    _p_CPP_DUMP_DEFINE_EXPORT_OBJECT_COMMON2;
  }
} // namespace cpp_dump::_detail
#define _p_LIBRARY_CPP_DUMP_MEMBER(member) pair{string_view(#member), cref(member)}
#define CPP_DUMP_DEFINE_DATA(...)                                                      \
  auto dump_data() const                                                               \
  {                                                                                    \
    return make_tuple(_p_CPP_DUMP_EXPAND_VA(_p_LIBRARY_CPP_DUMP_MEMBER, __VA_ARGS__)); \
  }
#define dump(...) cpp_dump(__VA_ARGS__)
namespace cp = cpp_dump;
CPP_DUMP_SET_OPTION_GLOBAL(log_label_func, cp::log_label::line());
CPP_DUMP_SET_OPTION_GLOBAL(max_iteration_count, 100);
#define local(...) __VA_ARGS__
#define oj(...)
#define local_oj(a, b) (a)
#else
#define CPP_DUMP_DEFINE_DATA(...)
#define dump(...) ((void)0)
#define local(...)
#define oj(...) __VA_ARGS__
#define local_oj(a, b) (b)
#endif

template <class T, class Sequence>
vc<T> content(queue<T, Sequence> que)
{
  vc<T> res;
  while (!que.empty())
  {
    res.eb(que.front());
    que.pop();
  }
  return res;
}
template <class T, class Sequence, class Compare>
vc<T> content(priority_queue<T, Sequence, Compare> pque)
{
  vc<T> res;
  while (!pque.empty())
  {
    res.eb(pque.top());
    pque.pop();
  }
  return res;
}
template <class T>
auto content(const T &obj) { return obj.content(); }
