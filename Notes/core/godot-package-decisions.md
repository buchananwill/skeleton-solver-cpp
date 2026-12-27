---
title: "Godot Package: Fixed Design Decisions"
type: decision-spec
area: embedding
status: approved
date: 2026-12-27
part_of: [standalone-solver-roadmap.md]
---

# Godot Package

This spec narrows roadmap node 16, the Godot package, to its first part: a GDExtension that gives GDScript Core's solve
and stepped solve over the public API in [solver/include/skeleton_solver](../../solver/include/skeleton_solver/), for
Godot 4.4.1, closing here at `/opt/godot` on Linux x64 (SSC.D653, SSC.D654) and verified on the user's Windows x64 host
for the first release (SSC.D676). It fixes the Godot classes, the build over godot-cpp, the package's layout, notices
and statement of verified platforms, the lock entry, one `dev.py` operation for both hosts, and a headless check that
the bits GDScript reads are the library's. It fixes declarations (§1, in code blocks) and behaviour
(§2, in numbered requirements), and carries no function bodies. Names are proposed for the user's approval (SSC.D656).

## 1. Type Roster

**The extension: `bindings/godot/src/`** (namespace `skeleton_solver_godot`; every class registered under its C++ name)

```cpp
// bindings/godot/src/straight_skeleton_solver.h
class StraightSkeletonSolver : public godot::Object // static methods only; never instantiated
{
    GDCLASS(StraightSkeletonSolver, godot::Object)
public:
    static godot::Ref<StraightSkeletonSolveOutcome> solve(godot::PackedFloat64Array const& outline,
                                                          godot::Ref<StraightSkeletonSolveOptions> const& options);
    static godot::Ref<StraightSkeletonSteppedSolveOutcome> solve_stepped(
        godot::PackedFloat64Array const& outline, godot::Ref<StraightSkeletonSolveOptions> const& options);
    static godot::String get_version(); // skeleton_solver::version_string
    static godot::PackedVector2Array to_points(godot::PackedFloat64Array const& coordinates); // rounds in a single-precision build
    static godot::PackedFloat64Array to_coordinates(godot::PackedVector2Array const& points);
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_hole.h
class StraightSkeletonHole : public godot::RefCounted
{
    GDCLASS(StraightSkeletonHole, godot::RefCounted)
public:
    void set_vertices(godot::PackedFloat64Array const& coordinates);
    godot::PackedFloat64Array get_vertices() const;
    void set_weights(godot::PackedFloat64Array const& weights); // empty: all ones
    godot::PackedFloat64Array get_weights() const;
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_solve_options.h
class StraightSkeletonSolveOptions : public godot::RefCounted
{
    GDCLASS(StraightSkeletonSolveOptions, godot::RefCounted)
public:
    enum WindingPolicy {
        NORMALISE = static_cast<int>(skeleton_solver::winding_policy::normalise),
        AS_GIVEN = static_cast<int>(skeleton_solver::winding_policy::as_given),
    };
    void set_weights(godot::PackedFloat64Array const& weights); // the outline's; empty: all ones
    void set_holes(godot::TypedArray<StraightSkeletonHole> const& holes);
    void set_perceptual_floor(double unit_length);
    void set_use_perceptual_floor(bool used); // false (the default): the library's default floor
    void set_noise_floor(double unit_length);
    void set_use_noise_floor(bool used);
    void set_winding(WindingPolicy winding); // NORMALISE by default
    // ...and a `get_` or `is_` twin of each setter
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_graph.h
class StraightSkeletonGraph : public godot::RefCounted // read-only once made
{
    GDCLASS(StraightSkeletonGraph, godot::RefCounted)
public:
    godot::PackedFloat64Array get_node_positions() const;           // x0, y0, x1, y1, ...
    godot::PackedInt32Array get_in_edges(int64_t node) const;
    godot::PackedInt32Array get_out_edges(int64_t node) const;
    godot::PackedInt32Array get_edge_sources() const;
    godot::PackedInt32Array get_edge_targets() const;               // -1: none
    godot::PackedFloat64Array get_edge_bases() const;               // x, y per edge
    godot::PackedInt32Array get_interior_edge_ids() const;
    godot::PackedInt32Array get_interior_clockwise_parents() const;
    godot::PackedInt32Array get_interior_widdershins_parents() const;
    godot::PackedFloat64Array get_interior_lengths() const;
    godot::PackedByteArray get_interior_has_max_offset() const;     // 0 or 1
    godot::PackedFloat64Array get_interior_max_offsets() const;     // 0 where absent
    godot::PackedByteArray get_interior_culled() const;             // 0 or 1
    godot::PackedFloat64Array get_exterior_weights() const;
    godot::PackedInt32Array get_loop_starts() const;                // loop 0 is the outline
    godot::PackedInt32Array get_loop_counts() const;
    int64_t get_num_exterior_nodes() const;
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_diagnostic.h
class StraightSkeletonDiagnostic : public godot::RefCounted
{
    GDCLASS(StraightSkeletonDiagnostic, godot::RefCounted)
public:
    enum Kind { // one constant per skeleton_solver::diagnostic_kind enumerator, upper-cased, with its value
        WINDING_NORMALISED = static_cast<int>(skeleton_solver::diagnostic_kind::winding_normalised),
        // ...
    };
    enum CausalityOracle { OFFSET, CLEARANCE, DIRECTION, RATE }; // values as skeleton_solver::causality_oracle
    enum ElementKind { ELEMENT_EDGE = 0, ELEMENT_NODE = 1 };     // the alternative of causality_detail::element_id
    Kind get_kind() const;
    bool is_blocking() const;                                    // skeleton_solver::is_blocking
    godot::String get_detail() const;                            // for people; not a contract
    bool has_causality() const;
    CausalityOracle get_causality_oracle() const;
    ElementKind get_causality_element_kind() const;
    int64_t get_causality_element() const;
    double get_causality_magnitude() const;                      // unit space
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_refusal.h
class StraightSkeletonRefusal : public godot::RefCounted
{
    GDCLASS(StraightSkeletonRefusal, godot::RefCounted)
public:
    enum Kind { // one constant per skeleton_solver::refusal_kind enumerator, upper-cased, with its value
        TOO_FEW_VERTICES = static_cast<int>(skeleton_solver::refusal_kind::too_few_vertices),
        // ...
    };
    enum IndexKind { INDEX_NONE = -1, INDEX_VERTEX = 0, INDEX_EDGE = 1 };
    Kind get_kind() const;
    int64_t get_loop() const;         // -1: none
    IndexKind get_index_kind() const;
    int64_t get_index() const;        // -1 where INDEX_NONE
    godot::String get_detail() const; // for people; not a contract
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_loop_map.h
class StraightSkeletonLoopMap : public godot::RefCounted
{
    GDCLASS(StraightSkeletonLoopMap, godot::RefCounted)
public:
    godot::PackedInt32Array get_vertex_to_node() const; // -1: removed
    godot::PackedInt32Array get_edge_to_edge() const;
    bool is_reversed() const;
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_normalisation.h
class StraightSkeletonNormalisation : public godot::RefCounted
{
    GDCLASS(StraightSkeletonNormalisation, godot::RefCounted)
public:
    godot::PackedFloat64Array get_centre() const; // x, y
    double get_to_unit_scale() const;
    double get_from_unit_scale() const;
    bool is_degenerate_extent() const;
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_solve_result.h
class StraightSkeletonSolveResult : public godot::RefCounted
{
    GDCLASS(StraightSkeletonSolveResult, godot::RefCounted)
public:
    godot::Ref<StraightSkeletonGraph> get_graph() const;
    godot::TypedArray<StraightSkeletonDiagnostic> get_diagnostics() const;
    godot::TypedArray<StraightSkeletonLoopMap> get_loop_maps() const;
    godot::Ref<StraightSkeletonNormalisation> get_normalisation() const;
    bool is_complete() const;
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_stepped_solve_result.h
class StraightSkeletonSteppedSolveResult : public godot::RefCounted
{
    GDCLASS(StraightSkeletonSteppedSolveResult, godot::RefCounted)
public:
    godot::TypedArray<StraightSkeletonGraph> get_snapshots() const;
    godot::Ref<StraightSkeletonSolveResult> get_result() const;
    int64_t get_first_failed_snapshot() const; // -1: none
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_solve_outcome.h
class StraightSkeletonSolveOutcome : public godot::RefCounted
{
    GDCLASS(StraightSkeletonSolveOutcome, godot::RefCounted)
public:
    bool is_refused() const;
    godot::Ref<StraightSkeletonSolveResult> get_result() const; // null when refused
    godot::Ref<StraightSkeletonRefusal> get_refusal() const;    // null when solved
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/straight_skeleton_stepped_solve_outcome.h
class StraightSkeletonSteppedSolveOutcome : public godot::RefCounted
{
    GDCLASS(StraightSkeletonSteppedSolveOutcome, godot::RefCounted)
public:
    bool is_refused() const;
    godot::Ref<StraightSkeletonSteppedSolveResult> get_stepped_result() const; // null when refused
    godot::Ref<StraightSkeletonRefusal> get_refusal() const;                   // null when solved
protected:
    static void _bind_methods();
};
```

```cpp
// bindings/godot/src/register_types.h
extern "C" GDExtensionBool GDE_EXPORT skeleton_solver_godot_init(GDExtensionInterfaceGetProcAddress get_proc_address,
                                                                  GDExtensionClassLibraryPtr library,
                                                                  GDExtensionInitialization* initialization);
```

**The package and its build**

- `bindings/godot/CMakeLists.txt` — the `skeleton_solver_godot` module library over `skeleton_solver::core` and godot-cpp.
- `bindings/godot/third_party/CMakeLists.txt` — adds godot-cpp from the provisioned source, over the dumped API.
- `bindings/godot/skeleton_solver_godot.gdextension` — the descriptor: entry `skeleton_solver_godot_init`,
  `compatibility_minimum = "4.4"`, two library keys `linux.x86_64` and `windows.x86_64`.
- `bindings/godot/THIRD_PARTY_NOTICES.md` — godot-cpp's and Godot Engine's licence texts and godot-cpp's origin.
- `bindings/godot/CHANGELOG.md` — the package's surface changes, and each version's statement of verification.
- `bindings/godot/tests/project/` — a blank project (`project.godot`) and `transcripts.gd`, the headless check.
- `CMakePresets.json` `linux_godot` — inherits `linux_gcc`, adds `SKELETON_SOLVER_GODOT`; in none of the six.
- `CMakePresets.json` `windows_godot` — inherits `windows_msvc`, adds `SKELETON_SOLVER_GODOT`; in none of the fifteen.
- `CMakeLists.txt` — gains `option(SKELETON_SOLVER_GODOT "Build the Godot package; needs godot-cpp" OFF)`.
- `build/<godot preset>/package/addons/skeleton_solver_godot/` — the assembled package: descriptor, `bin/`, `LICENSE`,
  the solver's and the binding's notices, and the package's changelog.

**The statement of verification**

```markdown
<!-- bindings/godot/CHANGELOG.md, directly under each version's heading; one line per platform -->
Verified on:
- Linux x64, Godot 4.4.1.stable <executable SHA-256>: `godot check: PASS` at <short commit>
- Windows x64, Godot 4.4.1.stable <executable SHA-256>: `godot check: PASS` at <short commit>
```

**The check's two sides**

```cpp
// tests/solve_outcome_bits.h
namespace skeleton_solver_tests
{
// One entry for each count, id, flag and number of the outcome, and none for a `detail`. A number is written as the
// 16 lower-case hex digits of its eight bytes in little-endian order (was: its bits as an unsigned decimal).
[[nodiscard]] std::vector<std::string> list_outcome_bits(skeleton_solver::stepped_solve_outcome const& outcome);
}
```

- `tests/package_bits/main.cpp` — `skeleton_solver_package_bits`, built by the host's reference preset: for each case
  writes `<case id>.input`, `<case id>.solve.bits` and `<case id>.stepped.bits` into the directory it is given.
- `tests/package_bits/refusals/` — one hand-written input per refusal kind that a small finite input reaches.

```text
# <case id>.input: every double as the 16 hex digits of its little-endian bytes; "-" for an absent option
skeleton_solver_package_input 1
loops <count>                          # loop 0 is the outline
loop <vertex count> <weight count>     # weight count 0: all ones
vertex <x> <y>
weight <w>
perceptual_floor -|<d>
noise_floor -|<d>
winding -|normalise|as_given
end
```

```gdscript
# bindings/godot/tests/project/transcripts.gd
extends SceneTree
func read_input(path: String) -> Dictionary          # outline, options
func list_outcome_bits(outcome: StraightSkeletonSteppedSolveOutcome) -> PackedStringArray
func list_plain_outcome_bits(outcome: StraightSkeletonSolveOutcome) -> PackedStringArray
func number_entry(name: String, value: float) -> String
```

**Tooling**

```python
# Scripts/hosts.py
class Roster(NamedTuple):
    ...
    godot: str  # the package's preset, `linux_godot` or `windows_godot`, in neither `PRESETS` nor the closing presets
GODOT_EXECUTABLE: Path  # the host's Godot 4.4.1: Path("/opt/godot/godot") here (SSC.D594); Windows's is question 7
```

```python
# Scripts/godot_package.py
def check_godot(toolchain: Toolchain) -> Verdict: ...  # `godot check`
```

```text
# Scripts/linux_toolchain.lock: a new kind, unpacked beside the crates' sources
gomodule <sha256> https://proxy.golang.org/github.com/godotengine/godot-cpp/@v/<pseudo-version of 507ed9d840c0>.zip
```

## 2. Decisions / Specification

### Scope and layering

1. **Node 16 closes on Godot 4.4.1 on Linux x64 in this workspace, and the first release, node 17, also requires the
   package verified on the user's Windows x64 host**, as `main` requires the Windows `gate` (SSC.D653, SSC.D655,
   SSC.D676); another Godot version, macOS, ARM64 and publication are downstream's.
2. **This spec covers Core: `solve` and `solve_stepped`**, with every field of their outcomes; Geometry, recursion trees
   and Parcels are later parts with their own specs.
3. **`bindings/godot` depends on `solver/` and godot-cpp alone**, never on `demo/`, `tests/`, `tools/` or another
   package, and nothing in `solver/` names, includes or has an option for Godot (scope 52).
4. **`solver/CMakeLists.txt` and every file under `solver/` stay unchanged by this package**, so position-independent
   code is requested by the package's build and never by the library's.
5. **The extension calls only the public headers**, as the demos do, so it is a proof that a host can wrap them.
6. **Host-dictated names follow Godot inside the binding only**: classes are PascalCase with the prefix
   `StraightSkeleton`, enum constants are upper-case, and methods, files and targets stay snake_case in the library's
   words (`normalisation`, `widdershins`, `num_exterior_nodes`).

### The GDScript surface

7. **A solve is a static call**, `StraightSkeletonSolver.solve(outline, options)` or `solve_stepped`, and `options` may
   be null for the library's defaults.
8. **A refusal is a value**: the outcome's `is_refused()` is true, `get_refusal()` holds it and `get_result()` is null;
   the call never raises a Godot error for input the library judges.
9. **A solve that could not finish is a result, not a refusal**: `is_complete()` is false and its diagnostics say why,
   as in the library.
10. **Every result object is read-only once made**, with each getter bound also as a read-only property named without
    `get_` or `is_`, so a result can be handed between threads and never changes under its reader.
11. **A result holds owned copies only**, no view of the input and no solver state (scope 16).
12. **An absent id or index is -1**, because every present one is at least 0: an edge's target, a removed vertex's node,
    a refusal's loop and index, and the first failed snapshot.
13. **An absent double is a presence flag beside a 0**, never a NaN or an infinity, because no public output double is
    NaN or infinite (scope 47); `interior_has_max_offset` is that flag for `max_offset`.
14. **Every enum constant has the value of the library enumerator it names**, fixed in its declaration, so a kind crosses
    as the library's integer and one appended to the library arrives as its integer before a constant names it.
15. **A diagnostic's and a refusal's `detail` are exposed as strings for people** and are no part of the contract.
16. **A caller error that never reaches the library is a Godot argument error**: an odd-length coordinate array or a
    null hole reports through Godot's error channel and returns null, because the library has no kind for a malformed
    call of the binding.
17. **`get_in_edges` and `get_out_edges` given a node outside the graph report a Godot error** and return an empty array.
18. **`get_version()` returns the library's version string**; the package has no version of its own.
19. **The solve is synchronous on the calling thread**; a caller that wants it off the main thread uses Godot's worker
    pool, as concurrent solves need no synchronisation (scope 15).

### Numbers

20. **Every coordinate crosses as a `PackedFloat64Array` of interleaved x and y**, in and out, so no solve entry forces a
    loss of precision in a single-precision build, Godot's default, whose vector types hold 32-bit floats (scope 54).
21. **A single double crosses as a GDScript `float`**, which is 64-bit in every Godot build.
22. **The binding does no floating-point arithmetic on a solve's path**: it copies doubles between Godot arrays and
    library types, so it cannot change a bit.
23. **`to_points` and `to_coordinates` are the only conversions between number widths**, named so that the rounding to
    a single-precision `Vector2` happens only where a caller asks for it, as for drawing; `to_coordinates` widens
    exactly, and in a double-precision build neither rounds.

### Build

24. **The root `CMakeLists.txt` adds the package under `SKELETON_SOLVER_GODOT`**, with godot-cpp added ahead of the build
    mode and the warnings, as `demo/third_party` is, so godot-cpp inherits neither.
25. **The extension and the solver build as C++20, and godot-cpp as C++17**, all with exceptions and RTTI off, as the
    probe did (SSC.F169).
26. **`bindings/godot/CMakeLists.txt` sets `POSITION_INDEPENDENT_CODE` on the solver targets it links**, because no
    preset's solver archive links into a shared object otherwise (SSC.F169).
27. **godot-cpp's headers are system includes of the extension**, so the house warnings, errors included, judge the
    binding's code and not godot-cpp's.
28. **Each host's Godot preset inherits its reference preset**, `linux_godot` from `linux_gcc` and `windows_godot` from
    `windows_msvc`, so the module is built by the toolchain the host already pins and nothing new is pinned for it.
29. **godot-cpp is generated from the API that the host's Godot dumps**, written into `build/<godot preset>/godot_api/`,
    so the extension is built for the engine that loads it.
30. **Every Godot invocation runs with its working directory and its user data, configuration and cache directories
    inside `build/<godot preset>/`**, on Linux through `XDG_DATA_HOME`, `XDG_CONFIG_HOME` and `XDG_CACHE_HOME`, so
    nothing is written to the checkout's root or the user's profile (SSC.F169).
31. **The library is one module per platform built as godot-cpp's release template**, keyed `linux.x86_64` and
    `windows.x86_64` in the one descriptor, so the same binary loads in the headless editor and in an exported project.
32. **The module exports `skeleton_solver_godot_init` alone**: no symbol of the solver, godot-cpp or the standard library
    is in its export table.
33. **The Linux module carries no RPATH or RUNPATH and links the C++ runtime statically**, so it needs nothing from the
    provisioned toolchain at run time and only the C library and its companions from the system.

### Package and notices

34. **The assembled package is `addons/skeleton_solver_godot/`**, holding the descriptor, `bin/` with the module, the
    repository's `LICENSE`, `solver/THIRD_PARTY_NOTICES.md`, `bindings/godot/THIRD_PARTY_NOTICES.md` and
    `bindings/godot/CHANGELOG.md`, so the statement of verification ships with the package.
35. **The binding's notices carry godot-cpp's MIT licence text verbatim from the fetched archive**, and Godot Engine's MIT
    text for the generated interface and API compiled in, copied from the dumped files' own headers and never written
    from memory.
36. **The binding's notices record godot-cpp's origin**: the Go module proxy, commit 507ed9d840c0, the archive's SHA-256,
    and that `sum.golang.org` did not confirm it (SSC.F169).
37. **The binding's notices name the GCC runtime library exception** for the statically linked C++ runtime.
38. **`bindings/godot/CHANGELOG.md` records every change of the package's surface**, because a downstream wrapper tracks
    it as it tracks `solver/CHANGELOG.md`, which names no engine.

### Verified platforms

39. **`bindings/godot/CHANGELOG.md` states under each version the platforms it was verified on, one line per platform
    in the form §1 shows**, and a line is written only from a `godot check: PASS` on that platform at the commit it
    names, so a user of the package reads what was proved and nothing that was only intended.
40. **Node 16's exit writes the Linux line under the unreleased version, and the session that runs `godot check` on the
    Windows host for node 17 adds the Windows line in the release commit**, so no version is released without both.
41. **`godot check` never writes the statement**; it prints the Godot version and executable SHA-256 the line names, and
    a person or session writes the line from that run.

### Lock and provisioning

42. **godot-cpp is one `gomodule` line of `Scripts/linux_toolchain.lock`**, by exact URL and SHA-256, and the SHA-256
    must begin `c1116ec0` and end `2e19d` as the probe's did.
43. **`provision` unpacks the module's tree beside the crates' sources**, at a path named in `toolchain_layout.py`, and
    `linux_godot` gives it to `bindings/godot/third_party/CMakeLists.txt` as the source directory in place.
44. **`bindings/godot/third_party/CMakeLists.txt` declares the same archive by the same URL and SHA-256**, and fetches it
    on Windows as `demo/third_party` fetches the window's pins there, so both hosts build one godot-cpp.
45. **Each host's Godot stays outside the lock**: `/opt/godot` is root-owned and counts as given (SSC.D594), the Windows
    one is the user's, and each run prints its executable's SHA-256 for the statement's line.
46. **The lock change lands as its own commit, when the lead schedules it**, because every operation refuses until
    `provision` runs again and the change of a pin asks `verify all` (SSC.D592).

### The operation

47. **`python Scripts/dev.py godot check` is the package's one operation**, in the form of `viewer check`, and its last
    line is `godot check: PASS`, `FAIL` or `INCOMPLETE`.
48. **`godot check` runs on both hosts and is refused on neither**, on the host's `Roster.godot` preset; it is written
    and proved here on Linux, and first run on Windows at node 17, on the user's host (SSC.D676).
49. **`godot check` refuses unless the host's `GODOT_EXECUTABLE --version` begins `4.4.1.stable`**, and prints the
    executable's SHA-256, so a run states the engine it proved.
50. **`godot check` lints the binding's C++ sources against the Godot preset's compile commands**, which `dev.py check`
    leaves to it; every deviation godot-cpp's idioms force is an entry in `lint_waivers.py`, never a suppression.
51. **`godot check` builds the module in the Godot preset and `skeleton_solver_package_bits` in the host's reference
    preset**, assembles the package, and checks the module's export table everywhere and its RPATH and runtime on Linux.
52. **`godot check` is in neither `verify` nor `gate`**; `validate-changes` selects it for a change under
    `bindings/godot`, `tests/package_bits` or `solver/include`.

### The headless check

53. **The check copies the committed blank project into `build/<godot preset>/project/`** and installs the assembled
    package into it, so Godot's import cache never lands in the tree.
54. **The check runs `--headless --import` before the script**, because the extension's classes do not resolve in a blank
    project without it (SSC.F169).
55. **The cases are the 93 of the roster's `single`, `weighted` and `holed` suites and the hand-written refusal
    inputs**, because the check proves the transport of every field and refusal kind, and corpus breadth is the suites'.
56. **Every double crosses between the two sides as its eight bytes, never as decimal text**, because Godot's parsing and
    printing of decimals are not the C++ library's.
57. **Both sides write `list_outcome_bits`' entries**: the native side calls it, and `transcripts.gd` writes the same
    entries in the same order from the Godot objects; a plain solve is written as a stepped outcome with no snapshots
    and no first failed snapshot.
    *Worked example:* a node at x = -1.0 writes `node x bits 000000000000f0bf`, the bytes `00 00 00 00 00 00 f0 bf` in
    memory order, which is `PackedFloat64Array([-1.0]).to_byte_array().hex_encode()`; `bff0000000000000` is the
    big-endian order and is wrong.
58. **The check passes when every case's two transcripts equal the native side's line for line**, and names the first
    differing entry of each case that does not.
59. **A missing transcript, a missing end marker or a run past its time limit fails**, whatever Godot's exit code,
    because a script error in a headless run need not change it.
60. **The check compares the module's bits with the host's reference preset's**, `linux_gcc`'s or `windows_msvc`'s, a
    different compiler configuration and link, which is the claim of scope 47 itself.
61. **A host meets the exit's "goldens' bits" when `godot check` passes there on a commit whose `test` of the host's
    reference preset passes against node 12's goldens**, since that preset is then held to the goldens.
62. **The Windows pathway is the Linux one unchanged**: at node 17, on the user's host, `godot check` runs the same lint,
    build, export check, blank-project run and cases against `windows_msvc`'s bits on a commit whose `gate` passed, and
    the release records that run's `godot check: PASS` and its `gate` in the journal, and its line in the changelog.

### The track

63. **The package is a yielding track** (SSC.D592): its work pauses rather than delay a frontier unit, and it asks no
    frontier unit to wait.
64. **A change of the public API that breaks the binding is the track's to repair**, and never holds the frontier's
    merge, because `godot check` is outside `verify`.
65. **Node 16's exit closes after node 12** on `godot check` passing on Linux against the goldens, with the Linux line
    written, and its Core part may merge to the feature branch before then.

## 3. Deferred (explicitly out of scope)

- Geometry's surface (offsets, rings, strips): after nodes 10 and 11 settle it; an amendment or a spec of its own.
- Recursion trees: after node 11.
- Parcels, as an optional part of the package: after node 15 (SSC.D656).
- A standalone build of `bindings/godot` beside a vendored `solver/`, with no repository root: node 17's guide.
- The sanitiser and the call that composes it with the solve: after node 13.
- Running `godot check` on Windows: written here, run at node 17 on the user's host (SSC.D676).
- Other Godot versions, macOS, ARM64, a double-precision Godot build and publication: downstream's.
- Async solves or progress signals: no caller has asked, and the worker pool serves.

## 4. Questions for the user

**All nine are ruled by the user's approval, SSC.D679, 2026-12-27, as recommended.**

1. **Class prefix.** `StraightSkeleton` (`StraightSkeletonSolver`, `StraightSkeletonGraph`) or `SkeletonSolver`.
   *Recommend `StraightSkeleton`:* a bare `Skeleton` prefix reads as Godot's bone classes `Skeleton2D` and `Skeleton3D`.
2. **Coordinates.** Every entry in `PackedFloat64Array` with the two converters, or every entry also in
   `PackedVector2Array`. *Recommend the first:* one form per entry point, and rounding only where asked for.
3. **A malformed call.** A Godot argument error returning null, or a binding-only refusal kind outside the library's
   range. *Recommend the argument error:* the library's kinds stay the library's, and the call is the caller's bug.
4. **The API dump.** Generated from the host's Godot on every build, or committed under `bindings/godot`. *Recommend
   generated:* it is Godot's file, derived from the binary that runs the check, and a committed copy could drift from it.
5. **The cases.** The 93 roster cases and the refusal inputs, or all 1,071 cases of the index. *Recommend the roster:*
   the check proves transport, and the suites already hold the corpus to its bits.
6. **The check's place.** Outside `verify`, selected by `validate-changes`, or in `verify`. *Recommend outside:* the track
   yields, and the frontier's verification must not wait on Godot.
7. **The Windows Godot.** Where it lives and how its provenance is fixed. *Recommend* the official
   `Godot_v4.4.1-stable_win64` release, its archive checked by you against the release's published SHA-512 sums, at a
   fixed path you name, which becomes the Windows `GODOT_EXECUTABLE` in `hosts.py`.
8. **Windows runtime and profile.** *Recommend* the Windows module links the MSVC runtime statically, as the Linux one
   links its C++ runtime, and the check redirects `APPDATA` and `LOCALAPPDATA` into `build/windows_godot/`; both are
   proved by the first Windows run, and a failure there reopens this question rather than blocking node 16.
9. **One addon or one per platform.** *Recommend one addon* whose descriptor names both keys and whose `bin/` holds both
   modules, assembled at node 17 from the two hosts' builds; each host's `godot check` installs only its own module.
