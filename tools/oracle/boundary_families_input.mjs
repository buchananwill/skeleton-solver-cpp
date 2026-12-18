// The families that exercise what the boundary stage checks of its input, before and at the weight door (boundary
// decision 55): `vertex_checks`, `weight_door`, `winding` and `options`. Their inputs are integers and upstream's own
// constants; thresholds are found by asking upstream where its answer changes.
import {nextDown, nextUp} from './double_bits.mjs';
import {prepareRaw} from './boundary_probe.mjs';
import {
    aroundTwoBelow, boundaryCase, clockwiseSquare, leastHolding, reversedRing, ring, widdershinsSquare,
} from './boundary_shapes.mjs';

const OUTLINE = clockwiseSquare(10);
const HOLE_A = widdershinsSquare(1, 3);
const HOLE_B = widdershinsSquare(5, 7);
const ONES = [1, 1, 1, 1];
const holeOf = (vertices, weights) => ({vertices, weights});
/** Options of holes, each given as a ring or as a hole with weights. */
const withHoles = (holes, extra = {}) =>
    ({holes: holes.map(hole => Array.isArray(hole) ? holeOf(hole) : hole), ...extra});

/** A ring with one coordinate replaced. */
const poisoned = (vertices, index, axis, value) =>
    vertices.map((vertex, i) => i === index ? {...vertex, [axis]: value} : vertex);

function vertexChecks() {
    const bad = [['nan', NaN], ['inf', Infinity], ['neg_inf', -Infinity]];
    const positions = [['first', 0], ['middle', 2], ['last', 3]];
    const nonFinite = ['x', 'y'].flatMap(axis => bad.flatMap(([word, value]) => positions.flatMap(([place, index]) => [
        boundaryCase('vertex_checks', `outline_${word}_${axis}_${place}`, poisoned(OUTLINE, index, axis, value)),
        boundaryCase('vertex_checks', `second_hole_${word}_${axis}_${place}`, OUTLINE,
            withHoles([HOLE_A, poisoned(HOLE_B, index, axis, value)])),
    ])));
    return [
        ...[0, 1, 2].map(count => boundaryCase('vertex_checks', `outline_${count}_vertices`, OUTLINE.slice(0, count))),
        ...[0, 2].map(count => boundaryCase('vertex_checks', `first_hole_${count}_vertices`, OUTLINE,
            withHoles([HOLE_A.slice(0, count)]))),
        boundaryCase('vertex_checks', 'second_hole_2_vertices', OUTLINE, withHoles([HOLE_A, HOLE_B.slice(0, 2)])),
        ...nonFinite,
        boundaryCase('vertex_checks', 'two_vertices_with_nan', [OUTLINE[0], {x: NaN, y: 0}]),
        boundaryCase('vertex_checks', 'short_outline_before_nan_hole', OUTLINE.slice(0, 2),
            withHoles([poisoned(HOLE_A, 1, 'x', NaN)])),
        boundaryCase('vertex_checks', 'short_hole_before_nan_second_hole', OUTLINE,
            withHoles([HOLE_A.slice(0, 2), poisoned(HOLE_B, 1, 'y', NaN)])),
        boundaryCase('vertex_checks', 'nan_outline_before_short_hole', poisoned(OUTLINE, 1, 'x', NaN),
            withHoles([HOLE_A.slice(0, 2)])),
    ];
}

/** The doubles, one ulp either side of `bound` and itself, as weights of one edge against ones. */
const aroundBound = bound => [nextDown(bound), bound, nextUp(bound)];

function ratioCases(upstream) {
    const floors = [undefined, 1e-4, 1e-2];
    return floors.flatMap(floor => {
        const options = floor === undefined ? {} : {perceptualFloor: floor};
        const bound = upstream.numeric.maxWeightRatio(floor ?? 1e-6);
        return aroundBound(bound).flatMap((ratio, i) => {
            const side = ['below', 'at', 'above'][i];
            const where = `floor_${floor ?? 'default'}_${side}`.replace('-', '_').replace('.', '_');
            return [
                boundaryCase('weight_door', `ratio_${where}`, OUTLINE, {...options, weights: [1, 1, 1, ratio]}),
                boundaryCase('weight_door', `ratio_across_loops_${where}`, OUTLINE,
                    {...options, weights: ONES, holes: [holeOf(HOLE_A, [ratio, 1, 1, 1])]}),
            ];
        });
    });
}

/**
 * The hole whose vertex 0, at height `y`, lies on the bottom edge's chord at `y` equal to 1, with weights that differ
 * either side of it: the turn at that vertex grows with `y`.
 */
const turnHole = y => ring([[2, y], [3, 1], [3, 3], [1, 3], [1, 1]]);
const TURN_WEIGHTS = [2, 1, 1, 1, 1];

function turnCases(upstream) {
    const refused = y => {
        const raw = prepareRaw(upstream, {
            vertices: OUTLINE, options: withHoles([holeOf(turnHole(y), TURN_WEIGHTS)]),
        });
        return 'refusal' in raw && raw.refusal.kind === 'weight-change-without-corner';
    };
    const bar = leastHolding(1, 1.01, y => !refused(y));
    const places = ['below_2', 'below_1', 'at', 'above_1'];
    return aroundTwoBelow(bar).map((y, i) => boundaryCase('weight_door', `turn_bar_${places[i]}`, OUTLINE,
        withHoles([holeOf(turnHole(y), TURN_WEIGHTS)])));
}

/** The least `x` above twice `slowest` whose next double divides to the same double by `slowest`. */
function dividesEqual(slowest) {
    for (let x = 2 * slowest, steps = 0; steps < 1e6; x = nextUp(x), steps++) {
        if (x / slowest === nextUp(x) / slowest) return [x, nextUp(x)];
    }
    throw new Error(`no two adjacent weights divide equal by ${slowest}`);
}

function weightCases(upstream) {
    const zeros = [['zero', 0], ['negative_zero', -0], ['minus_one', -1], ['nan', NaN], ['inf', Infinity],
        ['neg_inf', -Infinity]];
    const [x, y] = dividesEqual(3);
    return [
        boundaryCase('weight_door', 'outline_count_short', OUTLINE, {weights: [1, 1, 1]}),
        boundaryCase('weight_door', 'outline_count_long', OUTLINE, {weights: [1, 1, 1, 1, 1]}),
        boundaryCase('weight_door', 'hole_count_short', OUTLINE, withHoles([holeOf(HOLE_A, [1, 1, 1])])),
        boundaryCase('weight_door', 'hole_count_long', OUTLINE, withHoles([holeOf(HOLE_A, [1, 1, 1, 1, 1])])),
        boundaryCase('weight_door', 'second_hole_count_short', OUTLINE,
            withHoles([holeOf(HOLE_A, ONES), holeOf(HOLE_B, [1, 1, 1])])),
        boundaryCase('weight_door', 'hole_count_after_outline_empty', OUTLINE,
            withHoles([holeOf(HOLE_A, [1, 1, 1])], {weights: []})),
        boundaryCase('weight_door', 'hole_count_beats_outline_zero', OUTLINE,
            withHoles([holeOf(HOLE_A, [1, 1, 1])], {weights: [1, 0, 1, 1]})),
        ...zeros.flatMap(([word, value]) => [
            boundaryCase('weight_door', `outline_${word}`, OUTLINE, {weights: [1, 1, value, 1]}),
            boundaryCase('weight_door', `hole_${word}`, OUTLINE, withHoles([holeOf(HOLE_A, [1, value, 1, 1])])),
        ]),
        boundaryCase('weight_door', 'first_offender_of_two', OUTLINE, {weights: [1, 0, 1, NaN]}),
        ...ratioCases(upstream),
        ...turnCases(upstream),
        boundaryCase('weight_door', 'divide_equal_at_a_corner', OUTLINE, {weights: [3, x, y, 3]}),
        boundaryCase('weight_door', 'divide_equal_collinear', ring([[0, 0], [0, 5], [0, 10], [10, 10], [10, 0]]),
            {weights: [x, y, 3, 3, 3]}),
    ];
}

function windingCases() {
    const orientations = [['cw', false], ['ccw', true]];
    const wound = (vertices, reverse) => reverse ? reversedRing(vertices) : vertices;
    const loopsWound = [];
    for (const [o, reverseOutline] of orientations) {
        for (const [a, reverseA] of orientations) {
            for (const [b, reverseB] of orientations) {
                loopsWound.push([`outline_${o}_hole_a_${a}_hole_b_${b}`, wound(OUTLINE, reverseOutline),
                    [wound(HOLE_A, !reverseA), wound(HOLE_B, !reverseB)]]);
            }
        }
    }
    const policies = [['normalise', true], ['as_given', false]];
    const weighted = [['', undefined], ['_weighted', [[1, 2, 1, 2], [1, 1, 2, 2], [2, 1, 1, 2]]]];
    const holed = loopsWound.flatMap(([name, outline, holes]) => weighted.flatMap(([tag, weights]) =>
        policies.map(([policy, normaliseWinding]) => boundaryCase('winding', `${name}${tag}_${policy}`, outline, {
            holes: holes.map((vertices, k) => holeOf(vertices, weights?.[k + 1])),
            weights: weights?.[0],
            normaliseWinding,
        }))));
    const single = orientations.flatMap(([word, reverse]) => policies.map(([policy, normaliseWinding]) =>
        boundaryCase('winding', `single_${word}_${policy}`, wound(OUTLINE, reverse), {normaliseWinding})));
    const sliver = ring([[2, 2], [8, 2], [5, 2 + 1e-9]]);
    const slivers = [['ccw', sliver], ['cw', reversedRing(sliver)]].flatMap(([word, vertices]) =>
        policies.map(([policy, normaliseWinding]) =>
            boundaryCase('winding', `sliver_hole_${word}_${policy}`, OUTLINE,
                {holes: [holeOf(vertices)], normaliseWinding})));
    return [
        ...holed,
        ...single,
        boundaryCase('winding', 'single_ccw_weighted_as_given', reversedRing(OUTLINE),
            {weights: [1, 2, 1, 2], normaliseWinding: false}),
        ...slivers,
    ];
}

function optionCases() {
    const perceptual = [['zero', 0], ['minus_one', -1], ['nan', NaN], ['infinity', Infinity], ['tiny', 1e-300],
        ['half', 0.5]];
    const noise = [['minus_one', -1], ['nan', NaN], ['infinity', Infinity]];
    return [
        ...perceptual.map(([word, floor]) =>
            boundaryCase('options', `perceptual_floor_${word}`, OUTLINE, {perceptualFloor: floor})),
        ...noise.map(([word, floor]) => boundaryCase('options', `noise_floor_${word}`, OUTLINE, {noiseFloor: floor})),
    ];
}

export function inputFamilies(upstream) {
    return [...vertexChecks(), ...weightCases(upstream), ...windingCases(), ...optionCases()];
}
