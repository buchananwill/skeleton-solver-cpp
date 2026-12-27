---
title: "A holed shape far from the origin violates causality"
type: issue
area: core
status: open
date: 2026-12-27
---

# A holed shape far from the origin violates causality

A holed polygon that solves cleanly where it sits can, moved far from the origin, solve with causality violations while
reporting complete. It is the holed counterpart of [far translation causality](./ISSUE-far-translation-causality.md),
whose exhibits are single loops. Named by the [holed proof spec](./holed-solver-proof-decisions.md), decision 11, as
its first question recommended (SSC.D328).

## Exhibit

The 29 cells of the corpus's `sweep_holed` that are translated, by 1e11 to 1e13, and whose committed records hold
`complete 1` with at least one `causality_violation` diagnostic and no other kind. Each is a fixture of upstream's
`HOLED_TEST_POLYGONS` with the translation in its name added to every `x` and `y`, solved with every option at its
default. Their untranslated and less translated cells record no causality violation, and all of them are clean but
A′ at 1e10, `sweep_holed_holed_holed_a_prime_the_chamfered_concentric_square_10000000000`, whose record holds
`complete 0` and a `multi_ring_step_refused` diagnostic: upstream refuses it by name, and its row is
`skeleton.holed.refused.` (holed proof decision 12).

## Correct result

Each input completes at each translation with **no causality violation**, and its result is sound by the
[holed proof spec](./holed-solver-proof-decisions.md)'s decision 9.

## Where it is pinned

Each row asserts soundness and is a known red, with no step row (holed proof decision 16).

- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f1_turned_square_100000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f1_turned_square_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f1_turned_square_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f1_stretched_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f1_stretched_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f2_two_holes_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f2_two_holes_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f3_l_shaped_hole_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f3_l_shaped_hole_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f4_weighted_hole_100000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f4_weighted_hole_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f4_weighted_hole_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f5_reflex_outline_divides_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f5_reflex_outline_divides_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f5_mirrored_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f5_mirrored_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f6_hole_near_a_wall_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f6_hole_near_a_wall_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f7_deep_hole_100000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f7_deep_hole_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f7_deep_hole_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f8_pocket_with_a_hole_inside_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f8_pocket_with_a_hole_inside_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_a_prime_the_chamfered_concentric_square_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_a_prime_the_chamfered_concentric_square_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f_an_octagon_in_an_octagon_1000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_f_an_octagon_in_an_octagon_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_g_the_centred_diamond_10000000000000`
- `skeleton.solve_sound_sweep_holed.corpus.sweep_holed_holed_holed_h_a_centred_square_turned_0_3_rad_10000000000000`
