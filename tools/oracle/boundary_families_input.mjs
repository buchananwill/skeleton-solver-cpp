// The families that exercise what the boundary stage checks of its input, before and at the weight door (boundary
// decision 55): `vertex_checks`, `weight_door`, `winding` and `options`.
import {prepareRaw} from './boundary_probe.mjs';
import {
    OUTLINE, SLIVER, aroundNamed, aroundTwoBelowNamed, caseOf, clockwiseBox, holeOf, reversedRing, ring, widdershinsBox,
    withHoles,
} from './boundary_shapes.mjs';
import {leastHolding, nextUp} from './double_bits.mjs';

const HOLE_A = widdershinsBox(1, 1, 3, 3);
const HOLE_B = widdershinsBox(5, 5, 7, 7);
const ONES = [1, 1, 1, 1];

/** A ring with one coordinate replaced. */
const poisoned = (vertices, index, axis, value) =>
    vertices.map((vertex, i) => i === index ? {...vertex, [axis]: value} : vertex);

function vertexChecks() {
    const make = caseOf('vertex_checks');
    const bad = [['nan', NaN], ['inf', Infinity], ['neg_inf', -Infinity]];
    const positions = [['first', 0], ['middle', 2], ['last', 3]];
    const nonFinite = ['x', 'y'].flatMap(axis => bad.flatMap(([word, value]) => positions.flatMap(([place, index]) => [
        make(`outline_${word}_${axis}_${place}`, poisoned(OUTLINE, index, axis, value)),
        make(`second_hole_${word}_${axis}_${place}`, OUTLINE,
            withHoles([HOLE_A, poisoned(HOLE_B, index, axis, value)])),
    ])));
    return [
        ...[0, 1, 2].map(count => make(`outline_${count}_vertices`, OUTLINE.slice(0, count))),
        ...[0, 2].map(count => make(`first_hole_${count}_vertices`, OUTLINE, withHoles([HOLE_A.slice(0, count)]))),
        make('second_hole_2_vertices', OUTLINE, withHoles([HOLE_A, HOLE_B.slice(0, 2)])),
        ...nonFinite,
        make('two_vertices_with_nan', [OUTLINE[0], {x: NaN, y: 0}]),
        make('short_outline_before_nan_hole', OUTLINE.slice(0, 2), withHoles([poisoned(HOLE_A, 1, 'x', NaN)])),
        make('short_hole_before_nan_second_hole', OUTLINE,
            withHoles([HOLE_A.slice(0, 2), poisoned(HOLE_B, 1, 'y', NaN)])),
        make('nan_outline_before_short_hole', poisoned(OUTLINE, 1, 'x', NaN), withHoles([HOLE_A.slice(0, 2)])),
    ];
}

/** The floors the ratio rows are placed at, each beside the word that names it in a case's name. */
export const RATIO_FLOORS = [['default', undefined], ['0_0001', 1e-4], ['0_01', 1e-2]];

/** The name of the ratio row at a floor and a side of the bound, which the coverage check reads. */
export const ratioRowName = (floorWord, side) => `ratio_floor_${floorWord}_${side}`;

function ratioCases(upstream) {
    const make = caseOf('weight_door');
    return RATIO_FLOORS.flatMap(([floorWord, floor]) => {
        const options = floor === undefined ? {} : {perceptualFloor: floor};
        const bound = upstream.numeric.maxWeightRatio(upstream.boundary.resolvePerceptualFloor(options));
        return aroundNamed(bound).flatMap(([side, ratio]) => [
            make(ratioRowName(floorWord, side), OUTLINE, {...options, weights: [1, 1, 1, ratio]}),
            make(`ratio_across_loops_floor_${floorWord}_${side}`, OUTLINE,
                {...options, weights: ONES, holes: [holeOf(HOLE_A, [ratio, 1, 1, 1])]}),
        ]);
    });
}

/**
 * The hole whose vertex 0, at height `y`, lies on the bottom edge's chord at `y` equal to 0, with weights that differ
 * either side of it: the turn at that vertex grows with `y`. The chord runs through the centre of `TURN_OUTLINE`, so
 * that normalisation leaves `y` all of its bits and one ulp of it moves the turn's sine by one ulp of the sine.
 */
const turnHole = y => ring([[0, y], [1, 0], [1, 2], [-1, 2], [-1, 0]]);
const TURN_OUTLINE = clockwiseBox(-5, -5, 5, 5);
const TURN_WEIGHTS = [2, 1, 1, 1, 1];
/** The turn-bar rows' names begin so, then a place from `aroundTwoBelowNamed`. */
export const TURN_BAR_PREFIX = 'turn_bar_';

function turnCases(upstream) {
    const make = caseOf('weight_door');
    const holed = y => ({vertices: TURN_OUTLINE, options: withHoles([holeOf(turnHole(y), TURN_WEIGHTS)])});
    const refused = y => {
        const raw = prepareRaw(upstream, holed(y));
        return 'refusal' in raw && raw.refusal.kind === 'weight-change-without-corner';
    };
    const bar = leastHolding(1e-9, 1e-2, y => !refused(y));
    return aroundTwoBelowNamed(bar).map(([place, y]) => {
        const {vertices, options} = holed(y);
        return make(`${TURN_BAR_PREFIX}${place}`, vertices, options);
    });
}

/** The least `x` above twice `slowest` whose next double divides to the same double by `slowest`. */
function dividesEqual(slowest) {
    for (let x = 2 * slowest, steps = 0; steps < 1e6; x = nextUp(x), steps++) {
        if (x / slowest === nextUp(x) / slowest) return [x, nextUp(x)];
    }
    throw new Error(`no two adjacent weights divide equal by ${slowest}`);
}

function weightCases(upstream) {
    const make = caseOf('weight_door');
    const refusedWeights = [['zero', 0], ['negative_zero', -0], ['minus_one', -1], ['nan', NaN], ['inf', Infinity],
        ['neg_inf', -Infinity]];
    const [x, y] = dividesEqual(3);
    return [
        make('outline_count_short', OUTLINE, {weights: [1, 1, 1]}),
        make('outline_count_long', OUTLINE, {weights: [1, 1, 1, 1, 1]}),
        make('hole_count_short', OUTLINE, withHoles([holeOf(HOLE_A, [1, 1, 1])])),
        make('hole_count_long', OUTLINE, withHoles([holeOf(HOLE_A, [1, 1, 1, 1, 1])])),
        make('second_hole_count_short', OUTLINE, withHoles([holeOf(HOLE_A, ONES), holeOf(HOLE_B, [1, 1, 1])])),
        make('second_hole_count_long', OUTLINE, withHoles([holeOf(HOLE_A, ONES), holeOf(HOLE_B, [1, 1, 1, 1, 1])])),
        make('hole_count_after_outline_empty', OUTLINE, withHoles([holeOf(HOLE_A, [1, 1, 1])], {weights: []})),
        make('hole_count_beats_outline_zero', OUTLINE,
            withHoles([holeOf(HOLE_A, [1, 1, 1])], {weights: [1, 0, 1, 1]})),
        ...refusedWeights.flatMap(([word, value]) => [
            make(`outline_${word}`, OUTLINE, {weights: [1, 1, value, 1]}),
            make(`hole_${word}`, OUTLINE, withHoles([holeOf(HOLE_A, [1, value, 1, 1])])),
        ]),
        make('first_offender_of_two', OUTLINE, {weights: [1, 0, 1, NaN]}),
        ...ratioCases(upstream),
        ...turnCases(upstream),
        make('divide_equal_at_a_corner', OUTLINE, {weights: [3, x, y, 3]}),
        make('divide_equal_collinear', ring([[0, 0], [0, 5], [0, 10], [10, 10], [10, 0]]), {weights: [x, y, 3, 3, 3]}),
    ];
}

function windingCases() {
    const make = caseOf('winding');
    const orientations = [['cw', false], ['ccw', true]];
    const wound = (vertices, reverse) => reverse ? reversedRing(vertices) : vertices;
    const loopsWound = orientations.flatMap(([o, reverseOutline]) => orientations.flatMap(([a, reverseA]) =>
        orientations.map(([b, reverseB]) => [`outline_${o}_hole_a_${a}_hole_b_${b}`, wound(OUTLINE, reverseOutline),
            [wound(HOLE_A, !reverseA), wound(HOLE_B, !reverseB)]])));
    const policies = [['normalise', true], ['as_given', false]];
    const weighted = [['', undefined], ['_weighted', [[1, 2, 1, 2], [1, 1, 2, 2], [2, 1, 1, 2]]]];
    const holed = loopsWound.flatMap(([name, outline, holes]) => weighted.flatMap(([tag, weights]) =>
        policies.map(([policy, normaliseWinding]) => make(`${name}${tag}_${policy}`, outline, {
            holes: holes.map((vertices, k) => holeOf(vertices, weights?.[k + 1])),
            weights: weights?.[0],
            normaliseWinding,
        }))));
    const single = orientations.flatMap(([word, reverse]) => policies.map(([policy, normaliseWinding]) =>
        make(`single_${word}_${policy}`, wound(OUTLINE, reverse), {normaliseWinding})));
    const slivers = [['ccw', SLIVER], ['cw', reversedRing(SLIVER)]].flatMap(([word, vertices]) =>
        policies.map(([policy, normaliseWinding]) =>
            make(`sliver_hole_${word}_${policy}`, OUTLINE, {holes: [holeOf(vertices)], normaliseWinding})));
    return [
        ...holed,
        ...single,
        make('single_ccw_weighted_as_given', reversedRing(OUTLINE), {weights: [1, 2, 1, 2], normaliseWinding: false}),
        ...slivers,
    ];
}

function optionCases() {
    const make = caseOf('options');
    const perceptual = [['zero', 0], ['minus_one', -1], ['nan', NaN], ['infinity', Infinity], ['tiny', 1e-300],
        ['half', 0.5]];
    const noise = [['minus_one', -1], ['nan', NaN], ['infinity', Infinity]];
    return [
        ...perceptual.map(([word, floor]) => make(`perceptual_floor_${word}`, OUTLINE, {perceptualFloor: floor})),
        ...noise.map(([word, floor]) => make(`noise_floor_${word}`, OUTLINE, {noiseFloor: floor})),
    ];
}

export function inputFamilies(upstream) {
    return [...vertexChecks(), ...weightCases(upstream), ...windingCases(), ...optionCases()];
}
