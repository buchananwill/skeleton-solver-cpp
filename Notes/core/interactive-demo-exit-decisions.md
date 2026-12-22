---
title: "Interactive Demo Exit: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-18
part_of: [interactive-demo-decisions.md]
---

# Interactive Demo Exit

This component of node 9's [interactive demo](./interactive-demo-decisions.md) ("demo n"), its
[worker](./interactive-demo-worker-decisions.md) ("worker n"), its
[canvas](./interactive-demo-canvas-decisions.md) ("canvas n") and its
[viewer](./interactive-demo-viewer-decisions.md) ("viewer n") fixes what proves the roadmap's exit, "a fresh clone
reaches a running viewer through one CMake preset on Windows, and `solver/` is unchanged by it": the tests, the two
operations, the gate's share, completion and what each part waits on. It fixes declarations (§1) and behaviour (§2),
without function bodies. [Foundation](./foundation-decisions.md) is "foundation n",
[verification](./verification-decisions.md) "verification n" and node 7's [proof](./single-loop-proof-decisions.md)
"node 7's proof n". *(spike)* is what the viewer spike measured (SSC.F56), and *(unmeasured)* what was not tried. The
questions are demo §5's, all ruled (SSC.D204).

## 1. Type Roster

**`tests/`**

`tests/suites.h`

```cpp
void add_interactive_demo_tests(); // skeleton.interactive_demo
```

`tests/CMakeLists.txt`

```cmake
if(SKELETON_SOLVER_VIEWER)
    add_executable(skeleton_solver_viewer_check viewer_check/main.cpp)  # links skeleton_solver_demo_viewer
endif()
```

`tests/viewer_check/main.cpp`

```text
skeleton_solver_viewer_check <case file> <png file>      0 every assertion held | 1 one failed, named | 2 usage
```

`Scripts/dev.py`

```text
python Scripts/dev.py viewer run [case id]     build windows_viewer, then run skeleton_viewer until it is closed
python Scripts/dev.py viewer check             build windows_viewer, tidy the window's sources, run the frame check
```

`Scripts/builds.py`

```python
VIEWER_PRESET = "windows_viewer"   # in neither PRESETS nor CLOSING_PRESETS
def run_viewer(toolchain: Toolchain, case_id: str | None) -> Verdict: ...
def check_viewer(toolchain: Toolchain) -> Verdict: ...
```

`Scripts/lint_files.py`

```python
WINDOW_DIRECTORIES = ("demo/viewer/", "tests/viewer_check/")  # clang-tidy is `viewer check`'s
```

`Scripts/gate_checks.py`

```python
VIEWER_LAYER: re.Pattern[str]      # SDL, Dear ImGui and the viewer, by name
FORBIDDEN_NAMES = ((NAMED_THING, ...), (LATER_LAYER, ...), (VIEWER_LAYER, ...))  # was: the first two
THREAD_CHECKED_TESTS: tuple[str, ...]  # the rows that the ThreadSanitizer row runs, decision 21
```

## 2. Decisions / Specification

### Tests

1. **The suite is `skeleton.interactive_demo`, one named row per case or table entry** (CT.R3 cases-as-row-table),
   through production functions alone (CT.R2 no-mirrored-glue, CT.R13 no-test-seam):

   | Test | Rows | Asserts |
   |---|---|---|
   | `input_file.<id>` | 1,071 | the demo's parser and the reader give the same input by bits (node 7's proof 29), as does format then parse |
   | `input_fault.<row>` | planted | each fault named at its line, and each file that saving must not replace |
   | `edit.<row>` | hand-written | each edit, each worked example, each edit that changes nothing, the insert's closest point, a shared coordinate by bits, its ties, and the clicks that insert nothing |
   | `session.<row>` | hand-written | history, preview, cancel, unedited again after undo, the position kept and lost, selection kept and cleared |
   | `mapping.<row>` | hand-written | each worked example, the inverse, fit, unit size, each opening and its boundary, zoom with its limits and never backwards, the drag's threshold, non-finite and 1e13 from the origin |
   | `picking.<row>` | hand-written | each tie, the radius, nothing in reach |
   | `fill.<row>` | hand-written | two holes, a crossing, a vertex on a row, a horizontal edge, off the canvas |
   | `canvas.<id>` | 93 | at every position, one stroke or dot per element in its class by node 4's test table, one dot per node that is no exterior node, and none lost |
   | `look.<row>` | hand-written | each class's size, the dashes, each kind of selection's emphasis |
   | `numbering.<row>` | hand-written | one numbering after removal, after reversal and over holes, the `x` and the count, input indices without a current result |
   | `inspection.<row>` | hand-written | each row of the table of inspection, ids out of range |
   | `solved.<row>` | from node 7 | an edit's outcome, awaited through the worker, equals a direct public solve by bits and passes node 7's proof 9 soundness |
   | `comparison.<row>` | from node 7 | equal shows none, one changed bit shows a line, an edit clears them |
   | `worker.<row>` | from node 7 | a request's generation and bits; a burst of 1,000, whose delivered generations rise, each with its own input's bits, and end at the newest; an empty poll; destruction straight after none, one and two requests |
   | `worker_environment.<row>` | from node 7 | decision 19 |
   | `solving.<row>` | from node 7 | worker 16's worked example, each change of the input, the step kept, what is dimmed, and no mark, pick, report line or difference of an earlier outcome |

2. **The pun check covers every struct and parameter list of the five specs' §1** (scope 68,
   CPS.R70 no-accidental-type-pun), with scope 68's exemptions alone.
3. **No canvas, frame or picture is committed as an expectation** (CT.R4 oracle-produces-expectations,
   CT.R11 never-green-on-defect): a green row says that a record was shown, never that it is right.

### Verification

4. **`check` formats and runs the text rules on the window's two directories and leaves their clang-tidy to
   `viewer check`** (SSC.D204, question 9, amending lint's "everything"), as their headers exist only after a fetch and
   `check` is offline. `check` prints how many files that leaves. After review, a change to either directory requires
   a passing `check` before the viewer build and a passing `viewer check` to close (SSC.D307).
5. **`viewer check` builds the preset, tidies those files against the fetched headers as system headers and runs the
   frame check**, ending `viewer: PASS`, `FAIL`, or `INCOMPLETE` where an archive is neither held nor downloadable.
6. **The frame check is a program under `tests/` that drives the production host, so the viewer has no test mode**
   (CT.R13 no-test-seam). It opens a holed roster case in a software renderer with the window never shown, and asserts:
   - frames hold pixels at full opacity of the stated background's and the region's colours and of one class of the
     interior edges drawn, from node 7 once the first outcome is current and so never dimmed: that class is `skeleton`
     while the window shows the case's record, and `unresolved` once it solves live, where a holed solve draws
     `unresolved` stubs and no `skeleton` until node 8 (SSC.D481) *(whether a 1.5-point line keeps its exact colour
     unmeasured)*;
   - every pixel inside a fill span and clear of each stroke and dot has the region's colour;
   - every `skeleton` edge of 20 points or more holds, across its middle, at least 0.7 of the ink of a line of its
     class's width (SSC.D483);
   - a press, move and release pushed as SDL events move that vertex by `make_drag_edit`'s position and commit one
     state *(unmeasured: the spike injected into Dear ImGui)*;
   - from node 7 frames go on until that edit's outcome is current, failing by name after 60 s *(interpretation)*, and
     it is not `unsupported_floating_point_environment`;
   - two runs give the same bytes for that last frame, which is never one drawn while solving; equal bytes held
     *(spike)*.
7. **The frame check is outside CTest and its image is never a golden** (decision 3): it writes a PNG under
   `build/windows_viewer/check` for a person and adds nothing to a suite's figure.
8. **The source check on `solver/` also refuses the names of SDL, Dear ImGui and the viewer**, beside the demo's.
9. **The gate runs `viewer check` on its snapshot, as a preset beside the fifteen, reported by its own line**
   (SSC.D204, question 10). The snapshot has an empty `build/`, so the gate first copies the repository's
   `build/downloads` into it. Those archives are hashed input and no reused result (verification 12), and where one
   can be neither copied nor downloaded the gate is `INCOMPLETE`, so an unbuilt viewer never reads as a pass.
10. **The gate proves its new detectors on plants**: a wrong hash, a viewer name in `solver/`, a tidy violation in the
    window's sources, a failed assertion of the frame check and a data race (decision 23) each fail.
11. **`solver/` is proved unchanged twice**: each of the node's merges has an empty diff under `solver/` against its
    first parent, recorded in the merge's verification, and the gate finds the library's compile commands in
    `windows_viewer` equal to `windows_msvc`'s but for the build directory.
12. **The tiers are node 1's, and `viewer check` is added for the window**:

    | Unit | Loop | Closes on |
    |---|---|---|
    | document, number fields | `test windows_clang_sanitised` | `verify all`, as number text differs by platform |
    | drawing's move, replay, interaction | `test windows_clang_sanitised` | `verify`, and demo 55's comparison |
    | option, preset, third party | `viewer check` | `verify all` (verification 4) and `viewer check` |
    | window | `viewer check` | `verify` and `viewer check` |
    | worker, live solve, comparison | `test windows_clang_sanitised` | `verify all` and `viewer check` |

### The exit and completion

13. **Each clause of the exit has its proof**:

    | Clause | Proof |
    |---|---|
    | a fresh clone, one preset | a verifier runs viewer 15's first two commands in a new clone with an empty `build/` |
    | a running viewer | `viewer check`, and the user's run |
    | edits outlines, holes and weights | `skeleton.interactive_demo.edit`, `.session`, and the frame check's drag |
    | steps a solve, shows diagnostics | `.canvas`, `.inspection`, `.solved` and `.comparison` |
    | `solver/` unchanged | decision 11 |

14. **The user runs the viewer once from a fresh clone as the node closes** (SSC.D204, question 11), edits an outline,
    a hole and a weight, steps a solve by the step bar, uses unit size and fit, judges the dimming at 0.6 and reads a
    refusal, and the journal records what was said.
15. **The node completes on node 7 and never on replay alone** (SSC.D192): node 7 completed, the live solve and
    comparison merged, the gate passed and decision 13 met. The five specs then take
    `verified_by: [skeleton.interactive_demo]`.
16. **The implementing change carries its standing texts**: the README's three commands, the core index's lines if a
    name moves, and, put to the user by the lead (SSC.D118), `CLAUDE.md`'s row for `viewer` and what `check` leaves
    to it.

### Waits

17. **The parts wait as follows, and on nothing else** (SSC.D116, SSC.D192):

    | Part | Waits on |
    |---|---|
    | document, replay, the drawing's move, interaction, their tests | node 4's drawing slice and node 6's public types, each merged and verified |
    | the blocking label | node 6's C++ stage, merged and verified |
    | the window and its preset | the interaction |
    | the worker with its ThreadSanitizer row, the live solve and the comparison | node 7's public solves, merged and verified |
    | the node's completion | node 7 completed, node 1's gate, and decision 13 |

18. **Nothing placeholder is committed for node 7**: `solve_stepped`, the worker and their headers arrive with the
    change that calls the real solve, so no live solve is ever made on the window's thread.

### The worker's proof

19. **A test shows that the environment check runs on the worker**, on all fifteen presets, changing the test's thread
    inside `fp_environment_scope` and asserting after it has restored (foundation 13):

    | Row of `worker_environment` | Arranged | Asserts |
    |---|---|---|
    | `caller_changed` | the worker starts at the default, then the test's thread rounds upward, requests and solves directly | the direct solve is refused, and the worker's outcome has the bits of a solve at the default |
    | `creator_changed` | the worker and a plain `std::jthread` both start while the test's thread rounds upward | the worker's outcome has the bits of the plain thread's direct solve, a refusal where threads inherit |

    The first fails if the check is made on the requesting thread, on every platform. The second needs no branch by
    platform, though inheriting differs by platform (worker 26).
20. **A test waits for the worker only by polling, under a 60 s deadline that fails by name** *(interpretation)*: there
    is no wait, hook or substitute solve in production for a test (CT.R13 no-test-seam).
21. **A row of the gate runs ThreadSanitizer, and it adds no preset** (SSC.D204, question 12): WSL clang builds the
    tests with it in a directory of the gate's own and runs the worker's and the session's, which are the rows of
    `worker`, `worker_environment`, `solved`, `solving` and `session`, and any report of it fails. The address and
    undefined-behaviour sanitizers look for neither data races nor lock-order faults. A passing row proves only the
    interleavings that ran, and ARM64 under QEMU on x64 does not prove ARM64's memory ordering. GCC documents that the
    thread and address sanitizers cannot share a build, and Clang lists no Windows support for the thread one, so
    neither sanitised preset can take it on as it stands.
22. **That a waiting request is never solved once overwritten or stopped is unproved by the tests**, as no public path
    can hold the worker busy on cue: the implementing change files that gap and names it at the burst and destruction
    rows (CT.R15 name-fidelity-gap).
23. **The ThreadSanitizer row proves itself on a planted race and never passes unrun** (SSC.D204, question 12): the
    plant fails it, and where the thread sanitizer's runtime is absent or cannot start the gate is `INCOMPLETE`
    *(untried on clang 21, and the LLVM 22 pin's runtime unchecked)*.

## 3. Deferred (explicitly out of scope)

- Golden screenshots and canvases: they would pin one machine's renderer, or wrong output (decision 3).
- Driving a shown window automatically: the user's one run covers it (decision 14).

## 4. Retirement

- None.
