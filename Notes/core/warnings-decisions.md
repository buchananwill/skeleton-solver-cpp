---
title: "Warning Sets: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-17
part_of: [foundation-decisions.md]
verified_by: []
---

# Warning Sets

This component of node 1, Foundation, fixes each compiler's warning set and makes linker warnings fatal (SSC.D81,
SSC.D82). §1 holds the flags and §2 the behaviour. Measured on 2026-12-17: MSVC 19.44, VS clang and clang-tidy 19.1.5,
GCC 15.2 and clang 21.1.8 for x64 and ARM64, `link.exe`, `lld-link` and GNU ld 2.46, on hand-written samples shaped
like node 1's code, as that code does not exist yet.

## 1. Flag Roster

```text
GCC and clang (19)  -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wdouble-promotion
                    -Wold-style-cast -Wcast-qual -Wnon-virtual-dtor -Woverloaded-virtual -Wundef -Wformat=2
                    -Wimplicit-fallthrough -Wnull-dereference -Wmissing-declarations -Wzero-as-null-pointer-constant
                    -Wextra-semi -Wswitch-enum
clang adds (11)     -Wmissing-prototypes -Wshadow-all -Wimplicit-int-float-conversion -Wcomma -Wcast-align
                    -Wunreachable-code-aggressive -Wconditional-uninitialized -Wloop-analysis -Wunused-macros
                    -Wglobal-constructors -Wexit-time-destructors
GCC adds (7)        -Wsuggest-override -Wduplicated-cond -Wduplicated-branches -Wlogical-op -Wcast-align=strict
                    -Warith-conversion -Wunused-macros
MSVC (27)           /W4 /permissive-, and /w1NNNN for each of
                    4061 4062 4242 4254 4263 4264 4265 4287 4296 4365 4388 4545 4546
                    4547 4549 4555 4668 4826 4905 4906 4928 5038 5204 5219 5262
MSVC, toolchain (3) /external:env:INCLUDE /external:W0 /external:templates-
MSVC, framework     /external:I on its headers, silenced by the toolchain's /external:W0
warnings as errors  /WX | -Werror
linker              LINKER:/WX on Windows | LINKER:--fatal-warnings elsewhere
```

## 2. Decisions

### The sets

1. **Each toolchain takes exactly its set in §1**, in the top-level build alone, for the library, tests and smoke.
2. **A change to a set is a recorded decision**: adding, removing or disabling a warning takes a journal entry and an
   edit here, and no file, target or line turns one off.
3. **Flags that another flag or a default already covers stay**, so a set reads the same whatever the defaults are:
   `-Wsign-conversion`, `-Wshadow`, `-Woverloaded-virtual`, `-Wnull-dereference`, `-Wmissing-declarations` and
   `-Wimplicit-int-float-conversion` on clang, `-Wimplicit-fallthrough` on GCC, `/permissive-` under C++20 on MSVC.
4. **`/w14928` stays and cannot fire**: under `/permissive-` the code that C4928 reports is the error C2440.

19. **MSVC's toolchain headers are external and silent** (SSC.D175): `/external:env:INCLUDE` marks the directories of
    the developer environment's `INCLUDE`, the Windows SDK's and the C++ library's, and `/external:W0` silences them,
    because the SDK's `winioctl.h` raised C4668 in the smoke, which includes `<windows.h>`. `/external:templates-` still
    reports warnings raised by external templates that the library instantiates. The library's own headers and sources
    are reached by `-I` or by quoted includes, never through `INCLUDE`, so they keep the whole set *(unmeasured)*.

### Linker

5. **A linker warning fails the build on every preset**: `link.exe` under MSVC, `lld-link` under Windows clang, which
   CMake 3.31.6 selects, and GNU ld on Linux and ARM64. Both sanitised presets link clean with it.
6. **`/WX` is the only guard on `link.exe`**: without it a planted LNK4217 exited 0, and a CMake build through Ninja
   printed nothing.

### What the code does to stay silent

7. **A three-way result is read with `std::is_lt` and its siblings**: `(a <=> b) < 0` is
   `-Wzero-as-null-pointer-constant` on GCC 15 and clang 21.
8. **An init-capture takes a new name**: `[x = std::move(x)]` is `-Wshadow-all` on clang.
9. **Flush-to-zero and denormals-are-zero are set as MXCSR bits through `_mm_setcsr`**: GCC's
   `_MM_SET_DENORMALS_ZERO_MODE` is `-Wsign-conversion`.
10. **The smoke uses each host macro it defines**: an unused one is `-Wunused-macros` on clang and GCC.
11. **`pun_check.h` invokes both its macros on a type of its own**: lint analyses it as a main file, where a macro
    defined for others is otherwise `-Wunused-macros`.
18. **A helper is declared before it is defined**, at the top of its own `.cpp` or in an internal header (CPS.R72): a
    definition with no declaration before it is `-Wmissing-prototypes` on clang and `-Wmissing-declarations` on GCC,
    which fired on thirteen helpers in unit 1's file namespaces (SSC.F52), and those two warnings own that part of
    CPS.R72.

### Lint

12. **Lint takes the clang set whole**: both its targets reported all 30 plants as errors.
13. **Lint analyses a header with `-x c++-header`**, as `-x c++` rejects its `#pragma once`.

### Proof in the gate

14. **One planted switch proves each set is applied**: it hides one case of a three-case enum behind `default`, is
    compiled under the set on every preset, and must fail with C4061 or `-Wswitch-enum`, which `/W4` and
    `-Wall -Wextra` do not report.
15. **The Windows linker plant is a `dllimport` declaration of a function another source of the program defines**:
    LNK4217 fails `link.exe` and `lld-link`.
16. **The Linux linker plant is the link option `-e` naming an absent symbol**: a source plant calling `std::tmpnam`
    linked silently under the address sanitizer.
17. **An MSVC command-line warning, `D9xxx`, fails the gate**: an unknown warning number exited 0 under `/WX`.

### Deliberately off

| Off | Reason |
|---|---|
| `-Wfloat-equal` | exact comparison is the solver's contract, and it fired on solver-like code (SSC.F49) |
| `-Weverything`, `/Wall` | they fire on clean code for compatibility, padding, inlining, `switch` and build-mode reasons |
| every other warning | not in the approved sets: no sampled defect was left that one of them would catch (SSC.F49) |
| `/external:anglebrackets` | it silences the library's own `<skeleton_solver/...>` headers: a planted C4365 passed `/WX` |

## 3. Deferred (explicitly out of scope)

- Librarian warnings: `lib.exe` is not the linker, and an empty source did not make it warn.
- The sets on a later compiler: MSVC is reported, not pinned, so a new warning can turn the gate red.
