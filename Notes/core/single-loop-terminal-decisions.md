---
title: "Single-Loop Terminal Cases: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-18
part_of: [single-loop-events-decisions.md]
verified_by: [skeleton.solve_stages, skeleton.solve_steps]
---

# Single-Loop Terminal Cases

This spec holds the pair, the triangle and their ladder, split from the
[events spec](./single-loop-events-decisions.md), whose declarations it uses. Its decisions keep the numbers they had
there, 72 to 82. The TypeScript at `206b78d9c5604c3f42eea67ad9ea30da7d26be00` is the source of each body, and a decision
here fixes what a port could get wrong: a direction, a tie, an order, a signed zero or a state that is seen later.

## 1. Type Roster

All in `skeleton_solver::detail`. `[[nodiscard]]` is on every function that returns a value and is omitted here.

`solver/src/terminal_ladder.h`, `solver/src/terminal_cases.h`, each from its comment

```cpp
using closure_position = strong_value<struct closure_position_tag, vector2>;
using terminal_rung = std::variant<closure_position, colliding_edges>; // a closure, or the completion's pair
// terminal_ladder.h (amended by SSC.D414): the pair in the order given, the first instigating; acceptAll with
// retireBisectors
colliding_edges make_colliding_edges(std::array<edge_id, 2> ordered);
void close_edges(solver_state& state, std::span<edge_id const> ids);
std::vector<exterior_id> find_distinct_parents(graph const& solved, std::span<edge_id const> ids);
std::optional<closure_position> find_degenerate_closure(solver_state const& state, std::span<edge_id const> ids);
std::optional<terminal_rung> climb_terminal_ladder(solver_state& state, std::span<edge_id const> ids);
std::optional<step_failure_kind> apply_closure(solver_state& state, std::span<edge_id const> ids, closure_position at);
std::optional<step_failure_kind> handle_pair(solver_state& state, std::array<edge_id, 2> pair); // terminal_cases.h
std::optional<step_failure_kind> handle_triangle(solver_state& state, std::array<edge_id, 3> triangle);
```

`solver/src/parallel_closure.h`, `solver/src/diagnostic_construction.h`, each from its comment (amended by
SSC.D340)

```cpp
// parallel_closure.h: solveParallelClosure, with antiParallelArmAdmits
std::optional<closure_position> find_parallel_closure(solver_state const& state, std::span<edge_id const> ids);
// diagnostic_construction.h: a diagnostic that names no causality violation
diagnostic make_diagnostic(diagnostic_kind kind, std::string_view sentence);
```

## 2. Decisions / Specification

### The pair and the triangle

72. **The pair first snaps each bisector in order, then tries the one left again**: the nearest node but its source, at
    a positive root-of-squares distance on the ray by `point_on_ray_sine_bar`, not before the birth, and at the node's
    own arrival where it has one. The first of equal distances wins.
73. **The pair then takes, in order**: cross-wiring on head-on, the shared source on identical source, collisions, the
    degenerate closure, the reversed ordering, the ladder, failure. A snap made before any of them stays,
    for parity alone: the five rows that assert the phantom in-edge turn red when the code freeze lifts
    ([issue](./ISSUE-snap-phantom-in-edge.md), amended by SSC.D612).
74. **The pair's best event that is co-linear from the first closes on the leading source**, the second's where
    `dot(source2 - source1, basis1) > 0`, else the first's. Any other best terminates both at its point.
75. **The best event is the first by arrival of those neither phantom nor out of bounds, else of all.**
76. **The triangle is first the three-line solve**, with rows (inward normal, minus the weight) over exactly three
    distinct parents in first-seen order, refused where the determinant is within its rounding bound or the offset is
    negative beyond its own. It then tries the pairings (0,1), (1,2), (2,0), (1,0), (2,1), (0,2), then the ladder.
77. **The ladder is degenerate closure, parallel closure, coaxial completion, in that order for all three handlers.**
78. **A degenerate closure is the first anchor that every other ray reaches forward within the lane, none before its
    own birth and all arriving in one window of the first**, an edge already at the anchor arriving at its birth.
79. **A parallel closure needs parents and bases each pairwise parallel at the resolution and no opposed head-on
    pair**, and its anchor is the lowest id that every other reaches forward.
80. **A coaxial completion is, of the antiparallel pairs that point together, the first of least symmetric lateral
    offset**, and its diagnostic is pushed before anything is priced and stays if the step then fails.
81. **The pair cross-wires a completion and prices nothing, while the triangle and the layer price it head-on**, at the
    midpoint where the rates cancel and never as phantom: the triangle terminates all three at that point and the layer
    takes it as its one event.
82. **A closure terminates only edges without a target, culls every edge now at its own source, then accepts and
    retires all.**
