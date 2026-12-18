---
title: "LLVM 22 Toolchain: Fixed Design Decisions"
type: decision-spec
area: core
status: proposed
date: 2026-12-18
part_of: [foundation-decisions.md, lint-decisions.md]
---

# LLVM 22 Toolchain

This component of roadmap node 1, Foundation, moves the pinned LLVM from Visual Studio 2022's 19.1.5 to the official
LLVM 22.1.8 on Windows and in WSL Ubuntu (SSC.D173, SSC.D174), so that a query-based clang-tidy check can be added the
day one is wanted. It amends the [foundation](./foundation-decisions.md), [lint](./lint-decisions.md) and
[verification](./verification-decisions.md) specs, cited as "foundation n", "lint n" and "verification n". It fixes
declarations (§1) and behaviour (§2), without function bodies. §5 puts to the approver what is the user's to decide,
and §6 holds the evidence. **No LLVM 22 program was run**: what only a run can show is marked *(unmeasured)*.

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
LLVM_VARIABLE = "SKELETON_SOLVER_LLVM"                        # the pinned root, given to CMake on each host
VISUAL_STUDIO_LLVM = Path("VC") / "Tools" / "Llvm"            # under the installation: another LLVM
OTHER_LINUX_LLVM = "/usr/lib/llvm-"                           # how the path of a distribution's LLVM starts

class Toolchain(NamedTuple):                                  # its fields stand, and it gains, last:
    llvm: Path                                                # the pinned Windows root

def allowed_roots(installation: Path) -> tuple[Path, ...]: ...  # gains WINDOWS_LLVM
def without_other_llvm(environment: Mapping[str, str], installation: Path) -> dict[str, str]: ...
def require_pinned_llvm(path: str, others: Sequence[str]) -> None: ...  # refuses a path in another LLVM
def require_toolset_headers(reported: Sequence[str], environment: Mapping[str, str]) -> None: ...
```

**`Scripts/builds.py`**, **`Scripts/lint_tidy.py`** and **`Scripts/lint.py`**

```python
def is_clang(session: Session) -> bool: ...
def expected_compiler(session: Session) -> str | None: ...     # None where the preset is not clang
def needs_fresh_configure(session: Session, cache: Path) -> bool: ...
def require_linux_clang(session: Session) -> None: ...

CUSTOM_CHECKS_FLAG = "--experimental-custom-checks"            # lint_tidy.py: on every clang-tidy run

def assumed_name(root: Path, relative: str) -> Path: ...       # lint.py: the formatter's name for standard input
```

**`CMakePresets.json`**, the two hidden presets that the eight clang presets inherit:

```json
{"name": "windows_llvm", "hidden": true,
 "cacheVariables": {"CMAKE_CXX_COMPILER": "$env{SKELETON_SOLVER_LLVM}/bin/clang++.exe"}},
{"name": "linux_llvm", "hidden": true,
 "cacheVariables": {"CMAKE_CXX_COMPILER": "$env{SKELETON_SOLVER_LLVM}/bin/clang++"}}
```

`windows_llvm` was `vs_clang`, and `linux_llvm` was `clang` with the compiler `clang++`.

**The root `CMakeLists.txt`**

```cmake
# Where the build is Windows clang with the address sanitizer, copies that compiler's ASan DLL beside the target.
function(skeleton_solver_deploy_sanitizer_runtime target)
```

**`.clang-format`** and **`.clang-tidy`**, only the keys that change:

```yaml
SortIncludes: {Enabled: true, IgnoreCase: false}      # was: CaseSensitive, deprecated in 22
CheckOptions:
  misc-const-correctness.AnalyzePointers: 'false'     # new; every other option stands
```

**The form of a custom check**, for the first one; this job adds none:

```yaml
Checks: '..., custom-<name>'            # the existing list, which gains the prefixed name
CustomChecks:
  - Name: <name>                        # without the prefix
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
3. **The Windows installer and winget are never used**: the installer's directory and registry key are both `LLVM`, it
   uninstalls before installing and it offers to edit `PATH`, any of which endangers `C:/Program Files/LLVM`
   (SSC.F39).
4. **An archive is unpacked only after both its checks pass**: its SHA-256 equals §1's, and `gpg --verify` against a
   scratch keyring holding LLVM's published keys gives `VALIDSIG` with §1's fingerprint. The digest is required beside
   the signature because the GitHub release is not immutable.
5. **Each archive is unpacked whole and unmodified, its one top directory becoming §1's install directory**, and an
   existing directory of that name is never written over.
6. **The WSL install is owned by root and writable by root alone**, so it is unpacked as root without the archive's
   recorded owners.
7. **Neither install touches a `PATH`, the registry, a link in a directory that is on a `PATH`, or
   `C:/Program Files/LLVM`**, and Visual Studio's LLVM and Ubuntu's LLVM stay installed and unused.
8. **No operation of `Scripts/dev.py` downloads or installs**: the install is one act under SSC.D174, and a missing
   install is `INCOMPLETE` by its path.

### What moves

9. **clang, clang-format, clang-tidy, LLD, LLVM's binary tools and the sanitizer runtimes all come from the pin**, as
   one release is one thing to reason about. clang-format moves because foundation 43 pins it with the others.
10. **MSVC 14.44, the Windows SDK 10.0.26100, Visual Studio's CMake and Ninja, GCC and GNU ld stay as they are.**
11. **All eight clang presets build with 22.1.8 and none keeps clang 19 or 21**, subject to question 1 of §5. The
    fifteen presets keep their names.
12. **`Scripts/toolchains.py` is the one home of the version and both paths**: `cmake` gets the host's root in
    `SKELETON_SOLVER_LLVM`, set by the operation and never read from the caller.
13. **Linux x64 and the ARM64 cross build use the one x64 install**, which keeps Ubuntu's libstdc++, libgcc and GNU
    ld, and for ARM64 the cross GCC's headers and libraries in `/usr/aarch64-linux-gnu`; the release's own libc++ and
    LLD are not selected there *(unmeasured)*.

### Pin and reach checks

14. **Every Windows operation refuses, as `INCOMPLETE`, a clang, clang-format or clang-tidy that is not at the pinned
    path and exactly 22.1.8.**
15. **The Windows allowed roots gain `C:/Toolchains/llvm-22.1.8` alone**, not its parent.
16. **The built Windows environment drops every search-path entry inside Visual Studio's LLVM**, which `vcvars64.bat`
    puts first on `PATH` when that component is installed.
17. **A clang preset's configured compiler must resolve to the pinned one**, links followed, or the preset is
    `INCOMPLETE`.
18. **No cached tool and no path that clang reports may resolve inside another LLVM**, although those lie inside
    allowed roots: `<VS>/VC/Tools/Llvm` on Windows, and `/usr/lib/llvm-*` in WSL. This is checked on what CMake writes,
    for every preset.
19. **Before a Linux clang preset configures, its clang passes the checks that Windows clang passes**: exactly 22.1.8,
    and the resource and search paths of `x86_64-linux-gnu` and `aarch64-linux-gnu` inside `/usr` with links followed.
    `check` and `lint` still need no WSL.
20. **A configuration file in clang's report is refused, on either host**, as a file beside the compiler would change
    every build; neither archive carries one.
21. **Clang's report must name the headers of the MSVC toolset that `vcvars64.bat` selected**, as a clang outside
    Visual Studio could otherwise settle on another installed toolset, which the roots allow.
22. **A build directory whose cached compiler is not the preset's is configured with `cmake --fresh`**, after its
    cached paths pass the allowed roots. That old cache may name another LLVM, so it is not refused for that. Changing
    the compiler of an existing cache instead loses cache variables and could drop the sanitizer flags *(unmeasured)*.
23. **The tooling tests prove each new refusal as text alone**: another version on each host, each other LLVM, a
    configuration file, another toolset, and a hostile caller's `SKELETON_SOLVER_LLVM`, which changes nothing.

### Windows with MSVC's headers and the sanitizer runtimes

24. **LLVM 22 uses the Visual Studio 2022 headers and SDK already in use**: the 14.44 C++ library requires clang 19 or
    newer. The SDK under 22, and both lint targets, are proved by the Windows presets and `check` *(unmeasured)*.
25. **`windows_clang_sanitised` keeps ASan with UBSan and the static C runtime, `MultiThreaded`**: the Windows x64
    release carries both sanitizers' runtimes and the thunk for that C runtime.
26. **Every executable target of a sanitised Windows clang build has `clang_rt.asan_dynamic-x86_64.dll` copied beside
    it**, from the resource directory of the compiler that built it, and configure fails if the DLL is absent. Clang 22
    links ASan as that DLL whatever the C runtime, where 19 linked it statically.
27. **Nothing is added to the `PATH` of a built program**: the copied DLL's own imports are in System32, so foundation
    43's run-time rule holds.
28. **Both sanitised presets' flags are shown to detect before unit 2 closes**: in a scratch build a heap overflow and
    a signed overflow are each reported with a non-zero exit, as a runtime that does nothing would pass every green
    test. Unit 3's gate keeps the permanent plants.

### clang-format

29. **The formatter's assumed name is a path that names no existing file and keeps the file's base name and
    extension.** clang-format 22, unlike 19, applies an ancestor's `.clang-format-ignore` to standard input when the
    assumed name is an existing file, and then exits 0 with no output, which `format` would write over the file.
30. **An empty output for a non-empty file is a refusal and is never written.**
31. **`// clang-format Language:` is refused as `skeleton-suppression`**, with a sample: since 20 that comment changes
    the language, and so the rules, under which a header is formatted.
32. **The house layout is unchanged**: only the deprecated spelling of `SortIncludes` changes, and whatever 22 lays out
    differently is one commit of `format`'s output that holds nothing else *(unmeasured)*.

### clang-tidy

33. **The 77 enabled checks keep their names**: all are in 22.1.8, and the three that were renamed (`cert-dcl50-cpp`,
    `cert-msc50-cpp`, `google-readability-casting`) remain as aliases.
34. **`misc-const-correctness.AnalyzePointers` is `'false'`**: it is new since 19 and on by default, and this job
    enables no new class of finding.
35. **Every sample is re-proved on 22.1.8**: each check and text rule fires by name and each conforming sample is
    silent (lint 58).
36. **A tooling test runs `--verify-config` on the root configuration and requires it clean**, as 22 otherwise ignores
    an unknown check or option without a word. Its one tolerated report is an unknown `custom-` check, which that
    operation cannot see.
37. **The text rules stay text rules in this job**, and lint 53's "clang-tidy 19 has no check for" becomes "clang-tidy
    had no check for when the rule was written".

### Query-based custom checks

38. **Lint passes `--experimental-custom-checks` on every clang-tidy run from this job on**, as the feature is still
    experimental in 22, and without the flag 22 ignores the checks silently.
39. **Adding a custom check needs three things and no upgrade or code in lint**: a lint decision, its `CustomChecks`
    entry with its `custom-` name in `Checks`, and firing and silent samples.
40. **A custom check has at least one `Warning` diagnostic**: notes cannot stand alone, and `WarningsAsErrors: '*'`
    makes the warning a finding.
41. **A custom check is a match and its messages, and nothing more**: the feature has no fix-its, takes only `match`
    and `let` queries, and is not meant for complex checks.
42. **The tooling tests prove the mechanism now, with a scratch configuration**: a custom check fires by its name
    through lint's own invocation, and an unparsable query never gives `PASS` *(unmeasured)*.
43. **A later pin re-proves every custom check by its samples**, because LLVM promises stability for neither the
    configuration's structure nor the matchers.

### What a new compiler may not change

44. **No flag, warning, check or option is dropped to get LLVM 22 green**: a new diagnostic is fixed in the code, and
    anything else is a recorded decision under warnings 2 or lint 51 and 57.
45. **No expected result moves**: an output bit or manifest result that differs under 22 is a defect to find, and no
    oracle file is exported or edited by this job.
46. **The vendored GoogleTest stays unmodified**: if 22 cannot build it, the job returns that to the lead
    *(unmeasured)*.
47. **The guard is re-measured on all three clang 22 targets in a scratch build before unit 2 closes**: foundation
    32's clang rows give their required answers, and the three options of foundation 8 are still caught. Clang 20
    changed `-ffp-model=fast`, which no longer assumes finite-only maths.

### Placement and closing

48. **The job starts after the branches in flight at SSC.D173 have merged**, and is the last job of unit 2.
49. **Its loop is `check`, `tooling` and `test windows_clang_sanitised`, and it has no closing run of its own**: unit
    2's one `verify all` closes both, so the fifteen presets are certified once, on 22.1.8.
50. **A change of a toolchain pin closes on `verify all`**, which verification 4 now says beside a flag or a preset.

### Standing texts

51. **The implementing change makes these edits**, and leaves every dated measurement on 19.1.5 as the record it is:

    | Text | Edit |
    |---|---|
    | Foundation §1, presets | "VS clang" and its path become the pinned clang; the Linux clang presets name it too; `.clang-format` and `.clang-tidy` take §1's keys |
    | Foundation 28, 31 | "another Windows clang" becomes "another clang on either host"; "VS clang" becomes "the pinned clang" |
    | Foundation 35 | the pin plant gains another Linux version, and the leak plant both other LLVMs |
    | Foundation 43 | decisions 1, 9, 12 and 14 become its text, its LLVM and Linux rows take §1's paths, and the run-time row gains decision 26's DLL |
    | Foundation 44 | the roots gain decision 15's, and decisions 18 and 20 join the refusals |
    | Lint 46 | an ignore file does not skip standard input because the assumed name names no file (decision 29) |
    | Lint 49, 52, 53 | the flag of decision 38; the comment of decision 31; the words of decision 37 |
    | Verification 4 | "or a pinned toolchain" joins its list |
    | `CLAUDE.md`, Commands | "Visual Studio 2022's clang-format and clang-tidy" becomes "the pinned LLVM 22.1.8's"; `verify all` gains "or a toolchain pin"; the Linux line says clang is the pinned install; both bans stand |
    | Roadmap node 1 | "Visual Studio's clang" becomes "the pinned clang", made by the lead |

## 3. Deferred (explicitly out of scope)

- The first custom check, and moving any text rule to one: each is its own lint decision when wanted.
- LLVM 23 and later: the user ruled 22, and a later move is a decision (§5, question 3).
- Lint with Linux headers: foundation §3 leaves it to the user, and this install does not change that.
- clangd, editor integration and the other programs in the archives: nothing here runs them.
- An install operation or any provisioning of other machines: there is one development machine and no hosted CI.
- The Windows on ARM release: ARM64 Windows is a lint target alone and needs no runtime.
- Sanitised builds that catch C++ exceptions (SSC.F40): no preset needs one, and 22 is not assumed to cure it.

## 4. Retirement

- Visual Studio's LLVM as the pin: the path in `toolchains.resolve`, the comment that its release is the pin, the
  hidden preset `vs_clang` and the test `test_tools_are_visual_studio_s_by_absolute_path`.
- Ubuntu's unpinned `clang++` in the hidden preset `clang`.
- `SortIncludes: CaseSensitive`.

## 5. Open questions for the approver

1. **Does any preset keep Visual Studio's clang 19, or Ubuntu's clang 21? Recommended: no.**
   - One pin is what SSC.D173 asks, and a second one doubles what every lint and warning decision must satisfy.
   - The cost: clang 22 becomes the only clang proved, although clang 19 is what a Visual Studio 2022 host has, and
     scope 77 counts dropping a compiler as major. Nothing has been released, so nothing is broken today.
   - If an older clang is to stay supported, the cheaper proof is one vendored-copy row in unit 3's gate, built from
     plain sources with no warnings, lint or preset. The minimum clang is then named before the first release.
2. **Are the two install locations and the privileges agreed? Recommended: yes, as §1 has them.**
   - `C:/Toolchains` needs no elevation, and what is under it can be written by the user's account, unlike Visual
     Studio's directories. The alternative is an administrator-only directory, which needs the user at a UAC prompt.
   - WSL needs root once, to write under `/usr/local/lib`. `/opt` would instead widen the allowed roots.
   - The two downloads are 2.8 GB, and the Linux archive unpacks to 12.1 GB; both disks have room.
3. **Does 22 stand now that LLVM 23.1.8 (2026-12-15) is current? Recommended: yes.**
   - SSC.D174 names 22, which meets the purpose, and custom checks are still experimental in 23.1.8.
   - The cost: no 22.x release has appeared since June 2026, so a fix is unlikely to arrive on this line. What 23
     changes was not assessed.

## 6. Evidence

Read on 2026-12-18. Both archives were downloaded to a scratch directory, hashed, verified and listed; a few members
were read as bytes, and nothing was installed or run.

- **Release:** [the 22.1.8 release](https://github.com/llvm/llvm-project/releases/tag/llvmorg-22.1.8) gives the
  assets, their digests and the two ways to verify (GPG `.sig`, GitHub attestation `.jsonl`). Both digests of §1
  matched and both signatures were good. `gh` is not installed here, so the attestations were not checked.
- **Installer:** [LLVM's CMakeLists](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/llvm/CMakeLists.txt)
  sets `CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL`, `CPACK_NSIS_MODIFY_PATH` and the name and registry key `LLVM`.
- **Windows archive:** it holds clang, clang-format, clang-tidy, LLD, `clang_rt.asan_dynamic` (DLL and library), both
  ASan runtime thunks and both `ubsan_standalone` libraries. The DLL imports only System32's C runtime and kernel
  libraries. [The release script](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/llvm/utils/release/build_llvm_release.bat)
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
  glibc 2.34, libstdc++'s `GLIBCXX_3.4.30`, zlib and libgcc, all present (glibc 2.43, libstdc++ 16). Its
  [release configuration](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/clang/cmake/caches/Release.cmake)
  sets no default linker, runtime library or C++ library.
- **Custom checks:** [their document at 22.1.8](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/clang-tools-extra/docs/clang-tidy/QueryBasedCustomChecks.rst)
  and [at 23.1.8](https://github.com/llvm/llvm-project/blob/llvmorg-23.1.8/clang-tools-extra/docs/clang-tidy/QueryBasedCustomChecks.rst)
  both call them experimental behind the flag.
  [The source](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/clang-tools-extra/clang-tidy/ClangTidy.cpp)
  registers them only under it, the release's build option is on by default, and the Windows `clang-tidy.exe` holds
  the flag.
- **clang-tidy:** [22's notes](https://releases.llvm.org/22.1.0/tools/clang/tools/extra/docs/ReleaseNotes.html)
  introduce custom checks and the aliases.
  [misc-const-correctness](https://releases.llvm.org/22.1.0/tools/clang/tools/extra/docs/clang-tidy/checks/misc/const-correctness.html)
  gives `AnalyzePointers` the default true. The 77 names were compared with 22.1.8's list of checks and analyser
  checkers.
- **clang-format:** [its driver at 22.1.8](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/clang/tools/clang-format/ClangFormat.cpp)
  calls `isIgnored` on the assumed name, which is false for a path that is no regular file; 19.1.5's did not call it.
  `Format.h` deprecates `CaseSensitive`, and `Format.cpp` reads the language comment.
- **Floating point:** [clang 20's notes](https://releases.llvm.org/20.1.0/tools/clang/docs/ReleaseNotes.html) change
  `-ffp-model=fast`, and
  [22's manual](https://releases.llvm.org/22.1.0/tools/clang/docs/UsersManual.html) still says `-ffp-contract=fast`
  disregards pragmas.
- **This machine:** `vsdevcmd/ext/clang_cl.bat` prepends Visual Studio's LLVM to `PATH`; WSL has GCC 15 alone for both
  Linux targets; `apt` offers clang 22.1.2.
