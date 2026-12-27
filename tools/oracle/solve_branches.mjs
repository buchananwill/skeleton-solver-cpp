// The `branches` family: inputs from integers that reach blocks of the ported solver which the corpus and the other
// families leave unreached (single-loop proof decision 2). Each is named for the block it reaches.
// The `holed_branches` family does the same for the holed solver (holed proof decision 2): the fewest further inputs,
// found by running, each a rectangle of integers with rectangular holes, or a fixture of upstream's or a holed specimen
// jittered by upstream's own `jitterEveryLoop` at a whole multiple and seed.
import {caseOf, clockwiseBox, holeOf, ring, widdershinsBox} from './boundary_shapes.mjs';
import {HOLED_SPECIMENS} from './solve_holed_families.mjs';

/** Where a sorted pair of events ties on its first member, and where it ties on its second. */
const TIE_FIRST = [[4, -3], [8, -4], [6, 2], [5, 2], [8, 5], [-4, 7]];
const TIE_SECOND = [[-3, 8], [-2, 8], [1, 3], [6, 7], [6, -7], [1, -3], [-2, -8], [-3, -8]];

export function branchCases() {
    const make = caseOf('branches');
    return [
        make('event_order_tie_first', ring(TIE_FIRST)),
        make('event_order_tie_second', ring(TIE_SECOND)),
    ];
}

/**
 * A rectangle `[0, width] x [0, height]` with rectangular holes, each `[x0, y0, x1, y1]` or that and its weights from
 * the bottom wall widdershins.
 */
const gridCase = (width, height, holes) => [
    clockwiseBox(0, 0, width, height),
    {holes: holes.map(([corners, weights]) => holeOf(widdershinsBox(...corners), weights))},
];

/** Upstream's holed fixture named `name`, jittered by its sweep harness, with its options as the corpus gives them. */
function jitteredFixture({fixtures, sweep}, name, multiple, seed) {
    const jittered = sweep.jitterEveryLoop(fixtures.HOLED_TEST_POLYGONS.find(fixture => fixture.name === name),
        multiple, seed);
    return [jittered.outline, fixtures.holedSolveOptions(jittered)];
}

/** The holed specimen named `name`, jittered by upstream's sweep harness, its weights kept. */
function jitteredSpecimen({sweep}, name, multiple, seed) {
    const [, outline, {weights, holes}] = HOLED_SPECIMENS.find(([specimen]) => specimen === name);
    const jittered = sweep.jitterEveryLoop({outline, holes, weights}, multiple, seed);
    return [jittered.outline, {holes: jittered.holes, ...weights === undefined ? {} : {weights}}];
}

export function holedBranchCases(upstream) {
    const make = caseOf('holed_branches');
    const named = (name, [outline, options]) => make(name, outline, options);
    return [
        named('flat_level_runs_along_a_stretch',
            jitteredFixture(upstream, 'Holed A′: the chamfered concentric square', 1, 12)),
        named('flat_stretch_covered_other_than_twice',
            jitteredFixture(upstream, 'Holed C1: A with the hole of weight 2', 10, 14)),
        named('cross_ring_merge_not_one_run_on_each_of_two',
            gridCase(9, 8, [[[2, 2, 5, 5]], [[6, 6, 7, 7]], [[3, 6, 5, 7]]])),
        named('flat_pieces_in_order_along_the_front',
            gridCase(15, 6, [[[3, 2, 8, 4]], [[12, 2, 13, 3]], [[9, 2, 11, 4]]])),
        named('third_front_on_one_ring', gridCase(19, 6, [[[17, 2, 18, 3]], [[14, 2, 15, 5]], [[2, 2, 7, 3]]])),
        named('on_wall_cut_in_the_union_of_two_rings',
            gridCase(17, 6, [[[8, 4, 11, 5]], [[12, 4, 15, 5]], [[1, 4, 7, 5]]])),
        named('facing_gaps_other_than_one', jitteredSpecimen(upstream, 'two_h_int_1_turned', 1000, 3)),
        named('gap_between_same_facing_walls', gridCase(21, 16, [
            [[8, 6, 11, 14], [2, 2, 1, 1]], [[13, 6, 14, 13], [1, 1, 2, 1]], [[13, 2, 15, 4], [1, 1, 1, 1]],
        ])),
        named('flat_segment_against_its_wall', jitteredSpecimen(upstream, 'e_prime_turned', 10, 2)),
        named('flat_level_member_not_newborn', jitteredSpecimen(upstream, 'e_prime_w', 10, 3)),
        named('arc_of_two_wall_pairs', jitteredSpecimen(upstream, 'two_h_int_113', 1, 0)),
    ];
}
