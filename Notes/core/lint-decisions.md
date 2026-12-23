---
title: "Lint: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-19
part_of: [standalone-solver-roadmap.md]
depends_on: [foundation-decisions.md]
verified_by: []
---

# Lint

This spec traverses node 1, Foundation, of the [roadmap](./standalone-solver-roadmap.md), beside the
[foundation spec](./foundation-decisions.md) it was split from (SSC.D142): formatting, lint and when each runs.
Decisions 45 to 61 are foundation's, moved with every number and word kept, and unit 1 built them. In them "§1" is
foundation's §1, which keeps the two tool configurations and the `Waiver` record, "scope n" is the
[scope spec](./standalone-solver-scope-decisions.md), and a bare number is a decision of either spec, as the two share
one numbering. Decisions 63 on amend them for unit 2's job (a), the lint sweep (SSC.D143); where one names a moved
decision's words, it governs in their place. Decisions 86 to 94, proposed under SSC.D296 and ruled in §5, limit
lint's clang stage to one run at a time per Windows account. Decisions 98 to 100 limit the ARM64 pass to the files
that branch on the architecture and name the full run (SSC.D359, SSC.D360). The spec fixes declarations (§1) and
behaviour (§2), without function bodies. Nothing new here was probed: each new rule is proved by its samples, and a
claim about a tool's behaviour that no sample yet shows is marked *(unmeasured)*.

## 1. Type Roster

```text
Scripts/lint_raw_pointers.py        skeleton-raw-pointer and skeleton-raw-pointer-member, as lint_value_parameters.py
                                    holds skeleton-value-parameter
```

```python
# Scripts/lint_text_rules.py: CODE_RULES gains these entries beside its others
UNCOMMENTED_RULES: tuple[Rule, ...]  # read code with comments blanked and literals kept
def suppression_findings(relative: str, text: str) -> list[Finding]: ...  # all that lint.py asks of an unlinted file
def text_findings(relative: str, text: str) -> list[Finding]: ...
def in_guard(path: str) -> bool: ...
rule("static-function", everywhere, static_function_offsets),            # CSAFE.R13
rule("raw-pointer", outside_public_header, raw_pointer_offsets),          # CPS.R73
rule("raw-pointer", in_public_header, beyond_boundary_offsets),           # CPS.R73, the host boundary exempt
rule("raw-pointer-member", everywhere, raw_pointer_member_offsets),      # CSAFE.R4
def static_function_offsets(code: str) -> Iterator[int]: ...  # a `static` heading a function at namespace scope
def in_public_header(path: str) -> bool: ...                  # a .h under solver/include/
def outside_public_header(path: str) -> bool: ...

# Scripts/lint_source.py
def splice(text: str) -> Splice: ...  # each backslash-newline removed, with where each offset stood
def without_comment_breaks(view: str, comments: Sequence[tuple[int, str]]) -> str: ...  # each comment on one line
def translate(text: str) -> Translation: ...  # both, with the views read and the line in the file of each offset

# Scripts/lint_scopes.py
def declarations_of(code: str) -> Declarations: ...  # directives blanked, a macro's replacement list a statement
def angle_lists(text: str) -> list[tuple[int, int]]: ...  # each `<` with the `>` that closes it

# Scripts/lint_raw_pointers.py
def raw_pointer_offsets(code: str) -> Iterator[int]: ...         # each written pointer type but a data member's
def beyond_boundary_offsets(code: str) -> Iterator[int]: ...     # the same, less the host boundary
def raw_pointer_member_offsets(code: str) -> Iterator[int]: ...  # each written pointer type of a data member

# Scripts/lint.py
UNWAIVABLE = frozenset({FORMAT_CHECK, lint_text_rules.SUPPRESSION_CHECK, lint_files.REFUSED_CONFIGURATION,
                        lint_files.REFUSED_EXTENSION, "skeleton-raw-pointer-member", WAIVER_CHECK})

# Scripts/lint_samples.py
@dataclass(frozen=True)
class Sample:                          # its fields stand, and it gains, last:
    waivers: tuple[Waiver, ...] = ()   # applied when its conforming sample is proved
HELPER_SOURCE: str       # conforming: a detail helper declared atop its .cpp and defined below; a static member
RAW_POINTER_SOURCE: str  # conforming: multiplication, dereference, operator*, CPS.R73's forms

# Scripts/lint_proof.py
class Planting(NamedTuple):            # its fields stand, and it gains, last:
    waivers: tuple[Waiver, ...] = ()

# Scripts/lint_lock.py: the per-account lock on lint's clang stage (decisions 86 to 93)
LOCK_FOLDER: Path     # AppData/Local/Temp/skeleton-solver-lint under the profile, holding lint.lock and holder.txt
WAIT_SECONDS: float   # how long a waiter waits before its refusal (§5)
def lock_folder() -> Path: ...  # LOCK_FOLDER under the account's profile directory
class Holder(NamedTuple):   # holder.txt
    process: int; created: int  # the process id and its creation time, in the system's 100 ns ticks
    root: str; since: str       # the root the run lints, and when it took the lock, UTC
@contextlib.contextmanager
def held(root: Path) -> Iterator[None]: ...  # waits for the lock, printing why, and holds it for the block

# Scripts/windows_api.py
def profile_directory() -> Path: ...                # the account's, read for the process's token
def creation_time(process: int) -> int | None: ...  # None when that process id is not running

# Scripts/lint.py
Pass = Callable[[], list[Finding]]
def file_passes(toolchain: Toolchain, root: Path, relative: str) -> tuple[list[Pass], list[Pass]]: ...  # unheld, clang
def run_passes(passes: Sequence[Pass]) -> Report: ...  # a pass that cannot run leaves the others standing
def lint_paths(toolchain: Toolchain, root: Path, paths: Sequence[str], waivers: Sequence[Waiver],
               opening: Callable[[], None] = lambda: None) -> Report: ...  # opening runs once the run has its turn
```

## 2. Decisions / Specification

### Formatting and lint, and when each runs

45. **Both tools cover every tracked or unignored C++ file but `tests/third_party/googletest/`**, and another C++
    extension is refused. Nine files are formatted but not linted, by exact name. Violating is the job of eight:
    the smoke, its host macros header, the numeric unity probe, the three negative pun probes and the two planted mains.
    The ninth, `solver/src/fusion_probe_definition.h`, holds macros for other files alone, which linted alone is
    `-Wunused-macros` (SSC.D185). All nine are still refused a suppression (decision 52), as an exemption by name holds
    for whatever is later written under it. `solver/` neither names nor needs either tool.
46. **The formatter reads each file on standard input under an assumed name that names no file, with the root
    configuration named by path**: an ancestor's `.clang-format-ignore` silently skipped a named file, and
    clang-format 22 applies it to standard input too where the assumed name is an existing file.
47. **The format in §1 is the house layout**: four spaces, 120 columns, braces always present and on their own lines,
    east const, no namespace-end comment, the guard's include first. It holds wherever §1's C++ is laid out otherwise.
48. **No configuration from outside the repository applies, and none beside the two root files exists**: both tools are
    given theirs by path, clang gets `--no-default-config`, and any other configuration or ignore file in the tree
    fails. Left to discovery, both tools were disabled by a file one directory above.
49. **clang-tidy needs no build or compile database**: each `.cpp`, and each header as a file of its own, is analysed
    with fixed flags for `x86_64-pc-windows-msvc`, and for `aarch64-pc-windows-msvc` on the files decision 98 gives it:
    C++20, the repository's includes, vendored headers as system ones, the [warning spec](./warnings-decisions.md)'s
    clang set, `-x c++-header` for a header, and exceptions and RTTI off. `fp_guard_end.h` is analysed after
    `fp_guard.h`, as it pops its push. That, and linting a test file with RTTI off, are *(unmeasured)*. Every run passes
    `--experimental-custom-checks`, as the feature is still experimental in 22 and without the flag 22 ignores custom
    checks silently (LLVM 22 toolchain 38).
50. **Platform-conditional code cannot silently escape clang-tidy**: a preprocessor branch holding code that no target
    reading the file compiles (decision 98) is `skeleton-unreached-branch` and stands only by a waiver. Formatting and
    text rules read every branch, and a Linux-only branch has no analysis beyond them.
51. **A deviation is one entry in `Scripts/lint_waivers.py`**, outside the source so that `solver/` names no tool: one
    file, one check, one line and a reason. An entry that matches no line, or two, fails, and every run prints the
    entries. Compiler errors, formatting, suppressions and lint's reports of the waivers themselves cannot be waived.
52. **Every suppression in source is refused, as `skeleton-suppression`**: `NOLINT` in any form, `clang-format off`,
    IWYU pragmas, suppression attributes, analyser-detecting macros, token pasting (`##`), which can spell any of
    them, and any pragma but `#pragma once` outside `fp_guard.h` and `fp_guard_end.h`, and outside
    `tests/probes/numeric_unity.cpp`, whose plant is a host's pragma (SSC.D187); that probe is still refused every other
    suppression. The two guards alone carry no include guard, and hold only the pragmas that set and restore the
    floating-point mode: `float_control`, `fp_contract`, `clang fp`, and `GCC push_options`, `pop_options` and
    `optimize`. A paste through a vendored concatenation macro, such as GoogleTest's in `tests/`, spells no `##` and is
    not seen.
53. **A `skeleton-` rule is lint's own text rule**, for what clang-tidy had no check for when the rule was written: it
    reads code with comments and literals blanked, unless the rule is about comments or about a name a string can give.
    Every text rule reads the source as translation phases 2 and 3 leave it (decisions 80 and 81). 20, 50, 52 and 54 to
    56 declare them all. A rule that proves noisy is retired by a decision, never waived repeatedly (SSC.D67).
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
    | CSAFE.R15 strict doubles; R17 maths | `skeleton-float-type` (`float`, `long double` and their literals in `solver/`), `performance-type-promotion-in-math-fn`; `skeleton-platform-math` (R17's functions, the `std::` special functions, `std::arg`, `std::polar`, and `std::complex`, whose `std::abs` the text cannot part from a `double`'s) | semantics; the one home |
    | CSAFE.R19 ties (scope 31); R21 ambient state | `skeleton-unstable-sort` (the standard sorts in `solver/`, qualified or not; a declaration of a function so named is none); `skeleton-ambient-header` (clock, random, locale, thread), `cert-msc50-cpp` | tie-breaks; addresses |
    | CSAFE.R23 conversions; CSAFE.R24 bounded loops | `bugprone-narrowing-conversions`, `bugprone-implicit-widening-of-multiplication-result`, `bugprone-misplaced-widening-cast`, `bugprone-too-small-loop-variable`, `google-readability-casting`; `bugprone-infinite-loop`, `clang-analyzer-security.FloatLoopCounter` | range checks; every bound |
    | CT.R6, R7; R11; R13 | `skeleton-hidden-tolerance`, `skeleton-hidden-red` (20's forms, and `DISABLED_` in a string); `skeleton-test-seam` (R13's names, `FRIEND_TEST`) | other comparisons, pinned wrong output, other seams |
    | CSAFE.R25 by-value parameters | `skeleton-value-parameter` (the list below) | types off the list, as CSAFE.R25 words them |

    The by-value list (SSC.D122) exists so that a parameter of a listed type is refused by one rule and judged by no
    reviewer. `Scripts/value_parameters.py` alone holds it, and reviewers cite it. It stops at two words, so a longer
    type, such as a segment or ray, stays with the reviewers. Samples and waivers are as for the other text rules.
    The rule also lists every `enum class` and every alias of a listed type or of a `strong_value` over one, and
    refuses `T const*` for a listed `T`, `char const*` excepted; it reads one file, so an alias declared in another
    file is not seen, and reviewers cover it. The parentheses of a condition, of `sizeof` or `alignof`, and of a
    function type among template arguments hold no parameter list.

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
61. **The lead schedules lint at least once per build** (SSC.D307, amending SSC.D59 and SSC.D60). Drafts and
    revisions reach review as clean commits. The lead may request earlier lint when useful. Before each standalone
    build or rebuild the verifier requires a full `check` to pass on the clean commit being built. A single
    verification sweep checks once before building its presets (verification 8). The edit hook remains format-only.

### The helper sweep (SSC.D124, SSC.D125)

63. **A file-local `static` function is `skeleton-static-function`, a neighbour of `skeleton-mutable-static` and not an
    extension of it**: the two share one scan of `static` declarations but report different rules, CSAFE.R13's linkage
    and CSAFE.R9's mutable state, and a finding's check names the rule it breaks.
64. **`skeleton-static-function` refuses a `static` that heads a declaration at namespace scope whose first `(` comes
    before any `=`**: every brace open around it is a namespace's or an `extern` block's, or none is open. That covers
    a function whether `constexpr`, `inline` or a template, which no compiler warning reports, as a `static` function
    has internal linkage; it also refuses `static int count(0);` at namespace scope, which reads the same and which
    `skeleton-mutable-static` skips as a function. A `static` member function and a `static` in a function body are
    not its concern. The first `(` is read as decision 73 reads it: an `operator` name's symbol is no `=` or `(`, and
    the parentheses of `decltype`, an attribute or an all-capitals macro hold no parameter list, so
    `static decltype(read(4)) limit = 4;` is no function.
65. **The samples that encode the retired `detail::<file>_file` form take CPS.R72's**: in `FRAMEWORK_SOURCE`,
    `namespace detail::sample_tests_file` becomes `namespace detail`, and its two uses become `detail::registered_test`
    and `detail::leak_listener`, as a helper sits directly in its namespace's `detail` under a name as simple as it is.
    The CSAFE.R13 entry's conforming source becomes `HELPER_SOURCE`, and its `LEFT_TO_REVIEW` words, "the file
    namespace's name", become those of the CSAFE.R13 row in decision 78.
66. **The helper rules' samples** are in `Scripts/lint_samples.py`: `skeleton-static-function`, entered as CSAFE.R13,
    and `clang-diagnostic-missing-prototypes`, entered as CPS.R72. Each is silent on `HELPER_SOURCE`, which holds a
    `detail` helper declared at the top of its `.cpp` and defined below, and a struct with a `static` member function
    *(`clang-diagnostic-missing-prototypes` unmeasured under lint's flags)*.

### Raw pointers (CPS.R73, CSAFE.R4)

67. **`skeleton-raw-pointer` refuses each pointer type written in the code**, whether in a parameter, a return, a
    local, an alias, a cast or a template argument, as CPS.R73 allows a raw pointer only at the host boundary or by a
    justification; an alias's own declaration fires, so no alias declared in the repository hides one. It reads the
    formatted spelling, since lint fails any file the formatter would change: under `PointerAlignment: Left` a
    declarator's `*` stands against its type (`int* p`, `T const* p`, `std::vector<int>* p`), so a `*` straight after a
    word or a `>`, or after the parentheses of a `decltype`, is a pointer type *(unmeasured for each case; the samples
    prove it)*.
68. **A function-pointer type is a raw pointer and is refused**: `(*`, its qualifiers and optional name, `)` and then
    `(` or `[`. It is read in two forms. Spaced from what is before it, it follows a word, a `>` that closes a
    template's list or a reference's `&`, the word being none of the keywords that take an expression (`alignof`, `and`,
    `and_eq`, `bitand`, `bitor`, `case`, `catch`, `co_await`, `co_return`, `co_yield`, `compl`, `constexpr`,
    `decltype`, `delete`, `do`, `else`, `for`, `if`, `new`, `noexcept`, `not`, `not_eq`, `or`, `or_eq`, `requires`,
    `return`, `sizeof`, `static_assert`, `switch`, `throw`, `typeid`, `while`, `xor`, `xor_eq`), as in
    `void (*callback)(int)`, `int& (*make)();`, `int (*table)[3];` and `using callback = void (*)(int);`. With a calling
    convention before the `*`, it stands against its type, as in `void(__stdcall* callback)(int)`. A function
    reference, `void (&callback)(int)`, borrows a function that cannot be null, and a template parameter takes any
    callable.
69. **What spells no pointer type passes**: a multiplication, which the formatter spaces (`a * b`) but for a
    parenthesised factor it leaves bare (`(a)*b`); a dereference, whose `*` follows a space, `(`, `[` or an operator
    (`*p`, `(*this)`, `[*this]`); `operator*` and `operator*=`; a pointer to member (`int s::*`), which reviewers keep;
    and a pointer that no `*` spells, such as a deduced return or a vendored header's alias. One multiplication is
    refused: one standing bare in a macro's replacement list, which the formatter lays out as `width* height` and which
    no text parts from a pointer's declaration. It is written in parentheses, `(width * height)`.
70. **A smart pointer's `get` is not read by this rule**: it fires where a written type receives the raw pointer, as in
    `auto* raw = owner.get();` or a `T*` parameter. A call alone stays with `readability-redundant-smartptr-get` and
    the reviewers under CSAFE.R5, because `std::reference_wrapper::get`, which CPS.R73's nullable form calls, and
    `std::get` share the name.
71. **`auto*` is a written pointer type and is refused, and `readability-qualified-auto` refuses a bare `auto` that
    deduces a pointer** (CPS.R39, decision 54), so a local holding a raw pointer is refused in every spelling.
72. **`char const*` is a raw pointer like any other**: a borrowed text is a `std::string_view`, and a C API's
    null-terminated argument is a `std::string`'s `c_str()` passed straight, which declares nothing. Foundation's
    `have_same_bits` therefore takes its two expression texts as `std::string_view`, to which the string literals of
    `EXPECT_PRED_FORMAT2` convert *(unmeasured)*. The by-value rule's `char const*` exception speaks for that rule
    alone, and that rule still refuses `T const*` for a listed `T` at the host boundary, where this one is silent.
73. **The host boundary is exempt**: a `*` in a `.h` under `solver/include/`, outside every directive, every
    function body and every namespace whose qualified name has the component `detail`, in the declaration of a function
    — one whose first `(` comes before any `=` and opens no function pointer's declarator (`(*`, an optional name and
    `)`, then `(` or `[`) — the parameter or return type of a function a host calls. SSC.D167 narrows CPS.R73's boundary
    to `solver/include/`, and this decision governs. A declaration runs from its statement's start to its `;` or `{`,
    and a requires-clause's parentheses are not its `(`. At namespace scope, parentheses after a `const` name, or ones
    that start with a value, initialise an object and declare no function, as do those a `constexpr` declaration ends
    with at its `;`, a `constexpr` function being defined where it is declared. `int* shared(other);`, which only a
    name's meaning could tell from a declaration, stays with `cppcoreguidelines-avoid-non-const-global-variables`. A
    data member, a namespace-scope object and a local in an inline body stay refused in that header, as does an object
    or an alias of a function pointer, such as `inline void (*hook)(int) = nullptr;` and
    `typedef void (*callback)(int);`.
74. **A data member's pointer is `skeleton-raw-pointer-member`, which no exemption reaches and no waiver can name**,
    as CSAFE.R4 and SSC.D140 rule that a type's members are never raw pointers: a written pointer type in a class body,
    outside parentheses and member-function bodies, in a declaration that declares no function (decision 73) and is no
    alias. A macro's replacement list is read as a statement where the macro stands, so a member that a macro in a
    class body writes is one too. A function-pointer member (`void (*callback)(int);`), an array of pointers (`int* data[n];`) and a pointer
    to an array (`int (*table)[3];`) are members, and so is `decltype(f())* next;`. A class head that holds a
    parenthesis, such as `__declspec(dllexport)`, does not turn its members waivable. It joins lint's unwaivable
    checks, and a member is reported by it alone, never also as `skeleton-raw-pointer`.
75. **A justification is a waiver, and its reason is the justification** (SSC.D135): `Waiver(path,
    "skeleton-raw-pointer", line, reason)` in `Scripts/lint_waivers.py`, whose reason is one sentence naming what
    dictates the pointer, a third-party API or the language, and why no form of CPS.R73 serves; never a comment in
    source. A reviewer judges each new reason. Unit 2's tests are expected to need two: `main`'s `char** argv`, which
    the language fixes and GoogleTest's initialisation takes, and the registry's factory, whose written
    `testing::Test*` return is what GoogleTest's `RegisterTest` adopts.
76. **A sample may carry waivers, applied when its conforming source is proved**, and a waiver that matches no line
    there is stale noise, so the sample proves its waiver too. `FRAMEWORK_SOURCE` keeps its factory's
    `-> testing::Test*` and carries the waiver that decision 75 expects of the registry.
77. **The raw-pointer samples** are in `Scripts/lint_samples.py`: `skeleton-raw-pointer`, entered as CPS.R73, and
    `skeleton-raw-pointer-member`, entered as CSAFE.R4, which is planted both in a source and in a public header. Each
    is silent on `RAW_POINTER_SOURCE` or `VALUE_PARAMETER_SOURCE`, the latter standing at `PUBLIC_HEADER_PATH` so that
    its `char const*` parameter is at the boundary. `RAW_POINTER_SOURCE` holds a multiplication, a dereference of a
    `std::unique_ptr`, an `operator*`, a `std::unique_ptr<T> const&` parameter, a
    `std::optional<std::reference_wrapper<T>>` parameter and a function reference.

### Rows of decision 55

78. **Decision 55's table changes by these rows, and `LEFT_TO_REVIEW` in `Scripts/lint_samples.py` follows them**: the
    first two replace the moved row "CSAFE.R9 static state; R13 namespaces", and the other three are added.

    | Rule | Enforced by | Left to review |
    |---|---|---|
    | CSAFE.R9 static state | `cppcoreguidelines-avoid-non-const-global-variables`, `skeleton-mutable-static` (static, `thread_local`) | state behind pointers |
    | CSAFE.R13 namespaces | `skeleton-anonymous-namespace`; `skeleton-static-function` (a `static` function at namespace scope) | a helper held by a namespace-scope constant, such as a lambda |
    | CPS.R72 helper forms | `skeleton-anonymous-namespace`, `skeleton-static-function`; `-Wmissing-prototypes` (clang), `-Wmissing-declarations` (GCC), and clang's as `clang-diagnostic-missing-prototypes` under lint | the `detail` namespace; the declaration atop its `.cpp`; a helper another file re-declares; a padded name; a test that calls a helper |
    | CPS.R73 raw pointers | `skeleton-raw-pointer` (written pointer types, the host boundary exempt); `readability-qualified-auto` (a deduced pointer local) | the form chosen instead; a pointer no `*` spells; each waiver's reason |
    | CSAFE.R4 pointer members | `skeleton-raw-pointer-member` (unwaivable) | a member whose pointer type no `*` spells |

79. **No clang-tidy check is added by decisions 63 to 78**: each new rule is lint's own text rule, and every other
    check the rows name was already enabled.

### Text read as translation leaves it (SSC.F52, SSC.D117, SSC.D142, SSC.D167)

80. **Every text rule reads the source with its line continuations joined**: every backslash that ends a line, with any
    blanks or tabs between it and the newline, is removed together with that newline, as translation phase 2 splices them
    (GCC and clang splice the blanks too, with a warning), and a match is reported at the line where it starts in the
    file. Within a raw literal they stay, as translation reverts them there. A split token is then refused like an unsplit
    one, and the guards stay silent; the samples are the suppression rule's in `Scripts/lint_samples.py`.

81. **A comment then stands for one space, as translation phase 3 has it**, so that a comment over several lines parts
    no directive: `#/*`, a newline and `*/ pragma` is one. The digraph of a directive is read where only blanks stand
    before it on its own line, which is every place it can start a directive, so that reading it before a comment is
    joined gives the same. `%:%:` is the digraph of `##` and starts none.

### The compiler's part of CPS.R72

82. **The compiler's warnings own CPS.R72's rule that a helper is declared before it is defined**: a definition with
    external linkage and no earlier declaration is `-Wmissing-prototypes` on clang and `-Wmissing-declarations` on
    GCC, which fired on thirteen helpers in unit 1 (SSC.F52), and lint reports clang's as
    `clang-diagnostic-missing-prototypes` under the clang set. The MSVC set holds no such warning and needs none beside
    the other two builds. Neither warning reports internal linkage, which is why `skeleton-anonymous-namespace` and
    `skeleton-static-function` stand beside them.
83. **The [warning spec](./warnings-decisions.md) needs one decision under "What the code does to stay silent"**,
    which this spec does not make: "18. **A helper is declared before it is defined**, at the top of its own `.cpp` or
    in an internal header (CPS.R72): a definition with no declaration before it is `-Wmissing-prototypes` on clang and
    `-Wmissing-declarations` on GCC, which fired on thirteen helpers in unit 1's file namespaces (SSC.F52), and those
    two warnings own that part of CPS.R72."

### JavaScript

84. **`python Scripts/dev.py lint` covers C++ alone, and the JavaScript under `tools/oracle` stays outside it**, so
    naming a `.mjs` file keeps its refusal as naming no covered C++ file (SSC.F63). Every rule lint owns is a C++
    rule. A machine for JavaScript would be a linter installed as a package, which the
    [oracle spec](./oracle-decisions.md) refuses by keeping `tools/oracle` plain modules with no `package.json` and no
    `node_modules`, and whose download is the user's decision, as foundation §3 leaves formatting Python and CMake. The exporter is held by its own proofs,
    `oracle.test.mjs` and `oracle check`, which fails on any byte against the committed tree, and its style by
    reviewers under typescript-style and typescript-safety.

### Citations

85. **Each tooling citation of a moved decision names this spec**: a comment's "foundation decision n", for n from 45
    to 61, becomes "lint decision n", and a sample's rule label "foundation 47", "foundation 49", "foundation 50" or
    "foundation 52" becomes "lint n". "foundation 19" and every citation of decisions 40 to 44 stay. §4 lists the
    places.

### One clang stage at a time per Windows account (SSC.D296, SSC.D308, SSC.D310)

86. **One lint run per Windows account on this machine runs its clang stage at a time across all worktrees and
    clones** (SSC.D308). A run's pool already starts one process per logical CPU (decision 90), so two pools finish
    no sooner and multiply memory. Each account uses one lock in its local folder (decision 87). A key based on
    the repository path would give each worktree its own lock.
87. **The lock is an exclusive lock that the operating system holds for the process**, on `lint.lock` in
    `LOCK_FOLDER`, under `AppData/Local/Temp` of the account's profile directory, which
    `windows_api.profile_directory` reads for the process's token. No environment variable moves it: `TEMP` and `TMP`
    are the caller's (foundation 42), a sandbox or agent harness may give each session its own, and the shell's known
    folders expand the caller's `USERPROFILE`. It is taken without blocking by `msvcrt.locking`, standard library
    alone, and every lint run is a Windows process. A folder or file that cannot be opened is a refusal, and no run
    goes on unlocked.
88. **No lock outlives its process, so a stale lock needs no recovery and nothing ever breaks one**: the holder
    unlocks it before it closes the file, the operating system frees it when its process ends, killed or not
    *(unmeasured: how soon after a kill)*, and no timeout or deletion frees a lock another process holds. Once it has
    the lock, the holder replaces `holder.txt` whole, written beside it and renamed over it, with its process id, that
    process's creation time, the root it lints and when it took the lock, and empties it the same way before it lets
    go, so that every write is made under the lock. A record stays only when its holder was killed or could not empty
    it, and a failed emptying changes nothing that the run reports. A waiter names a holder only when the record's id
    is running with its creation time (`windows_api.creation_time`); an empty record, one that cannot be read after
    the writer's number of attempts, or one whose process has ended or whose id is reused, names none, and no fault of
    the record refuses.
89. **The lock covers lint's clang stage and the tooling sample proof.** The two `lint_tidy` passes use clang's
    preprocessor for decision 50 and clang-tidy for decision 49, as `lint_paths` runs them for `lint`, for `check` and
    for `verify`'s `check`. A run takes the lock before it reads anything it reports, so that a wait leaves nothing
    stale: holding it, it prints `check`'s commit and tree lines, lists and reads the files and makes one
    `parallel_map` of the clang passes. It then lets go, runs every file's other passes, formatting and the text rules,
    unheld, and then `check`'s source checks. A run with no file for the clang passes takes no lock. The entire
    `lint_proof.prove` sample proof takes the same lock because it also starts a pool of clang processes. Formatting,
    source checks, builds and test execution stay outside the lock (verification 10 and 11, SSC.D196).
90. **The per-run pool stays bounded as it is**: both maps of a run are `programs.parallel_map`, at most
    `os.cpu_count()` at once, so at most one such pool of lint's clang processes runs per account. A killed run adds no
    pool of its own: the job object of each of lint's clang jobs, the preprocessor's and clang-tidy's, kills what it
    holds when its last handle closes (SSC.D322), which the system does as the holder ends. No other program call does
    so (SSC.D325), so a build's helpers are not killed. A program starts suspended and is then assigned to its job, so
    a holder killed between starting a clang process and assigning it leaves a suspended process that never runs.
91. **A waiter retries the lock once a second, says why it waits, and refuses after `WAIT_SECONDS`, never hanging**:
    when it first finds the lock held, and again when the holder changes, it prints and flushes
    `waiting for clang: held by process <id> linting <root> since <UTC time>`, or, when the record names none (decision
    88), `waiting for clang: held by a run with no current record`. Past the wait it raises a refusal, so the operation
    prints `refused: waited <s> s for clang, held by` and the holder as its last waiting line named it, prints no
    finding, and ends `INCOMPLETE` with exit status 2 (foundation 27); in `verify` that ends the `verify` there, as any
    refusal of its `check` does. The order in which waiters are admitted is unspecified, and the wait bounds any.
    The limit is 3,600 seconds (SSC.D310). A run whose `HEAD` moves while it waits for the lock is refused too, once it
    has the lock and before it reads or prints anything, and so ends `INCOMPLETE` (SSC.D325): the Python rules and
    waivers it loaded before the wait may not be the new commit's.
92. **The lock changes nothing that a run reports**: a run that finds it free prints byte for byte what it printed
    before decision 86, and one that waited prints the same after its waiting lines. Each file's report is its unheld
    passes' and then its clang passes', in `file_findings`'s order, so no finding, refusal, waiver line, verdict or exit
    status moves. `file_findings` keeps all its passes, through `run_passes`, for the sample proof. No operation,
    option or flag names the lock, its count or its wait (foundation 40): each is a constant in `lint_lock.py`.
93. **Contention tests patch `LOCK_FOLDER` and `WAIT_SECONDS` in process** so simulated holders never block a
    real run. The sample proof and tests that invoke real `lint` or `check` take the real lock. Tests read past any
    waiting line:
    - held by a stub: a stub process takes the lock and records itself, and a clang stage waits, prints the waiting line
      naming the stub's id and root, and once the stub lets go returns the report and prints the lines an unheld run
      gives;
    - stale: the lock of a stub killed while holding it is taken by the next clang stage with no waiting line; under a
      lock held by a stub that records nothing, an empty record, one naming an ended process and one naming a running
      id with another creation time each give the waiting line that names no holder;
    - timing out: with the wait patched to one second, a held lock gives the refusal naming the stub, no finding and
      the verdict `INCOMPLETE`, and leaves the stub's lock held and its record unchanged;
    - letting go: after a clang stage, the record is empty and the lock is free, whether the stage ended or raised.
94. **The implementing change adds to `CLAUDE.md`'s Commands** that `lint` and `check` wait their turn for clang across
    the worktrees and clones of one Windows account, printing who holds it, and end `INCOMPLETE` past the wait.
95. **`viewer check` takes the same lock as `lint` and `check`** (SSC.D310): `lint.window_report` runs the
    window's clang-tidy under `lint_lock.held`, as decisions 86 to 93 give it, and takes none when the window has no
    file. It records `HEAD` before the wait and refuses past it (decision 91), reads the window's files only once it
    holds the lock (decision 89), and changes nothing that its report says (decision 92).

### The ARM64 target reads only what branches on the architecture (SSC.D359, SSC.D360)

98. **`lint` and `check` run clang-tidy and the unreached-branch preprocessing for `x86_64-pc-windows-msvc` on every
    file, and for `aarch64-pc-windows-msvc` only on a file that branches on the architecture** (SSC.D360, amending
    decisions 49 and 50). Formatting and the text rules are unchanged. A file that does not branch has the same findings
    as before only where its ARM64 run found nothing the x86-64 run did not; that is shown on the real tree by
    `check-full` ending `PASS` with the same waivers as `check` (decision 100), and no file is named in the tooling for
    the ARM64 target. Each `lint` and `check` run prints `ARM64 target: read N of M files`, so that a file joining or
    leaving the set shows in its output.
99. **A file branches on the architecture by a rule `Scripts/lint_targets.py` computes from the files and the compiler,
    never from a list.** An architecture macro is a name that `clang -dM` shows defined for one target and not the
    other (`_M_X64`, `__x86_64__`, `_M_ARM64` and `__aarch64__` are among them). A macro both targets define is not
    one, whatever its value: the toolset's version, `_MSC_VER`, differs because the machine's toolset detection does.
    A file branches when one of its preprocessor directives, read with comments and literals blanked and line
    continuations joined, names an architecture macro or an operator that the compiler answers per target, any
    `__has_` or `__is_target_`. A file that adds such a directive joins the set with no other change.
    - The rule reads the file's own directives alone. A file that only includes an architecture-branching header is read
      on x86-64 alone: clang-tidy reports nothing in a header against its includer (`HeaderFilterRegex`), and each header
      is linted as a file of its own, on both targets.
    - The rule does not see three more things, and only `check-full` covers them: a directive that tests a macro an
      included header defines from the architecture, a directive that tests the value of a macro both targets define,
      and a use of an architecture macro in code outside every directive, which is no branch of the preprocessor. Tests
      pin each. *(unmeasured: whether a file does any of them)*
    - `clang -dM` is a clang run: it runs inside the lock of decisions 86 to 93 with `kill_on_close`, at the first file
      that asks. One that cannot run is a refusal of the run, as every clang failure is, and each file is then read on
      both targets.
100. **`python Scripts/dev.py check-full` is the full run, the gate before a merge to `main` (SSC.D359 as amended).**
    It is `check` whole, with the ARM64 target reading every file as well. It takes no argument or flag, keeps `check`'s
    report, source checks and verdict line, and reads no cache: SSC.D359's per-file cache is a later unit, and
    `check-full` will stay outside it. `check`, `test` and `verify` keep their meaning, and `verify`, `verify all` and
    `validate-changes` run the narrow `check`: the standard run is narrow and the merge to `main` is full. Until node
    1's gate unit wires `check-full` into the gate, it is run by hand and nothing enforces it. `file_findings`, which
    the sample proof runs, and `viewer check`'s window files keep both targets on every file.

## 3. Deferred (explicitly out of scope)

- A pre-pass over the tree, so that an alias declared in one file reaches the by-value and raw-pointer rules in
  another (SSC.D131): each rule reads one file, and reviewers cover the rest.
- Linting JavaScript: it needs a package, which is the user's decision.
- File-local types: CPS.R72 speaks of helpers, and a class that two sources define differently in their `detail`, with
  members defined inline, is an ODR violation that no build outside unity reports. Whether such a type takes CPS.R72's
  form is the user's question; decision 65's sample structs follow the form until it is answered.
- Admitting waiters in their order of arrival: no waiter has been seen starved, and decision 91's wait bounds any.

## 4. Retirement

- Foundation decisions 45 to 61 leave [foundation](./foundation-decisions.md), which says where they went.
- The `detail::sample_tests_file` namespace of `FRAMEWORK_SOURCE`, and the CSAFE.R13 `LEFT_TO_REVIEW` words "the file
  namespace's name".
- These citations are repointed under decision 85: `.claude/hooks/format-cpp.py` (60); `Scripts/lint.py` (45 to 57);
  `Scripts/lint_files.py` (45 and 48); `Scripts/lint_proof.py` (58); `Scripts/lint_samples.py` (58 in its docstring,
  55 above `LEFT_TO_REVIEW`, and the labels "foundation 47", "49", "50" and "52"); `Scripts/lint_source.py` (53);
  `Scripts/lint_text_rules.py` (52 to 56); `Scripts/lint_tidy.py` (49 and 50); `Scripts/lint_value_parameters.py`
  and `Scripts/value_parameters.py` (55); `Scripts/lint_waivers.py` (51); and decision 1 of
  [verification tiers](./verification-decisions.md), "(foundation 61)".

## 5. User rulings (SSC.D307, SSC.D310)

| Setting | Approved value |
|---|---|
| Concurrent clang stages | One per Windows account across all worktrees and clones |
| Maximum wait | 60 minutes, then `INCOMPLETE` |
| Tooling sample proof | Hold the same lock for the entire proof |
