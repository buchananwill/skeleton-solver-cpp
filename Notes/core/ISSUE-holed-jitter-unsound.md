---
title: "A jittered holed shape solves unsound"
type: issue
area: core
status: open
date: 2026-12-27
---

# A jittered holed shape solves unsound

Some jittered holed polygons solve to a wrong skeleton: the holed guard blocks the result, or an unculled self-loop
stays in a complete result, or a causality violation does. Named by the
[holed proof spec](./holed-solver-proof-decisions.md), decision 11, as its first question recommended (SSC.D328); it
is split later where measurement shows two causes.

## Exhibit

Thirteen `jitter1x` cells of the corpus's `sweep_holed`, each a fixture of upstream's `HOLED_TEST_POLYGONS` with every
vertex moved by the seed's jitter, solved with every option at its default. Their committed records hold:

| Signal | Cells |
|---|---|
| blocked by the holed guard, `complete 0` | B s0 (planarity), D s1 and s3 (topology), D s4, E s0, s3 and s6 (planarity) |
| `complete 1` with `holed_unculled_self_loop` alone | C2 s4, C2′ s0, s5 and s7, E s5 |
| `complete 1` with `causality_violation` alone | A′ s0 |

The family case `holed_branches` `arc_of_two_wall_pairs`, specimen 2h-int-113 under `jitter1x` seed 0, is blocked by
the holed guard with `holed_topology_violation` (measured on `linux_gcc` at 993bb46; SSC.D678).

## Correct result

Each input completes with **no blocking diagnostic, no self-loop and no causality violation**, and its result is sound
by the [holed proof spec](./holed-solver-proof-decisions.md)'s decision 9.

## Where it is pinned

Each row asserts soundness and is a known red, with no step row (holed proof decision 16).

- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_a_prime_the_chamfered_concentric_square_jitter1x_s0`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_b_the_off_centre_rectangle_jitter1x_s0`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_c2_a_with_the_bottom_wall_of_weight_2_jitter1x_s4`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_c2_prime_c2_with_the_hole_listed_from_6_4_jitter1x_s0`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_c2_prime_c2_with_the_hole_listed_from_6_4_jitter1x_s5`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_c2_prime_c2_with_the_hole_listed_from_6_4_jitter1x_s7`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_d_the_courtyard_with_wings_jitter1x_s1`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_d_the_courtyard_with_wings_jitter1x_s3`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_d_the_courtyard_with_wings_jitter1x_s4`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_e_two_holes_jitter1x_s0`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_e_two_holes_jitter1x_s3`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_e_two_holes_jitter1x_s5`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_e_two_holes_jitter1x_s6`
- `skeleton.solve_sound_holed_branches.family.holed_branches_arc_of_two_wall_pairs`
