---
title: "Foundation: Fixed Design Decisions"
type: decision-spec
area: core
status: implementing
date: 2026-12-17
part_of: [standalone-solver-roadmap.md]
---

# Foundation

This spec traverses node 1, Foundation, of the [roadmap](./standalone-solver-roadmap.md) under the
[scope spec](./standalone-solver-scope-decisions.md), cited as "scope n". It fixes declarations (§1) and behaviour (§2),
without function bodies; the guard and the tool configurations are shown whole, as they are their own declarations.

Claims were probed on 2026-12-17 unless marked *(unmeasured)*: the guard and compilers with MSVC 19.44, VS clang
19.1.5, CMake 3.31.6, and in WSL GCC 15.2, clang 21.1.8, CMake 4.2.3 and QEMU 10.2.1; GoogleTest 1.17.0 and the
environment listener with exceptions and RTTI off on eight configurations by direct compiler calls; the runner, CMake
and CTest around GoogleTest 1.18.0 on five Windows presets with both on and on MSVC's two with both off; both LLVM tools
on Windows, where they run. *(unmeasured)*: the runner, CMake and CTest around 1.17.0, and 1.17.0 with both on; the FMA
presets, the presets' exact flags and the force-included check; the gate and `Scripts/dev.py` as wholes, though not
their mechanisms; the source checks, the warning plant, the edit hook, and the lone copy on Windows clang and ARM64.

## 1. Type Roster

```text
CMakeLists.txt, CMakePresets.json   development build: warnings, exceptions and RTTI by preset, solver, tests
.clang-format, .clang-tidy          the only configuration of either tool
solver/                             CMakeLists.txt, LICENSE, THIRD_PARTY_NOTICES.md, CHANGELOG.md
  include/skeleton_solver/          version.h, strong_value.h (exactly as scope §1 declares it)
  src/                              fp_guard.h, fp_guard_end.h, fp_environment.h, fp_environment.cpp
tests/                              CMakeLists.txt, run_suite.cmake, test_manifest.txt, build_mode_check.h,
                                    test_registry.{h,cpp}, fp_environment_scope.{h,cpp}, test_main.cpp, suites.h,
                                    version_tests.cpp, fp_environment_tests.cpp, pun_check.h, pun_check_tests.cpp
  third_party/                      CMakeLists.txt; googletest/: LICENSE, include/, src/, unmodified
  smoke/unity_smoke.cpp             the host-like translation unit
  probes/vendor_host/               CMakeLists.txt, main.cpp: a host of a copied solver/
  probes/                           pun_{good,field,parameter,missed_field}.cpp,
                                    planted_{results,faults}_{main.cpp,manifest.txt}
Scripts/dev.py                      the one command; cmake/development_flags.json is the one home of its flags
Scripts/  (modules, no command line) toolchains.py (pins, developer environment, search paths), programs.py (Refusal,
                                    bare_environment, reach), builds.py, lint.py,
                                    lint_{files,source,text_rules,tidy,value_parameters}.py, lint_waivers.py,
                                    lint_samples.py, value_parameters.py (the by-value list), lint_proof.py,
                                    gate.py (verdict), gate_checks.py (detectors), gate_plants.py (proof)
.claude/                            hooks/format-cpp.py, and settings.json registering it
targets: skeleton_solver_core (alias skeleton_solver::core), skeleton_solver_{tests,smoke,googletest}
```

```cpp
namespace skeleton_solver // version.h
{
inline constexpr int version_major = 0;
inline constexpr int version_minor = 1;
inline constexpr int version_patch = 0;
inline constexpr std::string_view version_string = "0.1.0-dev";
}
namespace skeleton_solver::detail // fp_environment.h
{
[[nodiscard]] bool is_fp_environment_supported();
}
```

```cpp
// fp_guard.h, whole. No include guard: each source of a unity build must apply it again.
#if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__)
#error "skeleton_solver: fast or finite-only floating point is not supported"
#endif
#if defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ == 2
#error "skeleton_solver: extended intermediate precision is not supported"
#endif
#if defined(__clang__)
#pragma float_control(push)
#pragma float_control(precise, on)
#pragma clang fp contract(off) reassociate(off)
#elif defined(_MSC_VER)
#pragma float_control(push)
#pragma float_control(precise, on)
#pragma fp_contract(off)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC optimize("fp-contract=off", "no-fast-math")
#endif
static_assert(sizeof(0.1) == sizeof(double), "skeleton_solver: single-precision constants are not supported");
// fp_guard_end.h, whole. No include guard: each source of a unity build gives the host its own mode back.
#if defined(__clang__) || defined(_MSC_VER)
#pragma float_control(pop)
#elif defined(__GNUC__)
#pragma GCC pop_options
#endif
```

```cpp
namespace skeleton_solver_tests
{
using test_body = std::function<void()>;                                     // test_registry.h
void add_test(std::string_view name, test_body body, std::source_location location = std::source_location::current());
[[nodiscard]] testing::AssertionResult have_same_bits(char const* left_text, char const* right_text, double left,
                                                      double right);
struct fp_environment_scope                                                  // fp_environment_scope.h
{
    std::fenv_t saved{};
    fp_environment_scope();                                                  // saves
    fp_environment_scope(fp_environment_scope const&) = delete;
    fp_environment_scope& operator=(fp_environment_scope const&) = delete;
    ~fp_environment_scope();                                                 // restores
};
void add_fp_environment_listener();
void add_version_tests();                                                    // suites.h
void add_fp_environment_tests();
template <typename To> void accept(To);                                      // pun_check.h
template <typename To, typename From>
concept list_initialises = requires(From& from) { accept<To>({from}); }
    || requires(From const& from) { accept<To>({from}); } || requires { accept<To>({std::declval<From>()}); };
template <typename Owner, std::size_t From, std::size_t To> inline constexpr bool is_exempt = false;
template <typename Owner, typename Fields> constexpr bool check_all_pairs(); // Fields is a std::tuple
}
// SKELETON_SOLVER_CHECK_FIELDS(Type, names...): binds every field, then checks every ordered pair
// SKELETON_SOLVER_CHECK_PARAMETERS(Function): checks every ordered pair of parameters
```

```python
class Waiver(NamedTuple):  # Scripts/lint_waivers.py
    path: str; check: str   # repository-relative, and one exact clang-tidy check or text rule
    line: str; reason: str  # the offending source line, stripped, and why it stands
WAIVERS: tuple[Waiver, ...] = ()
```

```text
python Scripts/dev.py format [path ...]        apply the formatter
python Scripts/dev.py lint [path ...]          formatting, text rules and clang-tidy, read-only
python Scripts/dev.py check                    before review: lint everything, and the source checks
python Scripts/dev.py configure <preset>
python Scripts/dev.py build <preset>           configures first
python Scripts/dev.py test <preset> [filter]   builds first; a filter is the leading components of a test's name
python Scripts/dev.py tooling                  the Python tooling tests
python Scripts/dev.py gate                     the merge gate
```

```yaml
# .clang-format, whole
{Language: Cpp, BasedOnStyle: LLVM, Standard: c++20, ColumnLimit: 120, IndentWidth: 4, AccessModifierOffset: -4,
 UseTab: Never, LineEnding: LF, InsertNewlineAtEOF: true, PointerAlignment: Left, QualifierAlignment: Right,
 BreakBeforeBraces: Custom, InsertBraces: true, BreakTemplateDeclarations: 'Yes', FixNamespaceComments: false,
 BreakBeforeBinaryOperators: NonAssignment, AllowShortBlocksOnASingleLine: Never, AllowShortLoopsOnASingleLine: false,
 AllowShortIfStatementsOnASingleLine: Never, AllowShortFunctionsOnASingleLine: Empty,
 BraceWrapping: {AfterCaseLabel: true, AfterClass: true, AfterControlStatement: Always, AfterEnum: false,
   AfterExternBlock: true, AfterFunction: true, AfterNamespace: true, AfterStruct: true, AfterUnion: true,
   BeforeCatch: true, BeforeElse: true, BeforeLambdaBody: false, BeforeWhile: true, SplitEmptyFunction: false,
   SplitEmptyRecord: false}, SortIncludes: CaseSensitive, IncludeBlocks: Regroup,
 IncludeCategories: [{Regex: '^".*fp_guard\.h"$', Priority: -1}, {Regex: '^"', Priority: 1},
   {Regex: '^<skeleton_solver/', Priority: 2}, {Regex: '^<gtest/', Priority: 3}, {Regex: '^<', Priority: 4}]}
```

```yaml
# .clang-tidy: Checks is '-*', 'clang-diagnostic-*' and exactly the checks named in decisions 54, 55 and 56.
# readability-identifier-naming.<Kind>Case is also lower_case, for each Kind of Namespace, Class, Struct, Union, Enum,
# EnumConstant, Concept, TypeAlias, Typedef, Function, Method, Variable, Parameter, Member, PublicMember,
# PrivateMember, ProtectedMember, ClassMember, ClassConstant, StaticConstant and GlobalConstant.
WarningsAsErrors: '*'
HeaderFilterRegex: '^$' # each header is linted as a file of its own
CheckOptions: {misc-const-correctness.AnalyzeValues: 'false', misc-const-correctness.AnalyzeReferences: 'true',
  misc-include-cleaner.IgnoreHeaders: 'gtest/.*', modernize-use-auto.MinTypeNameLength: '0',
  modernize-use-default-member-init.IgnoreMacros: 'false', modernize-use-override.IgnoreDestructors: 'false',
  modernize-use-using.IgnoreExternC: 'false', performance-for-range-copy.WarnOnAllAutoCopies: 'true',
  performance-move-const-arg.CheckTriviallyCopyableMove: 'true',
  readability-braces-around-statements.ShortStatementLines: '0', readability-function-size.StatementThreshold: 'none',
  readability-function-size.ParameterThreshold: '4', readability-function-size.NestingThreshold: '3',
  readability-identifier-naming.PrivateMemberSuffix: _, readability-identifier-naming.ProtectedMemberSuffix: _,
  readability-identifier-naming.TemplateParameterCase: CamelCase,
  readability-identifier-naming.MacroDefinitionCase: UPPER_CASE,
  readability-identifier-naming.MacroDefinitionPrefix: SKELETON_SOLVER_,
  readability-qualified-auto.AddConstToQualified: 'true'}
```

Presets: schema 3, Ninja, `build/<name>`, host condition. SAN: `-fsanitize=address,undefined -fno-sanitize-recover=all`.
ARM is `Linux`, `aarch64`, emulator `qemu-aarch64;-L;/usr/aarch64-linux-gnu`; VS clang is
`$env{VCINSTALLDIR}Tools/Llvm/x64/bin/clang++.exe`.

| Preset | Compiler | Beyond `Release`; exceptions and RTTI are off except in the last row |
|---|---|---|
| `windows_msvc`, `windows_clang`; `linux_gcc`, `linux_clang` | `cl`, VS clang; `g++`, `clang++` | none |
| `windows_msvc_fma`; `windows_clang_fma` | `cl`; VS clang | `/arch:AVX2 /fp:contract`, as MSVC fuses only when asked; `-march=x86-64-v3` |
| `windows_clang_sanitised` | VS clang | `Debug`, SAN, debug flags `-O0 -g`, runtime `MultiThreaded` |
| `linux_gcc_fma`, `linux_clang_fma` | `g++`, `clang++` | `-march=x86-64-v3` |
| `linux_clang_sanitised` | `clang++` | `Debug`, SAN |
| `linux_arm64_gcc`, `linux_arm64_clang` | `aarch64-linux-gnu-g++`, `clang++` | ARM; clang targets `aarch64-linux-gnu` |
| `windows_msvc_exceptions_rtti`, `linux_gcc_exceptions_rtti`, `windows_clang_exceptions_rtti` | `cl`, `g++`, VS clang | `SKELETON_SOLVER_EXCEPTIONS_AND_RTTI=ON`, the clang being Windows' *(interpretation of SSC.D67)* |

## 2. Decisions / Specification

### Layout and build

1. **Headers are `.h` and sources `.cpp`**, the forms the repository's rules and notes tooling already read.
2. **`solver/` defines one static target, with no option, test or compile flag**: C++20 required publicly, extensions
   off, sources listed, `include/` exported. Geometry and Parcels arrive with their nodes.
3. **CMake 3.24 is the minimum in every CMake file**, for CTest's truncation control; both installed CMakes meet it, and
   3.24 itself is *(unmeasured)*.
4. **Warnings are errors in the top-level build alone**, set once ahead of `solver/` so that no host inherits them:
   the sets of the [warning spec](./warnings-decisions.md) with `/WX` or `-Werror`, and linker warnings are fatal.
   They stay on the test files; the framework's target takes those warnings alone out of what it inherits, adds `/w`
   or `-w` (SSC.D64), and exports system headers.
5. **`demo/` is created by node 4** *(interpretation)*, as node 1 has nothing to draw; scope 44 is enforced from now.

### Floating point

6. **`fp_guard.h` is the first directive of every library `.cpp` and `fp_guard_end.h` the last**; under `#pragma once`
   a host pragma between two sources of a unity build undid the guard on every toolchain tried.
7. **Compilation is refused for fast and finite-only maths (scope 28), x87 evaluation and single-precision constants**;
   the last two gave wrong bits through the guard, passed the canary and are detectable *(interpretation)*.
8. **What escapes the guard with no macro is refused at run time**: with FMA available, clang's `-ffp-contract=fast`,
   and its unsafe and fast models, fused through the guard, and the canary caught each.
9. **Library code never computes or classifies a `double` through a standard template or inline function**, whose
   definition escapes the guard: `std::inner_product` fused in a unity build and, by link order, in a separate one, and
   `std::isnan` failed under `-fno-honor-nans`, with the canary passing. `std::sqrt` and `std::fabs` held and are
   allowed; the node that first needs another measures it *(interpretation of scope 28)*. Node 5's test of this rule
   covers ARM64 GCC at `-Os` in a unity build, where `std::inner_product` fused after a pop with the canary passing.
10. **The guard is pushed and popped within each source** (SSC.D71), so host code later in a unity build keeps its own
    floating-point mode; only a standard template shared by link order crossed that line, and no pragma reaches it.

### The environment check

11. **The check is the private `skeleton_solver::detail::is_fp_environment_supported`**, uncached, as a thread can
    change its environment; scope §1 gives it no public name, and node 6 makes it the first act of every solve.
12. **It holds only if all three probes hold**, with `one`, `half = 0x1p-53`, `next = 1 + 0x1p-52`, the smallest normal,
    `0.5`, `x = 1 + 0x1p-30` and `y = 1 + 0x1p-29` read from `volatile` locals:
    - rounding: `one + half == 1` and `next + half == 1 + 0x1p-51`, each sum stored in a `volatile` before comparing;
    - no flushing: the smallest normal times `0.5`, stored in a `volatile`, is `> 0`;
    - no fusion: `x` is read twice, into `ax` and `bx`, and `y` into `ay` and `by`, all four plain locals, and the one
      expression `ax * by - ay * bx == 0` has **no `volatile` intermediate**, which would hide fusion. Fused, it is
      non-zero, so the check is false and the solve is refused.
13. **Its tests need no seam**: they include the private header, set the real environment inside an
    `fp_environment_scope`, take the answer, and assert only after the scope has restored (SSC.D64), as decimals
    formatted under a changed mode were wrong. `skeleton.fp_environment.default` expects true; `.upward`, `.downward`
    and `.toward_zero` set that rounding and `.flushed` sets FTZ and DAZ separately on x64 or FPCR.FZ on ARM64, and
    these expect false.

### Version, changelog and notices

14. **`version.h` alone holds the version** (scope 56, 60), and `skeleton.version.consistent` holds its string equal to
    the three numbers, optionally followed by `-dev`.
15. **`solver/CHANGELOG.md` stands alone**: the policy of scope 57–61 and 69–78 in words without note references, then
    `## 0.1.0-dev` with `### API changes` (the two headers), `### Output changes` and `### Upgrade steps` (both "none").
16. **`solver/LICENSE` is a byte copy of the root's**, as scope 45 needs.
17. **`solver/THIRD_PARTY_NOTICES.md` cites the paper as the README does and says no third-party code is included yet**
    *(interpretation)*; each notice of scope 5 arrives with its routine, from that routine's licence.

### Tests

18. **The framework is GoogleTest 1.17.0, commit `52eb8108c5bdec04579160ae17225d66034bd723`, for tests alone**
    (SSC.D56, SSC.D78): `googletest/include`, `googletest/src` and the BSD-3-Clause `LICENSE` are vendored unmodified,
    held to one recorded SHA-256 and built from `gtest-all.cc` with the platform's threads; neither it nor its licence
    enters `solver/` or the smoke. It builds and runs with exceptions and RTTI off on the eight configurations measured
    (SSC.F48). The pin moves to a later release by a decision, once one meets SSC.D66 unmodified.
19. **A test is named `skeleton.<suite>.<feature>`, plus `.<row>` for a table row**, in lower snake case, and is
    registered by that whole name at run time through `add_test`: its suite is the first two components. `test_main.cpp`
    calls the suites, so nothing registers statically. `add_test` uses one fixture class for every test of a suite, as
    every test of a suite's second fixture class fails (SSC.F48).
20. **The framework is driven as follows**:
    - `test_main.cpp` initialises it, refuses any argument it did not consume with exit 2 *(unmeasured)*, installs the
      environment listener, registers through `testing::RegisterTest` and runs; the test name is what follows the suite;
    - a suite runs with `--gtest_filter`, `--gtest_output=xml:` and `--gtest_catch_exceptions=0`: with C++ exceptions
      off, default catching still turned an access violation into an ordinary failure. A failure is a `failure` element
      and a skip is `result="skipped"` on the test case;
    - *(unmeasured)* `have_same_bits` serves `EXPECT_PRED_FORMAT2`, as default comparisons held `-0.0` equal to `0.0`;
      it shows both values to 17 significant digits and both bit patterns in hexadecimal, formatted before streaming
      because `AssertionResult` drops manipulators;
    - *(unmeasured)* lint refuses its static registration (`TEST` family, instantiation), its skip, disable and
      expected-failure forms, and `EXPECT` and `ASSERT` `DOUBLE_EQ` and `FLOAT_EQ`, which allow four ULPs.
21. **`tests/test_manifest.txt` is the one list of tests and known reds**, so that a lost green test is seen too: a line
    is `<name>` or `<name> known_red <repository-relative issue note>`, `#` starts a comment, and none is red yet.
22. **CTest registers one test per suite in the manifest, so each suite is one process** (SSC.D64), through
    `cmake -P tests/run_suite.cmake`, with a 300 s timeout *(interpretation)*, the manifest as a configure dependency
    and no expectation property. The runner:
    - deletes the suite's old report before it runs the suite under the preset's emulator, narrowed by
      `SKELETON_SOLVER_TEST_FILTER` when that is set, with sanitizer exit code 86;
    - publishes the report only for exit 0 with no failure in it, or exit 1 with one, and fails in every case but the
      first, so a known red and an early exit both fail under plain CTest; a skip still passes there;
    - fails and never publishes a report with no test case, which an absent name gives at exit 0. It does not pass
      `--gtest_fail_if_no_test_selected`: 1.17.0 lacks it, and given it runs nothing and exits 0 (SSC.F48).
23. **The pun check is compile-time** (scope 68), failing with `accidental type pun` on any ordered pair that
    `is_exempt` does not specialise. Its test file proves it both ways on an aggregate wrapper, an optional,
    a `strong_value` and an exempt point; the node that lands a public type applies it to that type (SSC.D110).
24. **`skeleton_solver_smoke` proves the unity build beside a host's macros and mode, in every preset**: one translation
    unit of `<windows.h>` on Windows, scope 62's example macros undefined first (`min` and `max` on Windows alone, as
    they break libstdc++), public headers, scope §1's standard headers, then every library source, under the flags of
    every other target, with decision 12's fusion expression in host code before and after the sources. It exits 0 only
    if the check holds and those two agree; an unfiltered test operation and the gate run it, outside CTest.

### The gate

25. **The gate is `python Scripts/dev.py gate` on Windows, standard library only**: it uses the built Windows
    environment, and Linux is `wsl.exe -d Ubuntu --cd <dir> --exec timeout 1800 env -i` *(unmeasured in that form)*
    with the probed `PATH` of `/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin`, `LANG` and `TMPDIR`.
26. **It tests a snapshot and deletes only `build/gate/`**: `git ls-files --cached --others --exclude-standard` over the
    two root CMake files, `cmake`, the tool configurations, `.gitattributes`, `LICENSE`, `solver`, `tests`, every other
    C++ file and `Notes/**/ISSUE-*.md`. It reports the commit and whether those paths and `Scripts` are clean.
27. **A skipped platform never passes**: preflight proves each tool, WSL and `unshare -rn`, the rest still runs, and
    every operation's last line is `<operation>: ` and `PASS` (exit 0), `FAIL` (1: a check failed or a plant went
    undetected; outranks all) or `INCOMPLETE` (2: names what could not run or was refused), so that no partial run
    reads as the gate's.
28. **All fifteen presets are configured, built, tested and smoke-run, and `check` runs on the snapshot**; the gate
    holds each one's name and mode, so a deleted or switched preset fails, as does another Windows clang (SSC.D18).
29. **A result is a report, for the test operation and the gate alike** (SSC.D64): both delete all old reports first
    and then run CTest with `--no-tests=error --output-on-failure --test-output-truncation head`. A crash, abort, early
    exit, timeout or sanitizer stop publishes none, so it fails every test of its suite and is never a known red.
30. **A configuration holds when the executable's list, the manifest and the reports have the same unique names**, each
    unmarked test completed without failure, and each known red has a failure and an issue note that exists and
    contains its name (scope 35). A missing report or test, a skip, a disabled test and a leaked environment fail,
    marked red or not. It reports the count passed and the red names.
31. **An otherwise empty directory gets `solver/` and the vendor host** (scope 46), built on MSVC, VS clang and the four
    Linux compilers through CMake, with no build type and as `Release`, and as plain sources with one include path;
    Linux under `unshare -rn`, Windows unisolated. The host prints `supported` or `unsupported`, including the copy's
    private header by relative path until node 6 provides a solve *(interpretation)*.
32. **The host-flag matrix builds that copy as plain sources at `-O2` or `/O2`, with FMA available**:

    | Host flags | Toolchains | Required |
    |---|---|---|
    | none | all six | supported |
    | `/fp:contract`; `/fp:fast` | MSVC | supported |
    | `-ffp-contract=fast` | both GCC | supported |
    | `-ffp-contract=fast`, the deliberately fused build | all three clang | unsupported |
    | `-ffast-math` at link alone | the four Linux | unsupported |
    | `-ffast-math`; `-ffinite-math-only` | both GCC, all three clang | refused, with the guard's text |
    | `-mfpmath=387`; `-fsingle-precision-constant` | x64 GCC | refused, with the guard's text |

33. **Each ARM64 library archive fails on a fused mnemonic** (`fmadd`, `fmsub`, `fnmadd`, `fnmsub`, `fmla*`, `fmls*`,
    `fcmla`, `fmad`, `fmsb`, `fnmad`, `fnmsb`, `fnmla`, `fnmls`), an undefined `fma` or `fmaf`, or no `fmul` at all.
34. **Source checks cover the rest, and need no build**: guard first and end last; every source in the solver's list and
    the smoke; angle includes in `solver/` without dot or slash, quoted ones resolving inside it; nothing in `solver/`
    naming the framework, either tool or a suppression; the vendored digest; CMake target names in snake case; equal
    licences; newest changelog heading equal to the version, with its three sections.
35. **Every full run proves each detector on planted scratch copies**, where a planted main and manifest replace
    the tree's, and each must fire:

    | Detector | Plant and where |
    |---|---|
    | environment test; ARM scan; host's mode | neither guard include, on the four FMA and two ARM64 presets: the default test fails, and on the two ARM64 ones a fused mnemonic is found; no end include, on those six: the smoke fails |
    | refusal | no refusals: each refused row reports "not refused" |
    | judgement; plain CTest | planted main and manifests on MSVC, WSL GCC, QEMU GCC: each failure of 22, 29, 30, among them a seeded stale report, a report with no test case, `exit(0)`, `_Exit(0)`, a missing test, a skip, a fatal known red, and a green test beside a fatal one |
    | catching off | an access violation on MSVC in both modes, and a thrown exception on MSVC and GCC with both switches on, each of which default catching reports as a failure: no report |
    | environment listener | leaked rounding and flushing, one marked red, on the same three: each culprit fails and the next passes |
    | sanitizers | planted main in both sanitised presets: heap overflow, signed overflow, a fault at exit after the report, none published |
    | build mode | on all six toolchains with both off, and in the three presets with both on: each switch set against the mode, the other mode's expectation, a target without the check; a `try` with both off: each refused |
    | pun check; warnings; smoke | on all six toolchains the good probe compiles and the three others give their diagnostic; the [warning spec](./warnings-decisions.md)'s warning and linker plants; an unparenthesised `numeric_limits<double>::min()` |
    | source checks; lone copy; preflight; network isolation | one edit per check; an include from `tests/`; a nonexistent tool and distribution; only `lo` inside, more outside |
    | toolchain leak; pin; format, tidy, text rules | hostile caller variables change nothing; an Unreal, AutoSDK, `C:/Program Files/LLVM` or `/mnt` path, as text alone, refused in each place searched; another LLVM version refused; each violation in `lint_samples.py` fires by name and each conforming sample is silent, the framework's macros and registration among them; a CRLF file refused |
    | discovery; branches; waivers | configurations and an ignore file above and inside the copy: without effect or refused; code under `__linux__` reported; a stale and an ambiguous waiver and each suppression refused |

36. **`CLAUDE.md`'s Commands section is the operations of `python Scripts/dev.py` and nothing beneath them**: `check`
    before review, `test <preset> [filter]` for a verifier, `gate` with `PASS` on a clean tree for a merge. It names
    both tools, the vendored framework and the manifest with its known reds, and says no agent types a tool's flags.

### Suite integrity

37. **The whole development build is in one mode per preset: exceptions and RTTI off in twelve, both on in three**
    (SSC.D66, SSC.D67): library, framework, tests and smoke, by the top-level `SKELETON_SOLVER_EXCEPTIONS_AND_RTTI`,
    off by default and applied ahead of `solver/`. Off is `/EHs-c- /GR-`, with CMake's default `/EHsc` removed, or
    `-fno-exceptions -fno-rtti`, with `_HAS_EXCEPTIONS=0` on Windows; on is `/EHsc /GR` or `-fexceptions -frtti`.
38. **The gate proves each mode rather than trusting its flags**: the top-level build force-includes
    `tests/build_mode_check.h` with the expected mode, which refuses either switch or the MSVC library's exceptions
    against it by their predefined macros, and the gate requires both in every compile-database entry. As twelve
    presets compile every test with both off, none uses `catch`; lint refuses the `throw` and `typeid` MSVC lets by.
39. **A test that leaks a floating-point environment fails itself** (SSC.D64): at each test's end the listener compares
    rounding and the control register, less its status flags, with their values at start-up, restores, and fails the
    test with `floating-point environment leaked`.

### One command

40. **`Scripts/dev.py` is the one entry point and each operation has one form** (SSC.D61): it runs from an ordinary
    PowerShell or Git Bash with no developer prompt, takes no flag, and is told at most what to act on. The gate's
    modules have no command line. [Verification tiers](./verification-decisions.md) adds `verify`. The journal, notes
    and review scripts keep their own commands *(interpretation: SSC.D61 covers work on the code and the tooling tests)*.
41. **A filtered test judges exactly the manifest names it selects**: it builds, runs the selected suites narrowed to
    the filter, judges those names as the gate would, prints the red names, and fails when nothing is selected.
42. **Every operation builds its environment from scratch** (SSC.D60): only the Windows directories, program-file
    roots, temporary directory, processor variables and a `PATH` of System32 enter `vcvars64.bat`, found by `vswhere`
    at its fixed path, and its result is the environment. The caller's `PATH`, `INCLUDE`, `LIB`, compiler, Unreal,
    AutoSDK and LLVM variables never enter. Git is `%ProgramFiles%/Git/cmd/git.exe`.
43. **The pin is Visual Studio's `VC/Tools/Llvm/x64/bin`, exactly 19.1.5 for clang, clang-format and clang-tidy**
    (SSC.D60): each runs by absolute path, another version is `INCOMPLETE`, and moving the pin is a decision with the
    samples re-proved. MSVC and the SDK are reported, not pinned *(interpretation)*. The condition held from such an
    environment, through format, lint, configure, build and sanitised tests on Windows, and for Linux's compilers:

    | Part | Resolved |
    |---|---|
    | MSVC; LLVM, under `<VS>` = `C:/Program Files/Microsoft Visual Studio/2022/Community`, 17.14 | `<VS>/VC/Tools/MSVC/14.44.35207/bin/Hostx64/x64`; `<VS>/VC/Tools/Llvm/x64/bin`, resources `../lib/clang/19` |
    | CMake and CTest 3.31.6, Ninja 1.12.1; headers and libraries; at run time | `<VS>/Common7/IDE/CommonExtensions/Microsoft/CMake`; `<VS>/VC` and Windows Kits 10.0.26100.0; the executable and System32 alone |
    | Linux compilers, linkers, runtimes | `/usr/bin`, `/usr/lib`, `/usr/aarch64-linux-gnu` |

44. **A leak from outside the allowed roots is refused before use**: every built search path, tool, clang's resource,
    include and configuration-file report, and each CMake cache's compiler, linker and tool paths must resolve,
    junctions followed, inside Visual Studio and its installer, Windows Kits, Microsoft SDKs, Windows, Git for git
    alone, or the repository; in WSL inside `/usr` or the snapshot. An offending path is printed and never opened.

### Formatting and lint, and when each runs

45. **Both tools cover every tracked or unignored C++ file but `tests/third_party/googletest/`**, and another C++
    extension is refused. Six files are formatted but not linted, by exact name, as violating is their job: the smoke,
    the three negative pun probes and the two planted mains. `solver/` neither names nor needs either tool.
46. **The formatter reads each file on standard input, given its name, with the root configuration named by path**: an
    ancestor's `.clang-format-ignore` silently skipped a named file and did not skip standard input.
47. **The format in §1 is the house layout**: four spaces, 120 columns, braces always present and on their own lines,
    east const, no namespace-end comment, the guard's include first. It holds wherever §1's C++ is laid out otherwise.
48. **No configuration from outside the repository applies, and none beside the two root files exists**: both tools are
    given theirs by path, clang gets `--no-default-config`, and any other configuration or ignore file in the tree
    fails. Left to discovery, both tools were disabled by a file one directory above.
49. **clang-tidy needs no build or compile database**: each `.cpp`, and each header as a file of its own, is analysed
    with fixed flags for `x86_64-pc-windows-msvc` and `aarch64-pc-windows-msvc`: C++20, the repository's includes,
    vendored headers as system ones, the [warning spec](./warnings-decisions.md)'s clang set, `-x c++-header` for a
    header, and exceptions and RTTI off. `fp_guard_end.h` is analysed after `fp_guard.h`, as it pops its push. That, and
    linting a test file with RTTI off, are *(unmeasured)*.
50. **Platform-conditional code cannot silently escape clang-tidy**: a preprocessor branch holding code that neither
    target compiles is `skeleton-unreached-branch` and stands only by a waiver. Formatting and text rules read every
    branch, and a Linux-only branch has no analysis beyond them.
51. **A deviation is one entry in `Scripts/lint_waivers.py`**, outside the source so that `solver/` names no tool: one
    file, one check, one line and a reason. An entry that matches no line, or two, fails, and every run prints the
    entries. Compiler errors, formatting and suppressions cannot be waived.
52. **Every suppression in source is refused, as `skeleton-suppression`**: `NOLINT` in any form, `clang-format off`,
    IWYU pragmas, suppression attributes, analyser-detecting macros, and any pragma but `#pragma once` outside
    `fp_guard.h` and `fp_guard_end.h`, which alone carry no include guard.
53. **A `skeleton-` rule is lint's own text rule**, for what clang-tidy 19 has no check for: it reads code with
    comments and literals blanked, unless the rule is about comments. 20, 50, 52 and 54 to 56 declare them all. A rule
    that proves noisy is retired by a decision, never waived repeatedly (SSC.D67).
54. **A machine owns these rules whole, and no reviewer looks for them**:
    - clang-format: layout, CPS.R42 east const, and CPS.R24 braces with `readability-braces-around-statements`;
    - CPS.R3 `readability-identifier-naming`; R4 `modernize-use-using`; R13 `modernize-use-nullptr`;
      R14 `cppcoreguidelines-avoid-const-or-ref-data-members` (also refusing const members, which are unassignable);
      R15 `modernize-use-override`; R20 `readability-const-return-type`; R26 `cppcoreguidelines-pro-type-const-cast`;
      R34 `modernize-avoid-bind`; R39 `readability-qualified-auto`; R45 `performance-move-const-arg` and warnings;
      R46 `skeleton-implicit-capture` (`[&]`, `[=]`); R17 `skeleton-forced-inline`, waived only with a profile;
    - LE.R23 `readability-function-size`; CSAFE.R2 `skeleton-new-delete`, `cppcoreguidelines-no-malloc`; CSAFE.R11 as
      R45; decision 19 `skeleton-static-registration`; scope 13's exceptions and RTTI, the compiler under lint's flags.
55. **A machine owns these rules in part, and a reviewer looks only for what is left**; a rule in neither 54 nor this
    table stays wholly the reviewers':

    | Rule | Enforced by | Left to review |
    |---|---|---|
    | CPS.R62 naming (scope 62) | `readability-identifier-naming`; `skeleton-file-name` (snake-case files and directories) | type-kind prefixes, verbs |
    | CPS.R64 naming (scope 62) | `readability-identifier-naming`; `skeleton-file-name` (snake-case files and directories) | whether privacy is earned |
    | CPS.R65 host macro names | `skeleton-host-macro-name` (scope 62's list unqualified; `::min` and `::max` unparenthesised) | other hosts' macros |
    | CPS.R5; R7 and LE.R21 includes | source checks; `misc-include-cleaner`, `readability-duplicate-include` | host types; forward declaration |
    | CPS.R8 includes | source checks; `misc-include-cleaner`, `readability-duplicate-include` | weight |
    | CPS.R16 enums | `skeleton-enum-class` | bitmask operators |
    | CPS.R19 variadics; R27 one declaration | `cert-dcl50-cpp`; `readability-isolate-declaration` | undefined declarations; members and globals |
    | CPS.R21 member initialisers; R35 braces | `modernize-use-default-member-init`; `modernize-use-designated-initializers` | whether a list was needed; default-then-poke |
    | CPS.R23 five parameters; R28 bool parameter | `readability-function-size`; `skeleton-bool-parameter` (named ones) | the params struct; unnamed parameters |
    | CPS.R30 integer types; R33 concepts; CPS.R38, R40, R43 auto and const | `google-runtime-int`; `modernize-use-constraints`; `modernize-use-auto`, `performance-for-range-copy`, `misc-const-correctness`, `readability-make-member-function-const`, `readability-non-const-parameter` | where width matters; SFINAE beyond `enable_if`; other visible types; deliberate copies; returns by reference |
    | CPS.R53, R54 comments | `skeleton-section-comment` (ruled, region); `skeleton-commented-code` (ends `;`, `{`, `}`) | other wordings |
    | CPS.R61, LE.R15 library calls; LE.R16 dead code | `modernize-use-ranges`, `readability-use-anyofallof`; `misc-unused-alias-decls`, `misc-unused-parameters`, `misc-unused-using-decls`, `readability-redundant-declaration`, compiler warnings | hand-rolled loops, ties; unused public code |
    | CPS.R71 explicit constructors; CSAFE.R1, R5, R12 lifetimes | `google-explicit-constructor`; `clang-analyzer-cplusplus.InnerPointer`, `bugprone-dangling-handle`, `readability-redundant-smartptr-get`, `bugprone-use-after-move` | the strong type's form; containers, other `.get()`, other paths |
    | CSAFE.R9 static state; R13 namespaces | `cppcoreguidelines-avoid-non-const-global-variables`, `skeleton-mutable-static` (static, `thread_local`); `skeleton-anonymous-namespace` | state behind pointers; the file namespace's name |
    | CSAFE.R15 strict doubles; R17 maths | `skeleton-float-type` (`float`, `long double` in `solver/`), `performance-type-promotion-in-math-fn`; `skeleton-platform-math` (R17's functions) | semantics; the one home |
    | CSAFE.R19 ties (scope 31); R21 ambient state | `skeleton-unstable-sort` (the standard sorts in `solver/`); `skeleton-ambient-header` (clock, random, locale, thread), `cert-msc50-cpp` | tie-breaks; addresses |
    | CSAFE.R23 conversions; CSAFE.R24 bounded loops | `bugprone-narrowing-conversions`, `bugprone-implicit-widening-of-multiplication-result`, `bugprone-misplaced-widening-cast`, `bugprone-too-small-loop-variable`, `google-readability-casting`; `bugprone-infinite-loop`, `clang-analyzer-security.FloatLoopCounter` | range checks; every bound |
    | CT.R6, R7; R11; R13 | `skeleton-hidden-tolerance`, `skeleton-hidden-red` (20's forms); `skeleton-test-seam` (R13's names, `FRIEND_TEST`) | other comparisons, pinned wrong output, other seams |
    | CSAFE.R25 by-value parameters | `skeleton-value-parameter` (the list below) | types off the list, as CSAFE.R25 words them |

    The by-value list (SSC.D122) exists so that a parameter of a listed type is refused by one rule and judged by no
    reviewer. `Scripts/value_parameters.py` alone holds it, and reviewers cite it. It stops at two words, so a longer
    type, such as a segment or ray, stays with the reviewers. Samples and waivers are as for the other text rules.
    The rule also lists every `enum class` and every alias of a listed type or of a `strong_value` over one, and
    refuses `T const*` for a listed `T`, `char const*` excepted; it reads one file, so an alias declared in another
    file is not seen, and reviewers cover it.

56. **These are enabled for named defect classes, with compiler warnings**:

    | Defect | Checks |
    |---|---|
    | undefined values and operations | `clang-analyzer-core.{BitwiseShift,CallAndMessage,DivideZero,NullDereference,StackAddressEscape,UndefinedBinaryOperatorResult,uninitialized.Assign,uninitialized.UndefReturn}`, `cppcoreguidelines-pro-type-member-init`, `bugprone-return-const-ref-from-parameter` |
    | discarded or dead results | `clang-analyzer-deadcode.DeadStores`, `bugprone-{standalone-empty,unused-return-value,inaccurate-erase}` |
    | wrong arithmetic; misread conditions; unchecked or lost values; disagreeing declarations | `bugprone-{incorrect-roundings,integer-division,sizeof-container}`; `bugprone-{assert-side-effect,assignment-in-if-condition,chained-comparison,suspicious-semicolon}`, `misc-redundant-expression`; `bugprone-{optional-value-conversion,unchecked-optional-access}`, `cppcoreguidelines-slicing`; `readability-inconsistent-declaration-parameter-name` |
    | unity-build, inclusion and macro collisions | `bugprone-{macro-parentheses,suspicious-include}`, `google-build-using-namespace`, `misc-definitions-in-headers`, `skeleton-pragma-once` |

57. **No other check is enabled**: in particular none that wants anonymous namespaces (against CSAFE.R13) or `std::min`
    for a comparison (against CSAFE.R16), and no analyser leak check, which false-fired inside the framework's
    registration and adds nothing while `new` is refused.
58. **`Scripts/lint_samples.py` is the one machine-readable list of what lint owns**: each entry has the rule's serial
    or defect, its check, a violating sample and any conforming one, and a check or text rule without a firing sample
    fails the gate.
59. **Line endings are LF in the index and in this Windows checkout**: `.gitattributes`'s `eol=lf` overrode the
    installed `core.autocrlf=true` on checkout, lint refuses a CRLF file, and `format` writes LF.
60. **A hook formats as agents write**: after a `Write` or `Edit` of a C++ file it runs `dev.py format` on that file
    alone and hands a refusal back to the agent; what a shell command wrote is caught by `check`.
61. **`check` passes before review** (SSC.D59, SSC.D60): it builds nothing and reports the commit and whether the tree
    is clean. An implementer returns a draft or revision only with its `PASS` on a clean commit, and the lead
    dispatches no reviewer without it.

### Standing texts

62. **The implementing change makes these edits**, so that no text sends an agent to a tool's flags or spends a
    reviewer on what a machine owns:

    | Text | Edit |
    |---|---|
    | `CLAUDE.md`, Commands | becomes 36's; the no-build, tooling-test, CMake-path and compiler-path lines give way, keeping the bans on the `clang` on `PATH` and on changing that install |
    | `Notes/_schema.md`, Evidence | a `verified_by` filter is one that `dev.py test <preset> <filter>` accepts |
    | `cpp-style`, `cpp-safety`, `cpp-testing`, openings | layout and what `Scripts/lint_samples.py` lists belong to `dev.py check`; the rules' texts stay for writers |
    | `cpp-implementer`; both reviewers | the re-read list of mechanical rules and the formatter bullet become `dev.py check`; "Checks you ran" records its last line; "report what lint would refuse" and the style reviewer's formatting section become: raise nothing `check` owns, and judge what is left and each new waiver's reason |
    | `cpp-verifier`; `standing-cpp-team`, order of work | builds and tests by `dev.py build`, `test` and `gate` alone, recording their last lines, never `format`; each draft and revision carries `check: PASS` before review, which still precedes the build |
    | `Notes/core/_index-core.md`, this spec's line | "test harness" becomes "tests, formatting, lint, the one command" |

## 3. Deferred (explicitly out of scope)

- The solve, public structs, numeric helpers and oracle: nodes 3, 5 and 6.
- An MSVC debug preset, clang-cl and MinGW, which node 1 does not name; formatting Python or CMake, and lint with Linux
  headers, which need another tool or a sysroot, the user's decision.

## 4. Retirement

- `CLAUDE.md`'s "There is no C++ build yet", the README's "There is no library code or build yet", and any standing
  instruction to type CMake, CTest, compiler, formatter, lint or unittest flags, as decision 62 lists.
