---
title: "Standalone Solver Scope: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-17
part_of: [standalone-solver-roadmap.md]
---

# Standalone Solver Scope

This spec sets the scope of the whole [roadmap](./standalone-solver-roadmap.md): an MIT-licensed C++20 straight-skeleton
library that depends only on the standard library, agrees with the upstream TypeScript, and can be demoed without a
host. It fixes the targets and the public core declarations (§1) and the behaviour every node's spec must keep (§2).
It carries no function bodies.

**Approved by the user** (SSC.D51), with 8 (SSC.D39), 21 (SSC.D41, SSC.D44), 41 (SSC.D49) and 57 (SSC.D42, SSC.D49)
ruled one by one.

**"Until parity" means until roadmap node 12, the parity milestone.** From that milestone this repository is the
frontier of the solver's design.

## 1. Type Roster

**Layer 1: `solver/`, the library, vendorable by itself**

- `skeleton_solver::core` — the solver and the input sanitiser; standard library only.
- `skeleton_solver::geometry` — offsets, rings, strips and recursive subdivision over solve results; depends on Core.
- `skeleton_solver::parcels` — parcel slicing; optional; depends on Geometry.

**Layer 2: `demo/`, the minimal in-house renderer, depending on layer 1**

- `skeleton_svg` — headless demo executable; depends on the library and nothing else.
- `skeleton_viewer` — interactive demo executable; off by default; depends on SDL3 and Dear ImGui.

**Engine packages: `bindings/`, each depending on layer 1 alone**

- `bindings/godot` — the GDExtension; depends on the library and godot-cpp.

**Downstream, outside this repository**

- The Unreal plugin — wrapped by the user around a vendored copy of `solver/`.

**Development only, in neither layer**

- `tests/` — the suites and the committed oracle; depends on layer 1.
- `tools/oracle` — the exporter that runs upstream TypeScript; never needed to build or test the library.

**Core, public input**

```cpp
namespace skeleton_solver
{
template <typename Tag, typename Value>
struct strong_value
{
    Value value{};

    strong_value() = default;
    explicit constexpr strong_value(Value initial) : value(std::move(initial)) {}
    friend bool operator==(strong_value const&, strong_value const&)
        requires(!std::floating_point<Value>) = default; // no ordering, no arithmetic
};

using perceptual_floor_length = strong_value<struct perceptual_floor_length_tag, double>; // unit space
using noise_floor_length = strong_value<struct noise_floor_length_tag, double>;           // unit space

struct vector2
{
    double x{};
    double y{};
};

enum class winding_policy { normalise, as_given };

struct hole
{
    std::span<vector2 const> vertices;
    std::span<double const> weights; // empty: all ones
};

struct solve_options
{
    std::span<double const> weights; // the outline's; empty: all ones
    std::span<hole const> holes;
    std::optional<perceptual_floor_length> perceptual_floor;
    std::optional<noise_floor_length> noise_floor;
    winding_policy winding{winding_policy::normalise};
};
}
```

**Core, public output**

```cpp
namespace skeleton_solver
{
using node_id = strong_value<struct node_id_tag, int>;
using edge_id = strong_value<struct edge_id_tag, int>;
using exterior_id = strong_value<struct exterior_id_tag, int>; // an exterior node and its edge share one
using incoming_edge_ids = strong_value<struct incoming_edge_ids_tag, std::vector<edge_id>>;
using outgoing_edge_ids = strong_value<struct outgoing_edge_ids_tag, std::vector<edge_id>>;
using clockwise_parent_id = strong_value<struct clockwise_parent_id_tag, edge_id>;
using widdershins_parent_id = strong_value<struct widdershins_parent_id_tag, edge_id>;
using length = strong_value<struct length_tag, double>;
using offset_time = strong_value<struct offset_time_tag, double>;

struct node // its id is its index
{
    vector2 position;
    incoming_edge_ids in_edges;
    outgoing_edge_ids out_edges;
};

struct edge // its id is its index
{
    node_id source{};
    std::optional<node_id> target;
    vector2 basis;
};

struct interior_edge
{
    skeleton_solver::edge_id edge_id{};
    clockwise_parent_id clockwise_parent{};
    widdershins_parent_id widdershins_parent{};
    skeleton_solver::length length{};
    std::optional<offset_time> max_offset;
    bool culled{};
};

struct loop
{
    exterior_id start{};
    int count{};
};

struct graph
{
    std::vector<node> nodes;
    std::vector<edge> edges;
    std::vector<interior_edge> interior_edges;
    std::vector<double> exterior_weights;
    std::vector<loop> loops; // 0 is the outline
    int num_exterior_nodes{};
};

struct loop_map
{
    std::vector<std::optional<node_id>> vertex_to_node; // empty optional: removed
    std::vector<edge_id> edge_to_edge;
    bool reversed{};
};

using to_unit_factor = strong_value<struct to_unit_factor_tag, double>;
using from_unit_factor = strong_value<struct from_unit_factor_tag, double>;

struct normalisation
{
    vector2 centre;
    to_unit_factor to_unit_scale{1};
    from_unit_factor from_unit_scale{1};
    bool degenerate_extent{};
};

enum class diagnostic_kind
{
    winding_normalised, vertices_canonicalised, step_failure, unresolved_edges, coaxial_completion, causality_violation,
    simultaneous_across_rings, multi_ring_step_refused, holed_topology_violation, holed_equal_time_violation,
    holed_time_order_violation, holed_planarity_violation, holed_unculled_self_loop,
};

enum class causality_oracle { offset, clearance, direction, rate };

struct causality_detail
{
    causality_oracle oracle{};
    std::variant<edge_id, node_id> element_id; // a node for clearance, an interior edge otherwise
    double magnitude{}; // unit space
};

struct diagnostic
{
    diagnostic_kind kind{};
    std::string detail; // for people; not a contract
    std::optional<causality_detail> causality;
};

enum class refusal_kind
{
    too_few_vertices, non_finite_vertex, weight_count, weight_not_finite_positive, weight_ratio,
    weight_change_without_corner, mis_wound_loop, loop_conflict,
    self_intersecting, outline_touches_itself, outline_without_area, // not upstream's
    invalid_option, input_too_large, unsupported_floating_point_environment, // not upstream's
    extent_out_of_range, // not upstream's; amended in by SSC.D147, 2026-12-18
};

using loop_index = strong_value<struct loop_index_tag, int>;
using input_vertex_index = strong_value<struct input_vertex_index_tag, int>;
using input_edge_index = strong_value<struct input_edge_index_tag, int>;

struct input_refusal
{
    refusal_kind kind{};
    std::optional<loop_index> loop;
    std::optional<std::variant<input_vertex_index, input_edge_index>> index; // an edge for a weight
    std::string detail; // for people; not a contract
};

struct solve_result
{
    skeleton_solver::graph graph;
    std::vector<diagnostic> diagnostics;
    std::vector<loop_map> loop_maps;
    skeleton_solver::normalisation normalisation;
    bool complete{};
};

struct stepped_solve_result
{
    std::vector<graph> snapshots;
    solve_result result;
    std::optional<std::size_t> first_failed_snapshot;
};

using solve_outcome = std::variant<solve_result, input_refusal>;
using stepped_solve_outcome = std::variant<stepped_solve_result, input_refusal>;

[[nodiscard]] bool is_blocking(diagnostic_kind kind);
[[nodiscard]] solve_outcome solve_skeleton(std::span<vector2 const> outline, solve_options const& options = {});
[[nodiscard]] stepped_solve_outcome solve_skeleton_stepped(std::span<vector2 const> outline,
                                                           solve_options const& options = {});
}
```

The declarations of `skeleton_solver::geometry`, `skeleton_solver::parcels` and the input sanitiser belong to their
nodes' specs.

## 2. Decisions / Specification

### Source and provenance

1. **The library is ported from the TypeScript**, module by module, and is not translated from the UE C++, because that
   C++ differs from upstream under matching names and contains descriptions of engine internals.
2. **`ue-src` is closed to implementers and reviewers**; what was proven in it reaches them only through node specs and
   the difference register.
3. **No file or passage of `ue-src` is ever committed**, so the library's release does not depend on clearing it.
4. **Upstream is pinned by commit until parity**, starting at `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, and moving the
   pin is a change of its own with a regenerated oracle.
5. **Third-party-derived routines carry notices** in `solver/THIRD_PARTY_NOTICES.md`: point-in-polygon (PNPOLY, W. R. Franklin),
   `hypot` (the V8 approach, BSD-3-Clause) and mulberry32 (CC0, Tommy Ettinger); the original paper (O. Aichholzer,
   F. Aurenhammer, D. Alberts and B. Gärtner, *A Novel Type of Skeleton for Polygons*, 1995) is cited there by name and
   is never redistributed.

### Scope

6. **The core solves simple polygons with holes and per-edge positive weights**, including stepped output and every
   upstream diagnostic that applies to such input.
7. **The whole surface of the reference C++ package is in scope**: the solver in Core, offsets and strips in Geometry,
   and parcels in Parcels, so a host that does not want land-use policy does not link it.
8. **A self-intersecting outline is refused by the solve** as `self_intersecting`, as a simplification of its boundary,
   because upstream's decompose-and-merge silently loses a lobe of a figure eight and drops culled flags; a caller with
   such input uses core's sanitiser first.
9. **Recursive subdivision is in scope, in Geometry, with upstream's limits** (single loops, at most three levels, a
   failed region reported as data), as both showpiece and conformance test; regions, trees and spines are out of the
   first release, because recursion uses none of them.
10. **Upstream's legacy entries and its unused error-budget model are not ported**, because upstream deprecates the
    former and marks the latter as not for porting.

### Embedding and API

11. **The language is C++20 without extensions or modules**, because C++20 is Unreal's documented default and minimum.
12. **Core, Geometry and Parcels depend only on the standard library** and contain no host type, macro or header.
13. **The library builds with exceptions and RTTI off**; it reports every input or solver failure as a value, and
    allocation failure is the host's.
14. **No assertion is reachable from caller data** through a public function, in any build configuration.
15. **The library has no mutable global state**, so concurrent solves on separate inputs need no synchronisation.
16. **Input is borrowed for the call and output is owned plain data**, holding no solver context and no view into input.
17. **The API is source-stable under semantic versioning from 1.0**; binary stability is not promised, because standard
    library types have no stable ABI across toolchains, so a host builds the library with its own toolchain.
18. **The sources can be dropped into a host build without CMake**, including a unity build, with no generated header.

### Agreement with upstream until parity

19. **Core agrees with upstream bit for bit until parity** on topology, numbering, flags, coordinates, times and
    diagnostic kinds, for every input outside a registered deviation, on every supported platform.
20. **Detail strings are not compared** and are no part of the contract; tests assert kinds and structured fields.
21. **The only deliberate deviations until parity** are these, and any other needs a decision and a register entry:
    - refusals are returned and not thrown;
    - self-intersection is refused;
    - an outline that touches itself within the perceptual floor, or has no visible area, is refused as
      `outline_touches_itself` or `outline_without_area` after canonicalisation, the rule upstream holds holes to;
    - invalid options are refused, because upstream returns a complete wrong answer for an infinite floor;
    - input too large to index is refused;
    - an extent the normalisation cannot scale is refused as `extent_out_of_range`, after upstream's own refusals
      and before the outline rules above (DIFF-68; amended in by SSC.D147, 2026-12-18);
    - every public `-0` is returned as +0 and an unbounded `max_offset` as absent, and no value inside a solve changes
      (DIFF-70; amended by SSC.D258, SSC.D263, SSC.D300);
    - a solve in an unsupported floating-point environment is refused;
    - the step loop is bounded and reports exhaustion as `step_failure`;
    - parcel area is computed relative to the parcel, so it holds far from the origin.
22. **A step stops at its first failure**, with the same graph mutations as upstream's throw and nothing after them.
23. **A shared-source pair is not marked culled until parity**, as upstream, although the reference C++ marks it.
24. **Until parity the normalisation exponent is upstream's `round(log2(side))`, looked up in a threshold table** generated from the
    pinned upstream runtime, because the platforms' `log2` may disagree next to a half step and Core calls none of them.
25. **An upstream defect is reproduced until parity and may be cured here afterwards**: it stands as a known red, which
    holds up no node or release, unless the TypeScript cures it first and the pin moves, and it is never repaired
    silently.
26. **Geometry agrees with upstream bit for bit until parity, in upstream's coordinate space**, with any angle it
    decides by computed identically on every platform, because recursion feeds its output back into the solver and
    spreads a one-bit difference through the tree. *(amended by SSC.D297)* The plain-root `compute_hypotenuse` is
    outside this rule until a site calls it, and a site may call it only where its operand bounds are proven and the bit
    parity is shown *(amended by SSC.D314)*.

### Determinism

27. **The library owns its `hypot`**, because the platform's differed from upstream's on 38% of measured inputs.
    *(amended by SSC.D297)* It owns two forms: `compute_hypotenuse_slow`, V8's, for every other site, and
    `compute_hypotenuse`, a plain root with an `assert` of its unit-space contract (SSC.D293), which no site calls until
    its operand bounds are proven and its bit parity is shown (scope 26, SSC.D292, SSC.D314).
28. **Every library source guards its own floating point**, setting precise semantics and contraction off ahead of any
    other code, so a host needs no compiler flag; it refuses to compile only where the guard is known to fail and the
    compiler makes that detectable, as GCC and clang do for fast and finite-only maths.
29. **Every public solve checks the floating-point environment** for round-to-nearest, no flushing of denormals and, by a
    canary, no fused multiply-add, because a host's thread or flags can change each, and refuses the solve otherwise.
30. **No public header contains floating-point arithmetic or comparison**, because the host compiles headers with its
    own flags; so `strong_value` has no `==` for a floating-point value, and library code compares `.value`
    (SSC.D167).
31. **Sorting uses a library-owned stable sort that is defined for any comparator**, because upstream's weighted arrival
    comparator is not a strict weak ordering and would make `std::stable_sort` undefined.
32. **Every iteration order that can reach output is insertion order or an explicit sort**, never an unordered
    container's.

### Testing

33. **Until parity the oracle is generated from upstream and committed here**, so building and testing need neither Node
    nor the upstream repository.
34. **A known defect has a failing test of the correct result and an issue note**, and is never skipped, inverted,
    omitted or pinned to its wrong output.
35. **A merge requires the failing tests to be exactly the named known-red list**, so a regression, a cure or a lost
    test each stops the merge until ruled on.

### Demo

36. **`skeleton_svg` renders a solve, its steps and its diagnostics with no dependency**, so the algorithm can be shown
    in test reports, in documentation and on a machine without a display.
37. **`skeleton_viewer` uses SDL3 (zlib) and Dear ImGui (MIT) at pinned releases**, fetched by `demo/` only when that
    target is enabled, because the viewer is mostly an inspector, needing panels, text, thick lines and concave fill.
38. **The demos use only the public API**, which makes them the first proof that a host can wrap it.
39. **Agents never compile against Unreal Engine and this repository holds no Unreal code**, because compiler diagnostics
    would show engine source to the agent and the wrapper's licensing is kept apart from the library's.

### Platforms

40. **A platform is supported only where the local gate runs its tests**: Windows x64, Linux x64, and Linux ARM64 under
    emulation, all from the start.
41. **macOS is not supported in the first release**, because the project has no Mac on which to build, test or reproduce
    a failure.
42. **Verification is local**: one command on the development machine is the merge gate, and no merge waits on a hosted
    service.

### Related projects and layers

43. **Upstream means the TypeScript alone, and Piste Perfect is a sibling**: no decision, node or release waits on that
    game or is weighed by its effect on it.
44. **`demo/` depends on `solver/` and never the reverse**: nothing in `solver/` includes, links, names or has a build
    option for the demo, the tests, the tools or their dependencies.
45. **`solver/` works when copied alone**, carrying its own licence, notices, public headers, sources and CMake file, and
    it builds either through that file or as plain sources with one include path, fetching nothing.
46. **The local gate proves the layering** by copying `solver/` by itself to an empty directory and building and calling
    it there with default flags and no network.

### Determinism and the frontier

47. **Determinism is permanent**: the same version, input and options give the same bits on every supported platform,
    compiler and build configuration, in Core, Geometry and Parcels alike, with every maths function that can reach
    output owned by the library or exact under IEEE 754. No public output double is NaN or infinite, without exception:
    every `-0` becomes +0 and an unbounded `max_offset` is absent (DIFF-70; amended by SSC.D258, SSC.D263, SSC.D300).
48. **The parity milestone is the user's ruling on evidence**: Core, Geometry and recursion match the pinned upstream
    commit outside the registered deviations, and that commit of this repository is tagged.
49. **From parity this repository is the frontier**: it may cure, improve or re-architect without waiting on the
    TypeScript, and each change of output is a recorded decision with geometric invariants and reviewed goldens, never
    goldens re-recorded just to pass.
50. **From parity the TypeScript differential is a report**, kept for what it reveals and never a condition of a merge.
51. **Parcels is never held to the TypeScript's bits**, because it is ported after parity and upstream's `log`, `sin` and
    `cos` are its runtime's; it is compared by report and is itself deterministic.

### Engine packages

52. **Engine packages depend on `solver/` alone**, never on the demo or on each other, and `solver/` holds nothing for a
    particular engine.
53. **Godot is the first engine package**, because it is open source, which lets agents build, read and test against it.
54. **A package never forces a loss of precision**: where the engine's vector type is 32-bit, as Godot's is by default,
    it also takes and returns 64-bit coordinates.
55. **`solver/` is sufficient for a downstream drop-in Unreal plugin**: it builds from source inside another build with
    nothing to fetch and covers every capability of the UE C++ port, and the plugin itself is written and held outside
    this repository.

### Versioning

56. **A vendored copy identifies itself**: `solver/` carries its version in a public header, as compile-time constants,
    and its own `CHANGELOG.md`.
57. **A version number promises both API and solved output**, even output that was wrong, because a user may depend on
    it:
    - **major**: the API no longer matches, or an input that was solved gives different output;
    - **minor**: an input that crashed now returns, or an input that was refused safely is now solved;
    - **patch**: neither the API nor any output moves, as with a pure optimisation;
    - before 1.0, what would be major raises the minor version, and the changelog marks it as breaking.
58. **Every release's changelog entry lists API changes, output changes and upgrade steps separately**, each output
    change citing the decision that made it, with "none" written where there is none.
59. **A release is an annotated `vX.Y.Z` tag that is never moved**, and `solver/` at that tag is exactly what is
    vendored, with no export or generation step, so a diff against the tag shows a downstream copy's local edits.
60. **Between releases the version carries a `-dev` suffix**, so a copy taken from an untagged commit cannot pass for a
    release.
61. **1.0 is declared by the user**, and waits on no downstream wrapper.

### Naming

62. **Names are snake_case, applied as the standard library applies it**, because that is the C++ norm:
    - namespaces, types, concepts, functions, variables, parameters, members, enums and their values, files, include
      directories, CMake targets and executables are snake_case;
    - the root namespace is `skeleton_solver`, and the implementation namespace is `detail`;
    - macros are `SCREAMING_SNAKE_CASE` prefixed `SKELETON_SOLVER_`, and template parameters are PascalCase;
    - a name that a host dictates, such as a Godot class name, follows that host inside its binding only;
    - a data member that has earned being private takes a trailing underscore;
    - no name is a common host's lower-case macro, such as `check`, `verify`, `ensure`, `min`, `max`, `near`, `far`,
      `small` or `interface`;
    - a member or variable that shares its type's name spells that type qualified;
    - conventionally upper-case documents and tool-dictated files keep their names, such as `LICENSE`, `CHANGELOG.md`,
      `THIRD_PARTY_NOTICES.md` and `CMakeLists.txt`.

### Data and encapsulation

63. **Data is open and operations are free functions unless there is a named reason otherwise**: a member is private only
    to protect a named invariant, and an accessor to it must justify itself against that invariant, because privacy
    that an accessor undoes is ceremony.

### Input sanitisation

64. **Core includes an input sanitiser, so that no user has to write one**: given finite loops, however they cross,
    touch, overlap, repeat, nest or wind, it returns zero or more regions, each an outline with its holes, that the
    solve's boundary accepts.
65. **Sanitised regions are valid by construction**: every loop is simple and has visible area, no two parts of a region
    come within the perceptual floor, and an island within a hole is a region of its own.
66. **Sanitisation is explicit and never silent**: the solve never calls it, and it reports every repair, everything it
    dropped, and the caller's loop and edge behind each output edge, so weights and other per-edge data can follow.
67. **Sanitisation is deterministic, depends on the standard library alone, and is idempotent**: sanitising its own output
    changes nothing.

### Strong types

68. **Public data admits no accidental type-pun**: within a struct and within a parameter list, no field's value
    brace-initialises a field of a different meaning, because open data would otherwise take one meaning for another
    without a diagnostic.
    - Ids and indices are typed by what they index and scalars by quantity. Two roles of one kind are typed by role: a
      role of an id wraps that id, and a role of a scalar wraps the number directly.
    - A field that can name two kinds of element is a `std::variant` of their ids.
    - The one form of strong type is `strong_value<Tag, Value>`, because brace elision puns through an aggregate
      wrapper.
    - A point's `(x, y)` and a directed edge's `(source, target)` are exempt, as ubiquitous conventions.
    - A `vector2` and a `double` against a `normalisation` are exempt, beside the public types' checks alone (SSC.D178).
      Both reach it only by brace elision into its centre, the reverse directions do not compile, so a swapped call is
      still refused, and changing the public type would cost the settled surface to guard against a braced argument.
    - Compile-time checks over every ordered pair of fields prove it.
    - Convenience accessors over strong types are left to hardening and later, because the code starts out simple and
      readable and an accessor is easy to add.

### What versioning counts

69. **An input counts as solved when its result is complete**; the partial graph of an incomplete solve is not promised.
70. **Losing a solve is major**: an input that was solved and is now refused, incomplete or crashing.
71. **A change among failures is minor**, such as a different refusal kind for the same input.
72. **Output is every bit of a successful result** of Core, Geometry, Parcels and the sanitiser, with numbering, order and
    informational diagnostics, so a change to any of them is major, whether it comes from an accuracy fix, a better
    result, a faster algorithm that breaks ties differently, or a determinism fix that moves one platform.
73. **A changed default is major**, although the API still matches, because it changes output.
74. **The wording of detail strings is patch**, because it is not contract.
75. **An API change that can break or misdirect a caller is major**: a field inserted, appended or reordered, a parameter
    or overload added to an existing function, or a variant alternative added.
76. **An appended enum value and a deprecation are minor**, because they break only builds that treat warnings as errors;
    callers are told to keep a `default` branch.
77. **Dropping a platform or compiler, or requiring a newer C++ standard, is major**, and adding a platform is minor.
78. **The version covers `solver/` alone**, so a change to the demo, the tests, the tools or an engine package does not
    move it.

## 3. Deferred (explicitly out of scope)

- macOS support: promoted once someone on the project can debug on a Mac.
- Hosted CI: added once it is budgeted, running the same command as the local gate.
- A C binding: wanted only once a non-C++ host exists, and additive when it does.
- Language bindings and a web demo: no consumer yet.
- An Unreal plugin: wrapped downstream by the user, to keep licensing apart.
- Engine packages other than Godot: no host has asked for one.
- Unit-space offsets and strips: a candidate change for after parity, as before it every recursion tree would disagree.
- Recursion through holes or beyond three levels: a candidate for after parity; upstream supports neither.
- Decompose-and-merge inside the solve: replaced by the sanitiser, which hands back regions to solve separately.
- Contact between loops: a candidate for after parity; approved upstream and not built there.
- A faster algorithm: a candidate for after parity, once hardening has measured the cost.
- The building shell: an application of the skeleton, outside this library.

## 4. Retirement

- `ue-src/` leaves the working directory, by the user's hand, once the difference register is complete.
- The permission for implementers and reviewers to read `ue-src/`, in `CLAUDE.md` and the `cpp-*` agent definitions, is
  withdrawn when this spec is approved.
