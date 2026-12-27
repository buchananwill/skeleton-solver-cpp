---
title: "Bevy Package: Fixed Design Decisions"
type: decision-spec
area: embedding
status: implementing
date: 2026-12-27
part_of: [standalone-solver-roadmap.md]
---

# Bevy Package

This spec traverses node 19, Bevy package, of the [roadmap](./standalone-solver-roadmap.md), under the
[scope spec](./standalone-solver-scope-decisions.md) ("scope n") and the
[versioning spec](./standalone-solver-versioning-decisions.md). It adopts and widens the Bevy spike's crate
(`feature/bevy-spike` at 597a16d, findings accepted by SSC.D389) into a package that wraps `solver/` for Bevy 0.20.1, the
version the cargo mirror resolves today for this host's Rust 1.97.1, on Linux x64 (SSC.D654), and is verified on Windows
x64 on the user's host at the first release, node 17 (SSC.D676). It ships Core now;
Geometry's surface joins as nodes 10 and 11 land, and Parcels as an optional part after node 15 (SSC.D656). It states the
test of "simple and workable" that decides whether the hand-written C interface is kept (SSC.D621). It is a yielding
track (SSC.D592), and its exit closes only after node 12, when goldens exist. It fixes declarations (§1, in code blocks)
and behaviour (§2, in numbered requirements), and carries no function bodies.

Measured on this host on 2026-12-27: `cargo info bevy` resolves 0.20.1 (`rust-version` 1.97.1; no 0.21 exists on the
mirror). `bevy_app` and `bevy_ecs` 0.20.1 with default features off and `std` on lock 116 packages, build in 26 s and run
a system in a headless `App`. A blank project on the umbrella `bevy` 0.20.1 with default features off and `std` on locks
219 packages, builds in 40 s, and runs `MinimalPlugins` headless to `AppExit::Success`. `rustc`, `cargo-clippy` and
`rustfmt` are at `/usr/local/bin`, with no rustup.

## 1. Type Roster

**Package layout: `bindings/bevy/`, depending on `solver/` alone**

- `bindings/bevy/Cargo.toml` — the package `skeleton_solver_bevy` and the root of a workspace whose one other member is
  `oracle`.
- `bindings/bevy/Cargo.lock` — the committed lock of that workspace.
- `bindings/bevy/build.rs` — compiles `solver/`'s Core and Geometry sources and the shim with the `cc` crate.
- `bindings/bevy/shim/skeleton_solver_c.h` and `shim/skeleton_solver_c.cpp` — the hand-written C interface.
- `bindings/bevy/src/` — the Rust surface; `src/ffi.rs` is private and holds every `unsafe` block of the package.
- `bindings/bevy/tests/` — the integration tests: `solve_oracle.rs`, `boundary_oracle.rs`, `host_environment.rs`,
  `interface.rs`, `plugin.rs`.
- `bindings/bevy/oracle/` — the package `skeleton_solver_bevy_oracle`, `publish = false`: the readers and comparison of
  `tests/oracle`, used only by the tests and the blank project.
- `bindings/bevy/blank/` — the package `skeleton_solver_bevy_blank`, a blank Bevy project in a workspace of its own with
  its own committed `Cargo.lock`, consuming the package by a path dependency.

**Manifest**

```toml
# bindings/bevy/Cargo.toml
[package]
name = "skeleton_solver_bevy"
version = "0.1.0-dev"
edition = "2024"
rust-version = "1.97.1"
license = "MIT"
publish = false
links = "skeleton_solver"

[dependencies]
bevy_app = { version = "=0.20.1", default-features = false, features = ["std"] }
bevy_ecs = { version = "=0.20.1", default-features = false, features = ["std"] }

[build-dependencies]
cc = "1"

[dev-dependencies]
skeleton_solver_bevy_oracle = { path = "oracle" }

[workspace]
members = ["oracle"]
exclude = ["blank"]
```

**The C interface**

**Amended by SSC.D711**: the interface keeps the C ABI and its header is C++ alone, adapting the C form below under
SF.R4. Every function is declared `extern "C"` and `noexcept`; each record is a plain `struct` with no `typedef`; each
enum is an `enum class skeleton_solver_<name> : std::int32_t` whose enumerators are the library's in its order, in
`snake_case`, ending in `count`; the absent value is `inline constexpr std::int32_t skeleton_solver_absent = -1`; a
record's field or a parameter that holds an enum's value has that enum's type; and sizes are `std::size_t`. The layout
and the bits seen from Rust are unchanged.

```c
// bindings/bevy/shim/skeleton_solver_c.h
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define SKELETON_SOLVER_ABSENT (-1) // an absent id or index
typedef struct skeleton_solver_vector2 { double x; double y; } skeleton_solver_vector2;
typedef struct skeleton_solver_optional_double { bool has_value; double value; } skeleton_solver_optional_double;
// One constant per library enumerator, in the library's order, prefixed by the enum's name, ending in a _COUNT.
enum skeleton_solver_winding_policy { SKELETON_SOLVER_WINDING_POLICY_NORMALISE, /* ... */ };
enum skeleton_solver_diagnostic_kind { SKELETON_SOLVER_DIAGNOSTIC_KIND_WINDING_NORMALISED, /* ... */ };
enum skeleton_solver_causality_oracle { SKELETON_SOLVER_CAUSALITY_ORACLE_OFFSET, /* ... */ };
enum skeleton_solver_refusal_kind { SKELETON_SOLVER_REFUSAL_KIND_TOO_FEW_VERTICES, /* ... */ };
enum skeleton_solver_element_kind { SKELETON_SOLVER_ELEMENT_KIND_EDGE, SKELETON_SOLVER_ELEMENT_KIND_NODE };
enum skeleton_solver_index_kind { SKELETON_SOLVER_INDEX_KIND_NONE, SKELETON_SOLVER_INDEX_KIND_VERTEX,
                                  SKELETON_SOLVER_INDEX_KIND_EDGE };
typedef struct skeleton_solver_options {
    skeleton_solver_optional_double perceptual_floor;
    skeleton_solver_optional_double noise_floor;
    int32_t winding; // a skeleton_solver_winding_policy
} skeleton_solver_options;
typedef struct skeleton_solver_normalisation {
    skeleton_solver_vector2 centre; double to_unit_scale; double from_unit_scale; bool degenerate_extent;
} skeleton_solver_normalisation;
typedef struct skeleton_solver_enum_counts {
    int32_t diagnostic_kinds; int32_t causality_oracles; int32_t refusal_kinds;
} skeleton_solver_enum_counts;
typedef struct skeleton_solver_version_record {
    int32_t major; int32_t minor; int32_t patch; size_t string_length;
} skeleton_solver_version_record;
typedef struct skeleton_solver_refusal_record {
    int32_t kind; int32_t loop; int32_t index_kind; int32_t index; size_t detail_length;
} skeleton_solver_refusal_record;
typedef struct skeleton_solver_result_record {
    bool complete; skeleton_solver_normalisation normalisation;
    size_t diagnostic_count; size_t loop_map_count; size_t snapshot_count;
    bool has_first_failed_snapshot; size_t first_failed_snapshot;
} skeleton_solver_result_record;
typedef struct skeleton_solver_diagnostic {
    int32_t kind; bool has_causality; int32_t oracle; int32_t element_kind; int32_t element_id; double magnitude;
    size_t detail_length;
} skeleton_solver_diagnostic;
typedef struct skeleton_solver_loop_map_record {
    size_t vertex_count; size_t edge_count; bool reversed;
} skeleton_solver_loop_map_record;
typedef struct skeleton_solver_graph_record {
    size_t node_count; size_t node_edge_id_count; size_t edge_count; size_t interior_edge_count;
    size_t exterior_weight_count; size_t loop_count; int32_t num_exterior_nodes;
} skeleton_solver_graph_record;
typedef struct skeleton_solver_node {
    skeleton_solver_vector2 position; size_t in_first; size_t in_count; size_t out_first; size_t out_count;
} skeleton_solver_node; // in_ and out_ index the graph's node edge id pool
typedef struct skeleton_solver_edge {
    int32_t source; int32_t target; skeleton_solver_vector2 basis;
} skeleton_solver_edge;
typedef struct skeleton_solver_interior_edge {
    int32_t edge_id; int32_t clockwise_parent; int32_t widdershins_parent; double length;
    skeleton_solver_optional_double max_offset; bool culled;
} skeleton_solver_interior_edge;
typedef struct skeleton_solver_loop { int32_t start; int32_t count; } skeleton_solver_loop;
typedef struct skeleton_solver_canonical_record {
    size_t vertex_count; size_t remap_count; int32_t removed; double max_deviation; int32_t pinned;
    int32_t pinned_under_floor;
} skeleton_solver_canonical_record;
typedef struct skeleton_solver_outcome skeleton_solver_outcome;     // owned: a stepped_solve_outcome
typedef struct skeleton_solver_canonical skeleton_solver_canonical; // owned: a canonicalise_outcome
typedef struct skeleton_solver_refusal skeleton_solver_refusal;     // borrowed from its owner
typedef struct skeleton_solver_graph skeleton_solver_graph;         // borrowed from its outcome
// solve: loop 0 is the outline; vertices and weights hold every loop's, concatenated in loop order
skeleton_solver_outcome* skeleton_solver_solve(skeleton_solver_vector2 const* vertices,
    size_t const* loop_vertex_counts, double const* weights, size_t const* loop_weight_counts, size_t loop_count,
    skeleton_solver_options options);
skeleton_solver_outcome* skeleton_solver_solve_stepped(skeleton_solver_vector2 const* vertices,
    size_t const* loop_vertex_counts, double const* weights, size_t const* loop_weight_counts, size_t loop_count,
    skeleton_solver_options options);
skeleton_solver_canonical* skeleton_solver_canonicalise(skeleton_solver_vector2 const* vertices, size_t vertex_count,
    double const* weights, size_t weight_count, skeleton_solver_optional_double perceptual_floor);
// free
void skeleton_solver_outcome_free(skeleton_solver_outcome* outcome);
void skeleton_solver_canonical_free(skeleton_solver_canonical* canonical);
// borrow: null where there is none
skeleton_solver_refusal const* skeleton_solver_outcome_refusal(skeleton_solver_outcome const* outcome);
skeleton_solver_refusal const* skeleton_solver_canonical_refusal(skeleton_solver_canonical const* canonical);
skeleton_solver_graph const* skeleton_solver_outcome_graph(skeleton_solver_outcome const* outcome);
skeleton_solver_graph const* skeleton_solver_outcome_snapshot(skeleton_solver_outcome const* outcome, size_t index);
// read
skeleton_solver_refusal_record skeleton_solver_refusal_read(skeleton_solver_refusal const* refusal);
skeleton_solver_result_record skeleton_solver_outcome_read(skeleton_solver_outcome const* outcome);
skeleton_solver_loop_map_record skeleton_solver_outcome_loop_map_read(skeleton_solver_outcome const* outcome,
    size_t index);
skeleton_solver_graph_record skeleton_solver_graph_read(skeleton_solver_graph const* graph);
skeleton_solver_canonical_record skeleton_solver_canonical_read(skeleton_solver_canonical const* canonical);
skeleton_solver_version_record skeleton_solver_version(void);
skeleton_solver_enum_counts skeleton_solver_enum_count(void);
// fill: writes exactly the count its read gave into a buffer the caller owns
void skeleton_solver_refusal_detail(skeleton_solver_refusal const* refusal, char* out);
void skeleton_solver_outcome_diagnostics(skeleton_solver_outcome const* outcome, skeleton_solver_diagnostic* out);
void skeleton_solver_outcome_diagnostic_detail(skeleton_solver_outcome const* outcome, size_t index, char* out);
void skeleton_solver_outcome_loop_map_vertices(skeleton_solver_outcome const* outcome, size_t index, int32_t* out);
void skeleton_solver_outcome_loop_map_edges(skeleton_solver_outcome const* outcome, size_t index, int32_t* out);
void skeleton_solver_graph_nodes(skeleton_solver_graph const* graph, skeleton_solver_node* out);
void skeleton_solver_graph_node_edge_ids(skeleton_solver_graph const* graph, int32_t* out);
void skeleton_solver_graph_edges(skeleton_solver_graph const* graph, skeleton_solver_edge* out);
void skeleton_solver_graph_interior_edges(skeleton_solver_graph const* graph, skeleton_solver_interior_edge* out);
void skeleton_solver_graph_exterior_weights(skeleton_solver_graph const* graph, double* out);
void skeleton_solver_graph_loops(skeleton_solver_graph const* graph, skeleton_solver_loop* out);
void skeleton_solver_canonical_vertices(skeleton_solver_canonical const* canonical, skeleton_solver_vector2* out);
void skeleton_solver_canonical_remap(skeleton_solver_canonical const* canonical, int32_t* out);
void skeleton_solver_version_string(char* out);
// call
bool skeleton_solver_is_blocking(int32_t diagnostic_kind);
skeleton_solver_vector2 skeleton_solver_normalise_position(skeleton_solver_normalisation across,
                                                           skeleton_solver_vector2 caller_position);
skeleton_solver_vector2 skeleton_solver_denormalise_position(skeleton_solver_normalisation across,
                                                             skeleton_solver_vector2 unit_position);
double skeleton_solver_normalise_length(skeleton_solver_normalisation across, double caller_length);
double skeleton_solver_denormalise_length(skeleton_solver_normalisation across, double unit_length);
double skeleton_solver_normalise_area(skeleton_solver_normalisation across, double caller_area);
double skeleton_solver_denormalise_area(skeleton_solver_normalisation across, double unit_area);
```

**The Rust surface: plain data and plain functions**

```rust
// bindings/bevy/src/input.rs
#[repr(C)] // the layout of skeleton_solver_vector2
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Vector2 { pub x: f64, pub y: f64 }
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum WindingPolicy { #[default] Normalise, AsGiven }
#[derive(Clone, Debug, Default, PartialEq)]
pub struct Hole { pub vertices: Vec<Vector2>, pub weights: Vec<f64> } // empty weights: all ones
#[derive(Clone, Debug, Default, PartialEq)]
pub struct SolveOptions {
    pub weights: Vec<f64>, // the outline's; empty: all ones
    pub holes: Vec<Hole>,
    pub perceptual_floor: Option<f64>, // unit space
    pub noise_floor: Option<f64>,      // unit space
    pub winding: WindingPolicy,
}
```

```rust
// bindings/bevy/src/ids.rs — each derives Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord, Hash
pub struct NodeId(pub i32);
pub struct EdgeId(pub i32);
pub struct ExteriorId(pub i32);
pub struct LoopIndex(pub i32);
pub struct InputVertexIndex(pub i32);
pub struct InputEdgeIndex(pub i32);
pub struct CanonicalVertexIndex(pub i32);
```

```rust
// bindings/bevy/src/graph.rs — each derives Clone, Debug, PartialEq
pub struct Node { pub position: Vector2, pub in_edges: Vec<EdgeId>, pub out_edges: Vec<EdgeId> } // id is index
pub struct Edge { pub source: NodeId, pub target: Option<NodeId>, pub basis: Vector2 }           // id is index
pub struct InteriorEdge {
    pub edge_id: EdgeId, pub clockwise_parent: EdgeId, pub widdershins_parent: EdgeId, pub length: f64,
    pub max_offset: Option<f64>, pub culled: bool,
}
pub struct Loop { pub start: ExteriorId, pub count: i32 }
pub struct Graph {
    pub nodes: Vec<Node>, pub edges: Vec<Edge>, pub interior_edges: Vec<InteriorEdge>, pub exterior_weights: Vec<f64>,
    pub loops: Vec<Loop>, // 0 is the outline
    pub num_exterior_nodes: i32,
}
```

```rust
// bindings/bevy/src/result.rs — each derives Clone, Debug, PartialEq, and each enum also Copy, Eq
pub struct LoopMap { pub vertex_to_node: Vec<Option<NodeId>>, pub edge_to_edge: Vec<EdgeId>, pub reversed: bool }
pub struct Normalisation {
    pub centre: Vector2, pub to_unit_scale: f64, pub from_unit_scale: f64, pub degenerate_extent: bool,
}
#[non_exhaustive]
pub enum DiagnosticKind {
    WindingNormalised, VerticesCanonicalised, StepFailure, UnresolvedEdges, CoaxialCompletion, CausalityViolation,
    SimultaneousAcrossRings, MultiRingStepRefused, HoledTopologyViolation, HoledEqualTimeViolation,
    HoledTimeOrderViolation, HoledPlanarityViolation, HoledUnculledSelfLoop,
}
pub enum CausalityOracle { Offset, Clearance, Direction, Rate }
pub enum CausalityElement { Edge(EdgeId), Node(NodeId) } // a node for clearance, an interior edge otherwise
pub struct CausalityDetail { pub oracle: CausalityOracle, pub element_id: CausalityElement, pub magnitude: f64 }
pub struct Diagnostic { pub kind: DiagnosticKind, pub detail: String, pub causality: Option<CausalityDetail> }
pub struct SolveResult {
    pub graph: Graph, pub diagnostics: Vec<Diagnostic>, pub loop_maps: Vec<LoopMap>,
    pub normalisation: Normalisation, pub complete: bool,
}
pub struct SteppedSolveResult {
    pub snapshots: Vec<Graph>, pub result: SolveResult, pub first_failed_snapshot: Option<usize>,
}
```

```rust
// bindings/bevy/src/refusal.rs — each derives Clone, Debug, PartialEq, and each enum also Copy, Eq
#[non_exhaustive]
pub enum RefusalKind {
    TooFewVertices, NonFiniteVertex, WeightCount, WeightNotFinitePositive, WeightRatio, WeightChangeWithoutCorner,
    MisWoundLoop, LoopConflict, SelfIntersecting, OutlineTouchesItself, OutlineWithoutArea, InvalidOption,
    InputTooLarge, UnsupportedFloatingPointEnvironment, ExtentOutOfRange,
}
pub enum RefusalIndex { Vertex(InputVertexIndex), Edge(InputEdgeIndex) } // an edge for a weight
pub struct InputRefusal {
    pub kind: RefusalKind, pub loop_index: Option<LoopIndex>, pub index: Option<RefusalIndex>, pub detail: String,
}
```

```rust
// bindings/bevy/src/canonical.rs — derives Clone, Debug, PartialEq
pub struct CanonicalPolygon {
    pub vertices: Vec<Vector2>, pub removed: i32, pub max_deviation: f64,
    pub index_remap: Vec<Option<CanonicalVertexIndex>>, pub pinned: i32, pub pinned_under_floor: i32,
}
```

```rust
// bindings/bevy/src/solve.rs
pub fn solve_skeleton(outline: &[Vector2], options: &SolveOptions) -> Result<SolveResult, InputRefusal>;
pub fn solve_skeleton_stepped(outline: &[Vector2], options: &SolveOptions)
    -> Result<SteppedSolveResult, InputRefusal>;
pub fn canonicalise_for_solve(vertices: &[Vector2], weights: &[f64], perceptual_floor: Option<f64>)
    -> Result<CanonicalPolygon, InputRefusal>;
pub fn is_blocking(kind: DiagnosticKind) -> bool;
```

```rust
// bindings/bevy/src/normalisation.rs
pub fn normalise_position(across: &Normalisation, caller_position: Vector2) -> Vector2;
pub fn denormalise_position(across: &Normalisation, unit_position: Vector2) -> Vector2;
pub fn normalise_length(across: &Normalisation, caller_length: f64) -> f64;
pub fn denormalise_length(across: &Normalisation, unit_length: f64) -> f64;
pub fn normalise_area(across: &Normalisation, caller_area: f64) -> f64;
pub fn denormalise_area(across: &Normalisation, unit_area: f64) -> f64;
```

```rust
// bindings/bevy/src/version.rs
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct LibraryVersion { pub major: i32, pub minor: i32, pub patch: i32, pub string: String }
pub fn library_version() -> LibraryVersion; // the wrapped solver/'s, from version.h
```

**The Rust surface: Bevy**

```rust
// bindings/bevy/src/plugin.rs
#[derive(bevy_ecs::component::Component, Clone, Debug, Default, PartialEq)]
pub struct SkeletonInput { pub outline: Vec<Vector2>, pub options: SolveOptions }
#[derive(bevy_ecs::component::Component, Clone, Debug, PartialEq)]
pub struct SkeletonOutcome(pub Result<SolveResult, InputRefusal>);
pub struct SkeletonSolverPlugin;
impl bevy_app::Plugin for SkeletonSolverPlugin { fn build(&self, app: &mut bevy_app::App); }
pub fn solve_changed_inputs(
    commands: bevy_ecs::system::Commands,
    inputs: bevy_ecs::system::Query<(bevy_ecs::entity::Entity, &SkeletonInput),
                                    bevy_ecs::query::Changed<SkeletonInput>>,
);
```

**The test reader**

```rust
// bindings/bevy/oracle/src/lib.rs
pub fn oracle_root(manifest_directory: &std::path::Path) -> std::path::PathBuf; // the repository's tests/oracle
pub struct SolveCase {
    pub id: String, pub outline: Vec<Vector2>, pub options: SolveOptions,
    pub deviation: Option<String>, // the mark the solve index gives the case, as `diff_67`
    pub expected: Result<SteppedSolveResult, InputRefusal>, // a refusal's detail is empty
}
pub fn parity_cases(root: &std::path::Path) -> Vec<SolveCase>;
pub fn roster_cases(root: &std::path::Path) -> Vec<SolveCase>; // single, weighted and holed
pub struct BoundaryCase {
    pub name: String, pub vertices: Vec<Vector2>, pub weights: Vec<f64>, pub perceptual_floor: Option<f64>,
    pub expected: Option<Result<CanonicalPolygon, InputRefusal>>, // none where the record has no for_solve
}
pub fn boundary_cases(root: &std::path::Path) -> Vec<BoundaryCase>;
pub fn stepped_differences(expected: &Result<SteppedSolveResult, InputRefusal>,
                           actual: &Result<SteppedSolveResult, InputRefusal>) -> Vec<String>;
pub fn result_differences(expected: &Result<SteppedSolveResult, InputRefusal>,
                          actual: &Result<SolveResult, InputRefusal>) -> Vec<String>;
```

**Tooling**

- `python Scripts/dev.py bevy` — the package's one operation: its lint, its tests judged against the manifest, and the
  blank project's headless run.
- `tests/test_manifest.txt` — gains one line per Rust test, named `skeleton.bevy.<test target>.<test function>`.

**The statement of verification**

```markdown
<!-- bindings/bevy/CHANGELOG.md, directly under each version's heading; one line per platform -->
Verified on:
- Linux x64, Rust 1.97.1, Bevy 0.20.1, GCC 15.2: `bevy: PASS` at <short commit>
- Windows x64, Rust 1.97.1, Bevy 0.20.1, MSVC <cl.exe version>: `bevy: PASS` at <short commit>
```

## 2. Decisions / Specification

### What of the spike is adopted

1. **The spike's hand-written C interface, `build.rs`, Rust readers of `tests/oracle` and its boundary and
   host-environment tests are adopted**, renamed and widened to this roster, because SSC.D386 wrote them to be kept.
2. **The `cxx` slice is not adopted**: `shim/cxx_slice.*`, `src/cxx_slice.rs`, the `cxx` feature and its 26 extra crates
   leave, because SSC.D389 keeps the C interface only, and a second route would be a second form of one concept.
3. **The C interface carries no `detail` primitive** and the shim includes only `solver/include/`, never `solver/src/`,
   because a host-facing package uses the public API alone, as the demos do (scope 38).
4. **The spike's numeric-primitive tests and its cross-interface tests are retired** with the primitives and `cxx`; the
   solve comparison covers the same bits end to end through the public API.
5. **The spike's `scripts/` (`variants.py`, `wasm.py`, `wasm_oracle.mjs`, `linux.sh`) are not adopted**: `dev.py bevy`
   replaces the first and last, and the web route is not taken further (SSC.D389).
6. **`SKELETON_SOLVER_BEVY_CXXFLAGS` is not adopted**: the crate has no configuration of its own, and a host steers the
   compiler through `cc`'s standard `CXX` and `CXXFLAGS`.
7. **The spike's `oracle` module leaves the library** for the `skeleton_solver_bevy_oracle` package, so the shipped crate
   names no path under `tests/`.

### The C interface

8. **Every C function has one of six shapes**: solve, returning an owned handle; free; borrow, returning a handle whose
   life is its owner's; read, returning a plain record by value; fill, copying a field into a buffer the caller owns; and
   call, a pure function of plain values.
9. **No C struct holds a pointer and no C++ type crosses**: pointers appear only as function parameters and results,
   so every record is plain data that Rust declares as `#[repr(C)]` with no lifetime.
10. **C++ owns only the opaque handles and Rust owns every buffer**: Rust reads a count, allocates, passes the buffer to
    the fill, and frees the handle before the wrapping function returns, so no handle outlives the Rust call that made
    it.
11. **A borrowed handle is the library object's own address cast to the opaque type**, and the shim casts it back before
    any access, so no object is read through a type it does not have.
12. **The shim copies input into the library's own types** rather than reinterpreting `skeleton_solver_vector2` as
    `skeleton_solver::vector2`, so the shim makes no aliasing assumption.
13. **Input loops travel flattened**: loop 0 is the outline, `vertices` and `weights` hold every loop's concatenated in
    loop order, and a loop's weight count of 0 means all ones, as the library's empty span does.
14. **An absent id or index is `skeleton_solver_absent` (-1; amended by SSC.D711), and an absent double is a
    `skeleton_solver_optional_double` with `has_value` false**, because every id is non-negative and no sentinel double
    is safe.
15. **Every `extern "C"` function is `noexcept`**, so an allocation failure inside the library terminates the process
    instead of unwinding into Rust, leaving allocation failure to the host as scope 13 does.
16. **Each library enum is converted by an exhaustive `switch` with no `default`**, compiled with a missing enumerator as
    an error, so a new library enumerator fails the crate's build until the C interface names it. **Amended by
    SSC.D711**: the shim carries no pragma for it; `bevy` passes `-Werror=switch` (`/we4062` on Windows) through cc's
    standard `CXXFLAGS`.
17. **`skeleton_solver_enum_count` reports each C enum's `count`** (amended by SSC.D711), so a Rust test can prove that every C value converts
    to a Rust variant and back.
18. **The shim holds no logic**: each body is a conversion, one copy loop or one library call, and every decision about
    input or output stays in `solver/`.

### The Rust surface

19. **The surface mirrors the library's public Core one for one, in Rust's naming**: types `UpperCamelCase`, fields and
    functions `snake_case`, as scope 62 lets a host's names rule inside its binding, and `loop` becomes `loop_index`
    because `loop` is a Rust keyword.
20. **A C++ `std::variant` of outcome and refusal is a Rust `Result`**, with the refusal as the error, so a refusal is
    handled as any Rust error is.
21. **Ids and indices are newtypes of `i32` and role and quantity wrappers are plain fields**, because a Rust struct
    literal names every field and cannot take one meaning for another by brace elision, the pun scope 68 guards
    against, while a bare id passed to the wrong function still can.
22. **`DiagnosticKind` and `RefusalKind` are `#[non_exhaustive]`**, so an appended library enumerator is a minor change
    for a Rust caller, as versioning 76 makes it for a C++ one.
23. **Every public function is safe and every `unsafe` block is in `src/ffi.rs`**, one foreign call per block, each with
    a `SAFETY` line naming the contract it relies on.
24. **`ffi.rs` declares one `extern "C"` function per C function and one `#[repr(C)]` struct per C record, under the C
    names**, and converts into the public types; the public `Vector2` is itself the layout of `skeleton_solver_vector2`.
25. **A Rust conversion of a C enum value panics on a value it does not know**, naming the enum, because that can happen
    only when the C interface and the crate have fallen out of step, which the enum-count test catches first.
26. **Every public function may be called from any thread at once**, because the library has no mutable global state
    (scope 15) and no handle crosses threads.
27. **The floating-point environment is the calling thread's**, and an unsupported one returns
    `RefusalKind::UnsupportedFloatingPointEnvironment` like any other refusal (scope 29).
28. **`solve_skeleton_stepped`'s `result` is bit for bit `solve_skeleton`'s**, as the library promises, and a test
    checks it through the crate.
29. **`count_skeleton_holes` is not wrapped**, because it reads a C++ graph the Rust side no longer holds, and a caller
    reads `graph.loops` directly.

### Bevy

30. **The plain functions are the package's primary surface, and `SkeletonSolverPlugin` is a thin layer over them**
    that adds `solve_changed_inputs` to `PostUpdate`, so a caller who wants no ECS calls `solve_skeleton` from any system
    or thread.
31. **`solve_changed_inputs` solves every entity whose `SkeletonInput` was added or changed and inserts its
    `SkeletonOutcome`**, replacing the previous one, so systems reading the outcome after `PostUpdate` see the current
    input's solve.
32. **Removing `SkeletonInput` leaves `SkeletonOutcome` in place**, as the outcome of the last input solved, because
    removal tracking would add a path no consumer has asked for.
33. **The plugin holds no resource**, because the library holds no state that a resource could carry.
34. **The package depends on `bevy_app` and `bevy_ecs` 0.20.1 alone**, with default features off and `std` on, so it
    locks 116 packages rather than the umbrella's 219, and unifies with a project's `bevy` 0.20.1 by version.
35. **The solve is synchronous inside the system**, on whichever thread Bevy's executor gives it.

### Building

36. **`build.rs` finds the library at `../../solver` from `CARGO_MANIFEST_DIR`, with no override**, so a vendored copy
    keeps `solver/` and `bindings/bevy/` in the repository's relative layout.
37. **`build.rs` compiles the sources listed in the `skeleton_solver_core` and `skeleton_solver_geometry` blocks of
    `solver/CMakeLists.txt`**, which stays the one list of sources, and fails the build with a message naming the block
    when either is missing or empty.
38. **The library and the shim are compiled as C++20 with `solver/include` as the only include directory** and no flag
    of the crate's own, because the library guards its own floating point (scope 28) and needs no host flag.
39. **`links = "skeleton_solver"` is declared**, so cargo refuses two copies of the native library in one build.
40. **The crate's tests are integration tests under `tests/`, with no `#[cfg(test)]` in the library**, so the dev-only
    `skeleton_solver_bevy_oracle`, which depends on the crate, links the same copy of it. **Amended by SSC.D704 and
    SSC.D705**: the one exception is `src/ffi.rs`'s test module, which holds decision 59's enum round trip.
41. **Nothing under `bindings/bevy/` is generated**, and every build product goes under `build/bevy/`.

### Operation, pin and lock

42. **`python Scripts/dev.py bevy` takes no argument and ends `bevy: PASS`, `FAIL` or `INCOMPLETE`**, running rustfmt's
    check and clippy with warnings denied over all three packages, the shim's clang-format and clang-tidy, the crate's
    tests, and the blank project's run.
43. **`bevy` fixes every flag and environment variable itself**, so no agent types one, and an agent never calls `cargo`
    directly on this repository.
44. **On the Linux workspace, `bevy` compiles C++ with the lock's GCC 15.2 and its archiver, links and runs with that
    GCC's runtime, and refuses by name unless the toolchain stamp matches the lock**, as `linux_gcc` does, because the
    `clang` on `PATH` is forbidden and the system compiler is not the pin.
45. **On either host, `bevy` refuses by name unless `rustc --version` is exactly 1.97.1**, and `rust-version = "1.97.1"`
    makes cargo refuse older, because the Linux workspace has no rustup to pin Rust through and the mirror serves no Rust
    toolchain, so this check is the repository's one pin of Rust; this is a stated deviation, as clang's version is.
46. **Every cargo call `bevy` makes passes `--locked`** against the two committed locks, so a crate's version moves only
    in a commit that edits a lock.
47. **`bevy` runs the tests in cargo's release profile**, because the corpus comparison is slow unoptimised and the
    library's bits do not depend on its optimisation level (scope 47).
48. **`bevy` runs on Windows as it runs on the Linux workspace**, with the same lint, tests, blank project, locks and
    expected bits, and differs only in its C++ toolchain and that toolchain's check, so one operation verifies both
    platforms (SSC.D676).
49. **`dev.py check` leaves the shim's files to `bevy`**, as it leaves the window's to `viewer check`, so `check` on
    either host needs no Rust.
50. **`dev.py format` applies rustfmt to `bindings/bevy/**/*.rs`** beside clang-format on the shim, so formatting stays
    one operation.
51. **Neither `verify` nor `gate` runs `bevy`, and `validate-changes` selects it for any change under `bindings/bevy/` or
    `solver/`**, so the yielding track costs the frontier's loop nothing (SSC.D592) and a change that could break it is
    still caught.
52. **The raw-pointer rule exempts the C interface's function declarations and definitions as it exempts a host-called
    function of `solver/include/`**, because a C ABI has no other form; any other finding is a line of
    `lint_waivers.py`, never an `allow` or `NOLINT` in source. **Amended by SSC.D711**: the by-value parameter rule
    exempts the same functions' parameters, for the same reason.

### Testing

53. **`solve_oracle` solves, stepped, every case `skeleton_solver_parity` compares and compares every field but detail
    strings by bits**, any NaN matching any NaN, so the crate's figure equals parity's: a case marked with a deviation
    in the solve index may differ, and any other difference fails.
54. **`solve_oracle` also checks that each case's `solve_skeleton` result equals its stepped `result` by bits**.
55. **Holed cases join `solve_oracle` when parity counts them**, and until then are counted as awaiting node 8, as parity
    counts them.
56. **`boundary_oracle` compares `canonicalise_for_solve` with every boundary record that has one**, as the spike did,
    with a refused perceptual floor expected as `InvalidOption`.
57. **Every comparison asserts that it compared as many cases as the oracle lists**, so an empty or unread directory
    cannot pass.
58. **`host_environment` keeps the spike's proof on x86-64** that flush-to-zero or denormals-are-zero set on the calling
    thread gives `UnsupportedFloatingPointEnvironment` and that restoring them recovers.
59. **`interface` proves every C enum value converts to a Rust variant and back**, over the counts
    `skeleton_solver_enum_count` reports, and that `library_version` matches `version.h`'s constants. **Amended by
    SSC.D704**: the enum round trip is a unit test in `src/ffi.rs`'s test module, which sees the private counts and
    conversions with no public item for them; `interface` keeps the version.
60. **`plugin` proves, in a headless `App`, that an added input is solved, a changed input re-solved, and each outcome
    equals `solve_skeleton`'s by bits**.
61. **The blank project is a `bevy` 0.20.1 binary with default features off and `std` on**, running `MinimalPlugins` once
    with `SkeletonSolverPlugin`, spawning one `SkeletonInput` per roster case and exiting with failure on any outcome
    whose result differs from the oracle's by bits, under the same deviation and holed rules as `solve_oracle`.
62. **Each Rust test is a line of `tests/test_manifest.txt`**, and `bevy` judges cargo's report against those lines as
    `test` judges the suites: a missing, ignored or extra test fails, and the package has no known red at adoption.
63. **At node 12 the expected bits come from the goldens instead of `tests/oracle`**, by whatever path node 12's spec
    fixes, with every comparison otherwise unchanged, and the exit is met when `bevy` passes on the goldens.

### Versioning and notices

64. **The crate has its own version, starting at `0.1.0-dev`, and its own `bindings/bevy/CHANGELOG.md`**, because the
    library's version covers `solver/` alone (versioning 78); the crate's rules follow versioning 57 to 60 applied to
    its Rust API, and each entry names the library version it wraps.
65. **The crate owes no notice of its own**: it redistributes no third-party code, `cc` and Bevy are fetched by cargo
    under MIT or Apache-2.0, and the notices owed for the compiled library travel in `solver/THIRD_PARTY_NOTICES.md`.
66. **The crate's licence is the project's MIT**, declared as `license = "MIT"`.

### Geometry and Parcels

67. **Geometry's surface joins through the same six shapes** as nodes 10 and 11 make it public, each addition an
    amendment to this spec before its code.
68. **Parcels joins after node 15 as the cargo feature `parcels`**, compiling its sources only when selected, as the
    library keeps it an optional target (scope 12).

### The test of "simple and workable"

The C interface is kept only if every criterion below holds when Core's surface is complete (SSC.D621). A reviewer checks
each by reading the files or running `bevy`.

69. **Shapes**: every declaration of `skeleton_solver_c.h` is one of the six shapes, and no struct holds a pointer.
70. **Size**: `skeleton_solver_c.h`, `skeleton_solver_c.cpp` and `src/ffi.rs` together hold at most 1,200 non-blank
    lines.
71. **Reach of a change**: adding a field to a public output struct touches exactly three places, its C record, its
    fill in the shim and its conversion in `ffi.rs`, which the spike measured at three for the C route against five for
    `cxx`.
72. **Safety**: `unsafe` appears only in `src/ffi.rs`, each block holds one foreign call with a `SAFETY` line, and
    clippy and rustfmt pass with no `allow` attribute in source.
73. **Dependencies**: the crate's direct dependencies are `bevy_app`, `bevy_ecs` and, to build, `cc`, with no code
    generator.
74. **Consumption**: the blank project consumes the crate by a path dependency alone, with no environment variable,
    feature or build step of the crate's own.
75. **Bits**: `bevy` passes, with every compared case equal or excused as parity excuses it.
76. **A failed criterion stops the node** and returns to the user with the measurement, and `cxx` or a generator is
    never adopted in its place without the user's ruling.

### Windows and the release

77. **On Windows, `bevy` compiles C++ with the `cl.exe` of the Visual Studio 2022 developer environment that `dev.py`
    builds for `windows_msvc`, links with that environment's linker, as Rust's `x86_64-pc-windows-msvc` target does, and
    refuses by name unless that environment resolves as it does for `windows_msvc`**, because MSVC is the compiler the
    Windows host pins for `solver/` and that host has no toolchain stamp.
78. **Windows is verified only at the release**: node 19 closes on `bevy: PASS` on the Linux workspace, and node 17
    requires `bevy: PASS` on the user's Windows host at the release commit, as `main` requires the Windows `gate`
    (SSC.D655, SSC.D676).
79. **`bindings/bevy/CHANGELOG.md` states under each version the platforms it was verified on, one line per platform
    in the form §1 shows**, and a line is written only from a `bevy: PASS` on that platform at the commit it names.
80. **Node 19's exit writes the Linux line under the unreleased version, and the session that runs `bevy` on the
    Windows host for node 17 adds the Windows line in the release commit**, so no version is released without both.

## 3. Deferred (explicitly out of scope)

- An asynchronous solve on Bevy's task pool: no consumer yet, and a synchronous system is the simplest that works.
- A stepped-solve component: the stepped solve stays a plain function until a consumer asks.
- Meshes, gizmos or any rendering of a skeleton: the package carries data, and drawing is the demos' and the host's.
- Generating the Rust declarations with bindgen: it needs libclang at build time, and the hand-written route is on trial.
- The web (`wasm32-unknown-unknown`): the TypeScript solver with three.js serves it (SSC.D389).
- macOS, ARM64, Windows on ARM64 and Bevy versions other than 0.20.1: downstream's, under SSC.D654; Windows x64 is
  verified at the release (SSC.D676).
- Publication to crates.io, and a crate-local copy of `solver/` for it: publication is downstream (SSC.D654).
- A Rust binding without Bevy: no consumer (scope §3).

## 4. Retirement

- From the spike's crate: `shim/c_api.*` and `src/c_api.rs` become `shim/skeleton_solver_c.*` and `src/ffi.rs`;
  `src/oracle.rs` moves to `oracle/src/lib.rs`; `shim/cxx_slice.*`, `src/cxx_slice.rs`, `scripts/`,
  `tests/numeric_oracle.rs` and `tests/measures_and_environment.rs` are not carried over.
- `feature/bevy-spike` is never merged; the package's first commit takes what §2 adopts.

## 5. Questions for the user

**All six are ruled by the user, SSC.D677, 2026-12-27, as recommended.**

1. **Names.** The package `skeleton_solver_bevy` under `bindings/bevy`; the C prefix `skeleton_solver_` and the files
   `shim/skeleton_solver_c.{h,cpp}`; the Bevy names `SkeletonSolverPlugin`, `SkeletonInput`, `SkeletonOutcome` and
   `solve_changed_inputs`; the test packages `skeleton_solver_bevy_oracle` and `skeleton_solver_bevy_blank`; the
   operation `python Scripts/dev.py bevy`. *Recommendation:* approve as written. The spike's `ss_` prefix is short but
   global in a static link, where another library's `ss_` symbol could clash.
2. **The Bevy layer.** A plugin with one input and one outcome component over the plain functions, or plain functions
   alone for Core's first cut. *Recommendation:* the plugin as written: it is what makes the crate a Bevy package, and it
   is what the blank project proves.
3. **Strong types in Rust.** Ids and indices as newtypes, with role and quantity wrappers as plain fields, against a
   mirror of every C++ `strong_value`. *Recommendation:* as written: the pun scope 68 guards against needs positional
   brace initialisation, which Rust does not have.
4. **The numeric tests.** Retire the spike's 20,261-row numeric comparison with the `detail` primitives, or keep both
   through a test-only cargo feature. *Recommendation:* retire: keeping them reaches `solver/src` and adds a
   configuration, and the solve comparison carries every bit of output.
5. **The size bound.** 1,200 non-blank lines for the header, shim and `ffi.rs` together, estimated from the spike's
   slice widened to Core. *Recommendation:* as written, measured when Core's surface is complete. Running on Windows
   does not move it: the header, shim and `ffi.rs` are the same on both hosts, and what differs lives in `dev.py`.
6. **Rust on Windows.** This workspace cannot see how Rust 1.97.1 reaches the Windows host, or whether cargo there
   reaches crates.io or a mirror. *Recommendation:* `bevy` checks only the `rustc` it finds on `PATH`, never installs
   one and adds no `rust-toolchain.toml`; the user installs 1.97.1 by rustup or the standalone installer, and either
   registry serves the same crates, since `--locked` and the locks' checksums fix them.
