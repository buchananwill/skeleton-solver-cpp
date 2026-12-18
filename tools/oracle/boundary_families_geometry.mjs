// The families that exercise what the boundary stage does to the geometry (boundary decision 55): `loop_conflicts`,
// `canonicalisation`, `normalisation`, `extent` and `outline_rules`. Their inputs are integers and upstream's own
// constants; a threshold is found by asking upstream where its answer changes.
import {nextDown, nextUp} from './double_bits.mjs';
import {outlineHolding, prepareRaw, setsDegenerateExtent} from './boundary_probe.mjs';
import {thresholdGroups} from './numeric_thresholds.mjs';
import {
    aroundTwoBelow, boundaryCase, clockwiseSquare, leastHolding, reversedRing, ring, widdershinsSquare, withMidpoints,
} from './boundary_shapes.mjs';

const OUTLINE = clockwiseSquare(10);
const holeOf = vertices => ({vertices});
const withHoles = holes => ({holes: holes.map(holeOf)});
const SMALLEST_NORMAL = 2 ** -1022;
const LARGEST_SUBNORMAL = SMALLEST_NORMAL - Number.MIN_VALUE;

/** A ring of ten units whose notch's apex lies at `apexY`, which is on the top edge at 10. */
const notched = (apexY, offset = 0) =>
    ring([[0, 0], [0, 10], [10, 10], [10, 0], [6, 0], [5, apexY], [4, 0]]
        .map(([x, y]) => [x + offset, y + offset]));

const SLIVER = ring([[2, 2], [8, 2], [5, 2 + 1e-9]]);
const BOW_TIE = ring([[0, 0], [10, 10], [0, 10], [10, 0]]);

/** Each conflict kind's input, with the loop that upstream names first: an outline, then holes (decision 55). */
const CONFLICT_BASES = [
    ['self_crossing_outline', BOW_TIE, [widdershinsSquare(4, 6)]],
    ['self_crossing_hole', OUTLINE, [ring([[2, 2], [4, 4], [2, 4], [4, 2]])]],
    ['degenerate_hole', OUTLINE, [SLIVER]],
    ['crossing_outline_hole', OUTLINE, [ring([[8, 2], [12, 2], [12, 4], [8, 4]])]],
    ['crossing_hole_hole', OUTLINE, [widdershinsSquare(2, 6), ring([[4, 3], [8, 3], [8, 5], [4, 5]])]],
    ['contact_outline_hole', OUTLINE, [ring([[6, 2], [10, 2], [10, 4], [6, 4]])]],
    ['contact_hole_hole', OUTLINE,
        [ring([[1, 1], [4, 1], [4, 4], [1, 4]]), ring([[4, 1], [7, 1], [7, 4], [4, 4]])]],
    ['contact_outline_itself', notched(10), [widdershinsSquare(1, 3)]],
    ['contact_hole_itself', clockwiseSquare(30), [reversedRing(notched(10, 10))]],
    ['hole_outside_outline', OUTLINE, [widdershinsSquare(12, 14)]],
    ['hole_inside_hole', OUTLINE, [widdershinsSquare(2, 8), widdershinsSquare(4, 6)]],
    ['hole_inside_hole_inner_first', OUTLINE, [widdershinsSquare(4, 6), widdershinsSquare(2, 8)]],
];

function loopConflicts() {
    return CONFLICT_BASES.flatMap(([name, outline, holes]) => [
        boundaryCase('loop_conflicts', name, outline, withHoles(holes)),
        boundaryCase('loop_conflicts', `${name}_after_removals`, withMidpoints(outline),
            withHoles(holes.map(withMidpoints))),
        boundaryCase('loop_conflicts', `${name}_after_reversal`, reversedRing(outline),
            withHoles(holes.map(reversedRing))),
    ]);
}

/** A square with its midpoints pushed out by `bump` on every side, so that every vertex deviates by the same. */
const bumpedSquare = bump => ring([
    [0, 0], [-bump, 5], [0, 10], [5, 10 + bump], [10, 10], [10 + bump, 5], [10, 0], [5, -bump],
]);

function canonicalisation() {
    const arc = ring([[0, 0], [0, 10], [10, 10], [10, 0],
        ...Array.from({length: 199}, (_unused, i) => {
            const x = 10 - (i + 1) * 0.05;
            return [x, 0.04 * 4 * x * (10 - x) / 100];
        })]);
    const pinnedRing = ring([[0, 0], [0, 10], [10, 10], [10, 0], [5, 1e-5]]);
    const bumpy = bumpedSquare(3e-5);
    return [
        boundaryCase('canonicalisation', 'collinear_midpoints', withMidpoints(OUTLINE)),
        boundaryCase('canonicalisation', 'collinear_samples', withMidpoints(withMidpoints(OUTLINE))),
        boundaryCase('canonicalisation', 'arc_run_above_the_floor', arc),
        boundaryCase('canonicalisation', 'pinned_under_weights', pinnedRing,
            {weights: [1, 1, 1, 2, 1], perceptualFloor: 1e-3}),
        boundaryCase('canonicalisation', 'pinned_twin_unweighted', pinnedRing, {perceptualFloor: 1e-3}),
        boundaryCase('canonicalisation', 'held_at_three', OUTLINE, {perceptualFloor: 10}),
        boundaryCase('canonicalisation', 'triangle', ring([[0, 0], [0, 10], [10, 0]])),
        boundaryCase('canonicalisation', 'equal_deviations', bumpedSquare(4e-6)),
        boundaryCase('canonicalisation', 'noise_floor_default', bumpy),
        boundaryCase('canonicalisation', 'noise_floor_zero', bumpy, {noiseFloor: 0}),
        boundaryCase('canonicalisation', 'noise_floor_above_perceptual', bumpy, {noiseFloor: 1e-3}),
        boundaryCase('canonicalisation', 'noise_floor_below_perceptual', bumpy, {noiseFloor: 1e-9}),
        boundaryCase('canonicalisation', 'perceptual_floor_above_noise_floor', bumpy,
            {perceptualFloor: 1e-3, noiseFloor: 1e-9}),
    ];
}

/** Square sides of the binades node 5 pins, the double below each threshold and the threshold itself. */
const THRESHOLD_BINADES = [-1022, -10, -2, 0, 1, 10, 100, 1021];
const THRESHOLD_WINDOW = 1024;

function normalisation() {
    const thresholds = thresholdGroups(THRESHOLD_WINDOW).find(([name]) => name === 'thresholds')[1];
    const sides = [
        ['side_2_pow_minus_1022', SMALLEST_NORMAL], ['side_largest_subnormal', LARGEST_SUBNORMAL],
        ['side_above_2_pow_minus_1022', nextUp(SMALLEST_NORMAL)], ['side_2_pow_1022', 2 ** 1022],
        ['side_below_2_pow_1022', nextDown(2 ** 1022)], ['side_above_2_pow_1022', nextUp(2 ** 1022)],
        ...THRESHOLD_BINADES.flatMap(k => [0, 1].map(offset => [
            `threshold_binade_${k < 0 ? 'minus_' : ''}${Math.abs(k)}_${offset === 0 ? 'below' : 'at'}`,
            thresholds[2 * (k + 1022) + offset][0],
        ])),
    ];
    return [
        ...sides.map(([name, side]) => boundaryCase('normalisation', name, clockwiseSquare(side))),
        boundaryCase('normalisation', 'zeros_positive', ring([[0, 0], [0, 1], [1, 1], [1, 0]])),
        boundaryCase('normalisation', 'zeros_negative', ring([[-0, -0], [-0, 1], [1, 1], [1, -0]])),
        boundaryCase('normalisation', 'zeros_mixed', ring([[-0, 0], [0, 1], [1, 1], [1, -0]])),
        boundaryCase('normalisation', 'translated_1e15', clockwiseSquare(1, 1e15, 1e15)),
        boundaryCase('normalisation', 'translated_minus_1e15', clockwiseSquare(1, -1e15, -1e15)),
        boundaryCase('normalisation', 'translated_mixed_1e15', clockwiseSquare(1, 1e15, -1e15)),
        boundaryCase('normalisation', 'extent_on_one_axis_three', ring([[0, 0], [0, 5], [0, 10]])),
        boundaryCase('normalisation', 'extent_on_one_axis_four', ring([[0, 0], [0, 3], [0, 6], [0, 10]])),
    ];
}

function extent(upstream) {
    const half = side => ring([[-side, -side], [-side, side], [side, side], [side, -side]]);
    const flagged = side => setsDegenerateExtent(upstream, boundaryCase('extent', 'probe', clockwiseSquare(side)));
    const first = leastHolding(2 ** 1022, 2 ** 1023, flagged);
    return [
        boundaryCase('extent', 'issue_half_side_4_4e307', half(4.4e307)),
        boundaryCase('extent', 'issue_half_side_1e308', half(1e308)),
        boundaryCase('extent', 'issue_side_1e_310', clockwiseSquare(1e-310)),
        boundaryCase('extent', 'side_2_pow_1022', clockwiseSquare(2 ** 1022)),
        boundaryCase('extent', 'side_below_first_flagged', clockwiseSquare(nextDown(first))),
        boundaryCase('extent', 'side_first_flagged', clockwiseSquare(first)),
        boundaryCase('extent', 'zero_side_four_points', ring([[5, 5], [5, 5], [5, 5], [5, 5]])),
        boundaryCase('extent', 'zero_side_three_points', ring([[0, 0], [0, 0], [0, 0]])),
        boundaryCase('extent', 'beside_a_holed_crossing', half(1e308),
            withHoles([ring([[8e307, -1e307], [1.2e308, -1e307], [1.2e308, 1e307], [8e307, 1e307]])])),
    ];
}

function outlineRules(upstream) {
    const touching = y => {
        const item = boundaryCase('outline_rules', 'probe', notched(y));
        const raw = prepareRaw(upstream, item);
        return 'prepared' in raw && outlineHolding(upstream, raw.prepared.vertices, raw.floor).includes('contact');
    };
    const nearest = leastHolding(9.999, nextDown(10), touching);
    return [
        boundaryCase('outline_rules', 'figure_eight', ring([[0, 0], [0, 10], [10, 0], [10, 10]])),
        boundaryCase('outline_rules', 'pinch_touching', notched(10)),
        ...aroundTwoBelow(nearest).map((y, i) => boundaryCase('outline_rules',
            `near_contact_${['below_2', 'below_1', 'at', 'above_1'][i]}`, notched(y))),
        boundaryCase('outline_rules', 'zero_area_triangle', ring([[0, 0], [5, 0], [10, 0]])),
        boundaryCase('outline_rules', 'thin_sliver', ring([[0, 0], [0, 10], [1e-7, 5]])),
        boundaryCase('outline_rules', 'three_coincident_points', ring([[3, 3], [3, 3], [3, 3]])),
        boundaryCase('outline_rules', 'four_coincident_points', ring([[3, 3], [3, 3], [3, 3], [3, 3]])),
    ];
}

export function geometryFamilies(upstream) {
    return [...loopConflicts(), ...canonicalisation(), ...normalisation(), ...extent(upstream),
        ...outlineRules(upstream)];
}
