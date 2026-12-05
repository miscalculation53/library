from __future__ import annotations

import io
import hashlib
import json
from pathlib import Path
import shutil
import tempfile
import unittest
from unittest.mock import Mock, patch

import tools_test_paths

import submit_code


class SubmitCodeTest(unittest.TestCase):
    def test_digit_separators_do_not_hide_code_or_comments(self) -> None:
        for number in ["1'000'000'007", "0xAB'CD", "0b1'0", ".1'2e+3'4", "0xAB'CDp-1"]:
            with self.subTest(number=number):
                source = f'''#define VALUE {number} // removed
using Live = int;
using Dead = int;
int main() {{ Live x = VALUE; return x != VALUE; }}
'''
                cleaned = submit_code.strip_comments(source)
                self.assertNotIn("removed", cleaned)
                self.assertIn(number, cleaned)
                identifiers = list(submit_code.code_identifiers(cleaned))
                self.assertEqual(identifiers.count("VALUE"), 3)
                self.assertEqual(identifiers.count("Live"), 2)
                self.assertIn("main", identifiers)
                candidates = submit_code.unreferenced_declaration_candidates(source)
                self.assertEqual({c.name for c in candidates}, {"Dead"})

    def test_digit_separators_preserve_literal_and_function_boundaries(self) -> None:
        source = '''int f() { auto x = 0xAB'CD; return x; }
const char *raw = R"tag(first


last)tag";
char quote = '\\'';
int main() { return f() != 0xABCD; }
'''
        tokens = submit_code.structural_tokens(source.splitlines(keepends=True))
        self.assertEqual(tokens[0], ["(", ")", "{", ";", ";", "}"])
        self.assertEqual(submit_code.function_body_span(source),
                         (source.index("{"), source.index("}")))
        self.assertEqual(submit_code.collapse_blank_lines(source), source)
        visible = submit_code.preprocessor_lines(source)
        self.assertIn("int main()", visible[-1])
        self.assertEqual(list(submit_code.code_identifiers(source)),
                         ["int", "f", "auto", "x", "return", "x", "const", "char", "raw",
                          "char", "quote", "int", "main", "return", "f"])

    def test_function_body_skips_constraints_initializers_and_quoted_braces(self) -> None:
        body = '''{ auto s = u8R"tag("}{ ; )tag"; /* } */ return 1'023; }'''
        for prefix in ('int f() // {\n', 'C() : bases{1}... /* } */ ',
                       'template<class T> int f(T t) requires requires { t.f(); } '):
            with self.subTest(prefix=prefix):
                self.assertEqual(submit_code.function_body_span(prefix + body + ' int next();'),
                                 (len(prefix), len(prefix) + len(body) - 1))

    def test_strip_comments_preserves_literals(self) -> None:
        source = r'''int a/**/b;
const char *s = "// not a comment";
const char *r = R"tag(/* still text */)tag";
int x; // removed
int y /* removed
too */ = 1;
'''
        cleaned = submit_code.strip_comments(source)
        self.assertIn("int a b;", cleaned)
        self.assertIn('"// not a comment"', cleaned)
        self.assertIn('R"tag(/* still text */)tag"', cleaned)
        self.assertNotIn("// removed", cleaned)
        self.assertNotIn("too", cleaned)

    def test_blank_collapse_preserves_raw_strings_and_macro_boundaries(self) -> None:
        source = '''const char *s = R"tag(first

third  
)tag";
#define VALUE 1 \\

int main() { return VALUE; }
'''
        cleaned = submit_code.collapse_blank_lines(source)
        self.assertIn('R"tag(first\n\nthird  \n)tag"', cleaned)
        self.assertIn("#define VALUE 1 \\\n\nint main", cleaned)

    def test_blank_collapse_preserves_nonblank_lines(self) -> None:
        source = '''  int x = 0;  



  const char *s = R"tag(first
  raw indentation
)tag";
#define JOIN a \\
  b
'''
        cleaned = submit_code.collapse_blank_lines(source)
        self.assertTrue(cleaned.startswith("  int x = 0;  \n\n  const char"))
        self.assertIn("\n  raw indentation\n", cleaned)
        self.assertIn("#define JOIN a \\\n  b\n", cleaned)

    def test_blank_collapse_preserves_inline_whitespace(self) -> None:
        source = "  if (a[ i ]) {  f( x, y ); }  \n \t\n\n\t\n  return  0;\n"
        cleaned = submit_code.collapse_blank_lines(source)
        self.assertEqual(
            cleaned,
            "  if (a[ i ]) {  f( x, y ); }  \n \t\n  return  0;\n",
        )

    def test_fast_bundler_expands_pragma_once_headers(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "dep.hpp").write_text("#pragma once\nint dep = 1;\n")
            (root / "header.hpp").write_text(
                '#pragma once\n#include "dep.hpp"\nint header = dep;\n'
            )
            source = root / "main.cpp"
            source.write_text(
                '''#include <vector>
#include <vector>
// #include "missing-comment.hpp"
const char *raw = R"tag(
#include "missing-raw.hpp"
)tag";
#include "header.hpp"
#include "header.hpp"
int main() { return header - 1; }
'''
            )
            bundled = submit_code.FastBundler([root]).bundle(source)
        self.assertEqual(bundled.count("#include <vector>"), 2)
        self.assertEqual(bundled.count("int dep = 1;"), 1)
        self.assertEqual(bundled.count("int header = dep;"), 1)
        self.assertIn('#include "missing-raw.hpp"', bundled)

    def test_layout_preserves_literals_comments_and_continued_lines(self) -> None:
        source = '''  int main() {

    const char *raw = R"tag(first
  raw indentation\x20\x20

)tag";
    const char *joined = "first\\
  second";
    // solution comment\x20\x20
    /*! license

     * original formatting\x20\x20
     */
#define TOKEN first \\
  second
#define EXTENDED first \\\x20
  second
    return  0;
  }
'''
        compacted = submit_code.collapse_blank_lines(source)
        self.assertTrue(compacted.startswith('  int main() {\n\n    const char *raw'))
        self.assertIn('R"tag(first\n  raw indentation  \n\n)tag"', compacted)
        self.assertIn('"first\\\n  second"', compacted)
        self.assertIn('    // solution comment  \n', compacted)
        self.assertIn('    /*! license\n\n     * original formatting  \n     */', compacted)
        self.assertIn('#define TOKEN first \\\n  second\n', compacted)
        self.assertIn('#define EXTENDED first \\\x20\n  second\n', compacted)
        self.assertTrue(compacted.endswith('    return  0;\n  }\n'))
        self.assertEqual(submit_code.collapse_blank_lines(compacted), compacted)

    def test_declaration_graph_removes_self_references_and_alias_chains(self) -> None:
        source = '''template <class T>
struct Unused {
  Unused() {}
  using Self = Unused;
};
using UnusedAlias = Unused<int>;
struct Live { Live() {} };
using LiveAlias = Live;
LiveAlias instance;
int main() {}
'''
        candidates = submit_code.unreferenced_declaration_candidates(source)
        self.assertEqual({c.name for c in candidates}, {"Unused", "UnusedAlias"})
        cleaned = submit_code.apply_removals(source, candidates)
        self.assertIn("struct Live", cleaned)
        self.assertIn("LiveAlias instance;", cleaned)

    def test_declaration_graph_removes_unused_lambdas_with_their_dependencies(self) -> None:
        source = '''using Number = int;
inline constexpr auto unused = [](auto x) { return Number(x); };
inline constexpr auto used = [](int x) { return x; };
int main() { return used(0); }
'''
        candidates = submit_code.unreferenced_declaration_candidates(source)
        self.assertEqual({c.name for c in candidates}, {"Number", "unused"})

    def test_declaration_graph_preserves_initializers_friends_and_literals(self) -> None:
        source = '''int effect();
struct Guard { Guard() { effect(); } } guard;
struct StaticEffect { inline static int value = effect(); };
struct Friend { friend int effect() { return 0; } };
constexpr auto invoked = [] { return 0; }();
constexpr auto captured = [value = 0] { return value; };
using SharedLine = int; int effect_result = effect();
struct SharedType {}; struct AnotherEffect { inline static int value = effect(); };
constexpr auto shared_lambda = [] {}; int lambda_effect = effect();
#define EFFECT int macro_effect = effect();
using SharedMacro = int; EFFECT
const char *raw = R"tag(
struct InLiteral { InLiteral() {} };
using LiteralAlias = int;
)tag";
#define DEFINE_TYPE \\
  struct InMacro { InMacro() {} };
int main() {}
'''
        self.assertEqual(submit_code.unreferenced_declaration_candidates(source), [])

    def test_declaration_graph_does_not_guess_token_pasted_names(self) -> None:
        source = '''#define CAT(a, b) a ## b
struct Widget { Widget() {} };
CAT(Wid, get) instance;
int main() {}
'''
        self.assertEqual(submit_code.unreferenced_declaration_candidates(source), [])

    def test_declaration_graph_limits_token_paste_protection_to_matching_names(self) -> None:
        source = '''#define SUFFIX(name) name ## Tail
#define PREFIX(name) Head ## name
#define BOTH(name) Pre ## name ## Post
#define FIXED fixed ## Name
#define DIGRAPH(name) name %:%: Tail
struct WidgetTail {};
struct HeadWidget {};
struct PreWidgetPost {};
struct fixedName {};
struct Unused {};
SUFFIX(Widget) a;
PREFIX(Widget) b;
BOTH(Widget) c;
FIXED d;
DIGRAPH(Widget) e;
int main() {}
'''
        candidates = submit_code.unreferenced_declaration_candidates(source)
        self.assertEqual({candidate.name for candidate in candidates}, {"Unused"})

    def test_declaration_graph_preserves_unknown_and_variadic_pastes(self) -> None:
        for macro in ['#define CAT(...) __VA_ARGS__ ## Tail',
                      '#define CAT(x) x ## __VA_OPT__(Tail)',
                      '#define CAT(x) \\u0041 ## x']:
            with self.subTest(macro=macro):
                source = macro + '\nstruct WidgetTail {};\nint main() {}\n'
                self.assertEqual(submit_code.unreferenced_declaration_candidates(source), [])

    def test_declaration_graph_removes_scalar_constants_with_unused_traits(self) -> None:
        source = '''template <class T>
struct UnusedTrait {};
template <class T>
inline constexpr bool unused_v = UnusedTrait<T>::value;
constexpr int live = 7;
constexpr int first = 1, second = 2;
constexpr int f(int x = live) { return x; }
int main() { return f() - second - 5; }
'''
        candidates = submit_code.unreferenced_declaration_candidates(source)
        self.assertEqual({candidate.name for candidate in candidates}, {"UnusedTrait", "unused_v"})

    def test_template_candidates_distinguish_lambda_and_explicit_call_operators(self) -> None:
        source = '''auto lambda = [](auto x) { return x; };
struct Callable {
  template <class T>
  int operator()(T x) { return x; }
};
'''
        compiler = Mock()
        compiler.uninstantiated_template_functions.return_value = [
            (1, ""), (1, "operator()"), (4, "operator()")
        ]
        candidates = submit_code.uninstantiated_template_candidates(
            source, compiler=compiler, keep_functions=set()
        )
        self.assertEqual([(c.start, c.end) for c in candidates], [(2, 3)])

    def test_template_removal_includes_constraints_and_split_return_types(self) -> None:
        source = '''template <class T>
  requires (
    sizeof(T) > 0)
decltype(auto)
constrained(T x) { return x; }
template <class T>
struct Holder {
  int method() { return 0; }
};
template <class T>
[[deprecated("old helper; use another helper")]]
int deprecated_helper(T) { return 0; }
'''
        compiler = Mock()
        compiler.uninstantiated_template_functions.return_value = [
            (5, "constrained"), (8, "method"), (12, "deprecated_helper")
        ]
        candidates = submit_code.uninstantiated_template_candidates(
            source, compiler=compiler, keep_functions=set()
        )
        self.assertEqual([(c.start, c.end) for c in candidates], [(0, 4), (7, 7), (9, 11)])
        cleaned = submit_code.apply_removals(source, candidates)
        self.assertNotIn("requires", cleaned)
        self.assertNotIn("deprecated", cleaned)
        self.assertIn("template <class T>\nstruct Holder", cleaned)
        adjacent = ['template <class T> int previous(T) { return 0; }\n',
                    'struct Separate {};\n']
        self.assertEqual(submit_code.template_prefix_start(
            adjacent, 1, submit_code.structural_tokens(adjacent)
        ), 1)

    def test_template_candidates_use_constructor_names_from_source(self) -> None:
        source = '''template <class T>
struct Widget {
  template <class U>
  explicit Widget(U) {}
  ~Widget() {}
  explicit(false) Widget() {}
};
'''
        compiler = Mock()
        compiler.uninstantiated_template_functions.return_value = [
            (4, "__ct"), (5, "__dt"), (6, "__ct")
        ]
        candidates = submit_code.uninstantiated_template_candidates(
            source, compiler=compiler, keep_functions=set()
        )
        self.assertEqual([c.name for c in candidates], ["Widget", "~Widget"])

    def test_template_stub_handles_scoped_trailing_return_type(self) -> None:
        source = '''template <class T> struct Pair { using first_type = T; };
template <class T> Pair<T> convert(T) { return {}; }
template <class T>
auto wrapper(T x) -> typename decltype(convert(x))::first_type
{
  return x;
}
int main() { return 0; }
'''
        lines = source.splitlines(keepends=True)
        candidate = submit_code.removal_from_function_line(
            lines, submit_code.structural_tokens(lines), 3, "unused"
        )
        cleaned = submit_code.stub_uninstantiated_template_functions(source, [candidate])
        candidate = submit_code.Removal(candidate.start, candidate.end, candidate.label, "wrapper")
        cleaned = submit_code.stub_uninstantiated_template_functions(source, [candidate])
        self.assertIn("decltype(convert(x))::first_type;", cleaned)
        self.assertNotIn("return x", cleaned)

    def test_template_constructor_removal_covers_braced_initializers_and_body(self) -> None:
        source = '''template <class T> struct Box {
  T first, second;
  template <class U>
  Box(U x) : first{x},
             second{T{}}
  /* body begins after both initializers */
  {
    first += second;
  }
  int retained() { return 1; }
};
int main() { return 0; }
'''
        lines = source.splitlines(keepends=True)
        candidate = submit_code.removal_from_function_line(
            lines, submit_code.structural_tokens(lines), 3, "unused"
        )
        self.assertEqual((candidate.start, candidate.end), (2, 8))
        cleaned = submit_code.stub_uninstantiated_template_functions(source, [candidate])
        self.assertIn("Box(U x) : first{x},", cleaned)
        self.assertIn("first +=", cleaned)
        self.assertIn("int retained() { return 1; }", cleaned)

    def test_requires_expression_is_preserved_by_stub_and_removed_with_definition(self) -> None:
        source = '''template <class T> struct Box {
  template <class U>
    requires requires(U x)
    {
      x.value();
    }
  auto value(const U &x) -> decltype(x.value())
  {
    return x.value();
  }
};
int main() { return 0; }
'''
        lines = source.splitlines(keepends=True)
        candidate = submit_code.removal_from_function_line(
            lines, submit_code.structural_tokens(lines), 6, "unused"
        )
        self.assertEqual((candidate.start, candidate.end), (1, 9))
        candidate = submit_code.Removal(candidate.start, candidate.end, candidate.label, "value")
        stubbed = submit_code.stub_uninstantiated_template_functions(source, [candidate])
        self.assertIn("requires requires(U x)", stubbed)
        self.assertIn("auto value(const U &x) -> decltype(x.value());", stubbed)
        self.assertNotIn("return x.value()", stubbed)
        deleted = submit_code.stub_uninstantiated_template_functions(source, [candidate], deleted={candidate})
        self.assertEqual(deleted, stubbed)

        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        with submit_code.CompilerWorkspace(cxx=cxx, standard="c++23", include_paths=[],
                extra_args=[], timeout=None, reporter=submit_code.Reporter()) as compiler:
            for text in (source, stubbed, deleted):
                valid, error = compiler.validate(text)
                self.assertTrue(valid, error)

    def test_parenthesized_requires_expression_stays_with_template(self) -> None:
        source = '''struct Box {
  template <class T>
    requires(!requires(T x) { x.value(); })
  int get(T) { return 3; }
};
int main() { return 0; }
'''
        lines = source.splitlines(keepends=True)
        candidate = submit_code.removal_from_function_line(
            lines, submit_code.structural_tokens(lines), 3, "unused"
        )
        self.assertEqual((candidate.start, candidate.end), (1, 3))
        candidate = submit_code.Removal(candidate.start, candidate.end, candidate.label, "get")
        stubbed = submit_code.stub_uninstantiated_template_functions(source, [candidate])
        self.assertIn("requires(!requires(T x) { x.value(); })", stubbed)
        self.assertIn("int get(T);", stubbed)
        self.assertNotIn("requires", submit_code.apply_removals(source, [candidate]))

    def test_required_constructor_is_retained_without_batch_bisection(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''template <class T>
struct Box {
  template <class U>
  Box(U) {}
  T unused(T x) { return x; }
};
int main() { Box<int> box(0); }
'''
        reporter = submit_code.Reporter()
        with tempfile.TemporaryDirectory() as directory, submit_code.CompilerWorkspace(
            cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
            timeout=None, reporter=reporter,
        ) as compiler:
            with patch.object(compiler, "uninstantiated_template_functions", return_value=[
                (4, "__ct"), (5, "unused")
            ]):
                candidates = submit_code.uninstantiated_template_candidates(
                    source, compiler=compiler, keep_functions=set()
                )
            writer = submit_code.CheckpointWriter(Path(directory) / "bundle.cpp", reporter)
            with patch.object(compiler, "validate", wraps=compiler.validate) as validation:
                cleaned, accepted = submit_code.reduce_template_body_candidates(
                    source, candidates, compiler=compiler, writer=writer, reporter=reporter
                )
                self.assertLessEqual(validation.call_count, 3)
            self.assertEqual(accepted, 1)
            self.assertIn("Box(U) {}", cleaned)
            self.assertIn("T unused(T x);", cleaned)
            self.assertNotIn("return x", cleaned)

    def test_required_template_dependencies_are_retained_together(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''template <class T> int leaf(T) { return 7; }
template <class T> int middle(T x) { return leaf<T>(x); }
template <class T> int entry(T unused_function) { return middle<T>(unused_function); }
template <class T> int unused_function(T) { return -1; }
int main() { return entry(0) - 7; }
'''
        reporter = submit_code.Reporter()
        with tempfile.TemporaryDirectory() as directory, submit_code.CompilerWorkspace(
            cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
            timeout=None, reporter=reporter,
        ) as compiler:
            candidates = [submit_code.Removal(i, i, "template", name)
                          for i, name in enumerate(["leaf", "middle", "entry", "unused_function"])]
            writer = submit_code.CheckpointWriter(Path(directory) / "bundle.cpp", reporter)
            with patch.object(compiler, "validate", wraps=compiler.validate) as validation:
                cleaned, accepted = submit_code.reduce_template_body_candidates(
                    source, candidates, compiler=compiler, writer=writer, reporter=reporter
                )
                self.assertLessEqual(validation.call_count, 3)
            self.assertEqual(accepted, 1)
            self.assertIn("int unused_function(T);", cleaned)
            self.assertNotIn("return -1", cleaned)
            self.assertEqual(submit_code.run_command([str(compiler.executable)]).returncode, 0)

    def test_template_dependency_shortcut_does_not_prevent_size_checkpoint(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = (
            "template <class T> int helper(T) { return 7; }\n"
            "template <class T> int large_unused(T x) { return x" + " + 0" * 100 + "; }\n"
            "template <class T> int entry(T x) { return helper(x); }\n"
            "template <class T> int entry(T x, T) { return large_unused(x); }\n"
            "int main() { return entry(0) - 7; }\n"
        )
        limit = 300
        reporter = submit_code.Reporter()
        with tempfile.TemporaryDirectory() as directory, submit_code.CompilerWorkspace(
            cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
            timeout=None, reporter=reporter,
        ) as compiler:
            candidates = [submit_code.Removal(i, i, "template", name)
                          for i, name in enumerate(["helper", "large_unused", "entry", "entry"])]
            writer = submit_code.CheckpointWriter(Path(directory) / "bundle.cpp", reporter)
            writer.current = source
            events = []
            validate_original, save_original = compiler.validate, writer.save
            def validate(*args, **kwargs):
                events.append("validate")
                return validate_original(*args, **kwargs)
            def save(stage, value, **kwargs):
                result = save_original(stage, value, **kwargs)
                if writer.below_limit(value, limit):
                    events.append("ready")
                return result
            with patch.object(compiler, "validate", side_effect=validate), patch.object(writer, "save", side_effect=save):
                cleaned, _ = submit_code.reduce_template_body_candidates(
                    source, candidates, compiler=compiler, writer=writer,
                    reporter=reporter, target_bytes=limit,
                )
            self.assertIn("ready", events)
            self.assertIn("validate", events[events.index("ready") + 1:])
            self.assertTrue(submit_code.below_byte_limit(cleaned, limit))
            self.assertIn("int large_unused(T x);", cleaned)
            self.assertNotIn(" + 0", cleaned)
            self.assertEqual(submit_code.run_command([str(compiler.executable)]).returncode, 0)

    def test_declaration_checkpoint_precedes_template_analysis_and_checks_linking(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''struct UnusedSelfReferencingType {
  UnusedSelfReferencingType() {}
  using Self = UnusedSelfReferencingType;
  int unused_member() { return 123; }
};
int main() { return 0; }
'''
        class FirstCheckpoint(Exception):
            pass

        class RecordingWriter(submit_code.CheckpointWriter):
            def save(self, stage, text, *, force=False):
                saved = super().save(stage, text, force=force)
                if saved and submit_code.below_byte_limit(text, 80):
                    raise FirstCheckpoint()
                return saved

        reporter = submit_code.Reporter()
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "bundle.cpp"
            output.write_text(source)
            writer = RecordingWriter(output, reporter)
            writer.current = source
            with submit_code.CompilerWorkspace(
                cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
                timeout=None, reporter=reporter,
            ) as compiler:
                with patch.object(compiler, "uninstantiated_template_functions") as analysis:
                    with self.assertRaises(FirstCheckpoint):
                        submit_code.cleanup_text(
                            source, compiler=compiler, writer=writer, cppcheck=None,
                            keep_functions=set(), max_passes=1, safe_only=False,
                            require_validation=True, reporter=reporter, target_bytes=80,
                        )
                    analysis.assert_not_called()
                self.assertTrue(compiler.executable.is_file())
                self.assertEqual(submit_code.run_command([str(compiler.executable)]).returncode, 0)
                self.assertLess(output.stat().st_size, 80)

    def test_fast_bundler_links_the_library_repository_once(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "ds").mkdir()
            (root / "ds/dep.hpp").write_text("#pragma once\nint dep;\n")
            (root / "ds/header.hpp").write_text(
                '#pragma once\n#include "dep.hpp"\nint header;\n'
            )
            source = root / "main.cpp"
            source.write_text('#include "ds/header.hpp"\nint main() {}\n')
            bundled = submit_code.FastBundler(
                [root], library_root=root
            ).bundle(source)
        self.assertTrue(bundled.startswith("// " + submit_code.LIBRARY_REPOSITORY_URL + "\n"))
        self.assertEqual(bundled.count(submit_code.LIBRARY_REPOSITORY_URL), 1)
        self.assertNotIn("/tree/wip/", bundled)
        self.assertNotIn("tree/wip/main.cpp", bundled)

    def test_fast_bundler_expands_include_guard_headers(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "dep.hpp").write_text(
                "#ifndef DEP_HPP\n#define DEP_HPP 1\nint dep = 1;\n#endif\n"
            )
            (root / "header.hpp").write_text(
                '#ifndef HEADER_HPP\n#define HEADER_HPP\n#include "dep.hpp"\n'
                "int header = dep;\n#endif  // HEADER_HPP\n"
            )
            source = root / "main.cpp"
            source.write_text(
                '#include "header.hpp"\n#include "header.hpp"\n'
                "int main() { return header - 1; }\n"
            )
            bundled = submit_code.FastBundler([root]).bundle(source)
        self.assertEqual(bundled.count("int dep = 1;"), 2)
        self.assertEqual(bundled.count("int header = dep;"), 2)
        self.assertIn("#ifndef HEADER_HPP", bundled)
        self.assertIn("#ifndef DEP_HPP", bundled)

    def test_fast_bundler_rejects_conditional_local_include(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "header.hpp").write_text("#pragma once\n")
            source = root / "main.cpp"
            source.write_text(
                '#if ENABLED\n#include "header.hpp"\n#endif\nint main() {}\n'
            )
            with self.assertRaises(submit_code.FastBundleUnsupported):
                submit_code.FastBundler([root]).bundle(source)

    def test_reporter_can_force_color(self) -> None:
        stream = io.StringIO()
        reporter = submit_code.Reporter(color="always", stream=stream)
        reporter.phase("bundle", "working")
        reporter.size("cleanup", 12_345, 10_000)
        output = stream.getvalue()
        self.assertIn("\033[36m[bundle]\033[0m working", output)
        self.assertIn("\033[1m\033[32m10,000 B\033[0m", output)
        self.assertIn("[SIZE]", output)

    def test_line_paths_are_virtualized(self) -> None:
        home = Path.home()
        source = home / "private-project/main.cpp"
        header = home / "shared-library/header.hpp"
        resolver = submit_code.OriginResolver(
            base_dir=source.parent,
            source=source,
            include_paths=[home / "shared-library"],
        )
        bundled = (
            f'#line 1 {submit_code.json.dumps(str(source))}\n'
            "int value;\n"
            f'#line 1 {submit_code.json.dumps(str(header))}\n'
            "int helper();\n"
        )
        document = submit_code.BundleDocument.parse(bundled, resolver=resolver)
        rendered = document.render(set(), keep_line=True)
        marker_lines = [line for line in rendered.splitlines() if line.startswith("#line")]
        self.assertTrue(marker_lines)
        for line in marker_lines:
            self.assertNotIn(str(home), line)
            self.assertNotIn(f"/{home.name}/", line)
        self.assertIn('"bundle/source/main.cpp"', rendered)
        self.assertIn('"bundle/include-0/header.hpp"', rendered)

    def test_virtual_line_paths_are_stable(self) -> None:
        source = Path("/tmp/project/bundle.cpp")
        resolver = submit_code.OriginResolver(
            base_dir=source.parent,
            source=source,
            include_paths=[source.parent],
        )
        text = '#line 4 "bundle/include-0/a.hpp"\nint x;\n'
        document = submit_code.BundleDocument.parse(text, resolver=resolver)
        self.assertEqual(document.render(set(), keep_line=True), text)

    def test_bundle_document_links_only_repository_headers(self) -> None:
        root = Path("/tmp/library")
        source = Path("/tmp/contest/main.cpp")
        header = root / "math/rational.hpp"
        external = Path("/tmp/external/dependency.hpp")
        resolver = submit_code.OriginResolver(
            base_dir=source.parent,
            source=source,
            include_paths=[root, external.parent],
        )
        bundled = (
            f'#line 1 {submit_code.json.dumps(str(header))}\nint rational;\n'
            f'#line 1 {submit_code.json.dumps(str(external))}\nint dependency;\n'
            f'#line 1 {submit_code.json.dumps(str(source))}\nint main() {{}}\n'
        )
        document = submit_code.BundleDocument.parse(
            bundled,
            resolver=resolver,
            library_root=root,
        )
        rendered = document.render(set(), keep_line=False)
        self.assertTrue(rendered.startswith("// " + submit_code.LIBRARY_REPOSITORY_URL + "\n"))
        self.assertEqual(rendered.count(submit_code.LIBRARY_REPOSITORY_URL), 1)
        self.assertNotIn("/tree/wip/", rendered)
        self.assertNotIn("tree/wip/dependency.hpp", rendered)

    def test_cleanup_comment_stripping_preserves_source_links(self) -> None:
        source = (
            "// ordinary comment\n"
            "// https://github.com/miscalculation53/library/tree/wip/"
            "ds/segtree.hpp\n"
            "int value; // trailing comment\n"
        )
        cleaned = submit_code.strip_cleanup_comments(source)
        self.assertNotIn("ordinary comment", cleaned)
        self.assertNotIn("trailing comment", cleaned)
        self.assertIn(submit_code.LIBRARY_REPOSITORY_URL, cleaned)
        self.assertNotIn("tree/wip/ds/segtree.hpp", cleaned)

    def test_cleanup_preserves_important_comments_without_a_source_snapshot(self) -> None:
        source = '''/*! Copyright Example


Permission and disclaimer: R"tag( and #include "missing.hpp"
*/
//! Reference: https://example.com/source
/** ordinary documentation */
// ordinary implementation note
const char *text = "/*! only a string */";
const char *raw = R"tag(//! only a raw string)tag";
int main() { return 0; }
'''
        notices = submit_code.important_comments(source)
        self.assertEqual(len(notices), 2)
        cleaned = submit_code.collapse_blank_lines(submit_code.strip_cleanup_comments(source))
        for comment in notices:
            self.assertIn(comment, cleaned)
        self.assertNotIn('ordinary documentation', cleaned)
        self.assertNotIn('ordinary implementation note', cleaned)
        self.assertIn('"/*! only a string */"', cleaned)
        self.assertIn('R"tag(//! only a raw string)tag"', cleaned)
        self.assertEqual(submit_code.strip_cleanup_comments(cleaned), cleaned)
        self.assertNotIn('submit_code_comment_', cleaned)

    def test_scoped_notices_follow_any_of_the_named_identifiers(self) -> None:
        notice = '''/*!
 * @keep-if-code first_function
 * @keep-if-code SecondType
 * Copyright Example; permission and disclaimer.
 */'''
        for code in [
            'int first_function();', 'struct SecondType {};',
            '#define WRAPPER first_function',
        ]:
            with self.subTest(code=code):
                source = notice + '\n' + code + '\n'
                self.assertEqual(submit_code.retain_important_comments(source, [notice]), source)
                restored = submit_code.retain_important_comments(code, [notice])
                self.assertEqual(restored.count(notice), 1)
        source = notice + '''
// first_function SecondType
const char *text = "first_function";
const char *raw = R"tag(SecondType /*! first_function */)tag";
int main() { return 0; }
'''
        cleaned = submit_code.strip_cleanup_comments(source)
        self.assertNotIn(notice, cleaned)
        self.assertIn('"first_function"', cleaned)
        self.assertIn('R"tag(SecondType /*! first_function */)tag"', cleaned)
        self.assertEqual(submit_code.strip_cleanup_comments(cleaned), cleaned)
        self.assertNotIn(notice, submit_code.retain_important_comments(cleaned, [notice]))

    def test_incomplete_or_ordinary_scope_comments_are_preserved(self) -> None:
        for notice in [
            '/*! @keep-if-code */',
            '/*! @keep-if-code name, other */',
            '/*!\n * @keep-if-code first\n * @keep-if-code\n */',
            '//! Documentation mentioning @keep-if-code',
            '/* @keep-if-code missing */',
        ]:
            with self.subTest(notice=notice):
                source = notice + '\nint main() {}\n'
                self.assertEqual(submit_code.retain_important_comments(source, []), source)

    def test_scoped_notices_handle_cpp_line_splicing(self) -> None:
        notice = '/*! @keep-if-code first_function */'
        for newline in ['\n', '\r\n']:
            with self.subTest(newline=newline):
                source = notice + '\nint first_' + '\\' + newline + 'function();\n'
                self.assertIn(notice, submit_code.retain_important_comments(source, []))
                source = notice + '\n// hidden ' + '\\' + newline + 'first_function\nint main() {}\n'
                self.assertNotIn(notice, submit_code.retain_important_comments(source, []))

    def test_scoped_notice_removal_preserves_token_and_line_boundaries(self) -> None:
        notice = '/*!\n * @keep-if-code missing\n */'
        source = 'int' + notice + 'value;\n'
        cleaned = submit_code.retain_important_comments(source, [])
        self.assertEqual(cleaned.count('\n'), source.count('\n'))
        self.assertEqual(list(submit_code.code_identifiers(cleaned)), ['int', 'value'])

    def test_scoped_notices_survive_partial_removal_and_template_stubs(self) -> None:
        notice = '/*! @keep-if-code first second\n * Full permission and disclaimer.\n */'
        source = notice + '''
template <class T> int first() { return sizeof(T); }
template <class T> int second() { return sizeof(T); }
int main() { return 0; }
'''
        first = submit_code.Removal(3, 3, 'first', 'first')
        second = submit_code.Removal(4, 4, 'second', 'second')
        partial = submit_code.apply_removals(source, [first])
        self.assertIn(notice, partial)
        removed = submit_code.apply_removals(source, [first, second])
        self.assertNotIn(notice, removed)
        stubbed = submit_code.stub_uninstantiated_template_functions(source, [first, second])
        self.assertIn(notice, stubbed)
        self.assertIn('int first();', stubbed)
        self.assertNotIn('sizeof(T)', stubbed)
        deleted = submit_code.stub_uninstantiated_template_functions(
            source, [first, second], deleted={first, second},
        )
        self.assertNotIn(notice, deleted)

    def test_scoped_notice_follows_shared_code_in_remaining_headers(self) -> None:
        notice = '/*! @keep-if-code first second\n * Shared license.\n */'
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / 'main.cpp'
            raw = (f'#line 1 {json.dumps(str(source))}\n'
                   'int main() {}\n'
                   f'#line 1 {json.dumps(str(root / "first.hpp"))}\n'
                   f'{notice}\nint first();\n'
                   f'#line 1 {json.dumps(str(root / "second.hpp"))}\n'
                   f'{notice}\nint second();\n')
            resolver = submit_code.OriginResolver(base_dir=root, source=source, include_paths=[root])
            document = submit_code.BundleDocument.parse(raw, resolver=resolver)
            first = str((root / 'first.hpp').resolve())
            second = str((root / 'second.hpp').resolve())
            self.assertEqual(document.render({first}, keep_line=False).count(notice), 1)
            self.assertNotIn(notice, document.render({first, second}, keep_line=False))

    def test_scoped_notices_follow_conditional_code_after_either_bundler(self) -> None:
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        notice = '/*! @keep-if-code debug_value\n * Full permission and disclaimer.\n */'
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / 'main.cpp'
            source.write_text('#include "debug.hpp"\nint main() { return 0; }\n')
            (root / 'debug.hpp').write_text(
                f'#ifndef DEBUG_HPP\n#define DEBUG_HPP\n{notice}\n'
                '#ifdef LOCAL\nint debug_value = 1;\n#endif\n#endif\n',
            )
            fast = submit_code.FastBundler([root]).bundle(source)
            raw = ('#line 3 "debug.hpp"\n'
                   '#ifdef LOCAL\nint debug_value = 1;\n#endif\n'
                   '#line 2 "main.cpp"\nint main() { return 0; }\n')
            recovered = submit_code.restore_oj_bundle_notices(raw, source, [root])
            fallback = submit_code.canonical_oj_bundle(recovered, source, [root], root)
            for bundled in [fast, fallback]:
                self.assertIn(notice, bundled)
                for extra_args in [[], ['-DLOCAL']]:
                    with self.subTest(local=bool(extra_args), bundled=bundled), submit_code.CompilerWorkspace(
                        cxx=cxx, standard='c++23', include_paths=[], extra_args=extra_args,
                        timeout=None, reporter=submit_code.Reporter(),
                    ) as compiler:
                        cleaned = submit_code.safe_cleanup_candidate(bundled, compiler)
                        self.assertEqual(notice in cleaned, bool(extra_args))
                        self.assertEqual(submit_code.safe_cleanup_candidate(cleaned, compiler), cleaned)
                        valid, stderr = compiler.validate(cleaned)
                        self.assertTrue(valid, stderr)

    def test_cpp_dump_local_header_stays_out_of_the_fast_bundle(self) -> None:
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        repo_root = tools_test_paths.REPOSITORY_ROOT
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / 'main.cpp'
            source.write_text('#include "template/template_dump.hpp"\nint main() {}\n')
            includes = submit_code.default_include_paths(repo_root, source)
            bundler = submit_code.FastBundler(includes, library_root=repo_root)
            bundled = bundler.bundle(source)
            self.assert_cpp_dump_header_is_external(bundled, bundler.inputs)
            for local in [False, True]:
                if local and not any((path / 'cpp-dump.hpp').is_file() for path in includes):
                    continue
                with self.subTest(local=local), submit_code.CompilerWorkspace(
                    cxx=cxx, standard='c++23', include_paths=includes,
                    extra_args=['-DLOCAL'] if local else [], timeout=None,
                    reporter=submit_code.Reporter(),
                ) as compiler:
                    cleaned = submit_code.safe_cleanup_candidate(bundled, compiler)
                    self.assertNotIn('MIT License', cleaned)
                    valid, stderr = compiler.validate(cleaned)
                    self.assertTrue(valid, stderr)

    def assert_cpp_dump_header_is_external(self, bundled: str, inputs: dict[str, str]) -> None:
        self.assertIn('#ifdef LOCAL\n#include <template/template_dump_map_impl.hpp>\n#endif', bundled)
        self.assertNotIn('MIT License', bundled)
        self.assertNotIn('export_library_map', bundled)
        self.assertNotIn('map_values_for_dump', bundled)
        for name in ['template_dump_map.hpp', 'template_dump_map_impl.hpp']:
            header = tools_test_paths.REPOSITORY_ROOT / 'template' / name
            self.assertNotIn(str(header.resolve()), inputs)

    def test_cpp_dump_local_header_stays_out_of_the_oj_bundle(self) -> None:
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        repo_root = tools_test_paths.REPOSITORY_ROOT
        try:
            executable = submit_code.discover_oj_bundle(repo_root, None)
        except submit_code.ToolError:
            self.skipTest('oj-bundle is unavailable')
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / 'main.cpp'
            source.write_text('#include "template/template_dump.hpp"\nint main() {}\n')
            includes = submit_code.default_include_paths(repo_root, source)
            inputs: dict[str, str] = {}
            raw = submit_code.run_oj_bundle(executable=executable, source=source,
                include_paths=includes, cxx=cxx, inputs=inputs)
            bundled = submit_code.canonical_oj_bundle(raw, source, includes, repo_root)
            self.assert_cpp_dump_header_is_external(bundled, inputs)
            with submit_code.CompilerWorkspace(cxx=cxx, standard='c++23', include_paths=includes,
                    extra_args=[], timeout=None, reporter=submit_code.Reporter()) as compiler:
                valid, stderr = compiler.validate(bundled)
            self.assertTrue(valid, stderr)

    def test_declaration_and_template_removal_relocate_important_comments(self) -> None:
        source = '''template <class T> int unused() {
  /*! Copyright Example
   * Permission and disclaimer.
   */
  //! Reference: https://example.com/source
  const char *text = "/*! only a string */";
  return sizeof(T);
}
int main() { return 0; }
'''
        candidate = submit_code.Removal(0, 7, 'unused', 'unused')
        for cleaned in [
            submit_code.apply_removals(source, [candidate]),
            submit_code.stub_uninstantiated_template_functions(source, [candidate]),
            submit_code.stub_uninstantiated_template_functions(source, [candidate], deleted={candidate}),
        ]:
            with self.subTest(cleaned=cleaned):
                self.assertEqual(submit_code.important_comments(cleaned), submit_code.important_comments(source))
                self.assertNotIn('sizeof(T)', cleaned)
                self.assertNotIn('only a string', cleaned)
                self.assertIn('int main()', cleaned)

    def test_removal_keeps_surviving_notices_next_to_their_code(self) -> None:
        source = '''#include <vector>
int unused() { return 1; }
/*! Live function license */
template <class T> int live() {
  //! Live implementation reference
  return sizeof(T);
}
int main() { return 0; }
'''
        unchanged = submit_code.apply_removals(source, [])
        self.assertEqual(unchanged, source)
        removed = submit_code.apply_removals(source, [submit_code.Removal(1, 1, 'unused')])
        self.assertIn('#include <vector>\n/*! Live function license */\ntemplate', removed)
        self.assertIn('  //! Live implementation reference\n  return sizeof(T);', removed)
        stubbed = submit_code.stub_uninstantiated_template_functions(
            source, [submit_code.Removal(3, 6, 'live', 'live')],
        )
        self.assertIn('/*! Live function license */\ntemplate <class T> int live();', stubbed)
        self.assertEqual(stubbed.count('//! Live implementation reference'), 1)

    def test_removal_restores_whole_notices_crossing_removed_lines(self) -> None:
        source = '''#include <vector>
int unused; /*! License
 * All conditions.
 */
int main() { return 0; }
'''
        cleaned = submit_code.apply_removals(source, [submit_code.Removal(1, 1, 'unused')])
        self.assertEqual(submit_code.important_comments(cleaned), submit_code.important_comments(source))
        self.assertLess(cleaned.index('#include <vector>'), cleaned.index('/*! License'))
        self.assertIn('int main()', cleaned)
        final = submit_code.apply_removals('//! Final notice', [submit_code.Removal(0, 0, 'final')])
        self.assertEqual(submit_code.important_comments(final), ['//! Final notice'])

    def test_cleanup_preserves_only_comments_from_the_source(self) -> None:
        source = '''// 方針: 左から処理する
int main() { return 0; } // 終了
/* 計算量


O(N): R"tag( や ' も説明の一部
*/
'''
        comments = submit_code.source_comments(source)
        bundled = "// library implementation note\nint helper;\n" + source
        cleaned = submit_code.collapse_blank_lines(
            submit_code.strip_cleanup_comments(bundled, comments)
        )
        self.assertIn(source, cleaned)
        self.assertNotIn("library implementation note", cleaned)
        self.assertNotIn("submit_code_comment_", cleaned)
        literal = 'const char *s = R"tag(// only a string)tag";\n'
        self.assertEqual(submit_code.source_comments(literal), set())

    def test_comment_snapshot_survives_source_edits_and_custom_output_names(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "solution.cpp"
            source.write_text('// 展開時のメモ\nint main() {}\n')
            output = root / "custom.cpp"
            with patch('sys.stderr', io.StringIO()):
                submit_code.expand_command(submit_code.parse_args([
                    'expand', str(source), '-o', str(output), '--no-fallback',
                ]), root)
            source.write_text('// 後からの編集\nint main() {}\n')
            kept = submit_code.load_source_comments(output)
            self.assertEqual(kept, {'// 展開時のメモ'})
            self.assertIn('// 展開時のメモ', submit_code.strip_cleanup_comments(output.read_text(), kept))
            self.assertNotIn(str(root), output.read_text())

    def test_old_bundle_comment_policy_finds_the_original_source(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for original, output in [('main.cpp', 'bundle.cpp'), ('answer.cc', 'answer-bundle.cpp')]:
                (root / original).write_text('// 元コード\nint main() {}\n')
                self.assertEqual(submit_code.load_source_comments(root / output), {'// 元コード'})

    def test_fast_bundle_preserves_notes_on_replaced_includes(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'dep.hpp').write_text('#pragma once\nint value = 0;\n')
            source = root / 'main.cpp'
            original = '''#include "dep.hpp" // 値を使う
#include "dep.hpp" /* 複数行の説明
続き */
int main() { return value; }
'''
            source.write_text(original)
            expanded = submit_code.FastBundler([root]).bundle(source)
            self.assertEqual(submit_code.source_comments(expanded), submit_code.source_comments(original))
            self.assertEqual(expanded.count('int value = 0;'), 1)

    def test_fast_bundle_keeps_notices_attached_to_removed_directives(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            dependency = '''#pragma once /*! Dependency license
 * All conditions.
 */
int value = 0;
'''
            header = '''#ifndef HEADER_HPP //! Guard notice
#define HEADER_HPP
#include <vector> /*! System include notice
 * With multiple lines.
 */
#include "dep.hpp" /*! Local include notice
 * With multiple lines.
 */
#endif //! End guard notice
'''
            original = '''#include <vector>
#include "header.hpp" //! Source notice
#include "header.hpp"
int main() { return value; }
'''
            (root / 'dep.hpp').write_text(dependency)
            (root / 'header.hpp').write_text(header)
            source = root / 'main.cpp'
            source.write_text(original)
            expanded = submit_code.FastBundler([root]).bundle(source)
        notices = submit_code.important_comments(dependency + header + original)
        self.assertEqual(set(submit_code.important_comments(expanded)), set(notices))
        header_notices = set(submit_code.important_comments(header))
        for comment in notices:
            self.assertEqual(expanded.count(comment), 2 if comment in header_notices else 1)
        self.assertEqual(expanded.count('int value = 0;'), 1)
        self.assertEqual(expanded.count('#include <vector>'), 3)
        self.assertEqual(expanded.count('#ifndef HEADER_HPP'), 2)
        self.assertEqual(expanded.count('#define HEADER_HPP'), 2)
        self.assertLess(expanded.index('#include <vector>'), expanded.index('//! Source notice'))
        self.assertLess(expanded.index('//! Guard notice'), expanded.index('/*! System include notice'))
        self.assertLess(expanded.index('/*! System include notice'), expanded.index('/*! Local include notice'))
        self.assertLess(expanded.index('/*! Local include notice'), expanded.index('/*! Dependency license'))
        self.assertLess(expanded.index('int value = 0;'), expanded.index('//! End guard notice'))

    def test_fast_bundle_keeps_notices_after_the_header_link_and_in_original_order(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            dependency = '#pragma once\nint value = 0;\n'
            header = '''#pragma once
#include "dep.hpp"
/*! Header license */
//! Header reference
int helper() { return value; }
'''
            original = '''#include "header.hpp"
//! Solution reference
int main() { return helper(); }
'''
            (root / 'dep.hpp').write_text(dependency)
            (root / 'header.hpp').write_text(header)
            source = root / 'main.cpp'
            source.write_text(original)
            expanded = submit_code.FastBundler([root], library_root=root).bundle(source)
        repository_link = submit_code.source_link_comment(submit_code.LIBRARY_REPOSITORY_URL)
        self.assertTrue(expanded.startswith(repository_link))
        self.assertEqual(expanded.count(repository_link), 1)
        self.assertLess(expanded.index('int value = 0;'), expanded.index('/*! Header license */'))
        self.assertIn('/*! Header license */\n//! Header reference\nint helper()', expanded)
        self.assertIn('//! Solution reference\nint main()', expanded)

    def test_oj_bundle_fallback_recovers_notices_on_removed_directives(self) -> None:
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        repo_root = tools_test_paths.REPOSITORY_ROOT
        try:
            oj_bundle = submit_code.discover_oj_bundle(repo_root, None)
        except submit_code.ToolError:
            self.skipTest('oj-bundle is unavailable')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            header = '''#pragma once /*! Dependency license
 * Conditions attached to a removed directive.
 */
/*! Copyright Example
 * Permission and disclaimer.
 */
int value = 0;
'''
            empty = '#pragma once //! Empty dependency license\n'
            original = '''#include "empty.hpp"
#include "dep.hpp" /*! Source attribution
 * Conditions attached to an include.
 */
int main() { return value; }
'''
            (root / 'dep.hpp').write_text(header)
            (root / 'empty.hpp').write_text(empty)
            source = root / 'main.cpp'
            source.write_text(original)
            output = root / 'bundle.cpp'
            with patch.object(submit_code.FastBundler, 'bundle', side_effect=submit_code.FastBundleUnsupported('test fallback')):
                with patch('sys.stderr', io.StringIO()):
                    submit_code.expand_command(submit_code.parse_args([
                        'expand', str(source), '-o', str(output), '--cxx', cxx,
                        '--oj-bundle', oj_bundle,
                    ]), repo_root)
            expanded = output.read_text()
            with submit_code.CompilerWorkspace(cxx=cxx, standard='c++23', include_paths=[],
                    extra_args=[], timeout=None, reporter=submit_code.Reporter()) as compiler:
                valid, stderr = compiler.validate(expanded)
            self.assertTrue(valid, stderr)
            self.assertEqual(set(submit_code.important_comments(expanded)),
                             set(submit_code.important_comments(header + empty + original)))
            for comment in submit_code.important_comments(header + empty + original):
                self.assertEqual(expanded.count(comment), 1)
            self.assertEqual(source.read_text(), original)
            self.assertNotIn(str(root), expanded)

    def test_oj_notice_recovery_keeps_complete_comments_with_their_code(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / 'main.cpp'
            header = root / 'dep.hpp'
            source.write_text('''#include <vector>
#include "dep.hpp"
//! Solution reference
int main() { return value; }
''')
            header.write_text('''#ifndef DEP_HPP //! Guard license
#define DEP_HPP
int before;
/*! Implementation license */
int value = 0;
#endif //! End guard license
''')
            raw = ('#line 1 "main.cpp"\n#include <vector>\n'
                   '#line 3 "dep.hpp"\nint before;\n/*! Implementation license */\nint value = 0;\n'
                   '#line 3 "main.cpp"\n//! Solution reference\nint main() { return value; }\n')
            recovered = submit_code.restore_oj_bundle_notices(raw, source, [root])
            expanded = submit_code.canonical_oj_bundle(recovered, source, [root], root)
            link = submit_code.source_link_comment(submit_code.LIBRARY_REPOSITORY_URL)
        self.assertTrue(expanded.startswith(link))
        self.assertEqual(expanded.count(link), 1)
        self.assertLess(expanded.index(link), expanded.index('//! Guard license'))
        self.assertIn('int before;\n/*! Implementation license */\nint value = 0;', expanded)
        self.assertIn('//! Solution reference\nint main()', expanded)
        self.assertEqual(expanded.count('//! Guard license'), 1)
        self.assertLess(expanded.index('int value = 0;'), expanded.index('//! End guard license'))
        self.assertLess(expanded.index('//! End guard license'), expanded.index('//! Solution reference'))

    def test_comment_contents_do_not_become_line_or_include_directives(self) -> None:
        source = Path('/tmp/main.cpp')
        text = '''/* example:
#line 100 "not-a-real-file"
#include "missing.hpp"
*/
int main() {}
'''
        resolver = submit_code.OriginResolver(base_dir=source.parent, source=source, include_paths=[])
        self.assertEqual(submit_code.BundleDocument.parse(text, resolver=resolver).render(set(), keep_line=True), text)
        wrapped, includes = submit_code.wrap_include_directives(text)
        self.assertEqual(wrapped, text)
        self.assertEqual(includes, {})
        text = 'int main() {}\n// final note without newline'
        self.assertEqual(submit_code.collapse_blank_lines(text), text)
        self.assertEqual(submit_code.BundleDocument.parse(text, resolver=resolver).render(set(), keep_line=True), text)

    def test_preprocessor_preserves_source_comment_text_and_macro_semantics(self) -> None:
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        source = '''// 方針
#define VALUE 0 // 値の意味
#define OTHER /* 説明
続き */ 1
static_assert(VALUE == 0 && OTHER == 1);
/* 複数行


#include "missing.hpp"
*/
int main() { int /* 初期値 */ x = VALUE; return x + OTHER - 1; } // 終了
'''
        comments = submit_code.source_comments(source)
        with submit_code.CompilerWorkspace(cxx=cxx, standard='c++23', include_paths=[],
                extra_args=[], timeout=None, reporter=submit_code.Reporter()) as compiler:
            cleaned = submit_code.safe_cleanup_candidate('// library note\n' + source, compiler, comments)
            valid, stderr = compiler.validate(cleaned)
            again = submit_code.safe_cleanup_candidate(cleaned, compiler, comments)
        self.assertTrue(valid, stderr)
        self.assertEqual(submit_code.source_comments(cleaned), comments)
        self.assertEqual(again, cleaned)
        self.assertNotIn('submit_code_comment_', cleaned)

    def test_link_uses_quadmath_with_and_without_extra_compiler_arguments(self) -> None:
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        source = '''#include <quadmath.h>
int main(int argc, char **) {
  return sqrtq(__float128(argc)) == 0;
}
'''
        for extra_args in ([], ['-DLOCAL']):
            with self.subTest(extra_args=extra_args), submit_code.CompilerWorkspace(
                cxx=cxx, standard='c++23', include_paths=[], extra_args=extra_args,
                timeout=None, reporter=submit_code.Reporter(),
            ) as compiler:
                valid, stderr = compiler.validate(source)
                self.assertTrue(valid, stderr)

    def test_cleanup_preserves_float128_target_selection(self) -> None:
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        source = '''#include <bits/stdc++.h>
#if defined(__STDCPP_FLOAT128_T__) && defined(TEST_NATIVE)
#define LIBRARY_HAS_FLOAT128 1
using f128 = long double;
#else
#define LIBRARY_HAS_FLOAT128 0
using f128 = double;
#endif
#if LIBRARY_HAS_FLOAT128
#define LIBRARY_USE_QUADMATH 0
#else
#define LIBRARY_USE_QUADMATH 1
#endif
#if !LIBRARY_USE_QUADMATH
f128 native_value() { return 2; }
#endif
int main() {
#if LIBRARY_HAS_FLOAT128
  static_assert(std::is_same_v<f128, long double>);
  return native_value() != 2;
#else
  static_assert(std::is_same_v<f128, double>);
  return 0;
#endif
}
'''
        reporter = submit_code.Reporter(stream=io.StringIO())
        with tempfile.TemporaryDirectory() as directory, submit_code.CompilerWorkspace(
            cxx=cxx, standard='c++23', include_paths=[], extra_args=[],
            timeout=None, reporter=reporter,
        ) as compiler:
            safe = submit_code.safe_cleanup_candidate(source, compiler)
            self.assertIn('using f128 = long double;', safe)
            self.assertIn('using f128 = double;', safe)
            self.assertNotIn('submit_code_portable_', safe)
            self.assertEqual(submit_code.safe_cleanup_candidate(safe, compiler), safe)
            writer = submit_code.CheckpointWriter(Path(directory) / 'bundle.cpp', reporter)
            cleaned = submit_code.cleanup_text(
                safe, compiler=compiler, writer=writer, cppcheck=None,
                keep_functions=submit_code.DEFAULT_KEEP_FUNCTIONS, max_passes=1,
                safe_only=False, require_validation=True, reporter=reporter,
            )
            for extra_args in ([], ['-DTEST_NATIVE']):
                with submit_code.CompilerWorkspace(
                    cxx=cxx, standard='c++23', include_paths=[], extra_args=extra_args,
                    timeout=None, reporter=reporter,
                ) as target:
                    valid, stderr = target.validate(cleaned)
                    self.assertTrue(valid, stderr)

    def test_preprocessor_relocates_inactive_notices_and_preserves_macro_semantics(self) -> None:
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        source = '''#define VALUE 0 //! Value attribution
#define OTHER /*! Macro notice
 * More conditions.
 */ 1
#if 0
/*! Inactive branch license

 * Full disclaimer.
 */
//! Inactive reference
int invalid = ;
#endif
static_assert(VALUE == 0 && OTHER == 1);
int main() { return VALUE + OTHER - 1; }
'''
        with submit_code.CompilerWorkspace(cxx=cxx, standard='c++23', include_paths=[],
                extra_args=[], timeout=None, reporter=submit_code.Reporter()) as compiler:
            cleaned = submit_code.safe_cleanup_candidate(source, compiler)
            valid, stderr = compiler.validate(cleaned)
            again = submit_code.safe_cleanup_candidate(cleaned, compiler)
        self.assertTrue(valid, stderr)
        self.assertEqual(set(submit_code.important_comments(cleaned)),
                         set(submit_code.important_comments(source)))
        for comment in submit_code.important_comments(source):
            self.assertEqual(cleaned.count(comment), 1)
        self.assertNotIn('invalid', cleaned)
        self.assertNotIn('submit_code_comment_', cleaned)
        self.assertEqual(again, cleaned)

    def test_full_cleanup_keeps_solution_comments_and_removes_unused_library_code(self) -> None:
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        source = '''// 解法の説明
int main() {
    // 答えは 0
    return 0; // 出力の代わり
}
'''
        notice = '/*! Copyright Example\n * Permission and disclaimer.\n */'
        bundled = '// library note\nint unused_helper() {\n' + notice + '\nreturn 1;\n}\n' + source
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / 'bundle.cpp'
            output.write_text(bundled)
            reporter = submit_code.Reporter(stream=io.StringIO())
            writer = submit_code.CheckpointWriter(output, reporter)
            with submit_code.CompilerWorkspace(cxx=cxx, standard='c++23', include_paths=[],
                    extra_args=[], timeout=None, reporter=reporter) as compiler:
                cleaned = submit_code.cleanup_text(bundled, compiler=compiler, writer=writer,
                    cppcheck=None, keep_functions=submit_code.DEFAULT_KEEP_FUNCTIONS,
                    max_passes=2, safe_only=False, require_validation=True, reporter=reporter,
                    target_bytes=None, keep_comments=submit_code.source_comments(source))
        self.assertTrue(submit_code.source_comments(source) <= submit_code.source_comments(cleaned))
        self.assertNotIn('library note', cleaned)
        self.assertNotIn('unused_helper', cleaned)
        self.assertEqual(cleaned.count(notice), 1)

    def test_preprocessor_uses_real_system_headers(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        reporter = submit_code.Reporter()
        source = '''// removed comment
// https://github.com/miscalculation53/library/tree/wip/ds/segtree.hpp
#include <bits/stdc++.h>
#if __cplusplus >= 202302L
int main() { return 0; }
#else
int invalid = ;
#endif
'''
        with submit_code.CompilerWorkspace(
            cxx=cxx,
            standard="c++23",
            include_paths=[],
            extra_args=[],
            timeout=None,
            reporter=reporter,
        ) as compiler:
            cleaned = submit_code.safe_cleanup_candidate(source, compiler)
            valid, stderr = compiler.validate(cleaned)
        self.assertTrue(valid, submit_code.first_error(stderr))
        self.assertIn("int main()", cleaned)
        self.assertNotIn("invalid", cleaned)
        self.assertNotIn("removed comment", cleaned)
        self.assertIn(submit_code.LIBRARY_REPOSITORY_URL, cleaned)
        self.assertNotIn("tree/wip/ds/segtree.hpp", cleaned)
        self.assertIn("#include <bits/stdc++.h>", cleaned)

    def test_compiler_unused_macro_warning_is_enabled(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''#include <bits/stdc++.h>
#define SUBMIT_CODE_UNUSED_MACRO 1
int main() { return 0; }
'''
        with submit_code.CompilerWorkspace(
            cxx=cxx,
            standard="c++23",
            include_paths=[],
            extra_args=[],
            timeout=None,
            reporter=submit_code.Reporter(),
        ) as compiler:
            warnings = compiler.compiler_warnings(source)
        self.assertIn("SUBMIT_CODE_UNUSED_MACRO", warnings)
        self.assertIn("[-Wunused-macros]", warnings)

    def test_compiler_unused_function_warning_is_enabled(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''#include <bits/stdc++.h>
namespace {
int unused_function() { return 1; }
}
int main() { return 0; }
'''
        with submit_code.CompilerWorkspace(
            cxx=cxx,
            standard="c++23",
            include_paths=[],
            extra_args=[],
            timeout=None,
            reporter=submit_code.Reporter(),
        ) as compiler:
            warnings = compiler.compiler_warnings(source)
        self.assertIn("unused_function", warnings)
        self.assertIn("[-Wunused-function]", warnings)

    def test_anonymous_namespace_insertion_is_generic_and_idempotent(self) -> None:
        source = '''#include <bits/stdc++.h>
#define VALUE 1
using namespace std;
int helper() { return VALUE; }
signed main() { return 0; }
'''
        wrapped = submit_code.insert_anonymous_namespace(source)
        self.assertIn(
            "#define VALUE 1\nnamespace {\nusing namespace std;",
            wrapped,
        )
        self.assertIn("int helper() { return VALUE; }\n}\nsigned main()", wrapped)
        self.assertEqual(submit_code.insert_anonymous_namespace(wrapped), wrapped)

    def test_anonymous_namespace_ignores_late_conditional_include(self) -> None:
        source = '''#include <bits/stdc++.h>
using namespace std;
int helper() { return 1; }
#ifdef LOCAL
#include <local_debug.hpp>
#endif
int main() { return helper(); }
'''
        wrapped = submit_code.insert_anonymous_namespace(source)
        self.assertIn(
            "#include <bits/stdc++.h>\nnamespace {\nusing namespace std;",
            wrapped,
        )
        self.assertIn("#endif\n}\nint main()", wrapped)

    def test_anonymous_namespace_preserves_standard_specializations(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''#include <limits>
template <class T> struct Number {};
namespace std {
template <class T> struct numeric_limits<::Number<T>> {
  static constexpr int digits = 7;
};
}
int unused_helper() { return 10; }
int main() { return std::numeric_limits<Number<int>>::digits - 7; }
'''
        wrapped = submit_code.insert_anonymous_namespace(source)
        self.assertIn("}\nnamespace std {", wrapped)
        self.assertEqual(submit_code.insert_anonymous_namespace(wrapped), wrapped)
        with submit_code.CompilerWorkspace(
            cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
            timeout=None, reporter=submit_code.Reporter(),
        ) as compiler:
            valid, stderr = compiler.validate(wrapped)
            self.assertTrue(valid, stderr)
            warnings = compiler.compiler_warnings(wrapped)
            self.assertIn("unused_helper", warnings)
            self.assertIn("[-Wunused-function]", warnings)

    def test_validation_checks_linker_errors(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = "int missing();\nint main() { return missing(); }\n"
        with submit_code.CompilerWorkspace(
            cxx=cxx,
            standard="c++23",
            include_paths=[],
            extra_args=[],
            timeout=None,
            reporter=submit_code.Reporter(),
        ) as compiler:
            valid, _ = compiler.validate(source)
        self.assertFalse(valid)

    def test_checkpoint_writer_keeps_a_submission_under_the_limit(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "bundle.cpp"
            output.write_text("short\n")
            writer = submit_code.CheckpointWriter(
                output, submit_code.Reporter()
            )
            writer.current = output.read_text()
            writer.preserve_below = 10
            self.assertFalse(writer.save("larger", "too long here\n"))
            self.assertEqual(output.read_text(), "short\n")
            self.assertTrue(writer.save("smaller", "ok\n"))
            self.assertEqual(output.read_text(), "ok\n")

    def test_checkpoint_writer_preserves_both_default_milestones(self):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / 'bundle.cpp'
            writer = submit_code.CheckpointWriter(output, submit_code.Reporter(stream=io.StringIO()))
            writer.current = 'x' * 140000
            writer.preserve_below = 65536
            self.assertTrue(writer.save('priority', 'x' * 131071))
            self.assertEqual(writer.reached_limits, {131072})
            self.assertFalse(writer.save('too large for priority', 'x' * 131072, force=True))
            self.assertTrue(writer.save('secondary', 'x' * 65535))
            self.assertEqual(writer.reached_limits, {131072, 65536})
            self.assertFalse(writer.save('too large for secondary', 'x' * 65536, force=True))
            self.assertEqual(output.stat().st_size, 65535)
            self.assertEqual(submit_code.checkpoint_limits(None), ())
            self.assertEqual(submit_code.checkpoint_limits(100000), (100000,))

    def test_priority_checkpoint_is_verified_before_the_secondary_limit_is_met(self):
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        source = '// ' + 'c' * 80000 + '\nconstexpr char payload[]="' + 'x' * 70000 + '";\n'
        source += "int main(){return payload[0] != 'x';}\n"
        reporter = submit_code.Reporter(stream=io.StringIO())
        with tempfile.TemporaryDirectory() as directory, submit_code.CompilerWorkspace(
                cxx=cxx, standard='c++23', include_paths=[], extra_args=[], timeout=None,
                reporter=reporter) as compiler:
            writer = submit_code.CheckpointWriter(Path(directory) / 'bundle.cpp', reporter)
            writer.current = source
            writer.preserve_below = 65536
            result = submit_code.try_size_checkpoint(source, compiler=compiler, writer=writer,
                reporter=reporter, limit=131072)
            self.assertIsNotNone(result)
            self.assertLess(writer.size(result), 131072)
            self.assertGreaterEqual(writer.size(result), 65536)
            self.assertEqual(writer.reached_limits, {131072})
            self.assertTrue(compiler.validate_submission(result)[0])

    def test_cleanup_uses_the_verified_partial_result_when_fast_cleanup_needs_more_work(self):
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        source = '// ' + 'x' * 300 + '\nint main() { return 0; }\n'
        partial = '// ' + 'x' * 100 + '\nint main(){return 0;}\n'
        reporter = submit_code.Reporter(stream=io.StringIO())
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / 'bundle.cpp'
            writer = submit_code.CheckpointWriter(output, reporter)
            writer.current = source
            writer.preserve_below = 40
            def partial_cleanup(*args, **kwargs):
                writer.save('verified partial result', partial)
                return None
            with submit_code.CompilerWorkspace(cxx=cxx, standard='c++23', include_paths=[],
                    extra_args=[], timeout=None, reporter=reporter) as compiler:
                with patch.object(submit_code.bundle_fast, 'try_cleanup', side_effect=partial_cleanup):
                    result = submit_code.cleanup_text(source, compiler=compiler, writer=writer,
                        cppcheck=None, keep_functions=submit_code.DEFAULT_KEEP_FUNCTIONS, max_passes=1,
                        safe_only=False, require_validation=True, reporter=reporter, target_bytes=40)
            self.assertEqual(result.strip(), 'int main(){return 0;}')
            self.assertLess(output.stat().st_size, 40)

    def test_fast_checkpoint_is_published_before_additional_cleanup(self):
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        checkpoint = 'int unused_after_fast(){return 7;}\nint main(){return 0;}\n'
        source = '// ' + 'x' * 300 + '\n' + checkpoint
        limit = len(checkpoint.encode()) + 1
        saved = []
        reporter = submit_code.Reporter(stream=io.StringIO())
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / 'bundle.cpp'
            class RecordingWriter(submit_code.CheckpointWriter):
                def save(self, stage, value, **options):
                    changed = super().save(stage, value, **options)
                    if changed:
                        saved.append(output.read_text())
                    return changed
            writer = RecordingWriter(output, reporter)
            writer.current = source
            writer.preserve_below = limit
            def fast_cleanup(*args, **kwargs):
                writer.save('verified fast checkpoint', checkpoint)
                return checkpoint
            with submit_code.CompilerWorkspace(cxx=cxx, standard='c++23', include_paths=[],
                    extra_args=[], timeout=None, reporter=reporter) as compiler:
                with patch.object(submit_code.bundle_fast, 'try_cleanup', side_effect=fast_cleanup) as fast:
                    result = submit_code.cleanup_text(source, compiler=compiler, writer=writer,
                        cppcheck=None, keep_functions=submit_code.DEFAULT_KEEP_FUNCTIONS, max_passes=1,
                        safe_only=False, require_validation=True, reporter=reporter, target_bytes=limit)
                self.assertTrue(compiler.validate(result)[0])
            fast.assert_called_once()
            self.assertEqual(saved[0], checkpoint)
            self.assertGreater(len(saved), 1)
            self.assertNotIn('unused_after_fast', result)
            self.assertLess(len(saved[-1].encode()), len(saved[0].encode()))
            self.assertEqual(output.read_text(), result)

    def test_cleanup_continues_when_input_already_meets_target(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''#include <bits/stdc++.h>

int unused_after_checkpoint() { return 1; }

int unused_cycle_right(int);
int unused_cycle_left(int x) {
  return x ? unused_cycle_right(x - 1) : 0;
}
int unused_cycle_right(int x) {
  return x ? unused_cycle_left(x - 1) : 0;
}

struct UsedInitializer {
  constexpr UsedInitializer() {}
};
constexpr UsedInitializer used_initializer;

int selected_overload(int x) { return x; }
double selected_overload(double x) { return x; }


int main() {
  return  selected_overload(1) - 1 ;
}
'''
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "bundle.cpp"
            output.write_text(source)
            writer = submit_code.CheckpointWriter(
                output, submit_code.Reporter()
            )
            writer.current = source
            writer.preserve_below = 10_000
            with submit_code.CompilerWorkspace(
                cxx=cxx,
                standard="c++23",
                include_paths=[],
                extra_args=[],
                timeout=None,
                reporter=submit_code.Reporter(),
            ) as compiler:
                cleaned = submit_code.cleanup_text(
                    source,
                    compiler=compiler,
                    writer=writer,
                    cppcheck=None,
                    keep_functions=set(),
                    max_passes=1,
                    safe_only=False,
                    require_validation=True,
                    reporter=submit_code.Reporter(),
                    target_bytes=10_000,
                )
            written = output.read_text()
        self.assertNotIn("unused_after_checkpoint", cleaned)
        self.assertNotIn("unused_cycle_left", cleaned)
        self.assertNotIn("unused_cycle_right", cleaned)
        self.assertIn("return  selected_overload(1) - 1 ;", cleaned)
        self.assertLess(len(cleaned), len(source))
        self.assertEqual(written, cleaned)

    def test_cleanup_preserves_layout_when_target_requires_removing_indentation(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = 'int main() {\n' + ' ' * 200 + 'return  0;\n}\n'
        reporter = submit_code.Reporter()
        with tempfile.TemporaryDirectory() as directory, submit_code.CompilerWorkspace(
            cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
            timeout=None, reporter=reporter,
        ) as compiler:
            output = Path(directory) / "bundle.cpp"
            writer = submit_code.CheckpointWriter(output, reporter)
            writer.current = source
            writer.preserve_below = 80
            output.write_text(source)
            with patch.object(compiler, "uninstantiated_template_functions", return_value=[]), \
                 patch.object(compiler, "compiler_warnings", return_value=""), \
                 patch.object(compiler, "ipa_unused_functions", return_value=[]):
                cleaned = submit_code.cleanup_text(
                    source, compiler=compiler, writer=writer, cppcheck=None,
                    keep_functions=set(), max_passes=1, safe_only=False,
                    require_validation=True, reporter=reporter, target_bytes=80,
                )
            self.assertGreaterEqual(output.stat().st_size, 80)
            self.assertEqual(output.read_text(), cleaned)
            self.assertIn('\n' + ' ' * 200 + 'return  0;\n', cleaned)
            self.assertEqual(submit_code.run_command([str(compiler.executable)]).returncode, 0)

    def test_cleanup_rechecks_declarations_after_removing_recursive_groups(self) -> None:
        original_declarations = submit_code.unreferenced_declaration_candidates
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''struct OnlyUsedByCycle {};
int cycle(int x) { OnlyUsedByCycle value; return x ? cycle(x - 1) : 0; }
int main() { return 0; }
'''

        def cycle_candidate(text, **kwargs):
            line = next(i for i, row in enumerate(text.splitlines()) if row.startswith("int cycle("))
            return [submit_code.Removal(line, line, "unused function group (IPA)")]

        def declaration_candidates(text, names=(), macros=(), **options):
            return [] if 'int cycle(' in text else original_declarations(text, names, macros, **options)

        reporter = submit_code.Reporter()
        with tempfile.TemporaryDirectory() as directory, submit_code.CompilerWorkspace(
            cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
            timeout=None, reporter=reporter,
        ) as compiler:
            writer = submit_code.CheckpointWriter(Path(directory) / "bundle.cpp", reporter)
            writer.current = source
            with patch.object(compiler, "uninstantiated_template_functions", return_value=[]), \
                 patch.object(compiler, "compiler_warnings", return_value=""), \
                 patch.object(submit_code, "ipa_unused_candidates", side_effect=cycle_candidate), \
                 patch.object(submit_code, "unreferenced_declaration_candidates", side_effect=declaration_candidates):
                cleaned = submit_code.cleanup_text(
                    source, compiler=compiler, writer=writer, cppcheck=None,
                    keep_functions=set(), max_passes=1, safe_only=False,
                    require_validation=True, reporter=reporter,
                )
            self.assertNotIn("OnlyUsedByCycle", cleaned)
            self.assertNotIn("cycle", cleaned)
            self.assertEqual(submit_code.run_command([str(compiler.executable)]).returncode, 0)

    def test_uninstantiated_template_methods_are_removed(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''#include <bits/stdc++.h>
template <class T>
struct Box {
  T used(T x) { return x + 1; }
  T unused(T x) { return x + 2; }
  T unused_recursive(T x) { return x ? unused_recursive(x - 1) : 0; }
};
int main() {
  Box<int> box;
  return box.used(0) - 1;
}
'''
        reporter = submit_code.Reporter()
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "bundle.cpp"
            output.write_text(source)
            writer = submit_code.CheckpointWriter(output, reporter)
            writer.current = source
            with submit_code.CompilerWorkspace(
                cxx=cxx,
                standard="c++23",
                include_paths=[],
                extra_args=[],
                timeout=None,
                reporter=reporter,
            ) as compiler:
                candidates = submit_code.uninstantiated_template_candidates(
                    source,
                    compiler=compiler,
                    keep_functions=set(),
                )
                self.assertIn("unused", {candidate.name for candidate in candidates})
                self.assertIn(
                    "unused_recursive", {candidate.name for candidate in candidates}
                )
                cleaned, accepted = submit_code.reduce_unused_candidates(
                    source,
                    candidates,
                    compiler=compiler,
                    writer=writer,
                    reporter=reporter,
                )
        self.assertGreaterEqual(accepted, 2)
        self.assertIn("T used(T x)", cleaned)
        self.assertNotIn("T unused(T x)", cleaned)
        self.assertNotIn("unused_recursive", cleaned)

    def test_unused_reduction_skips_protected_source_conditionals_before_validation(self) -> None:
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        block = '#ifndef LOCAL\n#define FAST_IO\n#endif\n'
        source = block + 'int unused_helper() { return 1; }\nint main() {}\n'
        candidates = [submit_code.Removal(1, 1, 'unused macro', 'FAST_IO'),
                      submit_code.Removal(3, 3, 'unused function', 'unused_helper')]
        reporter = submit_code.Reporter(stream=io.StringIO())
        with tempfile.TemporaryDirectory() as directory, submit_code.CompilerWorkspace(
            cxx=cxx, standard='c++23', include_paths=[], extra_args=[],
            timeout=None, reporter=reporter,
        ) as compiler:
            compiler.source_conditionals = [block]
            writer = submit_code.CheckpointWriter(Path(directory) / 'bundle.cpp', reporter)
            writer.current = source
            with patch.object(compiler, 'validate', wraps=compiler.validate) as validate:
                cleaned, accepted = submit_code.reduce_unused_candidates(
                    source, candidates, compiler=compiler, writer=writer, reporter=reporter,
                )
            self.assertEqual(accepted, 1)
            self.assertIn(block, cleaned)
            self.assertNotIn('unused_helper', cleaned)
            self.assertTrue(all(compiler.preserves_source_conditionals(call.args[0])
                                for call in validate.call_args_list))

    def test_uninstantiated_template_bodies_can_be_stubbed_together(self) -> None:
        source = '''template <class T>
struct Box {
  Box() : value{} {}
  T helper(T x) { return x + 1; }
  T unused(T x) { return helper(x); }
  T value;
};
int main() { return 0; }
'''
        lines = source.splitlines(keepends=True)
        tokens = submit_code.structural_tokens(lines)
        candidates = []
        for line, name in [(2, 'Box'), (3, 'helper'), (4, 'unused')]:
            candidate = submit_code.removal_from_function_line(lines, tokens, line, "unused")
            candidates.append(submit_code.Removal(candidate.start, candidate.end, candidate.label, name))
        cleaned = submit_code.stub_uninstantiated_template_functions(
            source, [candidate for candidate in candidates if candidate is not None]
        )
        self.assertIn("T helper(T x);", cleaned)
        self.assertIn("T unused(T x);", cleaned)
        self.assertIn("Box() : value{} {}", cleaned)
        self.assertNotIn("return helper", cleaned)

    def test_unused_macro_before_standard_header_is_detected(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''#define UNUSED_BEFORE_BITS 1
#include <bits/stdc++.h>
int main() { std::cout << "UNUSED_BEFORE_BITS"; }
'''
        with submit_code.CompilerWorkspace(
            cxx=cxx,
            standard="c++23",
            include_paths=[],
            extra_args=[],
            timeout=None,
            reporter=submit_code.Reporter(),
        ) as compiler:
            candidates = submit_code.unused_candidates(
                source,
                compiler=compiler,
                cppcheck=None,
                keep_functions=set(),
                reporter=submit_code.Reporter(),
            )
        self.assertTrue(any(candidate.start == 0 for candidate in candidates))

    def test_validation_preserves_macros_before_standard_header(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''#define VALUE_BEFORE_BITS 7
#include <bits/stdc++.h>
int main() { static_assert(VALUE_BEFORE_BITS == 7); }
'''
        with submit_code.CompilerWorkspace(
            cxx=cxx,
            standard="c++23",
            include_paths=[],
            extra_args=[],
            timeout=None,
            reporter=submit_code.Reporter(),
        ) as compiler:
            valid, stderr = compiler.validate(source)
        self.assertTrue(valid, submit_code.first_error(stderr))

    def test_early_syntax_check_reuses_but_does_not_build_a_pch(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''#define VALUE_BEFORE_BITS 7
#include <bits/stdc++.h>
int main() { static_assert(VALUE_BEFORE_BITS == 7); }
'''
        with tempfile.TemporaryDirectory() as directory:
            cache = Path(directory) / "cache"
            with patch.dict(submit_code.os.environ, {"SUBMIT_CODE_CACHE_DIR": str(cache)}):
                with submit_code.CompilerWorkspace(
                    cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
                    timeout=None, reporter=submit_code.Reporter(),
                ) as compiler:
                    valid, stderr = compiler.syntax(source, build_pch=False)
                    self.assertTrue(valid, submit_code.first_error(stderr))
                    self.assertFalse(cache.exists())
                    self.assertIsNone(compiler.pch_available)
                    valid, stderr = compiler.validate(source)
                    self.assertTrue(valid, submit_code.first_error(stderr))
                    self.assertTrue(compiler.pch_output.is_file())
                with submit_code.CompilerWorkspace(
                    cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
                    timeout=None, reporter=submit_code.Reporter(),
                ) as compiler:
                    valid, stderr = compiler.syntax(source, build_pch=False)
                    self.assertTrue(valid, submit_code.first_error(stderr))
                    self.assertTrue(compiler.pch_available)

    def test_template_checkpoint_removes_unreferenced_signatures_immediately(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''template <class T>
T unused_first(T x) { return x + 1; }
template <class T>
T unused_second(T x) { return x + 2; }
int main() { return 0; }
'''
        candidates = [
            submit_code.Removal(0, 1, "unused", "unused_first"),
            submit_code.Removal(2, 3, "unused", "unused_second"),
        ]
        stubbed = submit_code.stub_uninstantiated_template_functions(source, candidates)
        target = submit_code.encoded_size(stubbed)
        saved = []

        class RecordingWriter(submit_code.CheckpointWriter):
            def save(self, stage, text, *, force=False):
                changed = super().save(stage, text, force=force)
                if changed:
                    saved.append(text)
                return changed

        reporter = submit_code.Reporter()
        with tempfile.TemporaryDirectory() as directory:
            writer = RecordingWriter(Path(directory) / "bundle.cpp", reporter)
            writer.current = source
            writer.preserve_below = target
            with submit_code.CompilerWorkspace(
                cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
                timeout=None, reporter=reporter,
            ) as compiler:
                cleaned, accepted = submit_code.reduce_template_body_candidates(
                    source, candidates, compiler=compiler, writer=writer,
                    reporter=reporter, target_bytes=target,
                )
                valid, stderr = compiler.validate(cleaned)
        self.assertTrue(valid, submit_code.first_error(stderr))
        self.assertEqual(accepted, 2)
        self.assertTrue(submit_code.below_byte_limit(saved[0], target))
        self.assertNotIn("unused_first", saved[0])
        self.assertNotIn("unused_second", saved[0])

    def test_template_checkpoint_falls_back_when_a_signature_must_remain(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        source = '''template <class T>
requires
    (sizeof(T) > 0)
T constrained_unused(T x) { return x; }
template <class T>
T other_unused(T x) { return x; }
int main() { return 0; }
'''
        # A partial declaration boundary must not leave an orphaned constraint
        # in any checkpoint, even if there are no textual uses of the name.
        candidates = [
            submit_code.Removal(3, 3, "unused", "constrained_unused"),
            submit_code.Removal(4, 5, "unused", "other_unused"),
        ]
        reporter = submit_code.Reporter()
        with tempfile.TemporaryDirectory() as directory:
            writer = submit_code.CheckpointWriter(Path(directory) / "bundle.cpp", reporter)
            writer.current = source
            with submit_code.CompilerWorkspace(
                cxx=cxx, standard="c++23", include_paths=[], extra_args=[],
                timeout=None, reporter=reporter,
            ) as compiler:
                cleaned, accepted = submit_code.reduce_template_body_candidates(
                    source, candidates, compiler=compiler, writer=writer,
                    reporter=reporter, target_bytes=100,
                )
                valid, stderr = compiler.validate(cleaned)
        self.assertTrue(valid, submit_code.first_error(stderr))
        self.assertGreater(accepted, 0)
        self.assertIn("constrained_unused(T x);", cleaned)

    def test_header_pruning_writes_only_valid_checkpoints(self) -> None:
        cxx = shutil.which("g++-15") or shutil.which("g++-14")
        if cxx is None:
            self.skipTest("GNU C++ compiler is unavailable")
        home = Path.home()
        source = home / "contest/main.cpp"
        unused = home / "library/unused.hpp"
        resolver = submit_code.OriginResolver(
            base_dir=source.parent,
            source=source,
            include_paths=[home / "library"],
        )
        bundled = (
            f'#line 1 {submit_code.json.dumps(str(source))}\n'
            "#include <iostream>\n"
            f'#line 1 {submit_code.json.dumps(str(unused))}\n'
            "/*! Copyright Example; permission and disclaimer. */\n"
            "struct NeverUsedType {};\n"
            f'#line 2 {submit_code.json.dumps(str(source))}\n'
            'int main() { std::cout << "ok\\n"; }\n'
        )
        document = submit_code.BundleDocument.parse(bundled, resolver=resolver)
        reporter = submit_code.Reporter()
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "bundle.cpp"
            writer = submit_code.CheckpointWriter(output, reporter)
            initial = document.render(set(), keep_line=True)
            writer.save("initial", initial, force=True)
            with submit_code.CompilerWorkspace(
                cxx=cxx,
                standard="c++23",
                include_paths=[],
                extra_args=[],
                timeout=None,
                reporter=reporter,
            ) as compiler:
                removed = submit_code.prune_header_origins(
                    document,
                    compiler=compiler,
                    writer=writer,
                    keep_patterns=[],
                    keep_line=True,
                    max_passes=2,
                    reporter=reporter,
                )
                valid, stderr = compiler.validate(output.read_text())
            self.assertTrue(valid, submit_code.first_error(stderr))
            self.assertIn(str(unused), removed)
            self.assertNotIn("NeverUsedType", output.read_text())
            self.assertEqual(output.read_text().count('/*! Copyright Example; permission and disclaimer. */'), 1)
            self.assertNotIn(str(home), output.read_text())


class SubmissionStampTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory(prefix="submission stamp ")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.source = self.root / "solution.cpp"
        self.output = self.root / "custom.cpp"
        self.dependency = self.root / "dependency.hpp"
        self.dependency.write_text('#pragma once\n/*! License and attribution. */\nint value = 0;\n')
        self.source.write_text('#include "dependency.hpp"\n// 解法のメモ\nint main() { return value; }\n')

    def command(self, *args):
        with patch('sys.stderr', io.StringIO()) as stderr, patch('sys.stdout', io.StringIO()) as stdout:
            result = submit_code.main(list(args))
        return result, stdout.getvalue() + stderr.getvalue()

    def test_priority_limit_can_succeed_with_the_secondary_limit_unreached(self):
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        notice = '/*! ' + 'x' * 70000 + ' */'
        self.output.write_text(notice + '\nint main(){return 0;}\n')
        result, message = self.command('cleanup', str(self.output), '--safe-only', '--cxx', cxx)
        self.assertEqual(result, 0, message)
        self.assertGreaterEqual(self.output.stat().st_size, 65536)
        self.assertLess(self.output.stat().st_size, 131072)
        self.assertIn(notice, self.output.read_text())
        self.assertIn('secondary target not reached', message)

    def expand(self):
        result, message = self.command('expand', str(self.source), '-o', str(self.output))
        self.assertEqual(result, 0, message)

    def clean(self):
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        return self.command('cleanup', str(self.output), '--safe-only', '--cxx', cxx)

    def test_cleanup_preserves_source_conditionals_and_cleans_header_conditionals(self):
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        self.dependency.write_text('''#pragma once
#ifdef LOCAL
int library_debug = 7;
#else
int value = 0;
#endif
''')
        source = '''#ifndef LOCAL
#define FAST_IO
#endif
#include "dependency.hpp"
#ifdef LOCAL
// 手元の設定
constexpr int source_mode = 2;
#elif defined(FAST_IO)
constexpr int source_mode = 1;
#else
constexpr int source_mode = 0;
#endif
int main() {
#if 0
  this branch is kept verbatim;
#else
#ifdef LOCAL
  return source_mode != 2;
#else
  return source_mode != 1;
#endif
#endif
}
'''
        for safe_only in (True, False):
            with self.subTest(safe_only=safe_only):
                self.source.write_text(source)
                self.expand()
                self.source.write_text('int main() {}\n')
                arguments = ['cleanup', str(self.output), '--cxx', cxx]
                if safe_only:
                    arguments.append('--safe-only')
                for iteration in range(2):
                    result, message = self.command(*arguments)
                    self.assertEqual(result, 0, message)
                    _, body = submit_code.SubmissionStamp.read(self.output.read_text())
                    self.assertNotIn('library_debug', body)
                    for block in submit_code.source_conditional_blocks(source, [True] * len(source.splitlines())):
                        self.assertIn(block, body)
                    self.assertNotIn('submit_code_portable_', body)
                    if iteration:
                        self.assertEqual(body, previous)
                    previous = body
                for extra_args in ([], ['-DLOCAL']):
                    with submit_code.CompilerWorkspace(
                        cxx=cxx, standard='c++23', include_paths=[], extra_args=extra_args,
                        timeout=None, reporter=submit_code.Reporter(stream=io.StringIO()),
                    ) as compiler:
                        valid, diagnostic = compiler.validate(body)
                        self.assertTrue(valid, diagnostic)

    def test_fallback_records_only_source_conditionals(self):
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        raw = '''#line 1 "dependency.hpp"
#ifdef LOCAL
int library_debug = 1;
#endif
#line 1 "solution.cpp"
#if defined(LOCAL)
int source_debug = 1;
#endif
int main() { return 0; }
'''
        metadata = {}
        bundled = submit_code.canonical_oj_bundle(raw, self.source, [self.root], self.root, metadata=metadata)
        with submit_code.CompilerWorkspace(
            cxx=cxx, standard='c++23', include_paths=[], extra_args=[],
            timeout=None, reporter=submit_code.Reporter(stream=io.StringIO()),
        ) as compiler:
            compiler.source_conditionals = metadata['source_conditionals']
            cleaned = submit_code.safe_cleanup_candidate(bundled, compiler)
            self.assertNotIn('library_debug', cleaned)
            self.assertIn('#if defined(LOCAL)\nint source_debug = 1;\n#endif', cleaned)
            self.assertEqual(submit_code.safe_cleanup_candidate(cleaned, compiler), cleaned)
            self.assertTrue(compiler.validate(cleaned)[0])

    def test_identical_source_and_header_conditionals_keep_their_ownership(self):
        block = '#if 0\nint inactive = 1;\n#endif\n'
        self.dependency.write_text('#pragma once\n' + block)
        self.source.write_text('#include "dependency.hpp"\n' + block + 'int main() {}\n')
        result, message = self.command('expand', str(self.source), '-o', str(self.output),
                                       '-I', str(self.root))
        self.assertEqual(result, 0, message)
        result, message = self.clean()
        self.assertEqual(result, 0, message)
        self.assertEqual(self.output.read_text().count(block), 1)

    def test_unreached_size_target_is_reported_as_failure(self):
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        self.expand()
        result, message = self.command('cleanup', str(self.output), '--safe-only',
                                       '--target-bytes', '1', '--cxx', cxx)
        self.assertNotEqual(result, 0)
        self.assertIn('target not reached', message)
        self.assertGreaterEqual(self.output.stat().st_size, 1)

    def test_quick_size_checkpoint_requires_successful_linking(self):
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        source = '// ' + 'x' * 70000 + '\nint missing();\nint main(){return missing();}\n'
        self.output.write_text(source)
        result, _ = self.command('cleanup', str(self.output), '--cxx', cxx)
        self.assertNotEqual(result, 0)
        self.assertEqual(self.output.read_text(), source)

    def test_verification_tracks_source_headers_output_and_cleanup(self):
        self.expand()
        stamp, _ = submit_code.SubmissionStamp.read(self.output.read_text())
        self.assertEqual(stamp.source_digest, hashlib.sha256(self.source.read_bytes()).hexdigest())
        record = json.loads(submit_code.comment_record_path(self.output).read_text())
        self.assertEqual(record['source'], str(self.source.resolve()))
        self.assertEqual(record['input_digest'], stamp.input_digest)
        self.assertEqual(record['inputs'][str(self.dependency.resolve())],
                         hashlib.sha256(self.dependency.read_bytes()).hexdigest())
        result, message = self.clean()
        self.assertEqual(result, 0, message)
        complete = self.output.read_text()
        actual, body = submit_code.SubmissionStamp.read(complete)
        self.assertEqual(actual, stamp)
        self.assertNotIn('state=', complete.splitlines()[-1])
        self.assertTrue(complete.splitlines()[-1].startswith(
            submit_code.SUBMISSION_PREFIX + 'hash=' + stamp.source_digest[:12]))
        self.assertFalse(complete.startswith(submit_code.SUBMISSION_PREFIX))
        self.assertIn('/*! License and attribution. */', body)
        self.assertIn('// 解法のメモ', body)
        self.assertNotIn(str(self.root), complete)
        self.assertEqual(complete.count(submit_code.SUBMISSION_PREFIX), 1)

        # Repeated cleanup replaces the footer and retains the input identity.
        result, message = self.clean()
        self.assertEqual(result, 0, message)
        self.assertEqual(self.output.read_text(), complete)
        for path in [self.source, self.dependency]:
            original = path.read_text()
            path.write_text(original + '// changed\n')
            self.assertNotEqual(hashlib.sha256(path.read_bytes()).hexdigest(),
                                record['inputs'][str(path.resolve())])
            path.write_text(original)
        self.output.write_text(complete + '// edited output\n')
        with self.assertRaises(submit_code.ToolError):
            submit_code.SubmissionStamp.read(self.output.read_text())

    def test_manually_edited_bundle_cannot_retain_input_provenance(self):
        self.expand()
        self.output.write_text(self.output.read_text().replace('return value;', 'return value + 1;'))
        result, message = self.clean()
        self.assertEqual(result, 0, message)
        self.assertIn('照合情報を外します', message)
        self.assertNotIn(submit_code.SUBMISSION_PREFIX, self.output.read_text())

    def test_failed_cleanup_preserves_existing_bundle(self):
        self.source.write_text('this is invalid C++;\n')
        self.expand()
        before = self.output.read_text()
        result, _ = self.clean()
        self.assertEqual(result, 1)
        self.assertEqual(self.output.read_text(), before)
        submit_code.SubmissionStamp.read(before)

    def test_stamp_checkpoints_count_the_footer_in_the_byte_limit(self):
        stamp = submit_code.SubmissionStamp('0' * 64, '1' * 64)
        reporter = submit_code.Reporter(stream=io.StringIO())
        writer = submit_code.CheckpointWriter(self.output, reporter, stamp=stamp)
        writer.preserve_below = 65536
        small = 'x' * (65535 - writer.stamp_size)
        large = small + 'x'
        self.assertTrue(writer.below_limit(small, 65536))
        self.assertFalse(writer.below_limit(large, 65536))
        self.assertTrue(writer.save('checkpoint', small))
        self.assertEqual(self.output.stat().st_size, 65535)
        self.assertEqual(submit_code.SubmissionStamp.read(self.output.read_text()),
                         (stamp, small))
        # A final candidate over the limit preserves the checked intermediate file.
        before = self.output.read_text()
        self.assertFalse(writer.save('final', large, force=True))
        self.assertEqual(self.output.read_text(), before)
        self.assertEqual(writer.stamp_size, len(stamp.render('').encode()))

    def test_footer_round_trip_preserves_body_and_rejects_changed_id(self):
        stamp = submit_code.SubmissionStamp('a' * 64, 'b' * 64)
        for body in ['int main() {}', 'int main() {}\n', '// 解法メモ\\\nint main() {}\n', '#define END \\']:
            rendered = stamp.render(body)
            self.assertEqual(submit_code.SubmissionStamp.read(rendered), (stamp, body))
            self.assertEqual(submit_code.SubmissionStamp.detach(rendered), (body, True))
        with self.assertRaises(submit_code.ToolError):
            submit_code.SubmissionStamp.read(stamp.render('int main() {}').replace('hash=' + 'a' * 12, 'hash=' + 'c' * 12))

    def test_first_line_stamp_is_migrated_to_footer_by_cleanup(self):
        self.expand()
        stamp, body = submit_code.SubmissionStamp.read(self.output.read_text())
        old = (f'// submit-code: source={stamp.source_digest} input={stamp.input_digest} '
               f'body={hashlib.sha256(body.encode()).hexdigest()}\n' + body)
        self.output.write_text(old)
        self.assertEqual(submit_code.SubmissionStamp.read(old), (stamp, body))
        result, message = self.clean()
        self.assertEqual(result, 0, message)
        self.assertEqual(submit_code.SubmissionStamp.read(self.output.read_text())[0], stamp)
        self.assertFalse(self.output.read_text().startswith(submit_code.SUBMISSION_PREFIX))

    def test_legacy_bundle_has_no_input_provenance(self):
        self.output.write_text('int main() {}\n')
        result, message = self.clean()
        self.assertEqual(result, 0, message)
        self.assertNotIn(submit_code.SUBMISSION_PREFIX, self.output.read_text())

    def test_oj_bundle_and_fallback_outputs_can_be_verified(self):
        cxx = shutil.which('g++-15') or shutil.which('g++-14')
        try:
            executable = submit_code.discover_oj_bundle(Path(submit_code.__file__).resolve().parents[1], None)
        except submit_code.ToolError:
            self.skipTest('oj-bundle is unavailable')
        if cxx is None:
            self.skipTest('GNU C++ compiler is unavailable')
        for command in ['expand', 'bundle']:
            with self.subTest(command=command):
                with patch.object(submit_code.FastBundler, 'bundle',
                                  side_effect=submit_code.FastBundleUnsupported('test fallback')):
                    result, message = self.command(command, str(self.source), '-o', str(self.output),
                                                   '--cxx', cxx, '--oj-bundle', executable)
                self.assertEqual(result, 0, message)
                if command == 'expand':
                    result, message = self.clean()
                    self.assertEqual(result, 0, message)
                stamp, _ = submit_code.SubmissionStamp.read(self.output.read_text())
                self.assertEqual(stamp.source_digest, hashlib.sha256(self.source.read_bytes()).hexdigest())
                record = json.loads(submit_code.comment_record_path(self.output).read_text())
                self.assertEqual(record['input_digest'], stamp.input_digest)
                self.assertIn(str(self.dependency.resolve()), record['inputs'])


if __name__ == "__main__":
    unittest.main()
