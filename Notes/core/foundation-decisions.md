---
title: "Foundation: Fixed Design Decisions"
type: decision-spec
area: core
status: proposed
date: 2026-12-17
part_of: [standalone-solver-roadmap.md]
---

# Foundation

This spec traverses node 1, Foundation, of the [roadmap](./standalone-solver-roadmap.md) under the
[scope spec](./standalone-solver-scope-decisions.md), cited as "scope n". It fixes declarations (§1) and behaviour (§2),
without function bodies; the guard is shown whole, as its directives are its declaration. Toolchain claims were probed
on 2026-12-17 with MSVC 19.44, VS clang 19.1.5, CMake 3.31.6, and in WSL GCC 15.2, clang 21.1.8, CMake 4.2.3 and QEMU
10.2.1, unless marked *(unmeasured)*. The gate as a whole is *(unmeasured)*: its mechanisms were probed separately, save
the source checks, the warning plant and the lone copy on Windows clang and ARM64, which are *(unmeasured)* too.

## 1. Type Roster

```text
CMakeLists.txt, CMakePresets.json   development build: warnings, solver, tests
solver/                             CMakeLists.txt, LICENSE, THIRD_PARTY_NOTICES.md, CHANGELOG.md
  include/skeleton_solver/          version.h, strong_value.h (exactly as scope §1 declares it)
  src/                              fp_guard.h, fp_environment.h, fp_environment.cpp
tests/                              CMakeLists.txt, test_manifest.txt, test_case.h, test_case.cpp, test_main.cpp,
                                    suites.h, version_tests.cpp, fp_environment_tests.cpp, pun_check.h,
                                    pun_check_tests.cpp
  smoke/unity_smoke.cpp             the host-like translation unit
  probes/vendor_host/               CMakeLists.txt, main.cpp: a host of a copied solver/
  probes/                           pun_{good,field,parameter,missed_field}.cpp,
                                    planted_{results,faults}_{main.cpp,manifest.txt}
Scripts/                            gate.py (command and verdict), gate_toolchains.py (reach), gate_checks.py
                                    (detectors), gate_plants.py (proof that each detector fires)
targets                             skeleton_solver_core (alias skeleton_solver::core), skeleton_solver_tests,
                                    skeleton_solver_smoke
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
#pragma float_control(precise, on)
#pragma clang fp contract(off) reassociate(off)
#elif defined(_MSC_VER)
#pragma float_control(precise, on)
#pragma fp_contract(off)
#elif defined(__GNUC__)
#pragma GCC optimize("fp-contract=off", "no-fast-math")
#endif
static_assert(sizeof(0.1) == sizeof(double), "skeleton_solver: single-precision constants are not supported");
```

```cpp
namespace skeleton_solver_tests
{
struct test_context { int failures{}; };                                    // test_case.h
struct test_case { std::string name; std::function<void(test_context&)> body; };
void report_failure(test_context& context, std::string_view what,
                    std::source_location location = std::source_location::current());
[[nodiscard]] int run_tests(std::span<char* const> arguments, std::span<test_case const> cases);
void add_version_tests(std::vector<test_case>& cases);                       // suites.h
void add_fp_environment_tests(std::vector<test_case>& cases);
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

Configure presets, each with a build and a test preset of its name: schema 3, Ninja, `build/<name>`, host condition.
SAN is `-fsanitize=address,undefined -fno-sanitize-recover=all`; ARM is system `Linux`, processor `aarch64` and emulator
`qemu-aarch64;-L;/usr/aarch64-linux-gnu`; VS clang is `$env{VCINSTALLDIR}Tools/Llvm/x64/bin/clang++.exe`.

| Preset | Compiler | Beyond `Release` |
|---|---|---|
| `windows_msvc`, `windows_clang` | `cl`, VS clang | none |
| `windows_msvc_fma` | `cl` | `/EHsc /arch:AVX2 /fp:contract`, as MSVC fuses only when asked |
| `windows_clang_fma` | VS clang | `-march=x86-64-v3` |
| `windows_clang_sanitised` | VS clang | `Debug`, SAN, debug flags `-O0 -g`, runtime `MultiThreaded` |
| `linux_gcc`, `linux_clang` | `g++`, `clang++` | none |
| `linux_gcc_fma`, `linux_clang_fma` | `g++`, `clang++` | `-march=x86-64-v3` |
| `linux_clang_sanitised` | `clang++` | `Debug`, SAN |
| `linux_arm64_gcc`, `linux_arm64_clang` | `aarch64-linux-gnu-g++`, `clang++` | ARM; clang targets `aarch64-linux-gnu` |

## 2. Decisions / Specification

### Layout and build

1. **Headers are `.h` and sources `.cpp`**, the forms the repository's rules and notes tooling already read.
2. **`solver/` defines one static target, with no option, test or compile flag**: C++20 required publicly, extensions
   off, sources listed, `include/` exported. Geometry and Parcels arrive with their nodes.
3. **CMake 3.24 is the minimum in every CMake file**, for CTest's truncation control; both installed CMakes meet it, and
   3.24 itself is *(unmeasured)*.
4. **Warnings are errors in the top-level build alone**, set once ahead of `solver/` so that no host inherits them:
   `/W4 /WX /permissive-` for MSVC, else `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Werror`.
5. **`demo/` is created by node 4** *(interpretation)*, as node 1 has nothing to draw; scope 44 is enforced from now.

### Floating point

6. **`fp_guard.h` is the first directive of every library `.cpp`**; under `#pragma once` a host pragma between two
   sources of a unity build undid it on every toolchain tried.
7. **Compilation is refused for fast and finite-only maths (scope 28), x87 evaluation and single-precision constants**;
   the last two gave wrong bits through the guard, passed the canary and are detectable *(interpretation)*.
8. **What escapes the guard with no macro is refused at run time**: with FMA available, clang's `-ffp-contract=fast`,
   and its unsafe and fast models, fused through the guard, and the canary caught each.
9. **Library code never computes or classifies a `double` through a standard template or inline function**, whose
   definition escapes the guard: `std::inner_product` fused in a unity build and, by link order, in a separate one, and
   `std::isnan` failed under `-fno-honor-nans`, with the canary passing. `std::sqrt` and `std::fabs` held and are
   allowed; the node that first needs another measures it *(interpretation of scope 28)*.
10. **The guard is not popped**, for one include per source; host code after it in a unity build therefore becomes
    precise too, which the changelog's introduction tells the host.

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
13. **Its tests need no seam**: they include the private header, set the real environment, report and restore it.
    `skeleton.fp_environment.default` expects true; `.upward`, `.downward` and `.toward_zero` set that rounding and
    `.flushed` sets FTZ and DAZ separately on x64 or FPCR.FZ on ARM64, and these expect false.

### Version, changelog and notices

14. **`version.h` alone holds the version** (scope 56, 60), and `skeleton.version.consistent` holds its string equal to
    the three numbers, optionally followed by `-dev`.
15. **`solver/CHANGELOG.md` stands alone**: the policy of scope 57–61 and 69–78 in words without note references, then
    `## 0.1.0-dev` with `### API changes` (the two headers), `### Output changes` and `### Upgrade steps` (both "none").
16. **`solver/LICENSE` is a byte copy of the root's**, as scope 45 needs.
17. **`solver/THIRD_PARTY_NOTICES.md` cites the paper as the README does and says no third-party code is included yet**
    *(interpretation)*; each notice of scope 5 arrives with its routine, from that routine's licence.

### Tests

18. **There is no test framework**: §1's named cases, one process each, need no dependency and no exceptions.
19. **A test is named `skeleton.<suite>.<feature>`, plus `.<row>` for a table row**, in lower snake case;
    `test_main.cpp` gathers cases by calling the suites, with no static registration.
20. **The executable takes one argument**, `--list` or a name. Success exits 0; a failed expectation prints its
    locations, then `skeleton_solver_tests: expectation failed` as the last line, flushes and exits 1; an unknown or
    duplicate name, or any other argument list, exits 2.
21. **`tests/test_manifest.txt` is the one list of tests and known reds**, so that a lost green test is seen too: a line
    is `<name>` or `<name> known_red <repository-relative issue note>`, `#` starts a comment, and none is red yet.
22. **CTest registers each manifest line**, with a 120 s timeout, the manifest as a configure dependency and no
    expectation property, so a known red fails under plain CTest.
23. **The pun check is compile-time** (scope 68), failing with `accidental type pun` on any ordered pair that
    `is_exempt` does not specialise. Its test file proves it both ways on an aggregate wrapper, an optional,
    a `strong_value` and an exempt point; node 6 applies it to the public roster.
24. **`skeleton_solver_smoke` is one translation unit in every preset**: `<windows.h>` on Windows, scope 62's example
    macros (undefined first), public headers, scope §1's standard headers, then every library source, all with
    exceptions and RTTI off (`_HAS_EXCEPTIONS=0` on Windows). It exits 0 only if the check holds; the gate runs it,
    outside CTest.

### The gate

25. **The gate is `python Scripts/gate.py` on Windows, standard library only**: `vswhere` and `vcvars64.bat` give MSVC,
    CMake, Ninja and clang; Linux is `wsl.exe -d Ubuntu --cd <dir> --exec timeout 1800 <command>`.
26. **It tests a snapshot and deletes only `build/gate/`**: `git ls-files --cached --others --exclude-standard` over the
    two root CMake files, `LICENSE`, `solver`, `tests` and `Notes/**/ISSUE-*.md`. It reports the commit and whether
    those paths and `Scripts` are clean.
27. **A skipped platform never passes**: preflight proves each tool, WSL and `unshare -rn`, the rest still runs, and the
    last line is `PASS` (exit 0), `FAIL` (1: a check failed or a plant went undetected; outranks all), `INCOMPLETE`
    (2: names what could not run) or `PARTIAL` (3: the one optional argument, a preset's name, was run for development).
28. **All twelve presets are configured, built, tested and smoke-run**; the gate holds their names, so a deleted preset
    fails, as does a Windows clang from outside Visual Studio (SSC.D18).
29. **Results are CTest's JUnit file**, with `--no-tests=error --test-output-truncation head`: an expectation failure
    has message `Failed` and the marker as its last line; a crash, timeout or sanitizer report is anything else.
30. **A configuration holds when executable list, manifest and results have the same unique names**, each unmarked test
    passed, and each known red is an expectation failure whose issue note exists and contains its name (scope 35);
    skipped and disabled fail. It reports the count passed and the red names.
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
34. **Source checks cover the rest**: guard first; every source in the solver's list and the smoke; angle includes in
    `solver/` without dot or slash, quoted ones resolving inside it; equal licences; newest changelog heading equal to
    the version, with its three sections.
35. **Every full run proves each detector on planted scratch copies**, where a planted main and manifest replace
    the tree's, and each must fire:

    | Detector | Plant and where |
    |---|---|
    | environment test | no guard include, on the four FMA and two ARM64 presets: the default test fails |
    | ARM scan | no guard include, on the two ARM64 presets: a fused mnemonic is found |
    | refusal | no refusals: each refused row reports "not refused" |
    | judgement; red under plain CTest | planted main and manifests on MSVC, WSL GCC, QEMU GCC: each failure of 29, 30 |
    | sanitizers | planted main in both sanitised presets: heap overflow, signed overflow, each with its report |
    | pun check | on all six toolchains the good probe compiles and the three others give their diagnostic |
    | warnings; smoke | an unused variable; a `throw`, and an unparenthesised `numeric_limits<double>::min()` |
    | source checks; lone copy | one edit per check; an include from `tests/` |
    | preflight; network isolation | a nonexistent tool and distribution; only `lo` inside, more outside |

36. **`CLAUDE.md` states these commands**: the merge gate `python Scripts/gate.py`, needing `PASS` and clean; one
    configuration `python Scripts/gate.py <preset>`; by hand, in the x64 Native Tools prompt or WSL,
    `cmake --preset <preset>`, `cmake --build --preset <preset>` and
    `ctest --preset <preset> -R <filter> --no-tests=error`; and that tests use no framework and are listed in
    `tests/test_manifest.txt`, known reds included.

## 3. Deferred (explicitly out of scope)

- The solve, public structs, numeric helpers and oracle: nodes 3, 5 and 6.
- A formatter, an MSVC debug preset, clang-cl and MinGW: node 1 names none of them.

## 4. Retirement

- `CLAUDE.md`'s "There is no C++ build yet" and the README's "There is no library code or build yet".
