---
name: cpp-style
description: >
  C++20 conventions for this host-independent, standard-library-only geometry library: naming, headers, value
  construction, auto and const, parameters, lambdas, comments and decomposition. Use whenever you write, edit, plan or
  review a .h, .hpp or .cpp file in this repository, or discuss its C++ style, naming or structure. Every rule carries
  a citable serial (CPS.R<n>).
---

# C++ Style

**Load the `cpp-safety` skill as well.** It holds the rules whose violation compiles and then crashes, corrupts, races,
leaks or gives a different answer; this skill holds the conventions that pick one form among forms that all work. The
design principles are `low-entropy-design`'s. Each rule is cited as `CPS.R<n> <label>`, and
`python Scripts/journal.py show CPS.R<n> --why` prints a rule with its reasons, which are at the end of this file.
Layout and what [`Scripts/lint_samples.py`](../../../Scripts/lint_samples.py) lists belong to
`python Scripts/dev.py check`; the rules' texts stay for writers.

## Naming

- **[CPS.R1 pascal-case]** *(retired: CPS.R62)* Names are `snake_case`.
- **[CPS.R62 snake-case-names]** Name namespaces, types, concepts, functions, variables, parameters, members, enums and
  their values, files, include directories, CMake targets and executables in `snake_case`, with no prefix for the kind
  of type; the library's root namespace is `skeleton_solver`.
  - Exception: a macro, which `CPS.R3 prefixed-macro-names` names.
  - Exception: a template parameter is PascalCase, as in the standard library.
  - Exception: a name a host dictates, such as a Godot class name, follows that host inside its binding only.
  - Exception: a conventionally upper-case document or tool-dictated file keeps its name (`LICENSE`, `CHANGELOG.md`,
    `THIRD_PARTY_NOTICES.md`, `CMakeLists.txt`).
- **[CPS.R2 verb-method-names]** Name functions with verbs: a bool-returning function asks a question (`is_convex`,
  `can_split`); a procedure is a strong verb and object (`insert_vertex`).
- **[CPS.R3 prefixed-macro-names]** Name a macro in `SCREAMING_SNAKE_CASE`, prefixed with the library's name.
- **[CPS.R4 using-over-typedef]** Declare aliases with `using`, never `typedef`.
- **[CPS.R64 trailing-underscore-private]** Give a data member that has earned being private a trailing underscore.
  - An accessor that would share the member's name is a reason to question the design under
    `CPS.R69 accessor-justifies-itself`, before it is a naming problem.
- **[CPS.R65 no-host-macro-names]** Never give a name the spelling of a common host's lower-case macro, such as
  `check`, `verify`, `ensure`, `min`, `max`, `near`, `far`, `small` or `interface`.
- **[CPS.R66 qualify-namesake-type]** Where a member or variable shares its type's name, spell that type qualified
  (`skeleton_solver::graph graph;`).

## Data and encapsulation

- **[CPS.R67 open-data-by-default]** Write data as a `struct` with public members and the operations on it as free
  functions; a class, member function, base, virtual or wrapper is added only for a need it can name.
- **[CPS.R68 private-needs-invariant]** Make a data member private only to protect a named invariant that outside code
  could otherwise break, such as the agreement of two members; "encapsulation" alone is no reason.
- **[CPS.R69 accessor-justifies-itself]** An accessor to a private member shows, by its shape or else by a one-line why,
  what it permits and how the member's invariant survives it; where it cannot, change the design.
  - An accessor that lets a caller do whatever a public member would undermines the reason for privacy: make the member
    public and delete the accessor.
- **[CPS.R70 no-accidental-type-pun]** Within a struct, and within a parameter list, let no field's value
  brace-initialise a field of a different meaning: where one would, type ids and indices by what they index, scalars by
  quantity, and two roles of one kind by role.
  - A role of an id wraps that id; a role of a scalar wraps the number directly.
  - A field that can name two kinds of element is a `std::variant` of their ids, never a bare integer read by another
    field's value.
  - Exception: a point's `(x, y)`.
  - Exception: a directed edge's `(source, target)`, which are both node ids or node indices.
  - Exception: `vector2` and `double` against `normalisation`, placed beside the public types' checks alone
    (SSC.D178).
- **[CPS.R71 strong-value-only]** Write a strong type only as an alias of `strong_value<Tag, Value>`, an open struct
  with a public `value`, a defaulted default constructor, an explicit converting constructor and defaulted equality,
  and with no ordering or arithmetic; this need is one `CPS.R67 open-data-by-default` accepts.
  - The defaulted equality is constrained to a value type that is not floating-point, and library code compares
    floating-point values through `.value` (SSC.D167).

## Dependencies

- **[CPS.R5 standard-library-only]** Use only the C++20 standard library in library code; a host's types, macros and
  headers never appear in it.

## Where new code goes

Before editing an existing header, count the files that include it. Compile cost decides when and how a change is made,
never whether the right design is made.

- **[CPS.R6 one-type-per-header]** Give each header one primary type and name the header for it.
  - It may also hold types that exist only to serve that type: nested types, its params and result structs, and an
    enum only it uses.
- **[CPS.R7 forward-declare-over-include]** Include a project header only where the complete type is needed (by-value
  members, base classes, containers of values, inline bodies that use it); forward-declare project types everywhere
  else, and never forward-declare a standard-library type.
- **[CPS.R8 heavy-includes-in-cpp]** Put heavy includes and non-trivial inline bodies in the `.cpp`, and never include
  an umbrella header from inside the library.
- **[CPS.R9 new-type-new-header]** Put a new data type in a new header, never an existing one, unless the language
  forces it there (a nested type).
- **[CPS.R10 wide-header-no-functions]** Put a new free function in a new header and source pair, never in a widely
  included header.
- **[CPS.R11 long-cpp-questioned]** Before adding to a `.cpp` over 300 lines, or to its header, decide whether the
  addition belongs in a new pair.
- **[CPS.R12 batch-header-edits]** Make every header change of a unit before its one build.

## General style

- **[CPS.R13 nullptr-only]** Write `nullptr` for a null pointer, never `NULL` or `0`.
- **[CPS.R14 no-reference-member-field]** Never declare a member field of reference type.
- **[CPS.R15 missing-override-keyword]** Mark every virtual override `override`, or `final` where no further override
  is allowed.
- **[CPS.R16 enum-class-only]** Declare enums as `enum class`; a bitmask enum has `none = 0` and defines its operators.
- **[CPS.R17 no-unprofiled-forced-inline]** Never force inlining without a profile that shows it helps.
- **[CPS.R18 mutable-needs-why]** Declare a member `mutable` only with a one-line why.
- **[CPS.R19 variadic-not-varargs]** Take variable arguments as a variadic template, never as C-style varargs.
- **[CPS.R20 no-const-value-return]** Never `const`-qualify a by-value return type.
- **[CPS.R21 default-member-initializers]** Initialise members in the class body, not a constructor list, unless the
  value depends on constructor arguments.
- **[CPS.R22 name-complex-conditions]** Name a compound boolean expression in a local
  (`bool const is_degenerate = has_repeated_point || has_zero_area;`).
- **[CPS.R23 params-struct-over-five]** Pass five or more parameters as a params struct, filled with a designated
  initializer at the call site.
- **[CPS.R24 braced-control-flow]** Brace every `if`, `else`, `for`, `while` and `do` body on its own lines, even a
  single statement.
- **[CPS.R25 string-view-constants]** Declare a string constant as `inline constexpr std::string_view`, never
  `char const*`.
- **[CPS.R26 no-const-cast]** Never write `const_cast`; an API respects const-correctness.
- **[CPS.R27 one-declaration-per-line]** Declare one variable per line.
- **[CPS.R28 no-bool-parameter]** Never take a `bool` parameter; name the modes with a two-member `enum class`.
- **[CPS.R29 outcome-not-bool]** An operation that can fail for more than one reason reports an outcome enum or result
  type, not a `bool`.
  - Exception: a genuine yes/no query returns `bool`.
- **[CPS.R30 fixed-width-when-needed]** Use a fixed-width integer where the width matters, as in a serialised value,
  `std::size_t` for a container's size, and plain `int` elsewhere.
- **[CPS.R31 generic-numeric-literals]** Write `0` and `1`, not `0.0f` and `1.0f`, in template and generic code.
- **[CPS.R32 nodiscard-ignored-results]** Mark `[[nodiscard]]` a function whose result it is a bug to ignore.
- **[CPS.R33 concepts-over-sfinae]** Constrain templates with concepts or `requires`, never SFINAE.
- **[CPS.R34 no-std-bind]** Write a lambda, never `std::bind`.

## Constructing values

- **[CPS.R35 default-then-poke]** Build an aggregate in one braced expression with every field it sets labelled; never
  default-construct a local and assign its fields.
  - Exception: a non-aggregate type, which cannot take the brace; use its constructor.
  - Exception: a field built by a loop, or set on a branch that neither a ternary nor a value-returning helper can
    express readably; brace every other field and assign that one after.
- **[CPS.R36 brace-at-call-site]** Put the braced initializer at the call site; a local that exists only to be moved
  into one call a few lines later is folded into the call.
- **[CPS.R37 build-and-return-once]** A function that only builds and returns a struct is a single `return` of a braced
  initializer.

## `auto` and `const`

- **[CPS.R38 auto-when-type-visible]** Use `auto` when the type already appears on the line (a cast, a constructor,
  `std::make_unique<T>()`).
- **[CPS.R39 explicit-auto-star]** Write `auto*` for a pointer, never a bare `auto` that hides the `*`.
- **[CPS.R40 range-for-const-ref]** Iterate with `auto const&`; use `auto&` only to mutate and by-value `auto` only
  for a deliberate copy of a trivially copyable element.
- **[CPS.R41 no-hidden-type-auto]** Never use a bare `auto` when the type is not visible on the line, outside
  range-for.
- **[CPS.R42 east-const]** Place `const` to the right of what it qualifies: `T const&`, `T const*`, `auto* const`.
- **[CPS.R43 const-on-contracts]** Make const what changes a contract: non-mutating member functions, pointers and
  references to unmodified objects, and returns by reference.

## Parameters and moves

- **[CPS.R74 by-value-default]** Take a parameter by value, unless copying it allocates, its copy is deleted, it is
  polymorphic, or its identity or mutation is the point of the call.
  - A parameter that is never plural and seems too big to copy is an architecture question first: decide why the callee
    needs that much of it, before reaching for a reference.
  - `Scripts/value_parameters.py` lists the small types that `python Scripts/dev.py check` enforces by value; the rest
    of this rule is the reviewers', since lint cannot know whether a type allocates.
- **[CPS.R44 null-means-pointer-param]** *(retired: CPS.R73)* Take a parameter as a raw pointer only when null is a
  valid argument; otherwise take a reference, a value or a span.
- **[CPS.R73 raw-pointer-policy]** Choose the form of a handle by what the code does with the object, and write a raw
  pointer only where the raw-pointer bullet allows it.
  - Owns: a value, a container or a smart pointer (`CSAFE.R2`, `CSAFE.R4`).
  - Borrows, and null is impossible: a reference, a span or a value (`CPS.R74 by-value-default`).
  - Borrows, and null is possible: split the function into one that takes the argument and one that does not. Only
    where a split is wrong, take a reference to the owning smart pointer, `std::unique_ptr<T> const&` or
    `std::shared_ptr<T> const&`. The shared form avoids the atomic reference-count bookkeeping that a by-value
    `std::shared_ptr` pays; by value is for a callee that keeps a share. Where the owner is no smart pointer, as with a
    value in a container, take a `std::optional<std::reference_wrapper<T>>`; it becomes `std::optional<T&>` when the
    library moves to C++26. Use the optional form rarely.
  - A raw pointer is allowed at the public API boundary and where its author justifies it. The boundary is a function
    that a header under `solver/include/` declares outside `detail` for a host to call, and nothing else; headers under
    `solver/src` are not exempt (SSC.D167).
  - The justification is an entry with a reason in `Scripts/lint_waivers.py`, never a comment in source.
  - Where the function also mutates, `CSAFE.R25 no-aliased-input` decides between a reference and a value.
- **[CPS.R45 no-pointless-move]** Never `std::move` a trivially copyable value or a prvalue.

## Lambdas

- **[CPS.R46 no-implicit-lambda-capture]** List every capture explicitly, never `[&]` or `[=]`.
- **[CPS.R47 short-inline-lambdas]** Keep a lambda written inline in an expression to a couple of statements.
- **[CPS.R48 explicit-large-lambda-return]** Give a large lambda an explicit return type.
- **[CPS.R49 no-iile]** Never write an immediately invoked lambda expression; extract a named function.

## Namespaces

- **[CPS.R50 private-sub-namespace]** *(retired: CPS.R63)* The implementation namespace is `detail`, since `private`
  is a keyword.
- **[CPS.R63 detail-sub-namespace]** Put implementation details in a `detail` sub-namespace of the library's namespace.
- **[CPS.R72 helper-forms]** Give a helper external linkage in the `detail` sub-namespace (`CPS.R63`), in one of two
  forms, chosen by judgement: a file-local helper is declared at the top of its own `.cpp` with its definition below,
  and a helper another file also calls is declared in an internal header.
  - A file that re-declares another file's helper has made it shared: move the declaration to the internal header. A
    test that calls an internal helper is a seam, which `CT.R13 no-test-seam` governs.
  - Name a helper as simply as it is, never padded to be unique; a collision between two simple names means the helper
    already exists, so reuse it or hoist it to the internal header.

## Comments

- **[CPS.R51 no-what-comments]** Never comment what code does; rename, or extract a named function.
- **[CPS.R52 no-process-narration]** Never narrate in source what was tried, learned or changed; that belongs in the
  commit message or the notes.
- **[CPS.R53 no-section-header-comments]** Never write a section-header comment; split the responsibility it marks.
- **[CPS.R54 no-commented-out-code]** Delete commented-out code.
- **[CPS.R55 no-conditional-block-comments]** Never explain a conditional block with a comment; extract it into a
  function whose name replaces the comment.
- **[CPS.R56 one-sentence-why]** Keep a comment that states intent to one sentence; which comments may exist at all is
  `LE.R11 comment-states-only-intent`.
- **[CPS.R57 no-restating-comments]** Never comment a name, type or signature with what it already says.

## Decomposition

- **[CPS.R58 split-by-lifetime]** Split out a group that holds no ownership: functions that act on data received by
  reference, a helper with value semantics, or short-lived computation mixed into a file of long-lived state.
- **[CPS.R59 keep-ownership-together]** Keep together what a split would scatter: owning members and the code that
  manages their lifetimes, direct member access that would become raw pointers across files, and functions sharing
  one lock.
- **[CPS.R60 extraction-is-free]** Never keep code inline to save a function call; extract it.
- **[CPS.R61 library-over-hand-rolled]** Replace these hand-rolled loops with their standard calls, the C++ forms of
  `LE.R15 use-library-algorithm`, where the call picks the same element among ties as the logic being ported:
  - A sorted-insertion loop becomes `std::ranges::lower_bound` plus `insert`.
  - A find-and-remove loop becomes `std::erase_if` or `std::ranges::find_if`.
  - A min or max scan becomes `std::ranges::min_element` or `std::ranges::max_element`.
  - A copy-if loop becomes `std::ranges::copy_if`.

## Reasons

### [CPS.R28 no-bool-parameter]

`offset(polygon, distance, false)` tells the reader nothing, and with a second flag the compiler cannot catch a swap.
The flag often appears after two near-identical functions are merged: the merge was right, the flag is the shortcut.
Before adding a second `bool` member, count the states: if some combinations are nonsense, an enum naming the legal
ones is the missing abstraction.

### [CPS.R29 outcome-not-bool]

A bare `false` throws away the reason, and the caller usually needs it to decide what to do next: too few vertices, a
non-finite coordinate and an exhausted iteration bound call for different responses.

### [CPS.R35 default-then-poke]

A default-constructed local with assigned fields is forced to be mutable, hides which fields were left default on
purpose, and is half-built for a window. One assignment is already too many: if a designated initializer compiles, it
is the required form. Designators follow declaration order.

```cpp
auto const node = skeleton_node{
    .position = position,
    .time     = event_time,
};
```

A type is not an aggregate when it has a user-declared or inherited constructor, a private or protected non-static
data member, a virtual function, or a virtual, private or protected base. A type that keeps attracting the ceremony
for that reason is usually fixed by dropping its hand-written constructor.

### [CPS.R36 brace-at-call-site]

A `std::move` on a freshly built local is the tell. A named local still earns its place when the value is used more
than once, when a loop must finish populating a field, or when inlining would bury the fields in a long argument list.

### [CPS.R41 no-hidden-type-auto]

`auto result = get_something();` leaves the reader to discover whether it is a copy or a pointer. In range-for, the
container to the right of `:` supplies the type.

### [CPS.R42 east-const]

`const auto x = get_edge();` makes a returned pointer const, not the edge it points at, though it reads the other way.
East const reads in one direction. Const on local values and by-value parameters is optional; be consistent within a
file.

### [CPS.R58 split-by-lifetime]

When a split has reasons both for and against, weigh them explicitly: where the lifetime risk outweighs the
organisational gain, the split is not made.

### [CPS.R62 snake-case-names]

`snake_case` is the norm in C++, the standard library's included. PascalCase is one host's convention, and this library
belongs to no host.

### [CPS.R65 no-host-macro-names]

A lower-case name can be spelled like a macro, and the preprocessor rewrites it wherever the host's header comes first.
The library is built inside its hosts, so it cannot choose the include order.

### [CPS.R66 qualify-namesake-type]

In `graph graph;` the unqualified name means the type before the declaration and the member after it. That is
ill-formed: GCC rejects it, and clang and MSVC accept it.

### [CPS.R68 private-needs-invariant]

`private` is a claim that outside code could break something. Made without an invariant, it is lip-service: it costs an
accessor, a constructor and the aggregate initializer, and protects nothing. A getter and setter pair over one member
is that claim and its retraction in the same class.

### [CPS.R71 strong-value-only]

A plain aggregate wrapper such as `struct node_id { int value{}; };` is no strong type: brace elision initialises it
from a bare `int`, positionally, by nested braces or by designator, so the only pun it rejects is one wrapper passed for
another. An alias of the raw type rejects nothing. The explicit constructor stops the type being an aggregate, which
closes all of these.

### [CPS.R72 helper-forms]

Internal linkage hides a helper from the linker, so two sources that define the same name build alone and collide as
one redefinition in a unity build, which is how a host compiles a vendored library. External linkage in a named
namespace fails loudly in every build for a second helper of the same name and signature, and the failure is the useful
signal: probable duplication. The same name with another signature is an overload wherever both declarations are
visible, as in unity, so the unity compile and review catch that case. Padding a name to avoid the collision hides the
duplication and lets near-identical clones multiply. Declaring a helper before its definition keeps
`-Wmissing-prototypes` (clang) and `-Wmissing-declarations` (GCC) reporting a helper that was never declared.

### [CPS.R73 raw-pointer-policy]

A raw pointer says nothing about ownership, about whether null may arrive, or about how long the object lives, so each
reader must find out from the callers. Each of the other forms states one property in its type: a smart pointer owns, a
reference cannot be null, and a reference to a smart pointer lends an object that may be absent, with the owner
visible at the call. A pointer parameter whose only job is to admit null states that property in the wrong place, and
nothing stops a caller from passing a pointer to a temporary, to an array element or to an object it will free.

A parameter that might be absent is usually two behaviours, one with the argument and one without, so two functions
state each contract in its own signature and leave no branch on null inside one body.
`std::optional<std::reference_wrapper<T>>` carries the same message for the rare case where a split is wrong and no
smart pointer owns the object, at the cost of `.value().get()`; `std::optional<T&>` is the same form without that cost.
The boundary is the one place where the host's language or API dictates the type, and a justification kept in the
waiver list reaches a reviewer with the line it excuses, where a comment in source drifts from it.

A reference to an owner is still a reference input, so `CSAFE.R25 no-aliased-input` applies to both forms: if the
callee, or anything it calls, can reset or reassign the owning pointer during the call, the reference dangles.

### [CPS.R74 by-value-default]

A by-value parameter is a copy the callee owns: nothing the callee does to its own storage can reach it, no caller can
change it part-way through the call, and its lifetime is the call's. That removes the aliasing hazard of
`CSAFE.R25 no-aliased-input`, where a reference input dangles or changes under the function's own mutation and no
sanitizer reports it. The four exceptions are the cases where a copy costs more than the guarantee: an allocation, a
deleted copy, a polymorphic type that a copy would slice, and an object whose identity or mutation is what the call is
for. A never-plural parameter too big to copy usually means the callee is asked for too little or handed too much, which
a profiler does not answer. Lint can list the small types because their size is fixed by the type's name; whether a type
allocates or is polymorphic is a property of its definition, which a reviewer reads.
