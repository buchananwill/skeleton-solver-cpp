---
title: "LLVM 22 Toolchain: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-18
part_of: [foundation-decisions.md, lint-decisions.md]
verified_by: []
---

# LLVM 22 Toolchain

This component of roadmap node 1, Foundation, moves the pinned LLVM from Visual Studio 2022's 19.1.5 to the official
LLVM 22.1.8 on Windows and in WSL Ubuntu (SSC.D173, SSC.D174), so that a query-based clang-tidy check can be added the
day one is wanted. It amends the [foundation](./foundation-decisions.md), [lint](./lint-decisions.md) and
[verification](./verification-decisions.md) specs, cited as "foundation n", "lint n" and "verification n". It fixes
declarations (§1) and behaviour (§2), without function bodies. §5 records what the user settled and §6 the evidence.
**LLVM 22.1.8 is installed (SSC.F85), and the spec's review ran its tools (SSC.D198)**; what no run has yet shown is
marked *(unmeasured)*.

## 1. Type Roster

**The pinned release**, tag `llvmorg-22.1.8` of `llvm/llvm-project`, published 2026-06-16:

```text
Windows x64   clang+llvm-22.1.8-x86_64-pc-windows-msvc.tar.xz   862,053,924 bytes
              sha256 d96c2cc1736f4eb7fa43cb9bbdf56d93551a9ae0a9aadb9c99c3c3b2b712a234
              into   C:/Toolchains/llvm-22.1.8
Linux x64     LLVM-22.1.8-Linux-X64.tar.xz                      1,938,859,476 bytes
              sha256 df0e1ecf16caf3489a272a5eea4eec9b0d82878f6477fa309504f918a0006384
              into   /usr/local/lib/llvm-22.1.8
signatures    <archive>.sig, by FFB3 3689 80F3 E6BB 5737 145A 316C 56D0 64CA CBA5 (Douglas Yung),
              a key of https://releases.llvm.org/release-keys.asc
```

**`Scripts/toolchains.py`**

```python
LLVM_VERSION = "22.1.8"                                       # was: "19.1.5"
WINDOWS_LLVM = Path(rf"C:\Toolchains\llvm-{LLVM_VERSION}")    # was: Visual Studio's VC/Tools/Llvm/x64
LINUX_LLVM = f"/usr/local/lib/llvm-{LLVM_VERSION}"            # new: Linux's clang was not pinned
LLVM_VARIABLE = "SKELETON_SOLVER_LLVM"                        # the host's pinned root, given to CMake alone
VISUAL_STUDIO_LLVM = Path("VC") / "Tools" / "Llvm"            # under the installation: another LLVM
OTHER_LINUX_LLVM = "/usr/lib/llvm-"                           # how the path of a distribution's LLVM starts

def allowed_roots(installation: Path) -> tuple[Path, ...]: ...  # gains WINDOWS_LLVM
def checked_without_other_llvm(bare: Mapping[str, str], built: Mapping[str, str], installation: Path,
                               roots: Sequence[Path]) -> dict[str, str]: ...  # refuses a path off the roots
def refuse_other_llvm(path: str, others: Sequence[str]) -> None: ...
def require_toolset_headers(reported: Sequence[str], environment: Mapping[str, str]) -> None: ...
```

**`Scripts/cmake_cache.py`**

```python
CXX_COMPILER = "CMAKE_CXX_COMPILER"                             # the cache entry that holds the compiler
COMPILER_RECORD = "CMakeCXXCompiler.cmake"                      # under CMakeFiles/<version>/

def recorded_compilers(directory: Path) -> list[str]: ...       # each record's CMAKE_CXX_COMPILER, "" where it sets none
```

**`Scripts/sessions.py`** and **`Scripts/pin_checks.py`** (amended by SSC.D225 and SSC.D233: these were declared in
`builds.py`, which keeps the operations; `Session` and the programs that run for it, on Windows or in WSL, moved
beneath the checks into `sessions.py`, and the checks hold what only they call)

```python
# sessions.py
def is_clang(session: Session) -> bool: ...
def pinned_llvm_root(session: Session) -> str: ...               # the one dispatch on the host; CMake's variable and the compiler derive from it
def run_in_wsl(command: Sequence[str | Path]) -> Done: ...      # a `toolchains.Run` for WSL

# pin_checks.py
def expected_compiler(session: Session) -> str | None: ...     # None where the preset is not clang
def held_tools(session: Session, cache: Path) -> list[HeldTool]: ...   # refuses a tool outside the roots
def needs_fresh_configure(session: Session, cache: Path, held: Sequence[HeldTool]) -> bool: ...
def require_linux_clang(session: Session) -> None: ...
```

**`Scripts/lint_tidy.py`**

```python
CUSTOM_CHECKS_FLAG = "--experimental-custom-checks"            # on every clang-tidy run
CONFIGURATION_ERROR = "clang-tidy-config"                      # an error under this name refuses the file's analysis
```

**`Scripts/lint.py`**

```python
def assumed_name(root: Path, relative: str) -> Path: ...       # the formatter's name for standard input
```

**`CMakePresets.json`**, the hidden presets `windows_llvm` and `linux_llvm`, and each preset whose `inherits` changes:

```json
{"name": "windows_llvm", "hidden": true,
 "cacheVariables": {"CMAKE_CXX_COMPILER": "$env{SKELETON_SOLVER_LLVM}/bin/clang++.exe"}},
{"name": "linux_llvm", "hidden": true,
 "cacheVariables": {"CMAKE_CXX_COMPILER": "$env{SKELETON_SOLVER_LLVM}/bin/clang++"}},
{"name": "windows_clang", "inherits": ["windows_host", "windows_llvm"]},
{"name": "windows_clang_fma", "inherits": ["windows_host", "windows_llvm", "x86_64_v3"]},
{"name": "windows_clang_sanitised", "inherits": ["sanitised", "windows_host", "windows_llvm"]},
{"name": "linux_clang", "inherits": ["linux_host", "linux_llvm"]},
{"name": "linux_clang_fma", "inherits": ["linux_host", "linux_llvm", "x86_64_v3"]},
{"name": "linux_clang_sanitised", "inherits": ["sanitised", "linux_host", "linux_llvm"]},
{"name": "linux_arm64_clang", "inherits": ["linux_host", "linux_llvm", "arm64"]}
```

`windows_llvm` was `vs_clang`, and `linux_llvm` was `clang` with the compiler `/usr/bin/clang++`. Every other key of
these presets stands, and `windows_clang_exceptions_rtti` follows `windows_clang`.

**`CMakeLists.txt`**, at the root

```cmake
# cmake/sanitizer_runtime.cmake, included by the root (amended by SSC.D225 and SSC.D233); the DLL's place is found once.
function(skeleton_solver_find_sanitizer_runtime resource_directory)
# Two targets of one directory share a copy, as file(COPY) leaves a file there with the same timestamp.
function(skeleton_solver_deploy_sanitizer_runtime target)
```

**`tests/CMakeLists.txt`**

```cmake
# was: "decomposes into|names provided|number of identifiers"
expect_pun_probe(pun_missed_field fails "decomposes into|names were provided|names provided|number of identifiers")
skeleton_solver_deploy_sanitizer_runtime(skeleton_solver_tests)
skeleton_solver_deploy_sanitizer_runtime(skeleton_solver_smoke)
```

**`.clang-tidy`**, only the key that changes:

```yaml
CheckOptions:
  misc-const-correctness.AnalyzePointers: 'false'     # new; every other option stands
```

**The form of a custom check in `.clang-tidy`**, for the first one; this job adds none:

```yaml
Checks: >-
  -*,
  <the existing names, as they stand>,
  custom-<name>
WarningsAsErrors: '*'
HeaderFilterRegex: '^$'
CheckOptions: {<the existing options, as they stand>}
CustomChecks:
  - Name: <name>
    Query: |
      match <matcher>.bind("<id>")
    Diagnostic:
      - {BindName: <id>, Message: <message>, Level: Warning}
```

## 2. Decisions / Specification

### The release and its install

1. **The pin is exactly 22.1.8**, the last 22.x release published by 2026-12-18.
2. **Both hosts take LLVM's own release archive**, so that Windows and Linux run one version: Ubuntu's `clang-22` is
   22.1.2, and a distribution's package moves with the distribution.
3. **The Windows installer and winget are never used**, as either can overwrite `C:/Program Files/LLVM` or edit `PATH`
   (SSC.F39).
4. **Each install is §1's archive, whole and unmodified, unpacked into §1's directory after its SHA-256 and signature
   both matched**: the install is done and recorded (SSC.F85), and an existing install is never written over.
5. **The WSL install is owned by root and writable by root alone.**
6. **Only administrators, SYSTEM and the user's account can write to `C:/Toolchains` and what is beneath it**, by a
   rule set on that directory without inheritance from the drive, as others could otherwise replace a pinned tool.
   SSC.D186 names administrators and that account, and the install has SYSTEM beside them.
7. **Neither install touches a `PATH`, the registry, a link in a directory that is on a `PATH`, or
   `C:/Program Files/LLVM`**, and Visual Studio's LLVM and Ubuntu's LLVM stay installed and unused.
8. **No operation of `Scripts/dev.py` downloads or installs**: the install is one act under SSC.D174, and a missing
   install is `INCOMPLETE` by its path.

### What moves

9. **clang, clang-format, clang-tidy, LLD, LLVM's binary tools and the sanitizer runtimes all come from the pin**, as
   one release is one thing to reason about. clang-format moves because foundation 43 pins it with the others.
10. **MSVC 14.44, the Windows SDK 10.0.26100, Visual Studio's CMake and Ninja, GCC and GNU ld stay as they are**, and
    the presets keep the three absolute compiler paths that `fix/reconfigure-refusal` gives MSVC, GCC and the cross GCC.
11. **All eight clang presets build with 22.1.8 and none keeps clang 19 or 21** (SSC.D195). The fifteen presets keep
    their names.
12. **`Scripts/toolchains.py` is the one home of the version and both paths, and `builds.run_cmake` alone puts the
    host's root in `SKELETON_SOLVER_LLVM`**:
    - the caller's value is never read;
    - neither `Toolchain.environment` nor a WSL stage other than CMake holds the variable;
    - `ReconfigureTest` expands it for each preset's host, as `builds.run_cmake` gives it.
13. **Linux x64 and the ARM64 cross build use the one x64 install**, which keeps Ubuntu's libstdc++, libgcc and GNU
    ld, and for ARM64 the cross GCC's headers and libraries in `/usr/aarch64-linux-gnu`. CMake caches the release's
    `ld.lld` as `CMAKE_LINKER`, which the driver does not use.

### Pin and reach checks

14. **Every Windows operation refuses, as `INCOMPLETE`, a clang, clang-format or clang-tidy that is not at the pinned
    path and exactly 22.1.8.**
15. **The Windows allowed roots gain `C:/Toolchains/llvm-22.1.8` alone**, not its parent.
16. **The built Windows environment drops every search-path entry inside Visual Studio's LLVM**, which `vcvars64.bat`
    puts first on `PATH` when that component is installed.
17. **A configured clang preset's compiler in each `CMakeFiles/<version>/CMakeCXXCompiler.cmake` and in its cache must
    each resolve, links followed, to the pinned one, or the preset is `INCOMPLETE`**, as is one with no such record:
    CMake builds with the recorded compiler, and a reconfigure can change the cache's alone (SSC.F89).
18. **No cached tool and no path that clang reports may resolve inside another LLVM**, although those lie inside
    allowed roots: `<VS>/VC/Tools/Llvm` on Windows, and `/usr/lib/llvm-*` in WSL. This is checked on what CMake writes,
    for every preset.
19. **Before a Linux clang preset configures, its clang passes the checks that Windows clang passes**: exactly 22.1.8,
    and the resource and search paths of `x86_64-linux-gnu` and `aarch64-linux-gnu` inside `/usr` with links followed.
    `check` and `lint` still need no WSL.
20. **A configuration file in clang's report is refused, on either host**, as a file beside the compiler would change
    every build; neither archive carries one.
21. **Every MSVC toolset directory that clang reports is under `VCToolsInstallDir`**, as a clang outside Visual Studio
    could otherwise add another installed toolset, which the roots allow.
22. **A clang preset's existing build directory is configured with `cmake --fresh` where its recorded or cached
    compiler is missing or, resolved with links followed, is not the pinned one resolved**:
    - resolved paths are compared, as CMake writes one path in more than one spelling;
    - its cached paths first pass the allowed roots, and an old cache is not refused for naming another LLVM inside
      them;
    - a cache that fails the roots, as one with a bare `clang++` does, stays refused and is deleted by hand;
    - a record with no compiler line, or an empty one, is a missing recorded compiler (amended by SSC.D233), and so is
      configured with `--fresh`;
    - changing the compiler of an existing cache instead loses cache variables and could drop the sanitizer flags
      *(unmeasured)*.
23. **The tooling tests prove each new refusal as text alone**: another version on each host, each other LLVM, a
    configuration file, another toolset, a recorded compiler that differs from the cache's, and a hostile caller's
    `SKELETON_SOLVER_LLVM`, which changes nothing.

### Windows with MSVC's headers and the sanitizer runtimes

24. **LLVM 22 uses the Visual Studio 2022 headers and SDK already in use**: both lint targets resolve to MSVC 14.44 and
    SDK 10.0.26100, and the Windows presets prove the builds *(unmeasured)*.
25. **`windows_clang_sanitised` keeps ASan with UBSan and the static C runtime, `MultiThreaded`**: the Windows x64
    release carries both sanitizers' runtimes and the thunk for that C runtime.
26. **A sanitised Windows clang build copies `clang_rt.asan_dynamic-x86_64.dll` at configure, ~~once for each output
    directory of an executable~~ one copy for each output directory** (amended by SSC.D225), as clang 22 links ASan as
    that DLL whatever the C runtime:
    - `tests/CMakeLists.txt` calls `skeleton_solver_deploy_sanitizer_runtime` for its two executables, and the list of
      every other executable target, present or later, calls it for its own; the functions are in
      `cmake/sanitizer_runtime.cmake`, and `file(COPY)` itself leaves a file already in the directory with the same
      timestamp (amended by SSC.D233: no global property keeps a list), so two executables of one directory make two
      calls and one copy; `SanitizerRuntimeTest` polices the calls, and proves that over a scratch project, as it
      proves that configure fails where the DLL is absent;
    - whether the build has the sanitizer is read from `CMAKE_CXX_FLAGS`, once at the root;
    - the DLL comes from the resource directory of the compiler in use, found once at the root, and configure fails if
      it is absent;
    - it is never a step after each link, where two parallel links would write one DLL.
27. **Nothing is added to the `PATH` of a built program**, so foundation 43's run-time rule holds: the copied DLL's
    imports are in System32 on this machine, `VCRUNTIME140.dll` through the Visual C++ redistributable and not Windows.
28. **A measurement delegate shows that both sanitised presets' flags detect before unit 2 closes** *(unmeasured)*:
    - its scratch script builds a heap overflow and a signed overflow with the presets' own flags, and each must be
      reported with a non-zero exit, as a runtime that does nothing would pass every green test;
    - its record is `Saved/Reviews/feature-standalone-solver/llvm-22-proofs.md`, and unit 3's gate keeps the permanent
      plants.

### clang-format

29. **`lint.assumed_name` gives `root / relative / <base name>`**, which names no existing file, as `relative` is a
    file, and keeps the base name and extension. clang-format 22, unlike 19, applies an ancestor's
    `.clang-format-ignore` to standard input when the assumed name is an existing file, and then exits 0 with no
    output, which `format` would write over the file.
30. **An empty output for a non-empty file is a refusal and is never written.**
31. **`.clang-format` stands unchanged**: 22 reads `SortIncludes: CaseSensitive` as 19 does, without a warning.
32. **The house layout is unchanged and the job has no reformatting commit**: 22 changed none of 125 files.

### clang-tidy

33. **The 77 enabled checks keep their names**: all are in 22.1.8, and the three that were renamed (`cert-dcl50-cpp`,
    `cert-msc50-cpp`, `google-readability-casting`) remain as aliases.
34. **Of the defaults that 22 changed, only `misc-const-correctness.AnalyzePointers` is held back, at `'false'`**, as
    its pointee finding fired under 22's default. The others are taken, `std::span` as a handle class among them, so
    **the new `bugprone-dangling-handle` finding on a span over a temporary is accepted as a new class of finding**,
    worth having because a span is a borrowed form that this library uses.
35. **Every sample is re-proved on 22.1.8**: each check and text rule fires by name and each conforming sample is
    silent (lint 58).
36. **A tooling test runs `--verify-config` on the root configuration and tolerates only an unknown `custom-<name>`
    whose `<name>` `CustomChecks` declares**: that operation calls every custom check unknown, and 22 otherwise ignores
    an unknown check or option without a word.
37. **The text rules stay text rules in this job**, and lint 53's "clang-tidy 19 has no check for" becomes "clang-tidy
    had no check for when the rule was written".

### Query-based custom checks

38. **Lint passes `--experimental-custom-checks` on every clang-tidy run from this job on**, as the feature is still
    experimental in 22, and without the flag 22 ignores the checks silently.
39. **Adding a custom check needs three things and no upgrade or code in lint**: a lint decision, §1's form with the
    name at the end of the existing `>-` list and `CustomChecks` after `CheckOptions`, and firing and silent samples.
    Only the firing sample catches a `BindName` that binds nothing.
40. **A custom check is a match with at least one `Warning` and no fix-it**, and each later pin re-proves it by samples.
41. **`lint_tidy.tidy_findings` refuses whenever clang-tidy's output holds a `clang-tidy-config` error, whatever else
    it found**: that error names no file, so beside a waived finding it would otherwise end in `PASS`.
42. **The tooling tests prove the mechanism now, with scratch configurations**: a custom check fires by its name
    through lint's own invocation, and an unparsable query planted beside a waived finding never gives `PASS`.

### What a new compiler requires and may not change

43. **The missed-field probe's pattern gains `names were provided` and keeps its other alternatives for GCC and
    MSVC**: clang 22 says "binds to 3 elements, but only 2 names were provided", on which all eight clang presets would
    otherwise fail at configure. Foundation 23's words stand.
44. **No flag, warning, check or option is dropped to get LLVM 22 green**:
    - a new diagnostic is fixed in the code;
    - a false positive is rewritten where that is no worse, and is otherwise a waiver under lint 51;
    - the `clang-analyzer-core.StackAddressEscape` at `tests/fp_environment_tests.cpp:43` on `feature/boundary-stage`
      is such a false positive, dealt with by whichever of node 6 and this job merges second;
    - anything else is a recorded decision under warnings 2 or lint 51 and 57.
45. **No expected result moves**: an output bit or manifest result that differs under 22 is a defect to find, and no
    oracle file is exported or edited by this job.
46. **The vendored GoogleTest stays unmodified**: if 22 cannot build it, the job returns that to the lead. It passes a
    syntax-only compile, and its build is *(unmeasured)*.
47. **A measurement delegate re-measures the guard on all three clang 22 targets before unit 2 closes**:
    - its scratch script shows that foundation 32's clang rows give their required answers and that the three options
      of foundation 8 are still caught at run time *(unmeasured)*, as clang 20 changed `-ffp-model=fast`;
    - its record is `Saved/Reviews/feature-standalone-solver/llvm-22-proofs.md`.

### Placement and closing

48. **The job starts after `fix/reconfigure-refusal` and `feature/demo-drawing` have merged**, the fix as this job
    builds on it and the drawing as a branch in flight when the user held the job back (SSC.D173, SSC.D180). It is the
    last job of unit 2 and does not wait for node 6.
49. **Its loop is `check`, `tooling` and `test windows_clang_sanitised`, and once before the closing run it runs
    `test linux_clang_sanitised` and `configure linux_arm64_clang`**, as the loop never reaches the WSL paths. It has
    no closing run of its own: unit 2's one `verify all` closes both, so the fifteen presets are certified once, on
    22.1.8.
50. **A change of a toolchain pin closes on `verify all`**, which verification 4 now says beside a flag or a preset.

### Standing texts

51. **The implementing change makes these edits**, and leaves every other dated measurement on 19.1.5 as the record it
    is:

    | Text | Edit |
    |---|---|
    | Foundation §1, the `Scripts/` module list | gains `sessions.py` and `pin_checks.py` (amended by SSC.D225 and SSC.D233) |
    | Foundation §1, presets | "VS clang" and `clang++` become "the pinned clang" in the table, the sentence that defines VS clang becomes the text below, and `.clang-tidy` takes §1's key |
    | Foundation 28, 31 | "another Windows clang" becomes "another clang on either host"; "VS clang" becomes "the pinned clang" |
    | Foundation 35 | the cell beside "toolchain leak; pin; format, tidy, text rules" becomes the text below |
    | Foundation 43 | its text and its table become the text and rows below |
    | Foundation 44 | the roots gain decision 15's, and decisions 18 and 20 join the refusals |
    | Lint 46 | the whole decision becomes the text below |
    | Lint 49, 53 | the flag of decision 38; the words of decision 37 |
    | Verification 4 | "or a pinned toolchain" joins its list |
    | `CLAUDE.md`, Commands, approved by the user (SSC.D199) | "Visual Studio 2022's clang-format and clang-tidy" becomes "the pinned LLVM 22.1.8's clang-format and clang-tidy"; `verify all`'s list gains "or a toolchain pin"; the WSL line says its clang is the pinned install; both bans stand |
    | Roadmap node 1 | "Visual Studio's clang" becomes "the pinned clang", made by the lead |

    Foundation §1's sentence under the presets:

    ```markdown
    ARM is `Linux`, `aarch64`, emulator `/usr/bin/qemu-aarch64;-L;/usr/aarch64-linux-gnu`; `cl` is
    `$env{VCToolsInstallDir}bin/Hostx64/x64/cl.exe`, `g++` is `/usr/bin/g++`, `aarch64-linux-gnu-g++` is
    `/usr/bin/aarch64-linux-gnu-g++`, and the pinned clang is `$env{SKELETON_SOLVER_LLVM}/bin/clang++.exe` on Windows
    and `$env{SKELETON_SOLVER_LLVM}/bin/clang++` on Linux.
    ```

    Foundation 35's cell:

    ```markdown
    hostile caller variables change nothing; an Unreal, AutoSDK, `C:/Program Files/LLVM`, Visual Studio LLVM,
    `/usr/lib/llvm-*` or `/mnt` path, as text alone, refused in each place searched; another LLVM version on either
    host, a configuration file in clang's report, another MSVC toolset and a recorded compiler that is not the pin, each
    refused; each violation in `lint_samples.py` fires by name and each conforming sample is silent, the framework's
    macros and registration among them; a CRLF file refused
    ```

    Foundation 43:

    ```markdown
    43. **The pin is LLVM's own 22.1.8 release, at `C:/Toolchains/llvm-22.1.8` on Windows and
        `/usr/local/lib/llvm-22.1.8` in WSL, for clang, clang-format, clang-tidy, LLD, LLVM's binary tools and the
        sanitizer runtimes** (SSC.D60, SSC.D173, SSC.D174): each runs by absolute path, `builds.run_cmake` gives CMake
        the host's root, another version is `INCOMPLETE`, and moving the pin is a decision with the samples re-proved.
        MSVC and the SDK are reported, not pinned *(interpretation)*. The condition held from such an environment,
        through format, lint, configure, build and sanitised tests on Windows, and for Linux's compilers, on 2026-12-17
        with 19.1.5. The table is what held then, except LLVM's row and the DLL at run time, which are of 2026-12-18
        with 22.1.8, before any configure or build:

        | Part | Resolved |
        |---|---|
        | MSVC, under `<VS>` = `C:/Program Files/Microsoft Visual Studio/2022/Community`, 17.14 | `<VS>/VC/Tools/MSVC/14.44.35207/bin/Hostx64/x64` |
        | LLVM 22.1.8 | `C:/Toolchains/llvm-22.1.8/bin` and, in WSL, `/usr/local/lib/llvm-22.1.8/bin`; resources `../lib/clang/22` |
        | CMake and CTest 3.31.6, Ninja 1.12.1; headers and libraries | `<VS>/Common7/IDE/CommonExtensions/Microsoft/CMake`; `<VS>/VC` and Windows Kits 10.0.26100.0 |
        | at run time | the executable, the ASan DLL beside it in a sanitised Windows clang build, and System32 alone |
        | GCC, GNU linkers, Linux's C and C++ runtimes | `/usr/bin`, `/usr/lib`, `/usr/aarch64-linux-gnu` |
    ```

    Lint 46:

    ```markdown
    46. **The formatter reads each file on standard input under an assumed name that names no file, with the root
        configuration named by path**: an ancestor's `.clang-format-ignore` silently skipped a named file, and
        clang-format 22 applies it to standard input too where the assumed name is an existing file.
    ```

## 3. Deferred (explicitly out of scope)

- The first custom check, and moving any text rule to one: each is its own lint decision when wanted.
- LLVM 23 and later: 22 stands although 23.1.8 is current (SSC.D195), and a later move is a decision.
- A fresh configure for MSVC and GCC presets whose compiler moves: this job moves clang's alone, although MSVC's path
  carries its toolset's version and has the same hazard.
- Lint with Linux headers: foundation §3 leaves it to the user, and this install does not change that.
- clangd, editor integration and the other programs in the archives: nothing here runs them.
- An install operation or any provisioning of other machines: there is one development machine and no hosted CI.
- The Windows on ARM release: ARM64 Windows is a lint target alone and needs no runtime.
- Sanitised builds that catch C++ exceptions (SSC.F40): no preset needs one, and 22 is not assumed to cure it.

## 4. Retirement

- Visual Studio's LLVM as the pin: the path in `toolchains.resolve`, the comment that its release is the pin, the
  hidden preset `vs_clang` and the test `test_tools_are_visual_studio_s_by_absolute_path`.
- Ubuntu's unpinned `/usr/bin/clang++` and the hidden preset `clang` that names it.

## 5. Settled questions

None is open. The user settled this spec's three questions as recommended (SSC.D195, confirming SSC.D180):

1. **No preset keeps Visual Studio's clang 19 or Ubuntu's clang 21.**
2. **The two install locations and their privileges stand as §1 has them**, with Windows write access restricted as
   decision 6 says (SSC.D186).
3. **22 stands although LLVM 23.1.8 is current.**

## 6. Evidence

Read on 2026-12-18. Both archives were hashed, verified and installed (SSC.F85), and the spec's review then ran the
installed tools without a build (SSC.D198).

- **Release:** [the 22.1.8 release](https://github.com/llvm/llvm-project/releases/tag/llvmorg-22.1.8) gives the
  assets, their digests and the two ways to verify (GPG `.sig`, GitHub attestation `.jsonl`). Both digests of §1
  matched and both signatures were good. `gh` is not installed here, so the attestations were not checked.
- **Installer:** [LLVM's CMakeLists](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/llvm/CMakeLists.txt)
  sets `CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL`, `CPACK_NSIS_MODIFY_PATH` and the name and registry key `LLVM`.
- **Review's runs:** lint of 120 files gave no finding on either target, 271 samples passed with this spec's
  configuration, and syntax checks of 51 sources with the warning set failed only on decision 43's probe. 22 reported
  a span over a temporary where 19 did not, and an unparsable query beside a waived finding gave `PASS`. Its analyser
  also loads three new core checkers that the configuration does not name.
- **Windows archive:** it holds clang, clang-format, clang-tidy, LLD, `clang_rt.asan_dynamic` (DLL and library), both
  ASan runtime thunks and both `ubsan_standalone` libraries. A dry-run link took the DLL and the static-runtime thunk.
  [The release script](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/llvm/utils/release/build_llvm_release.bat)
  runs the x64 runtime tests, less a named list of known failures.
- **ASan on Windows:** the MSVC driver at
  [22.1.8](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/clang/lib/Driver/ToolChains/MSVC.cpp) always
  links `asan_dynamic`, where
  [19.1.5](https://github.com/llvm/llvm-project/blob/llvmorg-19.1.5/clang/lib/Driver/ToolChains/MSVC.cpp) linked
  `asan` for the static C runtime.
  [The manual](https://releases.llvm.org/22.1.0/tools/clang/docs/AddressSanitizer.html) supports Windows 8.1 and
  later, and calls that port less well supported than the others.
- **MSVC:** `yvals_core.h` of 14.44.35207 refuses clang older than 19.
  [MSVC compatibility](https://releases.llvm.org/22.1.0/tools/clang/docs/MSVCCompatibility.html) promises no list of
  SDK versions, so the SDK rests on decision 24's run.
- **Linux archive:** it holds ASan and UBSan for x64 and none for ARM64, whose presets use neither. Its clang needs
  glibc 2.34, libstdc++'s `GLIBCXX_3.4.30`, zlib and libgcc, all present (glibc 2.43, libstdc++ 16). Every include and
  installation directory it reported for both targets is inside `/usr`.
- **Custom checks:** [their document at 22.1.8](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/clang-tools-extra/docs/clang-tidy/QueryBasedCustomChecks.rst)
  and [at 23.1.8](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.8/clang-tools-extra/docs/clang-tidy/QueryBasedCustomChecks.rst)
  both call them experimental behind the flag, and promise stability for neither configuration nor matchers.
  [The source](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/clang-tools-extra/clang-tidy/ClangTidy.cpp)
  registers them only under it.
- **clang-tidy:** [22's notes](https://releases.llvm.org/22.1.0/tools/clang/tools/extra/docs/ReleaseNotes.html)
  introduce custom checks and the aliases.
  [misc-const-correctness](https://releases.llvm.org/22.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/misc/const-correctness.html)
  gives `AnalyzePointers` the default true. The 77 names were compared with 22.1.8's list of checks and analyser
  checkers.
- **clang-format:** [its driver at 22.1.8](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/clang/tools/clang-format/ClangFormat.cpp)
  calls `isIgnored` on the assumed name, which is false for a path that is no regular file; 19.1.5's did not call it.
  With decision 29's name all 125 files formatted byte-identical and an ancestor's ignore file had no effect.
- **Floating point:** [clang 20's notes](https://releases.llvm.org/20.1.0/tools/clang/docs/ReleaseNotes.html) change
  `-ffp-model=fast`. Under 22 fast and finite-only maths were refused with the guard's text, and foundation 8's three
  options still fused on all three targets.
- **This machine:** `vsdevcmd/ext/clang_cl.bat` prepends Visual Studio's LLVM to `PATH`; WSL has GCC 15 alone for both
  Linux targets; `apt` offers clang 22.1.2.
