---
title: "Performance Measurement: Fixed Design Decisions"
type: decision-spec
area: core
status: proposed
date: 2026-12-22
part_of: [performance-decisions.md]
---

# Performance Measurement

This component spec of node 18, Performance, fixes how the [performance spec](./performance-decisions.md)
("performance n") measures: the inputs, the harness over Google Benchmark, Tracy, the `bench` operation, and the
experimental branches with their `check-full` rule (SSC.D416 to SSC.D423, SSC.D430 to SSC.D433, SSC.D436). It changes
nothing in the library, so it can be built and completed before node 12. It fixes declarations (§1, in code blocks) and
behaviour (§2, in numbered requirements), and carries no function bodies.

*(documented)* is a claim of public documentation, *(observed)* a read-only look at this machine on 2026-12-22, and
*(unverified)* what was not tried. No tool was downloaded, installed or built for this spec.

## 1. Type Roster

**Files on the feature line**

```text
tools/benchmark/CMakeLists.txt            the harness target; fetches Google Benchmark, and Tracy for a trace build
tools/benchmark/src/                      main, corpus, size_ladder, seeded_inputs, result_digest, work_tally,
                                          primitive_measurements, boundary_measurements, solver_measurements,
                                          geometry_measurements: each {h,cpp} as it needs
tools/benchmark/hooks/experiment_hooks.h  force-included into core and geometry by a benchmark build alone
CMakeLists.txt                            option SKELETON_SOLVER_BENCHMARK, off, which alone adds tools/benchmark
Scripts/benchmark.py                      builds, launches, judges and reports; no command line
Scripts/test_benchmark.py                 its tests, run by `tooling`
Scripts/experiment_rule.py                check-full's finding for the experiment prefix
Scripts/test_experiment_rule.py           its tests, run by `tooling`
Scripts/dev.py                            gains `bench`; `check-full` gains the finding
CLAUDE.md                                 the Branches line (SSC.D436), and the `bench` row worded with the user
                                          (SSC.D423)
```

**Under `build/`, never committed**

```text
build/bench_python/                       the Python environment of compare.py (SSC.D431)
```

**Only on experimental branches**

```text
SKELETON_EXPERIMENT_<NAME>                               one macro per experiment
benchmark_results/<tag name>/<preset>-<variant>.json     Google Benchmark's JSON
benchmark_results/<tag name>/<preset>-<variant>.digests  the digests beside it
```

`tools/benchmark/src/corpus.h`, `size_ladder.h`, `seeded_inputs.h`, in namespace `skeleton_solver_benchmark`

```cpp
using case_id = skeleton_solver::strong_value<struct case_id_tag, std::string>;
using family_name = skeleton_solver::strong_value<struct family_name_tag, std::string>;
struct measured_case { case_id id; skeleton_solver_oracle::case_input input; };
struct case_family { family_name name; std::vector<measured_case> cases; }; // index order
[[nodiscard]] skeleton_solver_oracle::read_result<std::vector<case_family>> read_corpus();
[[nodiscard]] std::vector<case_family> make_size_ladder();
struct primitive_inputs { std::vector<skeleton_solver::vector2> first, second, third; std::vector<double> x, y; };
[[nodiscard]] primitive_inputs make_primitive_inputs();
```

`tools/benchmark/src/primitive_measurements.h` and its three siblings; each registers with Google Benchmark

```cpp
void register_primitive_measurements(primitive_inputs const& inputs);
void register_boundary_measurements(std::span<case_family const> families);
void register_solver_measurements(std::span<case_family const> families);
void register_geometry_measurements(std::span<case_family const> families);
```

`tools/benchmark/src/result_digest.h`

```cpp
using result_digest = skeleton_solver::strong_value<struct result_digest_tag, std::uint64_t>;
struct case_digest { case_id id; result_digest digest; };
[[nodiscard]] result_digest digest_number(result_digest running, double value); // FNV-1a over the bit pattern
[[nodiscard]] result_digest digest_graph(result_digest running, skeleton_solver::graph const& solved);
[[nodiscard]] std::vector<case_digest> digest_cases(primitive_inputs const& inputs,
                                                    std::span<case_family const> families);
```

`tools/benchmark/src/work_tally.h`

```cpp
enum class work_kind { ray_intersection, pair_pricing, segment_validation, linear_scan_visit, sort_comparison,
                       allocation, count };
void tally_work(work_kind kind);
[[nodiscard]] std::array<std::uint64_t, static_cast<std::size_t>(work_kind::count)> take_work_tally();
```

`tools/benchmark/hooks/experiment_hooks.h`

```cpp
#define SKELETON_SOLVER_ZONE(name)       // a Tracy zone where TRACY_ENABLE is defined; nothing otherwise
#define SKELETON_SOLVER_TALLY(kind)      // tally_work(kind)
```

`Scripts/benchmark.py`

```python
ROUNDS = 3
REPETITIONS_PER_ROUND = 5
COMPARE_ENVIRONMENT = "build/bench_python"
COMPARE_REQUIREMENTS = ("numpy==2.5.4", "scipy==1.18.1")
MODE_PRESETS = {
    "cited": ("windows_clang", "windows_msvc"),
    "fused": ("windows_clang", "windows_msvc", "windows_clang_fma", "windows_msvc_fma"),
    "counters": ("linux_clang",),
    "bits": builds.PRESETS,
    "trace": ("windows_clang", "windows_msvc", builds.VIEWER_PRESET),
}
class Summary(NamedTuple):
    measurement: str
    variant: str          # "baseline", "unity" or the experiment's name
    median: float         # nanoseconds per unit of work
    minimum: float
    maximum: float
    spread: float         # (maximum - minimum) / median
    ratio: float          # median over the baseline's median on the same preset
def merge_rounds(rounds: Sequence[Mapping[str, object]]) -> dict[str, object]: ...  # Google Benchmark's JSON
def summarise(results: Mapping[str, Mapping[str, object]]) -> list[Summary]: ...
def run_bench(mode: str, experiment: str | None, toolchain: Toolchain) -> Verdict: ...
```

`Scripts/experiment_rule.py`

```python
EXPERIMENT_PREFIX = "SKELETON_EXPERIMENT_"
EXPERIMENT_CHECK = "source-experiment-prefix"
def experiment_findings(root: Path) -> list[Finding]: ...
```

`Scripts/dev.py`, `OPERATIONS` gains

```python
"bench": Operation(bench_operation, "cited|fused|counters|bits|trace [experiment]",
                   "build, measure and report the benchmarks of a mode", fewest=1, most=2),
```

## 2. Decisions / Specification

### Fixed inputs

1. **The corpus is the committed `tests/oracle` cases, in the families of `index.txt`**: `single`, `weighted`, `holed`
   and the seven `sweep_` families, every case in index order, refused and incomplete ones included, because a host's
   inputs include them.
2. **The seeded arrays come from `std::mt19937_64` with one seed constant, 2,048 of each.** The harness maps each
   output's top 53 bits to [-100, 100) itself, because each standard library has its own uniform distribution. A
   kernel that needs unit bases normalises them before timing.
3. **The size ladder has two shapes, built with IEEE basic operations alone**: a convex ring of rational points on the
   unit circle, turned by quarter turns, and an integer comb for reflex vertices.
4. **The ladder's sizes are fixed**: the powers of two from 16 to 4,096 for the boundary, and from 16 to 512 for every
   section that needs a solver's state. The boundary's table also answers SSC.D221's size-cost measurement.
5. **The primitive kernels are fixed**:
   - SSC.F114's: `cross_dot`, `minimum_cross_dot`, `composite`, `composite_wrapped`, and the owned, plain and standard
     hypotenuse, each in throughput and in a chain, with `chain_baseline`;
   - the solve's predicates: `intersect_rays`, `is_sine_below`, `compare_arrivals`, `compute_distance_to_segment` and
     `sort_stably`.
6. **A throughput kernel writes each result to its own slot and a chain kernel feeds each into the next call**, because
   the two gave ratios of about 8 and about 2.2 for the owned hypotenuse (SSC.F114).
7. **A figure is nanoseconds per unit of work**: per element for a kernel, and per case for every other section.

### The harness

8. **Google Benchmark is the timer, the repeater and the comparison** (SSC.D418). The harness has no timer or
   statistical test of its own, and compares through the tool's `compare.py` (SSC.D431).
9. **The harness times real time**, because on Windows the tool's CPU time comes from `GetThreadTimes` *(documented)*,
   whose tick is too coarse for a kernel *(unverified)*.
10. **The harness calls public functions, and private ones through the include path the tests use.** It never declares
    a stub, so a measurement lands only when the code it calls has merged.
11. **A measurement that consumes its input, as the driver consumes a state, gets a fresh copy for the whole family
    outside the timed region.**
12. **A timed pass only keeps each result observed**, so that no compiler can drop a solve and no hashing is timed.
13. **Each case's digest is taken in a separate untimed launch.** It covers every bit of the returned numbers and ids
    of every section and kernel, the refusal kind, completeness, and every snapshot of a stepped solve.
14. **`solver/` gains no include, name or option for a measurement tool** (scope 44). A benchmark build force-includes
    `experiment_hooks.h` from outside, which is also what the source checks on includes allow.
15. **Tracy builds are on demand, bound to localhost and without broadcast.** By default the client records from launch
    and announces itself on the network *(documented)*. Traces stay out of git (SSC.D419).
16. **The tools are downloaded for development only, by a benchmark build alone, each pinned by release and SHA-256**
    (SSC.D430): Google Benchmark v1.10.0, and Tracy v0.15.1 with its matching viewer binary. The fifteen presets and
    the viewer's ordinary build never fetch or compile them.
17. **`compare.py` runs in a Python environment of its own, `build/bench_python`** (SSC.D431), which `bench` creates
    with numpy 2.5.4 and scipy 1.18.1. The system Python's numpy 1.26.4 and scipy 1.12.0 stay as they are.
18. **`check` lints the harness as it lints other tools, except that clang-tidy on a file needing a fetched header runs
    in `bench`**, as the viewer's window files are left to `viewer check`.

### `bench`

19. **`bench` takes a mode and at most one experiment, never a flag.** It builds in `build/bench/<preset>/<variant>`
    with the preset's own flags and the pinned toolchain.
20. **Each mode has one purpose**:
    - `cited`: timings for a decision, on both presets;
    - `fused`: the same with both fusing presets beside them, for the guard;
    - `counters`: cycles, instructions and branch misses through libpfm in WSL, for explanation only;
    - `bits`: digests, and tallies where the experiment takes them, on every preset, ARM64 under QEMU included, with no
      timing;
    - `trace`: the harness and the viewer built with Tracy, printed as paths for a person to run, the GUI included.
21. **libpfm is to be installed in WSL for the counters** (SSC.D433). They are unproved until seen to count, so
    `counters` first runs a fixed loop at two lengths, and accepts counts only if they are non-zero and grow with the
    length.
22. **Counters are recorded on Windows only for a gap that nothing else explains, and by the user** (SSC.D433). `bench`
    has no mode for it, and decisions still cite the Windows presets' times.
23. **An experiment's variant differs from the baseline by one macro alone**, which `bench` derives from the prefix and
    the name in upper case.
24. **An experiment that no source tests is INCOMPLETE**, because a misspelt name would time the baseline twice.
25. **`cited` and `fused` also time a unity baseline, one unit of the unmodified sources, beside the directive
    experiments** (SSC.D432), because placement alone cost about 4 times on kernels (SSC.F115) and no directive can
    express it. It copies no source, and its digests must equal the baseline's.
26. **A timing is 15 repetitions: 3 rounds of 5.** Each round launches the variants in one order, baseline first, with
    Google Benchmark's random interleaving within a launch, so that drift falls on all alike.
27. **The report opens with the conditions, one per line**: commit and cleanliness, mode, preset, experiment, compiler
    id and version, both CMake flag strings, the tools' versions, processor, logical processors, operating system,
    repetitions, and the words `not pinned, not prioritised`. The same fields go into the JSON's context.
28. **The report then gives median, minimum, maximum, spread and ratio per measurement and variant, then the count of
    changed digests.** A ratio below 1 is faster than the baseline.
29. **A gain is claimed only where the median falls and `compare.py`'s U test gives p below 0.05 on both cited
    presets.** The spread is printed beside it, and a gain inside the spread is marked so.
30. **Speed never decides the verdict.**
31. **`bench` fails on three digest differences**: between one variant's rounds, between presets for the baseline, and
    between the unity baseline and the baseline. An experiment's changed digests are reported and do not fail.
32. **`bench` ends INCOMPLETE for** a failed build, a failed launch, an unreadable corpus, an unknown mode or
    experiment, missing JSON, or counters that `counters` asked for and did not get.
33. **A performance decision cites `windows_clang` and `windows_msvc` together, with the fusing variants when the guard
    is the subject** (SSC.D422), each through a journal finding that names its `perf/` tag.
34. **`build/` holds every report, and nothing under it is cited.**

### Experimental branches

35. **Comparisons are preprocessor directives on experimental branches, and no solver source is copied or swapped**
    (SSC.D416).
36. **Branches are `experiment/<slug>`, and `experiment/profile-directives` is the standing one**, holding the
    `profile_zones` and `work_tally` experiments (SSC.D417).
37. **`feature/standalone-solver` merges down into an experimental branch, and never the reverse.**
38. **A winner is copied, without its directives, onto an ordinary feature branch as a clean change** (SSC.D436), never
    merged or cherry-picked.
39. **A loser is deleted in place once its figures are recorded and tagged** (SSC.D416, SSC.D417).
40. **Every experiment has its own `SKELETON_EXPERIMENT_` macro, off by default.** Only the benchmark build defines one,
    so a checkout with none defined compiles the feature line's code.
41. **A source only tests an experiment's macro with `#if defined`, and never `#define`s one**, because lint holds a
    defined macro to the `SKELETON_SOLVER_` prefix. Every hook stands inside such a test.
42. **Experimental branches hold only directives, zones, tallies and recorded results** (SSC.D423). The harness,
    `bench`, the hooks, and every journal, finding, issue, spec and study are on the feature line (SSC.D420).
43. **Each experimental branch runs in its own worktree** (SSC.D421). Builds and results stay there, and notes are
    written only in the checkout that is on the feature line.
44. **Results are committed on the experimental branch just before their tag** (SSC.D419): the JSON and digests from a
    clean commit, which the JSON names with machine, compiler and preset. An unclean tree's figures are never recorded.
45. **The baseline audit's results are recorded the same way on the standing branch, straight after the merge down**,
    since with no macro defined it compiles the feature line's code.
46. **Each measured commit gets an annotated `perf/<name>` tag on its results commit**, which adds only results to the
    measured code. The tag is never moved, and it is pushed only with the user's agreement.
47. **`check-full` fails on `SKELETON_EXPERIMENT_` in any tracked or unignored file other than Markdown, files under
    `Notes/` and Python under `Scripts/`**, which must spell the rule. The finding cannot be waived.
48. **`check` and `verify` allow the prefix**, so an experimental branch can still pass both.
49. **[CLAUDE.md](../../CLAUDE.md)'s line lands with the check that enforces it** (SSC.D436), and both with the
    harness, as node 18's first change (SSC.D417).
50. **The Branches section's line reads** (SSC.D436): "Performance experiments run on `experiment/<slug>` branches in
    their own worktrees, behind `SKELETON_EXPERIMENT_` macros: the feature line merges into them, they never merge back,
    and `check-full` refuses the prefix. A winner is copied, without its directives, onto an ordinary feature branch."

### The tools as checked

51. **The tools fit as follows** *(documented)*, and no build of any was tried here *(unverified)*:

    | | [Google Benchmark](https://github.com/google/benchmark) | [Tracy](https://github.com/wolfpld/tracy) | [ISPC](https://github.com/ispc/ispc) |
    |---|---|---|---|
    | Release | v1.10.0, 2026-10-14 | v0.15.1, 2026-12-18; client and viewer pinned alike | v1.32.0, 2026-10-13 |
    | Licence | Apache-2.0 | BSD-3-Clause | BSD-3-Clause |
    | Needs | C++17 to build, CMake 3.13 | C++11, CMake 3.13, threads; MSVC, GCC or clang | its own compiler |
    | Gives | [JSON, context, repetitions, interleaving and user counters](https://github.com/google/benchmark/blob/main/docs/user_guide.md), and [comparison](https://github.com/google/benchmark/blob/main/docs/tools.md) of two JSON files | [zones, sampling, memory events and capture from a running program](https://github.com/wolfpld/tracy/releases/download/v0.15.1/tracy.pdf) | [vector kernels with a C interface](https://ispc.github.io/ispc.html) |
    | Fit with C++20, CMake 3.24 and the pinned toolchains | meets the stated needs; exceptions can be off; its tests, install and warnings-as-errors are to be off | meets the stated needs; nothing is said about exceptions or RTTI off | waits until the vectorisation study names a first kernel (SSC.D430); FMA is disabled by `--opt=disable-fma`, and NEON doubles are not established |
    | To try first | `compare.py` over merged rounds, the ARM64 and sanitised builds | a build under this repository's build mode | a kernel's bits on every target |
    | Other needs | `compare.py`: numpy 2.5.4 and scipy 1.18.1, in their own environment (SSC.D431) | the matching viewer binary (SSC.D430) | - |

52. **Hardware counters are obtainable as follows**:

    | Where | What | Limit |
    |---|---|---|
    | Windows, Google Benchmark | none: [its counters](https://github.com/google/benchmark/blob/main/docs/perf_counters.md) need libpfm and Linux's perf events *(documented)* | - |
    | Windows, Tracy | none: hardware sampling is for Linux and WSL 2 only *(documented)* | call-stack sampling works on Windows with elevation *(documented)* |
    | Windows, [WPR and xperf](https://learn.microsoft.com/en-us/windows-hardware/test/wpt/recording-pmu-events) | both are installed here, and `wpr -pmcsources` lists total cycles, retired instructions, branch mispredictions and cache misses *(observed)* | a system-wide recording read afterwards, six sources at most *(observed)*; elevation to record *(unverified)* |
    | WSL 2 | the kernel binds AMD's Family 17h PMU driver and lists cycles, instructions, branch and cache events *(observed)*; Tracy's manual says they can be read there *(documented)* | libpfm is approved and, like `perf`, not yet installed *(observed)*, and that the counters count is unproved *(unverified)*; [Microsoft](https://learn.microsoft.com/en-us/windows-server/virtualization/hyper-v/manage/performance-monitoring-hardware) documents guest counters as off by default, and enabling them for Intel alone |
    | ARM64 under QEMU | none | emulated, so neither times nor counts mean anything |

## 3. Deferred (explicitly out of scope)

- Timings on ARM64: the project has no native hardware.
- A speed threshold in a gate: no ruling asks for one, and the machine is not quiet (SSC.F115).
- Pinning or raising priority: the report shows spread and minimum and does not pretend to control the machine.
- A link-time-optimised baseline: the unity baseline already prices inlining across sources.
- A comparison with the TypeScript's speed: the two runtimes have different floors.
- An ISPC experiment in `bench`, with the files it puts on an experimental branch: added by amendment once the
  vectorisation study names a first kernel, as ISPC waits until then (SSC.D430).

## 4. Retirement

- The unmerged benchmark harness draft on `docs/benchmark-spec` is replaced by node 18's two specs and is not to be
  merged: SSC.D416 and SSC.D418 overrule its source copies and timer, and SSC.D413 and SSC.D415 its place in the order.
- The scratch benchmarks of SSC.F114 and SSC.F115 are superseded by the primitive kernels.
