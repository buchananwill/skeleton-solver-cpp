# Node 7 unit 17: births and children (unbuilt, unreviewed)

Branch feature/n7-unit-17 from integration/wave-1 3ca500a. Worktree: D:/Coding/skeleton-solver-cpp-n7-unit-17.

## Done

- solver/src/layer_births.{h,cpp}: partition_birth_ids, layer_births, bear_births (bearBirths + selectPartitionEvents).
- solver/src/layer_children.{h,cpp}: child_group, order_child_steps (orderChildren alone), find_children_of_one_ring.
- solver/src/step_input.h: step_input (see interpretation 1).
- Tests: solve_stages_births_tests.cpp, solve_stages_births_partition_tests.cpp, solve_stages_children_tests.cpp,
  solve_stages_birth_states.{h,cpp}, solve_stages_births_pun_checks.cpp; 17 rows `skeleton.solve_stages.births.*`.
- Lint passes on every changed C++ file; nothing built or run.

## Interpretations

1. step_input is declared by the spec in step_driver.h (unit 19), which does not exist. order_child_steps and
   find_children_of_one_ring return it, so I put it in its own header step_input.h. Unit 19 should include it, not
   redeclare it. Not a workaround of behaviour; a placement question for the lead.
2. `borne` is `span<vector<birth_token> const>`, as the events spec declares it: each event's tokens in the
   order the link writers returned them. Upstream's BisectionParams are read back from layer.births[token].born.
   Unit 16's handle_collision_event must return tokens of this layer (spec line 258).
3. Upstream's Map/Set keyed on BisectionParams identity become keys on tokens (unique per birth).
4. order_child_steps: a member missing from `outgoing` has no place; JS gives NaN there, which a sort reads as 0, so an
   absent place compares equal (a row pins it). Duplicate ids in `outgoing`: the later place stands, as Map.
5. bear_births on failure returns the failure at once (upstream throws), leaving earlier births borne and the layer
   unsettled; a row asserts the edge count only.
6. No floating-point arithmetic in this unit, so fusion_probe.h and fp_environment.cpp are untouched.

## Hazard: count_exterior_steps / get_adjacent_exterior_edge past the loops

count_exterior_steps indexes `loops` one past its end only when BOTH ids are past every loop (one in range gives a
differing loop index and returns 1). My only path is measure_partition_arc in select_partition_births, over partition
tokens (two or more births of an event) and the live bisectors of their rings. Both ids are clockwise parents: a
birth's, and a live bisector's. A bisector's are always exterior walls. A birth's come from unit 15/16's handlers, which
take them from the graph's edges, so the hazard needs a birth AND another ring member whose clockwise parent is not a
wall. I do not check it: select runs before bear_bisector, which is the first to refuse a bad parent, so a handler that
produced such a pair would be UB here. I never call get_adjacent_exterior_edge. Collapse births never reach it.
