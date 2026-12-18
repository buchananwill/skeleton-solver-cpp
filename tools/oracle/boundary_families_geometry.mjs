// The families that exercise what the boundary stage does to the geometry (boundary decision 55): `loop_conflicts`,
// `canonicalisation`, `normalisation`, `extent` and `outline_rules`.
import {outlineOf, prepareRaw, setsDegenerateExtent} from './boundary_probe.mjs';
import {
    FLOOR_BRACKET, OUTLINE, SLIVER, aroundTwoBelowNamed, caseOf, clockwiseBox, reversedRing, ring, widdershinsBox,
    withHoles, withMidpoints,
} from './boundary_shapes.mjs';
import {leastHolding, nextDown, nextUp} from './double_bits.mjs';
import {JITLESS_WINDOW, thresholdBinades} from './numeric_thresholds.mjs';

/** A ring of ten units whose notch's apex touches the top edge. */
const notched = (offset = 0) =>
    ring([[0, 0], [0, 10], [10, 10], [10, 0], [6, 0], [5, 10], [4, 0]]
        .map(([x, y]) => [x + offset, y + offset]));

const BOW_TIE = ring([[0, 0], [10, 10], [0, 10], [10, 0]]);

/** Each conflict kind's input, with the loop that upstream names first: an outline, then holes (decision 55). */
const CONFLICT_BASES = [
    ['self_crossing_outline', BOW_TIE, [widdershinsBox(4, 4, 6, 6)]],
    ['self_crossing_hole', OUTLINE, [ring([[2, 2], [4, 4], [2, 4], [4, 2]])]],
    ['degenerate_hole', OUTLINE, [SLIVER]],
    ['crossing_outline_hole', OUTLINE, [widdershinsBox(8, 2, 12, 4)]],
    ['crossing_hole_hole', OUTLINE, [widdershinsBox(2, 2, 6, 6), widdershinsBox(4, 3, 8, 5)]],
    ['contact_outline_hole', OUTLINE, [widdershinsBox(6, 2, 10, 4)]],
    ['contact_hole_hole', OUTLINE, [widdershinsBox(1, 1, 4, 4), widdershinsBox(4, 1, 7, 4)]],
    ['contact_outline_itself', notched(), [widdershinsBox(1, 1, 3, 3)]],
    ['contact_hole_itself', clockwiseBox(0, 0, 30, 30), [reversedRing(notched(10))]],
    ['hole_outside_outline', OUTLINE, [widdershinsBox(12, 12, 14, 14)]],
    ['hole_inside_hole', OUTLINE, [widdershinsBox(2, 2, 8, 8), widdershinsBox(4, 4, 6, 6)]],
    ['hole_inside_hole_inner_first', OUTLINE, [widdershinsBox(4, 4, 6, 6), widdershinsBox(2, 2, 8, 8)]],
];

function loopConflicts() {
    const make = caseOf('loop_conflicts');
    return CONFLICT_BASES.flatMap(([name, outline, holes]) => [
        make(name, outline, withHoles(holes)),
        make(`${name}_after_removals`, withMidpoints(outline), withHoles(holes.map(withMidpoints))),
        make(`${name}_after_reversal`, reversedRing(outline), withHoles(holes.map(reversedRing))),
    ]);
}

/**
 * Two vertices of the top edge, pushed in by the same amount and mirrored: their deviations are bit-identical and under
 * the floor, and each is above it once the other is gone. So which of the two survives is the tie rule's alone.
 */
const TIED_DEPTH = 5 * 2 ** -19;
const TIED_RING = ring([[0, 0], [0, 10], [3, 10 - TIED_DEPTH], [7, 10 - TIED_DEPTH], [10, 10], [10, 0]]);

/** A square with its midpoints pushed out on every side. */
const BUMP = 3e-5;
const BUMPED_SQUARE = ring([
    [0, 0], [-BUMP, 5], [0, 10], [5, 10 + BUMP], [10, 10], [10 + BUMP, 5], [10, 0], [5, -BUMP],
]);

/** The staircase row, which the coverage check reads by name. */
export const STAIRCASE_ROW = 'staircase_above_the_floor';

function canonicalisation() {
    const make = caseOf('canonicalisation');
    const arc = ring([[0, 0], [0, 10], [10, 10], [10, 0],
        ...Array.from({length: 199}, (_unused, i) => {
            const x = 10 - (i + 1) * 0.05;
            return [x, 0.04 * 4 * x * (10 - x) / 100];
        })]);
    // Eight steps along the bottom edge, each rising by 1e-3: every corner lies well above the floor from its chord.
    const staircase = ring([[0, 0], [0, 10], [10, 10], [10, 0],
        [8, 0], [8, 1e-3], [6, 1e-3], [6, 2e-3], [4, 2e-3], [4, 3e-3], [2, 3e-3], [2, 4e-3]]);
    const pinnedRing = ring([[0, 0], [0, 10], [10, 10], [10, 0], [5, 1e-5]]);
    return [
        make('collinear_midpoints', withMidpoints(OUTLINE)),
        make('collinear_samples', withMidpoints(withMidpoints(OUTLINE))),
        make('arc_run_above_the_floor', arc),
        make(STAIRCASE_ROW, staircase),
        make('pinned_under_weights', pinnedRing, {weights: [1, 1, 1, 2, 1], perceptualFloor: 1e-3}),
        make('pinned_twin_unweighted', pinnedRing, {perceptualFloor: 1e-3}),
        make('held_at_three', OUTLINE, {perceptualFloor: 10}),
        make('triangle', ring([[0, 0], [0, 10], [10, 0]])),
        make('equal_deviations', TIED_RING),
        make('noise_floor_default', BUMPED_SQUARE),
        make('noise_floor_zero', BUMPED_SQUARE, {noiseFloor: 0}),
        make('noise_floor_above_perceptual', BUMPED_SQUARE, {noiseFloor: 1e-3}),
        make('noise_floor_below_perceptual', BUMPED_SQUARE, {noiseFloor: 1e-9}),
        make('perceptual_floor_above_noise_floor', BUMPED_SQUARE, {perceptualFloor: 1e-3, noiseFloor: 1e-9}),
    ];
}

/** Square sides of the binades node 5 pins, the double below each threshold and the threshold itself. */
const THRESHOLD_BINADES = [-1022, -10, -2, 0, 1, 10, 100, 1021];

const square = side => clockwiseBox(0, 0, side, side);

function normalisation(upstream) {
    const make = caseOf('normalisation');
    const smallest = upstream.numeric.SMALLEST_NORMAL_DOUBLE;
    const binades = thresholdBinades(JITLESS_WINDOW);
    const thresholdSides = THRESHOLD_BINADES.flatMap(k => {
        const {threshold} = binades.find(binade => binade.k === k);
        return [['below', nextDown(threshold)], ['at', threshold]].map(([place, side]) =>
            [`threshold_binade_${k < 0 ? 'minus_' : ''}${Math.abs(k)}_${place}`, side]);
    });
    const sides = [
        ['side_2_pow_minus_1022', smallest], ['side_largest_subnormal', nextDown(smallest)],
        ['side_above_2_pow_minus_1022', nextUp(smallest)], ['side_2_pow_1022', 2 ** 1022],
        ['side_below_2_pow_1022', nextDown(2 ** 1022)], ['side_above_2_pow_1022', nextUp(2 ** 1022)],
        ...thresholdSides,
    ];
    return [
        ...sides.map(([name, side]) => make(name, square(side))),
        make('zeros_positive', ring([[0, 0], [0, 1], [1, 1], [1, 0]])),
        make('zeros_negative', ring([[-0, -0], [-0, 1], [1, 1], [1, -0]])),
        make('zeros_mixed', ring([[-0, 0], [0, 1], [1, 1], [1, -0]])),
        make('translated_1e15', clockwiseBox(1e15, 1e15, 1e15 + 1, 1e15 + 1)),
        make('translated_minus_1e15', clockwiseBox(-1e15, -1e15, -1e15 + 1, -1e15 + 1)),
        make('translated_mixed_1e15', clockwiseBox(1e15, -1e15, 1e15 + 1, -1e15 + 1)),
        make('extent_on_one_axis_three', ring([[0, 0], [0, 5], [0, 10]])),
        make('extent_on_one_axis_four', ring([[0, 0], [0, 3], [0, 6], [0, 10]])),
    ];
}

/** The `extent` rows, which the coverage check reads by name. */
export const EXTENT_ROWS = {
    issueNarrow: 'issue_half_side_4_4e307',
    issueInfinite: 'issue_half_side_1e308',
    issueSubnormal: 'issue_side_1e_310',
    ceiling: 'side_2_pow_1022',
    belowFirstFlagged: 'side_below_first_flagged',
    firstFlagged: 'side_first_flagged',
    zeroFour: 'zero_side_four_points',
    zeroThree: 'zero_side_three_points',
    besideCrossing: 'beside_a_holed_crossing',
    holed: 'holed_without_a_conflict',
};

function extent(upstream) {
    const make = caseOf('extent');
    const half = side => clockwiseBox(-side, -side, side, side);
    const flagged = side => setsDegenerateExtent(upstream, {vertices: square(side), options: {}});
    // The exponent is the rounded log, so the first side that sets the flag lies above 2^1022 (SSC.F66).
    const first = leastHolding(2 ** 1022, 2 ** 1023, flagged);
    return [
        make(EXTENT_ROWS.issueNarrow, half(4.4e307)),
        make(EXTENT_ROWS.issueInfinite, half(1e308)),
        make(EXTENT_ROWS.issueSubnormal, square(1e-310)),
        make(EXTENT_ROWS.ceiling, square(2 ** 1022)),
        make(EXTENT_ROWS.belowFirstFlagged, square(nextDown(first))),
        make(EXTENT_ROWS.firstFlagged, square(first)),
        make(EXTENT_ROWS.zeroFour, ring([[5, 5], [5, 5], [5, 5], [5, 5]])),
        make(EXTENT_ROWS.zeroThree, ring([[0, 0], [0, 0], [0, 0]])),
        make(EXTENT_ROWS.besideCrossing, half(1e308),
            withHoles([widdershinsBox(8e307, -1e307, 1.2e308, 1e307)])),
        make(EXTENT_ROWS.holed, half(4.4e307), withHoles([widdershinsBox(-1e307, -1e307, 1e307, 1e307)])),
    ];
}

/**
 * A square of ten units about the origin, a slot in its top whose floor lies at 0, and below it a spike whose apex lies
 * `gap` under that floor.
 */
const slotted = gap => ring([
    [-5, -5], [-5, 5], [-1, 5], [-1, 0], [1, 0], [1, 5], [5, 5], [5, -5], [1, -5], [0, -gap], [-1, -5],
]);

/** The `outline_rules` rows of a threshold, which the coverage check compares. */
export const NEAR_CONTACT_PREFIX = 'near_contact_';

function outlineRules(upstream) {
    const make = caseOf('outline_rules');
    const clear = gap => {
        const raw = prepareRaw(upstream, {vertices: slotted(gap), options: {}});
        const outline = outlineOf(upstream, raw);
        // A refused ring states no outline, and so is not clear of contact.
        return outline !== undefined && !outline.includes('contact');
    };
    const nearest = leastHolding(...FLOOR_BRACKET, clear);
    return [
        make('figure_eight', ring([[0, 0], [0, 10], [10, 0], [10, 10]])),
        make('pinch_touching', notched()),
        ...aroundTwoBelowNamed(nearest)
            .map(([place, gap]) => make(`${NEAR_CONTACT_PREFIX}${place}`, slotted(gap))),
        make('zero_area_triangle', ring([[0, 0], [5, 0], [10, 0]])),
        make('thin_sliver', ring([[0, 0], [0, 10], [1e-7, 5]])),
        make('three_coincident_points', ring([[3, 3], [3, 3], [3, 3]])),
        make('four_coincident_points', ring([[3, 3], [3, 3], [3, 3], [3, 3]])),
    ];
}

export function geometryFamilies(upstream) {
    return [...loopConflicts(), ...canonicalisation(), ...normalisation(upstream), ...extent(upstream),
        ...outlineRules(upstream)];
}
