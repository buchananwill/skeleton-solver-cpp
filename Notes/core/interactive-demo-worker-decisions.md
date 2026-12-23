---
title: "Interactive Demo Worker: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-18
part_of: [interactive-demo-decisions.md]
verified_by: [skeleton.interactive_demo]
---

# Interactive Demo Worker

This component of node 9's [interactive demo](./interactive-demo-decisions.md) ("demo n") fixes the live solve as the
user ruled it (SSC.D199): on a worker thread from node 7's first live solve, with the earlier skeleton dimmed while the
next one solves. The [viewer](./interactive-demo-viewer-decisions.md) ("viewer n") fixes when the window calls it and
the [exit](./interactive-demo-exit-decisions.md) ("exit n") what proves it. It fixes declarations (§1) and behaviour
(§2), without function bodies. [Foundation](./foundation-decisions.md) is "foundation n".

*(standard)* was read in the C++ working draft on 2026-12-18. *(probed)* is this writer's probe of that day through
Python's threads, which the C runtimes create, with rounding set upward. *(interpretation)* is this writer's reading of
the ruling, and *(unmeasured)* what was not tried. Nothing here was compiled or pun-checked.

## 1. Type Roster

In namespace `skeleton_solver_demo`, in target `skeleton_solver_demo_interaction`, all of it arriving with node 7's
live solve. The session's fields are in [session](./interactive-demo-session-decisions.md) §1's block of their file. `emphasis::dimmed` and `dimmed_opacity` are in
[canvas](./interactive-demo-canvas-decisions.md) §1's, cited "canvas n".

`demo/CMakeLists.txt`, beside the target's declaration there (SSC.D380)

```cmake
find_package(Threads REQUIRED)                                              # the platform's threads, nothing fetched
target_link_libraries(skeleton_solver_demo_interaction PUBLIC Threads::Threads)
```

`demo/interaction/include/skeleton_solver_demo/solved_outcome.h`

```cpp
using solve_generation = strong_value<struct solve_generation_tag, std::uint64_t>;
struct solved_outcome { solve_generation generation; skeleton_solver::stepped_solve_outcome outcome; };
```

`demo/interaction/include/skeleton_solver_demo/solve_worker.h`

```cpp
namespace detail { struct solve_boxes; }
struct solve_worker
{
    std::shared_ptr<detail::solve_boxes> boxes;   // shared with the thread
    solve_generation newest;                      // the last given out
    std::jthread thread;                          // its destruction requests the stop and joins
};
[[nodiscard]] solve_worker start_solve_worker();
[[nodiscard]] solve_generation request_solve(solve_worker& worker, solve_input input); // waits for no solve
[[nodiscard]] std::optional<solved_outcome> poll_solve(solve_worker& worker);          // never blocks
```

`demo/interaction/src/solve_boxes.h`

```cpp
namespace detail
{
struct solve_request { solve_generation generation; solve_input input; };
struct solve_boxes
{
    std::mutex guard;                        // of both boxes
    std::condition_variable_any requested;
    std::optional<solve_request> request;    // one slot
    std::optional<solved_outcome> result;    // one slot
};
}
```

`demo/interaction/include/skeleton_solver_demo/live_solve.h`

```cpp
void note_solve_request(session& changed, solve_generation generation);
void take_solved_outcome(session& changed, solved_outcome arrived);
void update_solve(session& changed, solve_worker& worker); // once a frame: requests, polls and takes
[[nodiscard]] bool is_solving(session const& shown);       // the solved origin is shown without its current outcome
```

## 2. Decisions / Specification

### The thread

1. **One `std::jthread` makes every live solve, one at a time, by `solve_stepped`**, for as long as the viewer runs, so
   no solve runs on the window's thread and none needs a thread of its own.
2. **The worker is wholly in the library half, without SDL or Dear ImGui**, so it is built and tested on all fifteen
   presets *(`<thread>` and `<stop_token>` with exceptions off unmeasured)*.
3. **The thread is stopped by its `stop_token` alone**: a stop ends its wait, is looked at before a waiting request is
   taken, and discards that request, so closing waits for at most the solve in progress.
4. **A solve in progress is never cancelled**, as that would change `solver/`'s public API.
5. **The thread owns a share of the boxes and captures nothing by reference, raw pointer or `this`**
   (CSAFE.R7 deferred-capture-owns-state), so moving the `solve_worker` is safe.

### The boxes

6. **The request box is one slot under the mutex and a `std::condition_variable_any`, and the newest input overwrites
   what waits**, so at most one request waits and it is always the newest.
7. **The result box is one slot under the same mutex, and the newest outcome overwrites one not yet taken**, so no
   backlog of outcomes can form.
8. **The mutex is held only to move a value in or out, never during a solve, a copy or the destruction of an
   overwritten value**, so a request never waits for a solve.
9. **A poll never blocks**: it tries the lock and returns nothing where that fails or the box is empty, and the next
   frame asks again.
10. **The boxes are all that the two threads share**: each request owns its input and each result its outcome, and the
    session is the window's thread's alone (CSAFE.R10 synchronised-shared-state).

### Generations

11. **Each request takes the worker's next generation, its result carries the same number, and a number is never used
    again in that worker's life**, across sessions included.
12. **Each change of the input empties the session's `requested` within the operation that made it**, whether an edit,
    preview, cancel, undo or redo, so no frame shows an outcome as that of an outline it was not solved from.
13. **`update_solve` requests the input as shown whenever `requested` is empty and only then**, so there is no debounce,
    each frame of a drag that moved makes one request, and an unchanged input makes none.
14. **An outcome is current exactly when its generation equals `requested`**, and the differences from a record (demo
    12) are of a current outcome alone.
15. **An outcome is dropped where the session has made no request or its generation is below the session's first**, so
    a newly opened input never shows another's skeleton.
16. **An outcome of the session that is not current is still taken and shown as the earlier one**, so the skeleton
    follows a drag whose solves are slower than its frames. Worked, for a session whose first request is 5 and whose
    newest is 7: an arriving 4 is dropped, 5 is shown dimmed, and 7 is shown in full.

### While the next one solves

17. **While `is_solving`, the earlier outcome's skeleton stays at the shown step, dimmed**: its interior edges in their
    classes, and the dots of its nodes that are no exterior node (canvas 9), at `dimmed_opacity`, which is 0.6
    (SSC.D203), over the outline, holes and fill of the input as shown.
18. **Nothing else of an earlier outcome is shown as the input's**: no mark, failed ground, label, report line or
    difference, and the report says `solving`.
19. **Nothing of an earlier outcome can be picked, selected or inspected**, as its ids and maps are another input's.
20. **The steps of an earlier outcome can still be moved through**, so a drag can be watched at one step.
21. **Where the session has no earlier outcome, or that outcome is a refusal, only the input is drawn** while it solves.
22. **The recorded origin is never dimmed**, as a record is shown only for the unedited input it was made from.
23. **A moving drag shows its skeleton dimmed however fast the solve is, and in full once the pointer rests**
    *(interpretation)*: a frame waits for no solve, so it has no outcome for the position that it just took.

### The floating-point environment

24. **The environment check is the worker's**: each solve makes it on the thread that solves, as its first act
    (foundation 11), and the window's thread never makes it on the worker's behalf or caches its answer.
25. **The worker neither sets nor repairs its environment**, so an unsupported one is the library's own refusal, shown
    like any other.
26. **No code assumes which environment a new thread starts in**: it should be its creator's *(standard,
    [cfenv.thread])*, which held in WSL x64, while on Windows a new thread started at round-to-nearest whatever its
    creator's was *(probed; `std::jthread`, flushing and ARM64 unmeasured)*.

## 3. Deferred (explicitly out of scope)

- Cancelling a solve in progress: it needs a change of `solver/`'s public API.
- Coroutines: one thread and two slots need none.
- More workers than one: only the newest input matters to the view.
- A worker for `skeleton_svg`: it solves one input and exits.

## 4. Retirement

- None.
