---
title: "Standalone Solver Scope: Fixed Design Decisions"
type: decision-spec
area: core
status: proposed
date: 2026-12-17
part_of: [standalone-solver-roadmap.md]
---

# Standalone Solver Scope

This spec sets the scope of the whole [roadmap](./standalone-solver-roadmap.md): an MIT-licensed C++20 straight-skeleton
library that depends only on the standard library, agrees with the upstream TypeScript, and can be demoed without a
host. It fixes the targets and the public core declarations (§1) and the behaviour every node's spec must keep (§2).
It carries no function bodies.

**Four decisions most need the approver's eye:** 8 (self-intersection refused), 21 (deliberate deviations), 41 (macOS not
supported at first) and 57 (what each version number promises).

**"Until parity" means until roadmap node 12, the parity milestone.** From that milestone this repository is the
frontier of the solver's design.

## 1. Type Roster

**Layer 1: `solver/`, the library, vendorable by itself**

- `SkeletonSolver::Core` — the solver; standard library only.
- `SkeletonSolver::Geometry` — offsets, rings, strips and recursive subdivision over solve results; depends on Core.
- `SkeletonSolver::Parcels` — parcel slicing; optional; depends on Geometry.

**Layer 2: `demo/`, the minimal in-house renderer, depending on layer 1**

- `skeleton-svg` — headless demo executable; depends on the library and nothing else.
- `skeleton-viewer` — interactive demo executable; off by default; depends on SDL3 and Dear ImGui.

**Engine packages: `bindings/`, each depending on layer 1 alone**

- `bindings/godot` — the GDExtension; depends on the library and godot-cpp.

**Downstream, outside this repository**

- The Unreal plugin — wrapped by the user around a vendored copy of `solver/`.

**Development only, in neither layer**

- `tests/` — the suites and the committed oracle; depends on layer 1.
- `tools/oracle` — the exporter that runs upstream TypeScript; never needed to build or test the library.

**Core, public input**

```cpp
namespace SkeletonSolver
{
struct Vector2
{
    double X{};
    double Y{};
};

enum class WindingPolicy { Normalise, AsGiven };

struct Hole
{
    std::span<Vector2 const> Vertices;
    std::span<double const> Weights; // empty: all ones
};

struct SolveOptions
{
    std::span<double const> Weights; // the outline's; empty: all ones
    std::span<Hole const> Holes;
    std::optional<double> PerceptualFloor; // unit space
    std::optional<double> NoiseFloor;      // unit space
    WindingPolicy Winding{WindingPolicy::Normalise};
};
}
```

**Core, public output**

```cpp
namespace SkeletonSolver
{
struct Node // its id is its index
{
    Vector2 Position;
    std::vector<int> InEdges;
    std::vector<int> OutEdges;
};

struct Edge // its id is its index
{
    int Source{};
    std::optional<int> Target;
    Vector2 Basis;
};

struct InteriorEdge
{
    int EdgeId{};
    int ClockwiseParent{};
    int WiddershinsParent{};
    double Length{};
    std::optional<double> MaxOffset; // a time
    bool Culled{};
};

struct Loop
{
    int Start{};
    int Count{};
};

struct Graph
{
    std::vector<Node> Nodes;
    std::vector<Edge> Edges;
    std::vector<InteriorEdge> InteriorEdges;
    std::vector<double> ExteriorWeights;
    std::vector<Loop> Loops; // 0 is the outline
    int NumExteriorNodes{};
};

struct LoopMap
{
    std::vector<std::optional<int>> VertexToNode; // empty optional: removed
    std::vector<int> EdgeToEdge;
    bool Reversed{};
};

struct Normalisation
{
    Vector2 Centre;
    double ToUnitScale{1};
    double FromUnitScale{1};
    bool DegenerateExtent{};
};

enum class DiagnosticKind
{
    WindingNormalised, VerticesCanonicalised, StepFailure, UnresolvedEdges, CoaxialCompletion, CausalityViolation,
    SimultaneousAcrossRings, MultiRingStepRefused, HoledTopologyViolation, HoledEqualTimeViolation,
    HoledTimeOrderViolation, HoledPlanarityViolation, HoledUnculledSelfLoop,
};

enum class CausalityOracle { Offset, Clearance, Direction, Rate };

struct CausalityDetail
{
    CausalityOracle Oracle{};
    int ElementId{};
    double Magnitude{}; // unit space
};

struct Diagnostic
{
    DiagnosticKind Kind{};
    std::string Detail; // for people; not a contract
    std::optional<CausalityDetail> Causality;
};

enum class RefusalKind
{
    TooFewVertices, NonFiniteVertex, WeightCount, WeightNotFinitePositive, WeightRatio, WeightChangeWithoutCorner,
    MisWoundLoop, LoopConflict,
    SelfIntersecting, InvalidOption, InputTooLarge, UnsupportedFloatingPointEnvironment, // not upstream's
};

struct InputRefusal
{
    RefusalKind Kind{};
    std::optional<int> Loop;
    std::optional<int> Index;
    std::string Detail; // for people; not a contract
};

struct SolveResult
{
    SkeletonSolver::Graph Graph;
    std::vector<Diagnostic> Diagnostics;
    std::vector<LoopMap> LoopMaps;
    SkeletonSolver::Normalisation Normalisation;
    bool Complete{};
};

struct SteppedSolveResult
{
    std::vector<Graph> Snapshots;
    SolveResult Result;
    std::optional<std::size_t> FirstFailedSnapshot;
};

using SolveOutcome = std::variant<SolveResult, InputRefusal>;
using SteppedSolveOutcome = std::variant<SteppedSolveResult, InputRefusal>;

[[nodiscard]] bool IsBlocking(DiagnosticKind Kind);
[[nodiscard]] SolveOutcome SolveSkeleton(std::span<Vector2 const> Outline, SolveOptions const& Options = {});
[[nodiscard]] SteppedSolveOutcome SolveSkeletonStepped(std::span<Vector2 const> Outline,
                                                       SolveOptions const& Options = {});
}
```

The declarations of `SkeletonSolver::Geometry` and `SkeletonSolver::Parcels` belong to their nodes' specs.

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
8. **A self-intersecting outline is refused** as `SelfIntersecting`, because upstream's decompose-and-merge silently
   loses a lobe of a figure eight and drops culled flags.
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
    - invalid options are refused, because upstream returns a complete wrong answer for an infinite floor;
    - input too large to index is refused;
    - a solve in an unsupported floating-point environment is refused;
    - the step loop is bounded and reports exhaustion as `StepFailure`;
    - parcel area is computed relative to the parcel, so it holds far from the origin.
22. **A step stops at its first failure**, with the same graph mutations as upstream's throw and nothing after them.
23. **A shared-source pair is not marked culled until parity**, as upstream, although the reference C++ marks it.
24. **Until parity the normalisation exponent is upstream's `round(log2(side))`, looked up in a threshold table** generated from the
    pinned upstream runtime, because the platforms' `log2` may disagree next to a half step and Core calls none of them.
25. **An upstream defect is reproduced until parity and may be cured here afterwards**: it stands as a known red, which
    holds up no node or release, unless the TypeScript cures it first and the pin moves, and it is never repaired
    silently.
26. **Geometry agrees with upstream bit for bit until parity, in upstream's coordinate space**, with any angle it decides
    by computed identically on every platform, because recursion feeds its output back into the solver and spreads a
    one-bit difference through the tree.

### Determinism

27. **The library owns its `hypot`**, because the platform's differed from upstream's on 38% of measured inputs.
28. **Every library source guards its own floating point**, setting precise semantics and contraction off ahead of any
    other code, so a host needs no compiler flag; it refuses to compile only where the guard is known to fail and the
    compiler makes that detectable, as GCC and clang do for fast and finite-only maths.
29. **Every public solve checks the floating-point environment** for round-to-nearest, no flushing of denormals and, by a
    canary, no fused multiply-add, because a host's thread or flags can change each, and refuses the solve otherwise.
30. **No public header contains floating-point arithmetic**, because the host compiles headers with its own flags.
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

36. **`skeleton-svg` renders a solve, its steps and its diagnostics with no dependency**, so the algorithm can be shown
    in test reports, in documentation and on a machine without a display.
37. **`skeleton-viewer` uses SDL3 (zlib) and Dear ImGui (MIT) at pinned releases**, fetched by `demo/` only when that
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

47. **Determinism is permanent**: one version of the library, given the same input and options, returns the same bits on
    every supported platform, compiler and build configuration, in Core, Geometry and Parcels alike, with every maths
    function that can reach output owned by the library or exact under IEEE 754.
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
57. **A version number promises both API and output**: a patch changes neither; a change of output raises at least the
    minor version; a breaking API change raises the major version from 1.0, and the minor version before it.
58. **Every release's changelog entry lists API changes, output changes and upgrade steps separately**, each output
    change citing the decision that made it, with "none" written where there is none.
59. **A release is an annotated `vX.Y.Z` tag that is never moved**, and `solver/` at that tag is exactly what is
    vendored, with no export or generation step, so a diff against the tag shows a downstream copy's local edits.
60. **Between releases the version carries a `-dev` suffix**, so a copy taken from an untagged commit cannot pass for a
    release.
61. **1.0 is declared by the user**, and waits on no downstream wrapper.

## 3. Deferred (explicitly out of scope)

- macOS support: promoted once someone on the project can debug on a Mac.
- Hosted CI: added once it is budgeted, running the same command as the local gate.
- A C binding: wanted only once a non-C++ host exists, and additive when it does.
- Language bindings and a web demo: no consumer yet.
- An Unreal plugin: wrapped downstream by the user, to keep licensing apart.
- Engine packages other than Godot: no host has asked for one.
- Unit-space offsets and strips: a candidate change for after parity, as before it every recursion tree would disagree.
- Recursion through holes or beyond three levels: a candidate for after parity; upstream supports neither.
- Decompose-and-merge of crossing input: a candidate for after parity, without upstream's two defects.
- Contact between loops: a candidate for after parity; approved upstream and not built there.
- A faster algorithm: a candidate for after parity, once hardening has measured the cost.
- The building shell: an application of the skeleton, outside this library.

## 4. Retirement

- `ue-src/` leaves the working directory, by the user's hand, once the difference register is complete.
- The permission for implementers and reviewers to read `ue-src/`, in `CLAUDE.md` and the `cpp-*` agent definitions, is
  withdrawn when this spec is approved.
