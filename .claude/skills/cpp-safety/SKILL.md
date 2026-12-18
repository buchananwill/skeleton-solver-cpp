---
name: cpp-safety
description: >
  C++20 runtime-safety and correctness rules for this geometry library: the rules whose violation compiles and then
  crashes, corrupts, races, leaks or gives a different answer. Covers lifetimes, ownership, moves, shared state,
  linkage, floating-point determinism, comparators, iteration order, untrusted geometric input and bounded loops.
  Loaded by name alongside cpp-style by implementers, planners and reviewers of C++; every rule carries a citable
  serial (CSAFE.R<n>).
---

# C++ Safety

A rule lives here when breaking it compiles and then crashes, corrupts, races, leaks or gives a different answer. A
rule that picks one form among forms that all work lives in `cpp-style`; fidelity to a spec is `spec-fidelity`'s. Each
rule is cited as `CSAFE.R<n> <label>`; `python Scripts/journal.py show CSAFE.R<n> --why` prints a rule with its
reasons, which are at the end of this file.
Layout and what [`Scripts/lint_samples.py`](../../../Scripts/lint_samples.py) lists belong to
`python Scripts/dev.py check`; the rules' texts stay for writers.

## Lifetimes and ownership

- **[CSAFE.R1 no-ref-across-growth]** Never hold a reference, pointer, iterator, span or view into a container across
  an operation that can invalidate it (`push_back`, `insert`, `resize`, `reserve`, `erase`, a rehash).
- **[CSAFE.R2 no-raw-new-delete]** Never call `new` or `delete`; use a value, a container, `std::make_unique` or
  `std::make_shared`.
- **[CSAFE.R3 weak-ptr-breaks-cycles]** Break every `std::shared_ptr` reference cycle with a `std::weak_ptr`.
- **[CSAFE.R4 no-raw-pointer-member]** Never declare a raw pointer member field; hold the value inline, an index into
  its owning container, or the smart pointer that states the ownership.
  - `CPS.R73 raw-pointer-policy` gives the form of a borrow.
- **[CSAFE.R5 no-smart-ptr-get]** Never call `.get()` on a smart pointer; dereference for same-scope use, pass the
  handle when the callee stores it, and `.lock()` a weak pointer.
  - Exception: lending the raw pointer to a C API.
- **[CSAFE.R6 no-deref-address-laundering]** Never turn a smart pointer into a raw one with `&*handle`.
- **[CSAFE.R25 no-aliased-input]** Never read an input through a reference, pointer, span or view after the function
  has mutated anything that could hold it, as in `void f(std::vector<int>& values, int const& value)`.
  - Take a small trivially copyable input by value: a scalar, an id, a strong value of either, a point.
  - Copy a larger input before the first mutation that could reach it, or take an index where the element's current
    value is what is meant.
  - Exception: ported code whose upstream passes an object and depends on seeing it change keeps that behaviour under
    `CSAFE.R16 preserve-oracle-arithmetic`, reads it through an index where the container can grow, and says so in a
    one-line why.

## Deferred work and shared state

- **[CSAFE.R7 deferred-capture-owns-state]** A callable that can run after the current scope captures values or owning
  or weak handles, never a raw pointer or `this`.
- **[CSAFE.R8 no-escaping-reference-capture]** Never store, or pass to another thread, a lambda that captures locals
  by reference.
- **[CSAFE.R9 no-mutable-static-state]** Never keep mutable state in a static or global; pass it through context the
  caller holds.
- **[CSAFE.R10 synchronised-shared-state]** Guard state that more than one thread mutates with a lock or an atomic.

## Moves

- **[CSAFE.R11 no-move-from-const]** Never `std::move` a `const` object; it silently copies.
- **[CSAFE.R12 no-use-after-move]** Never read a moved-from variable; only assign to it or let it be destroyed.

## Linkage and library semantics

- **[CSAFE.R13 no-anonymous-namespace]** Never write an anonymous namespace or a file-local `static` function; a helper
  has external linkage in a named namespace, in the form `CPS.R72 helper-forms` gives.
- **[CSAFE.R14 explicit-like-neighbours]** Where neighbouring code is explicit about a library behaviour (a default
  argument, a container's order, a tie-break), be explicit about it too.

## Floating-point determinism

- **[CSAFE.R15 strict-float-semantics]** Compute in `double` under strict IEEE-754 semantics: no fast-math, no
  contraction into fused multiply-add, no extended intermediate precision.
- **[CSAFE.R16 preserve-oracle-arithmetic]** Keep the TypeScript solver's operations, evaluation order, thresholds and
  special-value behaviour; never substitute an expression or library call that is only mathematically equal.
- **[CSAFE.R17 one-home-math-functions]** Call each math function that is not correctly rounded (trigonometry,
  logarithms, `hypot`, `pow`) through one named function of this library, and never assume that the platform's version
  gives the same bits as another platform's or as the TypeScript solver's.

## Order

- **[CSAFE.R18 strict-weak-ordering]** Give every sort, heap and ordered-container comparator a strict weak ordering:
  no tolerance inside the comparison, no `<=`, and no NaN among the keys.
  - Exception: a comparator ported from the TypeScript that is inconsistent goes unchanged to the library's own stable
    sort, which is defined for any comparator (scope decision 31, DIFF-24), and never to a standard algorithm.
- **[CSAFE.R19 explicit-tie-order]** Resolve equal keys as the TypeScript solver does, with a stable algorithm or an
  explicit tie-break, never by whatever an unstable algorithm leaves.
- **[CSAFE.R20 no-unordered-iteration]** Never let the iteration order of an unordered container reach a result, a
  tie-break or the order of floating-point operations; iterate an explicitly ordered sequence.
- **[CSAFE.R21 no-ambient-nondeterminism]** Never let an address, the clock, an unseeded random source, the locale or
  thread scheduling affect a result.

## Untrusted geometric input

- **[CSAFE.R22 validate-geometric-input]** Treat every coordinate, count and index from a caller as untrusted: check
  finiteness, range and the degeneracies the algorithm cannot take before relying on them, and report a failure as an
  outcome, never only by `assert`.
- **[CSAFE.R23 checked-numeric-conversions]** Range-check before converting a floating-point value to an integer or
  narrowing an integer, and check size and index arithmetic for overflow and unsigned wrap.
- **[CSAFE.R24 bounded-loops]** Give every loop and recursion whose end depends on geometry an explicit bound derived
  from the input's size, and report exhaustion as a failure, never as a partial success.

## Reasons

### [CSAFE.R1 no-ref-across-growth]

A vector that reallocates leaves every reference, span and iterator into it dangling. A rehash invalidates iterators
even though references to elements survive. An index or key re-resolved after the mutation avoids both.

### [CSAFE.R25 no-aliased-input]

`const&` promises only that this name will not write; it does not promise that the value stays still. A caller may pass
`f(values, values.front())`, and each signature looks harmless at both ends:

- If the function grows `values`, the input dangles.
- If it only writes the elements, the input changes part-way through: scaling `{2, 3, 4}` by its own first element gives
  `{4, 12, 16}` and not `{4, 6, 8}`. Every access is valid, so no sanitizer reports it.
- The compiler must allow for both, so it reloads the input or guards its vectorised loop with an overlap test.

`python Scripts/dev.py check` refuses a parameter of a type on the list in
[`Scripts/value_parameters.py`](../../../Scripts/value_parameters.py) that is taken by reference to const or pointer to
const; no check or compiler warning reports the cases off the list, so writers and reviewers own those. TypeScript
passes a number by value and an object by reference, so a number parameter is always ported by value.

### [CSAFE.R13 no-anonymous-namespace]

A host may compile several of the library's sources as one translation unit. Equal names in different files' anonymous
namespaces or `static` functions then share one scope and collide or change overload resolution. External linkage in a
named namespace reports a collision of equal signatures in every build; the same name with another signature is an
overload wherever both declarations are visible, so the unity compile and review catch that case.

### [CSAFE.R15 strict-float-semantics]

Fast-math may reassociate, drop signed zeros and assume that NaN never occurs. Contraction changes the rounding of
`a * b - c * d`, which is exactly the shape of an orientation test, so a predicate can change sign between compilers.
The library is built by its hosts, so these requirements must hold in the build it ships.

### [CSAFE.R16 preserve-oracle-arithmetic]

Floating-point addition is not associative, and JavaScript and C++ differ where they look alike:

- `Math.round` sends ties towards positive infinity; `std::round` sends them away from zero.
- `Math.min` and `Math.max` propagate NaN and order negative zero below positive zero; `std::min` and `std::max` do
  neither.
- `Math.hypot` and `std::hypot` can differ in the last bits.
- A bitwise operation wraps a number to 32 bits; a `static_cast` of an out-of-range `double` is undefined behaviour.
- Reading past an array's end gives `undefined` in JavaScript and undefined behaviour in C++.
- A number used as a condition is false for NaN in JavaScript and true in C++.
- `Math.min()` of nothing is positive infinity and `Math.max()` negative infinity; dereferencing `std::min_element` or
  `std::max_element` of an empty range is undefined behaviour.

### [CSAFE.R18 strict-weak-ordering]

"Equal within epsilon" is not transitive: A can equal B and B equal C while A is less than C. `std::sort` has
undefined behaviour under such a comparator and can read out of bounds. An inconsistent TypeScript comparator still has
an order to port, the one the pinned runtime gives, and repairing the comparator would change the solver's output.

### [CSAFE.R19 explicit-tie-order]

JavaScript's `Array.prototype.sort` is stable and `std::sort` is not. Symmetric polygons produce equal keys routinely.

### [CSAFE.R20 no-unordered-iteration]

JavaScript's `Map` and `Set` iterate in insertion order. `std::unordered_map` and `std::unordered_set` promise no
order, so a direct substitution can pass on one standard library and diverge on another.

### [CSAFE.R24 bounded-loops]

Rounding can stop an event loop from making progress, and hostile input can make that certain. Choose a bound that
cannot fire on an input the TypeScript solver completes, so that adding it changes no result.
